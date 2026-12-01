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

//! the contents of a revision, or nullopt if the ID is empty or the file could not be read
std::optional< FormationContents >
revision_contents( const FormationRevisionStore & store,
                   const QString & id )
{
    if ( id.isEmpty() )
    {
        return std::nullopt;
    }
    return read_contents( store.confPath( id ) );
}

/*!
  the summary of the changes to the contents (S13)
  \param before the contents before, if they could be read
  \param has_before true if there is a revision before, even if it could not be read
  \param after the contents after
*/
QString
summary_text( const std::optional< FormationContents > & before,
              const bool has_before,
              const FormationContents & after )
{
    if ( has_before && ! before )
    {
        const std::size_t size = ( after.state_.data_ ? after.state_.data_->dataCont().size() : 0 );
        return QStringLiteral( "The previous contents could not be read: %1 data" ).arg( size );
    }

    return QString::fromStdString( FormationContentsDiff::compare( before ? &*before : nullptr,
                                                                   after ).makeText() );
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
    rev.summary_ = summary_text( revision_contents( store, rev.parent_ ), ! rev.parent_.isEmpty(), contents );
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
FormationRevisionTracker::SaveDecision
FormationRevisionTracker::decideRevisions( const QString & save_path,
                                           const FormationContents & contents,
                                           const std::optional< FormationContents > & saved_contents ) const
{
    SaveDecision decision;
    decision.save_path_ = absolute_path( save_path );
    decision.history_dir_ = FormationRevisionStore::make_default_root( decision.save_path_ );
    decision.method_ = QString::fromStdString( contents.method_ );
    decision.new_hash_ = FormationRevisionStore::make_contents_hash( contents );

    const FormationRevisionStore store( decision.history_dir_ );
    const std::vector< FormationRevision > revisions = store.list();
    decision.history_is_new_ = revisions.empty();

    const bool same_file = ( ! M_conf_path.isEmpty()
                             && decision.save_path_ == M_conf_path );

    //
    // the parent: the contents on the disk to be overwritten (S8)
    //
    bool has_parent = false;
    std::optional< FormationContents > parent_contents;
    if ( QFileInfo( decision.save_path_ ).isFile() )
    {
        decision.disk_exists_ = true;
        read_bytes( decision.save_path_, &decision.disk_bytes_, nullptr );
        decision.disk_contents_ = read_contents( decision.save_path_ );
        decision.disk_hash_ = ( decision.disk_contents_
                          ? FormationRevisionStore::make_contents_hash( *decision.disk_contents_ )
                          : FormationRevisionStore::make_raw_hash( decision.disk_bytes_ ) );
        has_parent = true;
        parent_contents = decision.disk_contents_;

        const FormationRevision * known = nullptr;
        if ( same_file
             && M_base_hash == decision.disk_hash_ )
        {
            known = find_revision( revisions, M_base_id );
        }
        if ( ! known )
        {
            known = newest_with_hash( revisions, decision.disk_hash_ );
        }

        if ( known )
        {
            decision.parent_ = known->id_;
            decision.summary_against_ = known->id_;
        }
        else
        {
            // changed outside the editor, or the history is new
            decision.disk_unknown_ = true;
            if ( same_file
                 && find_revision( revisions, M_base_id ) )
            {
                decision.external_parent_ = M_base_id;
            }
            else if ( ! revisions.empty() )
            {
                decision.external_parent_ = revisions.back().id_;
            }
        }
    }

    // changed outside the editor, unless the history has no revision yet
    decision.changed_outside_ = ( decision.disk_unknown_
                                  && ! decision.history_is_new_ );

    // no revision if only the version changes (S9)
    decision.record_ = ( ! has_parent
                    || decision.new_hash_ != decision.disk_hash_ );
    if ( ! decision.record_ )
    {
        return decision;
    }

    //
    // Save As to another file (S10)
    //
    if ( ! same_file
         && ! M_conf_path.isEmpty() )
    {
        decision.origin_file_ = QDir( decision.history_dir_ ).relativeFilePath( M_conf_path );
        decision.origin_revision_ = M_base_id;
    }

    //
    // the summary of the changes (S13)
    //
    if ( has_parent )
    {
        decision.summary_ = summary_text( parent_contents, true, contents );
    }
    else if ( ! decision.origin_file_.isEmpty()
              && saved_contents )
    {
        // against the contents of the file saved as the new file (S10)
        decision.summary_ = summary_text( saved_contents, true, contents );
    }
    else
    {
        decision.summary_ = summary_text( std::nullopt, false, contents );
    }

    //
    // the change (S25, S27)
    //
    decision.can_continue_ = has_parent;
    if ( decision.can_continue_ )
    {
        QString change_base;
        if ( decision.disk_unknown_ )
        {
            // the change would be the external revision only
            change_base = decision.external_parent_;
        }
        else
        {
            const std::vector< const FormationRevision * > chain = change_chain( revisions, decision.parent_ );
            for ( const FormationRevision * rev : chain )
            {
                if ( ! rev->memo_.isEmpty() )
                {
                    decision.change_memos_.push_back( rev->memo_ );
                }
            }

            if ( ! chain.empty()
                 && find_revision( revisions, chain.front()->parent_ ) )
            {
                change_base = chain.front()->parent_;
            }

            // continued by default after the last save of this editor (D10)
            decision.continue_by_default_ = ( same_file
                                       && ! M_last_saved_id.isEmpty()
                                       && decision.parent_ == M_last_saved_id );
        }

        decision.change_summary_ = summary_text( revision_contents( store, change_base ),
                                                 ! change_base.isEmpty(),
                                                 contents );
    }

    return decision;
}

/*-------------------------------------------------------------------*/
bool
FormationRevisionTracker::recordExternal( SaveDecision * decision,
                                          QString * error )
{
    FormationRevisionStore store( decision->history_dir_ );

    FormationRevision rev;
    rev.kind_ = QStringLiteral( "external" );
    rev.created_at_ = QDateTime::currentDateTimeUtc();
    rev.author_ = get_current_author();
    rev.file_ = QFileInfo( decision->save_path_ ).fileName();
    rev.conf_version_ = read_version( decision->disk_bytes_ );
    rev.contents_hash_ = decision->disk_hash_;
    rev.parent_ = decision->external_parent_;
    rev.summary_against_ = rev.parent_;
    if ( decision->disk_contents_ )
    {
        rev.method_ = QString::fromStdString( decision->disk_contents_->method_ );
        rev.summary_ = summary_text( revision_contents( store, rev.parent_ ),
                                     ! rev.parent_.isEmpty(),
                                     *decision->disk_contents_ );
    }
    else
    {
        rev.summary_ = QStringLiteral( "Could not be read as a formation" );
    }

    if ( ! store.add( &rev, decision->disk_bytes_, error ) )
    {
        return false;
    }

    decision->parent_ = rev.id_;
    decision->summary_against_ = rev.id_;

    if ( decision->save_path_ == M_conf_path )
    {
        M_base_id = rev.id_;
        M_base_hash = decision->disk_hash_;
    }
    M_last_saved_id.clear();
    return true;
}

/*-------------------------------------------------------------------*/
bool
FormationRevisionTracker::recordSave( const SaveDecision & decision,
                                      const QByteArray & bytes,
                                      QString * error )
{
    FormationRevisionStore store( decision.history_dir_ );

    FormationRevision rev;
    rev.kind_ = QStringLiteral( "save" );
    rev.created_at_ = QDateTime::currentDateTimeUtc();
    rev.author_ = get_current_author();
    rev.file_ = QFileInfo( decision.save_path_ ).fileName();
    rev.conf_version_ = read_version( bytes );
    rev.method_ = decision.method_;
    rev.contents_hash_ = decision.new_hash_;
    rev.parent_ = decision.parent_;
    rev.memo_ = decision.memo_;
    rev.summary_ = decision.summary_;
    rev.summary_against_ = decision.summary_against_;
    rev.continues_ = ( decision.continues_
                       && decision.can_continue_
                       && ! decision.parent_.isEmpty() );
    rev.origin_file_ = decision.origin_file_;
    rev.origin_revision_ = decision.origin_revision_;

    M_conf_path = decision.save_path_;

    if ( ! store.add( &rev, bytes, error ) )
    {
        M_base_id.clear();
        M_base_hash.clear();
        M_last_saved_id.clear();
        return false;
    }

    M_base_id = rev.id_;
    M_base_hash = decision.new_hash_;
    M_last_saved_id = rev.id_;
    return true;
}

/*-------------------------------------------------------------------*/
bool
FormationRevisionTracker::recordBeforeSave( SaveDecision * decision,
                                            QString * error )
{
    if ( ! decision->record_
         || ! decision->disk_unknown_ )
    {
        return true;
    }

    return recordExternal( decision, error );
}

/*-------------------------------------------------------------------*/
bool
FormationRevisionTracker::recordAfterSave( const SaveDecision & decision,
                                           QString * error )
{
    if ( ! decision.record_ )
    {
        setSavedWithoutRevision( decision );
        return true;
    }

    // the revision of the bytes written (S11)
    QByteArray bytes;
    if ( ! read_bytes( decision.save_path_, &bytes, error ) )
    {
        setSavedWithoutRevision( decision );
        return false;
    }

    return recordSave( decision, bytes, error );
}

/*-------------------------------------------------------------------*/
void
FormationRevisionTracker::setSavedWithoutRevision( const SaveDecision & decision )
{
    M_conf_path = decision.save_path_;

    if ( ! decision.record_
         && decision.disk_exists_
         && ! decision.disk_unknown_
         && ! decision.parent_.isEmpty() )
    {
        // the contents are the same as the revision on the disk (S9)
        if ( M_base_id != decision.parent_ )
        {
            M_last_saved_id.clear();
        }
        M_base_id = decision.parent_;
        M_base_hash = decision.disk_hash_;
    }
    else
    {
        M_base_id.clear();
        M_base_hash.clear();
        M_last_saved_id.clear();
    }
}
