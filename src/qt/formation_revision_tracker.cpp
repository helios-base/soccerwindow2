// -*-c++-*-

/*!
  \file formation_revision_tracker.cpp
  \brief the revision of a formation file opened in the formation editor,
  and the revisions to record at a save Source File.
*/

/*
 *Copyright:

 Copyright (C) Hidehisa AKIYAMA

 This code is free software; you can redistribute it and/or modify
 it under the terms of the GNU General Public License as published by
 the Free Software Foundation; either version 3, or (at your option)
 any later version.

 This code is distributed in the hope that it will be useful,
 but WITHOUT ANY WARRANTY; without even the implied warranty of
 MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 GNU General Public License for more details.

 You should have received a copy of the GNU General Public License
 along with this code; see the file COPYING.  If not, write to
 the Free Software Foundation, 675 Mass Ave, Cambridge, MA 02139, USA.

 *EndCopyright:
 */

/////////////////////////////////////////////////////////////////////

#ifdef HAVE_CONFIG_H
#include <config.h>
#endif

#include "formation_revision_tracker.h"

#include "formation_revision_store.h"

#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonParseError>
#include <QRegularExpression>

#include <algorithm>
#include <set>
#include <vector>

namespace {

QString
absolute_path( const QString & path )
{
    return QFileInfo( path ).absoluteFilePath();
}

void
set_error( QString * error,
           const QString & message )
{
    if ( error )
    {
        *error = message;
    }
}

//! read the bytes of a file
bool
read_bytes( const QString & path,
            QByteArray * bytes,
            QString * error )
{
    QFile file( path );
    if ( ! file.open( QIODevice::ReadOnly ) )
    {
        set_error( error, QStringLiteral( "Could not read %1: %2" ).arg( path, file.errorString() ) );
        return false;
    }

    *bytes = file.readAll();
    return true;
}

//! read the contents of a formation file
std::optional< FormationContents >
read_contents( const QString & path )
{
    return FormationContents::create_from_file( QFile::encodeName( path ).toStdString() );
}

//! the revision of the ID, or nullptr
const FormationRevision *
find_revision( const std::vector< FormationRevision > & revisions,
               const QString & id )
{
    if ( id.isEmpty() )
    {
        return nullptr;
    }

    for ( const FormationRevision & rev : revisions )
    {
        if ( rev.id_ == id )
        {
            return &rev;
        }
    }
    return nullptr;
}

//! the newest revision of the contents hash, or nullptr
const FormationRevision *
newest_with_hash( const std::vector< FormationRevision > & revisions,
                  const QString & hash )
{
    for ( std::vector< FormationRevision >::const_reverse_iterator it = revisions.rbegin();
          it != revisions.rend();
          ++it )
    {
        if ( it->contents_hash_ == hash )
        {
            return &*it;
        }
    }
    return nullptr;
}

/*!
  the revisions of the change that ends at the revision, from the first
  revision of the change: the revisions are followed to the parents while
  "continues" is true (S25)
*/
std::vector< const FormationRevision * >
change_chain( const std::vector< FormationRevision > & revisions,
              const QString & last_id )
{
    std::vector< const FormationRevision * > chain;
    std::set< QString > visited;

    const FormationRevision * rev = find_revision( revisions, last_id );
    while ( rev
            && visited.insert( rev->id_ ).second )
    {
        chain.insert( chain.begin(), rev );
        if ( ! rev->continues_ )
        {
            break;
        }
        rev = find_revision( revisions, rev->parent_ );
    }

    return chain;
}

}

/*-------------------------------------------------------------------*/
QString
FormationRevisionTracker::get_current_author()
{
    QString user = qEnvironmentVariable( "USER" );
    if ( user.isEmpty() )
    {
        user = qEnvironmentVariable( "USERNAME" );
    }
    if ( user.isEmpty() )
    {
        user = QStringLiteral( "unknown" );
    }
    return user;
}

/*-------------------------------------------------------------------*/
QString
FormationRevisionTracker::read_version( const QByteArray & bytes )
{
    QJsonParseError error;
    const QJsonDocument doc = QJsonDocument::fromJson( bytes, &error );
    if ( error.error != QJsonParseError::NoError
         || ! doc.isObject() )
    {
        return QString();
    }

    return doc.object().value( QStringLiteral( "version" ) ).toString();
}

/*-------------------------------------------------------------------*/
std::vector< FormationRevisionTracker::Backup >
FormationRevisionTracker::find_backups( const QString & conf_path )
{
    std::vector< Backup > backups;

    // FILE_YYYYmmdd-HHMMSS, the name made by the old automatic backup (S19)
    const QFileInfo conf( conf_path );
    const QRegularExpression pattern( QStringLiteral( "^" )
                                      + QRegularExpression::escape( conf.fileName() )
                                      + QStringLiteral( "_(\\d{8}-\\d{6})$" ) );

    const QDir dir = conf.absoluteDir();
    for ( const QString & name : dir.entryList( QDir::Files | QDir::Hidden, QDir::Name ) )
    {
        const QRegularExpressionMatch match = pattern.match( name );
        if ( ! match.hasMatch() )
        {
            continue;
        }

        // the local time of the computer that saved it
        const QDateTime local = QDateTime::fromString( match.captured( 1 ), QStringLiteral( "yyyyMMdd-HHmmss" ) );
        if ( ! local.isValid() )
        {
            continue;
        }

        Backup backup;
        backup.path_ = dir.absoluteFilePath( name );
        backup.name_ = name;
        backup.time_ = local.toUTC();
        backups.push_back( backup );
    }

    std::stable_sort( backups.begin(), backups.end(),
                      []( const Backup & lhs,
                          const Backup & rhs )
                        {
                            return lhs.time_ < rhs.time_;
                        } );
    return backups;
}

/*-------------------------------------------------------------------*/
FormationRevisionTracker::BackupImport
FormationRevisionTracker::examine_backups( const QString & conf_path )
{
    return process_backups( conf_path, false );
}

/*-------------------------------------------------------------------*/
FormationRevisionTracker::BackupImport
FormationRevisionTracker::import_backups( const QString & conf_path )
{
    return process_backups( conf_path, true );
}

/*-------------------------------------------------------------------*/
FormationRevisionTracker::BackupImport
FormationRevisionTracker::process_backups( const QString & conf_path,
                                           const bool write )
{
    BackupImport result;

    const QString path = absolute_path( conf_path );
    FormationRevisionStore store( FormationRevisionStore::make_default_root( path ) );
    const std::vector< FormationRevision > revisions = store.list();

    // the backups imported before (S19)
    std::set< QString > sources;
    for ( const FormationRevision & rev : revisions )
    {
        if ( ! rev.source_.isEmpty() )
        {
            sources.insert( rev.source_ );
        }
    }

    // the revisions in the order of the time, with the backups imported
    // here: the previous one in the time becomes the parent of a backup
    struct Entry {
        QDateTime time_;
        QString id_; //!< empty for a backup examined but not written
        QString hash_;
        std::optional< FormationContents > contents_; //!< only for a backup imported here
    };
    std::vector< Entry > timeline;
    for ( const FormationRevision & rev : revisions )
    {
        timeline.push_back( Entry{ rev.created_at_, rev.id_, rev.contents_hash_, std::nullopt } );
    }
    std::stable_sort( timeline.begin(), timeline.end(),
                      []( const Entry & lhs,
                          const Entry & rhs )
                        {
                            return lhs.time_ < rhs.time_;
                        } );

    for ( const Backup & backup : find_backups( path ) )
    {
        if ( sources.contains( backup.name_ ) )
        {
            // imported before
            result.skipped_ << backup.name_;
            continue;
        }

        QByteArray bytes;
        QString error;
        if ( ! read_bytes( backup.path_, &bytes, &error ) )
        {
            result.problems_ << backup.name_ + QStringLiteral( ": " ) + error;
            continue;
        }

        const std::optional< FormationContents > contents = read_contents( backup.path_ );
        if ( ! contents )
        {
            result.problems_ << backup.name_ + QStringLiteral( ": could not be read as a formation" );
            continue;
        }
        const QString hash = FormationRevisionStore::make_contents_hash( *contents );

        // the previous revision in the time. A backup of the same contents
        // adds nothing to the history
        const std::vector< Entry >::iterator next
            = std::upper_bound( timeline.begin(), timeline.end(), backup.time_,
                                []( const QDateTime & time,
                                    const Entry & entry )
                                  {
                                      return time < entry.time_;
                                  } );
        const Entry * previous = ( next == timeline.begin() ? nullptr : &*( next - 1 ) );
        if ( previous
             && previous->hash_ == hash )
        {
            result.skipped_ << backup.name_;
            continue;
        }

        Entry entry{ backup.time_, QString(), hash, contents };

        if ( write )
        {
            FormationRevision rev;
            rev.kind_ = QStringLiteral( "imported" );
            rev.created_at_ = backup.time_;
            rev.author_ = get_current_author();
            rev.file_ = QFileInfo( path ).fileName();
            rev.conf_version_ = read_version( bytes );
            rev.method_ = QString::fromStdString( contents->method_ );
            rev.contents_hash_ = hash;
            rev.source_ = backup.name_;
            if ( previous )
            {
                rev.parent_ = previous->id_;
                rev.summary_ = FormationRevisionStore::make_summary_text( previous->contents_
                                                                          ? previous->contents_
                                                                          : store.readContents( previous->id_ ),
                                                                          true,
                                                                          *contents );
            }
            else
            {
                rev.summary_ = FormationRevisionStore::make_summary_text( std::nullopt, false, *contents );
            }
            rev.summary_against_ = rev.parent_;

            if ( ! store.add( &rev, bytes, &error ) )
            {
                result.problems_ << backup.name_ + QStringLiteral( ": " ) + error;
                continue;
            }
            entry.id_ = rev.id_;
        }

        timeline.insert( next, entry );
        result.imported_ << backup.name_;
    }

    return result;
}

/*-------------------------------------------------------------------*/
FormationRevisionTracker::FormationRevisionTracker()
{

}

/*-------------------------------------------------------------------*/
void
FormationRevisionTracker::reset()
{
    M_conf_path.clear();
    M_base_id.clear();
    M_base_hash.clear();
    M_last_saved_id.clear();
    M_pending_save.reset();
}

/*-------------------------------------------------------------------*/
void
FormationRevisionTracker::forgetRevisions( const QStringList & ids )
{
    if ( ids.contains( M_base_id ) )
    {
        // the next save finds the revision of the contents on the disk
        // again, or records them as an external revision (S8)
        M_base_id.clear();
        M_base_hash.clear();
    }

    if ( ids.contains( M_last_saved_id ) )
    {
        M_last_saved_id.clear();
    }
}

/*-------------------------------------------------------------------*/
bool
FormationRevisionTracker::findBaseRevision( const FormationContents & contents )
{
    if ( ! M_base_id.isEmpty()
         || M_conf_path.isEmpty() )
    {
        return ! M_base_id.isEmpty();
    }

    const QString hash = FormationRevisionStore::make_contents_hash( contents );
    const FormationRevisionStore store( FormationRevisionStore::make_default_root( M_conf_path ) );
    const std::vector< FormationRevision > revisions = store.list();
    if ( const FormationRevision * same = newest_with_hash( revisions, hash ) )
    {
        M_base_id = same->id_;
        M_base_hash = hash;
        return true;
    }

    return false;
}

/*-------------------------------------------------------------------*/
FormationRevisionTracker::OpenResult
FormationRevisionTracker::open( const QString & conf_path,
                                const FormationContents & contents )
{
    reset();
    M_conf_path = absolute_path( conf_path );

    OpenResult result;

    // nothing is written if the file has no history (S7)
    FormationRevisionStore store( FormationRevisionStore::make_default_root( M_conf_path ) );
    if ( ! store.exists() )
    {
        return result;
    }

    const QString hash = FormationRevisionStore::make_contents_hash( contents );
    const std::vector< FormationRevision > revisions = store.list();

    if ( const FormationRevision * same = newest_with_hash( revisions, hash ) )
    {
        M_base_id = same->id_;
        M_base_hash = hash;
        result.base_id_ = same->id_;
        return result;
    }

    // changed outside the editor: recorded as an external revision (S7)
    QByteArray bytes;
    if ( ! read_bytes( M_conf_path, &bytes, &result.error_ ) )
    {
        return result;
    }

    FormationRevision rev;
    rev.kind_ = QStringLiteral( "external" );
    rev.created_at_ = QDateTime::currentDateTimeUtc();
    rev.author_ = get_current_author();
    rev.file_ = QFileInfo( M_conf_path ).fileName();
    rev.conf_version_ = read_version( bytes );
    rev.method_ = QString::fromStdString( contents.method_ );
    rev.contents_hash_ = hash;
    if ( ! revisions.empty() )
    {
        rev.parent_ = revisions.back().id_;
    }
    rev.summary_ = FormationRevisionStore::make_summary_text( store.readContents( rev.parent_ ),
                                                              ! rev.parent_.isEmpty(),
                                                              contents );
    rev.summary_against_ = rev.parent_;

    if ( ! store.add( &rev, bytes, &result.error_ ) )
    {
        return result;
    }

    M_base_id = rev.id_;
    M_base_hash = hash;
    result.recorded_ = true;
    result.base_id_ = rev.id_;
    return result;
}

/*-------------------------------------------------------------------*/
FormationRevisionTracker::SavePreview
FormationRevisionTracker::decideRevisions( const QString & save_path,
                                           const FormationContents & contents,
                                           const std::optional< FormationContents > & saved_contents )
{
    M_pending_save = makePendingSave( save_path, contents, saved_contents );
    return M_pending_save->preview_;
}

/*-------------------------------------------------------------------*/
FormationRevisionTracker::PendingSave
FormationRevisionTracker::makePendingSave( const QString & save_path,
                                           const FormationContents & contents,
                                           const std::optional< FormationContents > & saved_contents ) const
{
    PendingSave pending;
    SavePreview & preview = pending.preview_;

    pending.save_path_ = absolute_path( save_path );
    pending.method_ = QString::fromStdString( contents.method_ );
    pending.new_hash_ = FormationRevisionStore::make_contents_hash( contents );
    preview.file_name_ = QFileInfo( pending.save_path_ ).fileName();
    preview.history_dir_ = FormationRevisionStore::make_default_root( pending.save_path_ );

    const FormationRevisionStore store( preview.history_dir_ );
    const std::vector< FormationRevision > revisions = store.list();
    preview.history_is_new_ = revisions.empty();

    const bool same_file = ( ! M_conf_path.isEmpty()
                             && pending.save_path_ == M_conf_path );

    // the revision restored by "Restore Revision", kept in the contents (S35)
    pending.restored_from_ = QString::fromStdString( contents.state_.restored_from_ );

    //
    // the parent: the contents on the disk to be overwritten (S8)
    //
    bool has_parent = false;
    std::optional< FormationContents > parent_contents;
    if ( QFileInfo( pending.save_path_ ).isFile() )
    {
        pending.disk_exists_ = true;
        read_bytes( pending.save_path_, &pending.disk_bytes_, nullptr );
        pending.disk_contents_ = read_contents( pending.save_path_ );
        pending.disk_hash_ = ( pending.disk_contents_
                               ? FormationRevisionStore::make_contents_hash( *pending.disk_contents_ )
                               : FormationRevisionStore::make_raw_hash( pending.disk_bytes_ ) );
        has_parent = true;
        parent_contents = pending.disk_contents_;

        const FormationRevision * known = nullptr;
        if ( same_file
             && M_base_hash == pending.disk_hash_ )
        {
            known = find_revision( revisions, M_base_id );
        }
        if ( ! known )
        {
            known = newest_with_hash( revisions, pending.disk_hash_ );
        }

        if ( known )
        {
            pending.parent_ = known->id_;
            pending.summary_against_ = known->id_;
        }
        else
        {
            // changed outside the editor, or the history is new
            pending.disk_unknown_ = true;
            if ( same_file
                 && find_revision( revisions, M_base_id ) )
            {
                pending.external_parent_ = M_base_id;
            }
            else if ( ! revisions.empty() )
            {
                pending.external_parent_ = revisions.back().id_;
            }
        }
    }

    // changed outside the editor, unless the history has no revision yet
    preview.changed_outside_ = ( pending.disk_unknown_
                                 && ! preview.history_is_new_ );

    // no revision if only the version changes (S9)
    preview.needs_recording_ = ( ! has_parent
                                 || pending.new_hash_ != pending.disk_hash_ );
    if ( ! preview.needs_recording_ )
    {
        return pending;
    }

    //
    // Save As to another file (S10)
    //
    if ( ! same_file
         && ! M_conf_path.isEmpty() )
    {
        pending.origin_file_ = QDir( preview.history_dir_ ).relativeFilePath( M_conf_path );
        pending.origin_revision_ = M_base_id;
    }

    //
    // the summary of the changes (S13)
    //
    if ( has_parent )
    {
        preview.summary_ = FormationRevisionStore::make_summary_text( parent_contents, true, contents );
        if ( pending.disk_unknown_ )
        {
            // used if the contents on the disk could not be recorded
            pending.summary_without_parent_ = FormationRevisionStore::make_summary_text( std::nullopt, false, contents );
        }
    }
    else if ( ! pending.origin_file_.isEmpty()
              && saved_contents )
    {
        // against the contents of the file saved as the new file (S10)
        preview.summary_ = FormationRevisionStore::make_summary_text( saved_contents, true, contents );
    }
    else
    {
        preview.summary_ = FormationRevisionStore::make_summary_text( std::nullopt, false, contents );
    }

    //
    // the change (S25, S27)
    //
    preview.can_continue_ = has_parent;
    if ( preview.can_continue_ )
    {
        QString change_base;
        if ( pending.disk_unknown_ )
        {
            // the change would be the external revision only
            change_base = pending.external_parent_;
        }
        else
        {
            const std::vector< const FormationRevision * > chain = change_chain( revisions, pending.parent_ );
            for ( const FormationRevision * rev : chain )
            {
                if ( ! rev->memo_.isEmpty() )
                {
                    preview.change_memos_.push_back( rev->memo_ );
                }
            }

            if ( ! chain.empty()
                 && find_revision( revisions, chain.front()->parent_ ) )
            {
                change_base = chain.front()->parent_;
            }

            // continued by default after the last save of this editor (D10),
            // unless a revision was restored after it (S27, S35)
            preview.continue_by_default_ = ( same_file
                                             && ! M_last_saved_id.isEmpty()
                                             && pending.parent_ == M_last_saved_id
                                             && pending.restored_from_.isEmpty() );
        }

        preview.change_summary_
            = FormationRevisionStore::make_summary_text( store.readContents( change_base ),
                                                         ! change_base.isEmpty(),
                                                         contents );
    }

    return pending;
}

/*-------------------------------------------------------------------*/
bool
FormationRevisionTracker::recordBeforeSave( QString * error )
{
    if ( ! M_pending_save )
    {
        // decideRevisions() was not called, or the save decided has ended
        set_error( error, QStringLiteral( "No save is decided" ) );
        return false;
    }

    if ( ! M_pending_save->preview_.needs_recording_ )
    {
        // the contents to save are the same as the file on the disk (S9):
        // nothing is recorded at this save, not even the contents on the disk
        return true;
    }

    if ( ! M_pending_save->disk_unknown_ )
    {
        // the contents on the disk are already in the history (that revision
        // is the parent of the save), or there is no file on the disk (the
        // save has no parent): nothing has to be kept before the file is
        // overwritten
        return true;
    }

    // the contents on the disk are not in the history (changed outside the
    // editor, or the history is new): they are recorded as an external
    // revision, which becomes the parent of the save (S8). If they could not
    // be recorded, the save has no parent
    return recordExternal( &*M_pending_save, error );
}

/*-------------------------------------------------------------------*/
bool
FormationRevisionTracker::recordAfterSave( const QString & memo,
                                           const bool continues,
                                           QString * error )
{
    if ( ! M_pending_save )
    {
        // decideRevisions() was not called, or the save decided has ended
        set_error( error, QStringLiteral( "No save is decided" ) );
        return false;
    }

    // the save decided ends here, whether its revision is recorded or not.
    // The next save is decided again by decideRevisions()
    const PendingSave pending = *M_pending_save;
    M_pending_save.reset();

    if ( ! pending.preview_.needs_recording_ )
    {
        // the contents are the same as the file on the disk (S9): no
        // revision, and the revision on the disk becomes the base revision
        setSavedWithoutRevision( pending );
        return true;
    }

    // the revision keeps the bytes of the file written, with the version
    // written at the save, not the contents in the editor (S11)
    QByteArray bytes;
    if ( ! read_bytes( pending.save_path_, &bytes, error ) )
    {
        // the file written could not be read: no revision, and no base
        // revision
        setSavedWithoutRevision( pending );
        return false;
    }

    return recordSave( pending, bytes, memo, continues, error );
}

/*-------------------------------------------------------------------*/
bool
FormationRevisionTracker::recordExternal( PendingSave * pending,
                                          QString * error )
{
    FormationRevisionStore store( pending->preview_.history_dir_ );

    // the external revision keeps the bytes on the disk before the save. Its
    // parent is the base revision if the file is the one opened in this
    // editor, otherwise the newest revision, or none if the history is new
    // (decided in makePendingSave())
    FormationRevision rev;
    rev.kind_ = QStringLiteral( "external" );
    rev.created_at_ = QDateTime::currentDateTimeUtc();
    rev.author_ = get_current_author();
    rev.file_ = pending->preview_.file_name_;
    rev.conf_version_ = read_version( pending->disk_bytes_ );
    rev.contents_hash_ = pending->disk_hash_;
    rev.parent_ = pending->external_parent_;
    rev.summary_against_ = rev.parent_;
    if ( pending->disk_contents_ )
    {
        // the summary of the changes made outside the editor, against the
        // parent (the first revision if there is no parent)
        rev.method_ = QString::fromStdString( pending->disk_contents_->method_ );
        rev.summary_ = FormationRevisionStore::make_summary_text( store.readContents( rev.parent_ ),
                                                                  ! rev.parent_.isEmpty(),
                                                                  *pending->disk_contents_ );
    }
    else
    {
        // the file on the disk could not be read as a formation: its bytes
        // are kept, and the hash is the hash of the bytes (S5)
        rev.summary_ = QStringLiteral( "Could not be read as a formation" );
    }

    if ( ! store.add( &rev, pending->disk_bytes_, error ) )
    {
        // nothing is changed: the save has no parent, and its summary is
        // made as the first revision (recordSave())
        return false;
    }

    // the save becomes a child of the external revision, and its summary,
    // made against the contents on the disk, is against this revision
    pending->parent_ = rev.id_;
    pending->summary_against_ = rev.id_;

    if ( pending->save_path_ == M_conf_path )
    {
        // the file opened was changed outside the editor: the external
        // revision is the base revision until the save is recorded. For
        // Save As over another file, the base revision of the file opened
        // is not changed
        M_base_id = rev.id_;
        M_base_hash = pending->disk_hash_;
    }

    // the contents on the disk came after the last save of this editor: its
    // change is no longer continued by default (D10)
    M_last_saved_id.clear();
    return true;
}

/*-------------------------------------------------------------------*/
bool
FormationRevisionTracker::recordSave( const PendingSave & pending,
                                      const QByteArray & bytes,
                                      const QString & memo,
                                      const bool continues,
                                      QString * error )
{
    FormationRevisionStore store( pending.preview_.history_dir_ );

    // the revision of the save: the bytes written, with the memo, and the
    // summary shown in the memo dialog
    FormationRevision rev;
    rev.kind_ = QStringLiteral( "save" );
    rev.created_at_ = QDateTime::currentDateTimeUtc();
    rev.author_ = get_current_author();
    rev.file_ = pending.preview_.file_name_;
    rev.conf_version_ = read_version( bytes );
    rev.method_ = pending.method_;
    rev.contents_hash_ = pending.new_hash_;
    rev.parent_ = pending.parent_;
    rev.memo_ = memo;
    if ( pending.disk_unknown_
         && pending.parent_.isEmpty() )
    {
        // the external revision could not be recorded, and the file was
        // saved anyway: the contents the summary of the preview was made
        // against are not in the history, so the summary is made as the
        // first revision
        rev.summary_ = pending.summary_without_parent_;
    }
    else
    {
        rev.summary_ = pending.preview_.summary_;
    }
    rev.summary_against_ = pending.summary_against_;

    // the save continues the change of its parent only if the memo dialog
    // allowed it and the parent is recorded. The parent is empty if the
    // external revision could not be recorded and the file was saved anyway
    // (S27)
    rev.continues_ = ( continues
                       && pending.preview_.can_continue_
                       && ! pending.parent_.isEmpty() );

    // written only for Save As to another file (S10)
    rev.origin_file_ = pending.origin_file_;
    rev.origin_revision_ = pending.origin_revision_;

    // written only after Restore Revision (S15, S35)
    rev.restored_from_ = pending.restored_from_;

    // the editor edits the file saved from now on, also after Save As
    M_conf_path = pending.save_path_;

    if ( ! store.add( &rev, bytes, error ) )
    {
        // the file was saved, but its contents are not in the history: no
        // base revision. The next save that changes the contents records
        // the contents on the disk as an external revision first (S8)
        M_base_id.clear();
        M_base_hash.clear();
        M_last_saved_id.clear();
        return false;
    }

    // the revision of the save becomes the base revision, and the next save
    // in this editor continues its change by default (D10)
    M_base_id = rev.id_;
    M_base_hash = pending.new_hash_;
    M_last_saved_id = rev.id_;
    return true;
}

/*-------------------------------------------------------------------*/
void
FormationRevisionTracker::setSavedWithoutRevision( const PendingSave & pending )
{
    // the editor edits the file saved from now on, also after Save As
    M_conf_path = pending.save_path_;

    if ( ! pending.preview_.needs_recording_
         && pending.disk_exists_
         && ! pending.disk_unknown_
         && ! pending.parent_.isEmpty() )
    {
        // the contents are the same as a revision on the disk (S9): that
        // revision becomes the base revision
        if ( M_base_id != pending.parent_ )
        {
            // another revision becomes the base revision (for example,
            // Save As to a file with the same contents): the change of the
            // last save of this editor is not continued by default (D10)
            M_last_saved_id.clear();
        }
        M_base_id = pending.parent_;
        M_base_hash = pending.disk_hash_;
    }
    else
    {
        // the contents saved are not in the history: the revision could not
        // be recorded, or the save did not change the contents on the disk
        // that were not in the history (S9). No base revision
        M_base_id.clear();
        M_base_hash.clear();
        M_last_saved_id.clear();
    }
}
