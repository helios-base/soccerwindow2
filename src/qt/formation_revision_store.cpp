// -*-c++-*-

/*!
  \file formation_revision_store.cpp
  \brief the store of the revisions of a formation file Source File.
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

#include "formation_revision_store.h"

#include "formation_contents.h"

#include <QCryptographicHash>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonDocument>
#include <QJsonParseError>
#include <QJsonValue>
#include <QRandomGenerator>
#include <QRegularExpression>
#include <QSaveFile>
#include <QStringList>

#include <algorithm>
#include <map>
#include <set>

namespace {

//! the pattern of a revision ID and a note ID (S2)
const QString ID_PATTERN = QStringLiteral( "\\d{8}T\\d{6}Z-[0-9a-f]{8}" );

//! the number of the tries to make an unused ID
const int ID_TRIES = 5;

/*!
  the keys of the metadata of a revision, ID.json
  (docs/plan/2026-11-30-00_formation-revision-history.md S3; how to read
  them: "Files of the Revision History" in docs/formation-editor.en.md).
  The keys are written in this order (QJsonObject sorts them).
*/
const QStringList REVISION_KEYS = {
    // the login name of the user who recorded the revision (S23)
    QStringLiteral( "author" ),
    // "version" in the formation file: the local time of the save, YYYYmmdd-HHMMSS
    QStringLiteral( "conf_version" ),
    // "c1:" and the SHA-256 of the canonical text of the contents, or "raw:"
    // and the SHA-256 of the bytes if the file could not be read (S5)
    QStringLiteral( "contents_hash" ),
    // true if the revision belongs to the change of the parent (S25)
    QStringLiteral( "continues" ),
    // the time recorded, in UTC with milliseconds (2026-11-30T03:34:56.789Z)
    QStringLiteral( "created_at" ),
    // the name of the formation file, without the directory
    QStringLiteral( "file" ),
    // the revision ID: the time in UTC and 8 random hexadecimal digits, the
    // same as the file name (S2)
    QStringLiteral( "id" ),
    // "save" (a save of the editor), "external" (the contents found on the
    // disk, changed outside the editor), or "imported" (an old backup file)
    QStringLiteral( "kind" ),
    // the memo of the intent written at the save (D4)
    QStringLiteral( "memo" ),
    // the time the memo was changed after the save, in UTC (optional)
    QStringLiteral( "memo_updated_at" ),
    // the method of the formation, e.g. "DelaunayTriangulation"
    QStringLiteral( "method" ),
    // { "file": the file saved as this file by Save As, relative to this
    // directory, "revision": its revision } (optional, S10)
    QStringLiteral( "origin" ),
    // the ID of the parent revision: the contents on the disk that this
    // revision replaced. Empty for the first revision (S8)
    QStringLiteral( "parent" ),
    // the ID of the revision restored before the save (optional, S15)
    QStringLiteral( "restored_from" ),
    // the version of the schema of this file (the keys and their meanings):
    // SCHEMA_VERSION (1). Not the format of the formation file nor its
    // "version". A newer one is kept when the file is rewritten (S3, D12)
    QStringLiteral( "schema_version" ),
    // the name of the backup file imported (optional, S19)
    QStringLiteral( "source" ),
    // { "against": the ID of the revision compared, "text": the summary of
    // the changes from it } (S13)
    QStringLiteral( "summary" ),
};

/*!
  the keys of a note added to a revision, REVISIONID.note-NOTEID.json (S4)
*/
const QStringList NOTE_KEYS = {
    // the login name of the user who added the note (S23)
    QStringLiteral( "author" ),
    // the time added, in UTC with milliseconds
    QStringLiteral( "created_at" ),
    // the note ID: the same form as the revision ID
    QStringLiteral( "id" ),
    // the ID of the revision of the note
    QStringLiteral( "revision" ),
    // the version of the schema of this file, as that of a revision
    QStringLiteral( "schema_version" ),
    // the text of the note, e.g. the effect found by games
    QStringLiteral( "text" ),
    // the time the text was changed, in UTC (optional)
    QStringLiteral( "updated_at" ),
};

//! the time in UTC with milliseconds, e.g. 2026-11-30T03:34:56.789Z
QString
time_string( const QDateTime & time )
{
    return time.toUTC().toString( Qt::ISODateWithMs );
}

//! read a time written by time_string(). invalid if it could not be read
QDateTime
read_time( const QJsonValue & value )
{
    if ( ! value.isString() )
    {
        return QDateTime();
    }

    const QDateTime time = QDateTime::fromString( value.toString(), Qt::ISODateWithMs );
    return time.isValid() ? time.toUTC() : QDateTime();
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

//! the keys of the object that are not in the known keys
QJsonObject
unknown_keys( const QJsonObject & obj,
              const QStringList & known )
{
    QJsonObject result;
    for ( QJsonObject::const_iterator it = obj.begin(); it != obj.end(); ++it )
    {
        if ( ! known.contains( it.key() ) )
        {
            result.insert( it.key(), it.value() );
        }
    }
    return result;
}

/*!
  the unknown keys of a JSON object, and the schema version if it is newer
  than SCHEMA_VERSION: a newer schema version is kept when the object is
  written back (S3)
*/
QJsonObject
unknown_keys_and_schema_version( const QJsonObject & obj,
                                 const QStringList & known )
{
    QJsonObject result = unknown_keys( obj, known );
    const QJsonValue version = obj.value( QStringLiteral( "schema_version" ) );
    if ( version.toInt() > FormationRevisionStore::SCHEMA_VERSION )
    {
        result.insert( QStringLiteral( "schema_version" ), version );
    }
    return result;
}

//! insert the schema version, unless a newer one is kept in the unknown keys
void
insert_schema_version( QJsonObject * obj )
{
    if ( ! obj->contains( QStringLiteral( "schema_version" ) ) )
    {
        obj->insert( QStringLiteral( "schema_version" ), FormationRevisionStore::SCHEMA_VERSION );
    }
}

//! the metadata of a revision as a JSON object (S3)
QJsonObject
revision_to_json( const FormationRevision & rev )
{
    // the unknown keys first, then the known keys over them
    QJsonObject obj = rev.unknown_;

    insert_schema_version( &obj );
    obj.insert( QStringLiteral( "id" ), rev.id_ );
    obj.insert( QStringLiteral( "kind" ), rev.kind_ );
    obj.insert( QStringLiteral( "created_at" ), time_string( rev.created_at_ ) );
    obj.insert( QStringLiteral( "author" ), rev.author_ );
    obj.insert( QStringLiteral( "file" ), rev.file_ );
    obj.insert( QStringLiteral( "conf_version" ), rev.conf_version_ );
    obj.insert( QStringLiteral( "method" ), rev.method_ );
    obj.insert( QStringLiteral( "contents_hash" ), rev.contents_hash_ );
    obj.insert( QStringLiteral( "parent" ), rev.parent_ );
    obj.insert( QStringLiteral( "memo" ), rev.memo_ );
    obj.insert( QStringLiteral( "continues" ), rev.continues_ );

    QJsonObject summary;
    summary.insert( QStringLiteral( "against" ), rev.summary_against_ );
    summary.insert( QStringLiteral( "text" ), rev.summary_ );
    obj.insert( QStringLiteral( "summary" ), summary );

    // the optional keys
    obj.remove( QStringLiteral( "memo_updated_at" ) );
    if ( rev.memo_updated_at_.isValid() )
    {
        obj.insert( QStringLiteral( "memo_updated_at" ), time_string( rev.memo_updated_at_ ) );
    }

    obj.remove( QStringLiteral( "restored_from" ) );
    if ( ! rev.restored_from_.isEmpty() )
    {
        obj.insert( QStringLiteral( "restored_from" ), rev.restored_from_ );
    }

    obj.remove( QStringLiteral( "origin" ) );
    if ( ! rev.origin_file_.isEmpty()
         || ! rev.origin_revision_.isEmpty() )
    {
        QJsonObject origin;
        origin.insert( QStringLiteral( "file" ), rev.origin_file_ );
        origin.insert( QStringLiteral( "revision" ), rev.origin_revision_ );
        obj.insert( QStringLiteral( "origin" ), origin );
    }

    obj.remove( QStringLiteral( "source" ) );
    if ( ! rev.source_.isEmpty() )
    {
        obj.insert( QStringLiteral( "source" ), rev.source_ );
    }

    return obj;
}

//! read the metadata of a revision. false if the required keys are wrong
bool
revision_from_json( const QJsonObject & obj,
                    FormationRevision * rev,
                    QString * error )
{
    if ( ! obj.value( QStringLiteral( "schema_version" ) ).isDouble()
         || obj.value( QStringLiteral( "schema_version" ) ).toInt() < 1 )
    {
        set_error( error, QStringLiteral( "no schema version" ) );
        return false;
    }

    rev->id_ = obj.value( QStringLiteral( "id" ) ).toString();
    rev->created_at_ = read_time( obj.value( QStringLiteral( "created_at" ) ) );
    if ( ! FormationRevisionStore::is_valid_id( rev->id_ ) )
    {
        set_error( error, QStringLiteral( "no valid id" ) );
        return false;
    }
    if ( ! rev->created_at_.isValid() )
    {
        set_error( error, QStringLiteral( "no valid created_at" ) );
        return false;
    }

    rev->kind_ = obj.value( QStringLiteral( "kind" ) ).toString();
    rev->author_ = obj.value( QStringLiteral( "author" ) ).toString();
    rev->file_ = obj.value( QStringLiteral( "file" ) ).toString();
    rev->conf_version_ = obj.value( QStringLiteral( "conf_version" ) ).toString();
    rev->method_ = obj.value( QStringLiteral( "method" ) ).toString();
    rev->contents_hash_ = obj.value( QStringLiteral( "contents_hash" ) ).toString();
    rev->parent_ = obj.value( QStringLiteral( "parent" ) ).toString();
    rev->memo_ = obj.value( QStringLiteral( "memo" ) ).toString();
    rev->memo_updated_at_ = read_time( obj.value( QStringLiteral( "memo_updated_at" ) ) );
    rev->continues_ = obj.value( QStringLiteral( "continues" ) ).toBool( false );

    const QJsonObject summary = obj.value( QStringLiteral( "summary" ) ).toObject();
    rev->summary_ = summary.value( QStringLiteral( "text" ) ).toString();
    rev->summary_against_ = summary.value( QStringLiteral( "against" ) ).toString();

    rev->restored_from_ = obj.value( QStringLiteral( "restored_from" ) ).toString();

    const QJsonObject origin = obj.value( QStringLiteral( "origin" ) ).toObject();
    rev->origin_file_ = origin.value( QStringLiteral( "file" ) ).toString();
    rev->origin_revision_ = origin.value( QStringLiteral( "revision" ) ).toString();

    rev->source_ = obj.value( QStringLiteral( "source" ) ).toString();

    rev->unknown_ = unknown_keys_and_schema_version( obj, REVISION_KEYS );
    return true;
}

//! a note as a JSON object (S4)
QJsonObject
note_to_json( const FormationRevisionNote & note )
{
    QJsonObject obj = note.unknown_;

    insert_schema_version( &obj );
    obj.insert( QStringLiteral( "id" ), note.id_ );
    obj.insert( QStringLiteral( "revision" ), note.revision_ );
    obj.insert( QStringLiteral( "author" ), note.author_ );
    obj.insert( QStringLiteral( "created_at" ), time_string( note.created_at_ ) );
    obj.insert( QStringLiteral( "text" ), note.text_ );

    obj.remove( QStringLiteral( "updated_at" ) );
    if ( note.updated_at_.isValid() )
    {
        obj.insert( QStringLiteral( "updated_at" ), time_string( note.updated_at_ ) );
    }

    return obj;
}

//! read a note. false if the required keys are wrong
bool
note_from_json( const QJsonObject & obj,
                FormationRevisionNote * note,
                QString * error )
{
    if ( ! obj.value( QStringLiteral( "schema_version" ) ).isDouble()
         || obj.value( QStringLiteral( "schema_version" ) ).toInt() < 1 )
    {
        set_error( error, QStringLiteral( "no schema version" ) );
        return false;
    }

    note->id_ = obj.value( QStringLiteral( "id" ) ).toString();
    note->revision_ = obj.value( QStringLiteral( "revision" ) ).toString();
    note->created_at_ = read_time( obj.value( QStringLiteral( "created_at" ) ) );
    if ( ! FormationRevisionStore::is_valid_id( note->id_ )
         || ! FormationRevisionStore::is_valid_id( note->revision_ ) )
    {
        set_error( error, QStringLiteral( "no valid id" ) );
        return false;
    }
    if ( ! note->created_at_.isValid() )
    {
        set_error( error, QStringLiteral( "no valid created_at" ) );
        return false;
    }

    note->author_ = obj.value( QStringLiteral( "author" ) ).toString();
    note->updated_at_ = read_time( obj.value( QStringLiteral( "updated_at" ) ) );
    note->text_ = obj.value( QStringLiteral( "text" ) ).toString();
    note->unknown_ = unknown_keys_and_schema_version( obj, NOTE_KEYS );
    return true;
}

//! the bytes of a JSON object: indented, the keys in the order of QJsonObject
QByteArray
json_bytes( const QJsonObject & obj )
{
    return QJsonDocument( obj ).toJson( QJsonDocument::Indented );
}

//! read a JSON object from a file
bool
read_json_object( const QString & path,
                  QJsonObject * obj,
                  QString * error )
{
    QFile file( path );
    if ( ! file.open( QIODevice::ReadOnly ) )
    {
        set_error( error, QStringLiteral( "could not be opened: " ) + file.errorString() );
        return false;
    }

    QJsonParseError parse_error;
    const QJsonDocument doc = QJsonDocument::fromJson( file.readAll(), &parse_error );
    if ( parse_error.error != QJsonParseError::NoError )
    {
        set_error( error, QStringLiteral( "broken JSON: " ) + parse_error.errorString() );
        return false;
    }
    if ( ! doc.isObject() )
    {
        set_error( error, QStringLiteral( "not a JSON object" ) );
        return false;
    }

    *obj = doc.object();
    return true;
}

//! write a file at once (QSaveFile): the file is complete or not changed (S6)
bool
write_file( const QString & path,
            const QByteArray & bytes,
            QString * error )
{
    QSaveFile file( path );
    if ( ! file.open( QIODevice::WriteOnly ) )
    {
        set_error( error, QStringLiteral( "Could not write %1: %2" ).arg( path, file.errorString() ) );
        return false;
    }

    if ( file.write( bytes ) != bytes.size()
         || ! file.commit() )
    {
        set_error( error, QStringLiteral( "Could not write %1: %2" ).arg( path, file.errorString() ) );
        file.cancelWriting();
        return false;
    }

    return true;
}

//! the hexadecimal SHA-256 of the bytes
QString
sha256_hex( const QByteArray & bytes )
{
    return QString::fromLatin1( QCryptographicHash::hash( bytes, QCryptographicHash::Sha256 ).toHex() );
}

}

/*-------------------------------------------------------------------*/

const int FormationRevisionStore::SCHEMA_VERSION = 1;

/*-------------------------------------------------------------------*/
QString
FormationRevisionStore::history_dir_name()
{
    return QStringLiteral( ".formation-history" );
}

/*-------------------------------------------------------------------*/
QString
FormationRevisionStore::make_default_root( const QString & conf_path )
{
    const QFileInfo info( conf_path );
    return info.absolutePath() + QLatin1Char( '/' ) + history_dir_name()
        + QLatin1Char( '/' ) + info.fileName();
}

/*-------------------------------------------------------------------*/
QString
FormationRevisionStore::make_id( const QDateTime & time,
                                 const quint32 random )
{
    return time.toUTC().toString( QStringLiteral( "yyyyMMdd'T'HHmmss'Z'" ) )
        + QLatin1Char( '-' )
        + QStringLiteral( "%1" ).arg( random, 8, 16, QLatin1Char( '0' ) );
}

/*-------------------------------------------------------------------*/
QString
FormationRevisionStore::make_random_id( const QDateTime & time )
{
    return make_id( time, QRandomGenerator::global()->generate() );
}

/*-------------------------------------------------------------------*/
bool
FormationRevisionStore::is_valid_id( const QString & id )
{
    static const QRegularExpression re( QStringLiteral( "^" ) + ID_PATTERN + QStringLiteral( "$" ) );
    return re.match( id ).hasMatch();
}

/*-------------------------------------------------------------------*/
QString
FormationRevisionStore::make_contents_hash( const FormationContents & contents )
{
    return QStringLiteral( "c1:" )
        + sha256_hex( QByteArray::fromStdString( contents.makeCanonicalText() ) );
}

/*-------------------------------------------------------------------*/
QString
FormationRevisionStore::make_raw_hash( const QByteArray & bytes )
{
    return QStringLiteral( "raw:" ) + sha256_hex( bytes );
}

/*-------------------------------------------------------------------*/
std::vector< FormationRevisionStore::Change >
FormationRevisionStore::make_changes( const std::vector< FormationRevision > & revisions )
{
    std::map< QString, std::size_t > index_of;
    for ( std::size_t i = 0; i < revisions.size(); ++i )
    {
        index_of.emplace( revisions[i].id_, i );
    }

    // the revision each revision's change starts at: the parents are
    // followed while "continues" is true and the parent is found
    std::vector< std::size_t > start_of( revisions.size() );
    for ( std::size_t i = 0; i < revisions.size(); ++i )
    {
        std::size_t current = i;
        std::set< std::size_t > visited;
        while ( revisions[current].continues_
                && visited.insert( current ).second ) // stop at a loop of broken parents
        {
            const std::map< QString, std::size_t >::const_iterator parent = index_of.find( revisions[current].parent_ );
            if ( parent == index_of.end() )
            {
                // the parent was removed, or is in another history: the
                // change starts here
                break;
            }
            current = parent->second;
        }
        start_of[i] = current;
    }

    // the changes in the order of the revisions they start at
    std::map< std::size_t, Change > changes_by_start;
    for ( std::size_t i = 0; i < revisions.size(); ++i )
    {
        Change & change = changes_by_start[start_of[i]];
        change.start_ = start_of[i];
        change.revisions_.push_back( i );
    }

    std::vector< Change > changes;
    changes.reserve( changes_by_start.size() );
    for ( std::map< std::size_t, Change >::value_type & value : changes_by_start )
    {
        changes.push_back( std::move( value.second ) );
    }
    return changes;
}

/*-------------------------------------------------------------------*/
QString
FormationRevisionStore::make_summary_text( const std::optional< FormationContents > & before,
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

/*-------------------------------------------------------------------*/
FormationRevisionStore::FormationRevisionStore( const QString & root )
    : M_root( root )
{

}

/*-------------------------------------------------------------------*/
bool
FormationRevisionStore::exists() const
{
    return QFileInfo( M_root ).isDir();
}

/*-------------------------------------------------------------------*/
QString
FormationRevisionStore::confPath( const QString & id ) const
{
    return M_root + QLatin1Char( '/' ) + id + QStringLiteral( ".conf" );
}

/*-------------------------------------------------------------------*/
QString
FormationRevisionStore::metaPath( const QString & id ) const
{
    return M_root + QLatin1Char( '/' ) + id + QStringLiteral( ".json" );
}

/*-------------------------------------------------------------------*/
QString
FormationRevisionStore::notePath( const QString & revision_id,
                                  const QString & note_id ) const
{
    return M_root + QLatin1Char( '/' ) + revision_id
        + QStringLiteral( ".note-" ) + note_id + QStringLiteral( ".json" );
}

/*-------------------------------------------------------------------*/
std::vector< FormationRevision >
FormationRevisionStore::list( std::vector< Problem > * problems ) const
{
    std::vector< FormationRevision > result;

    const QDir dir( M_root );
    if ( ! exists() )
    {
        return result;
    }

    static const QRegularExpression revision_re( QStringLiteral( "^(" ) + ID_PATTERN
                                                 + QStringLiteral( ")\\.(json|conf)$" ) );
    static const QRegularExpression note_re( QStringLiteral( "^(" ) + ID_PATTERN
                                             + QStringLiteral( ")\\.note-" ) + ID_PATTERN
                                             + QStringLiteral( "\\.json$" ) );

    std::set< QString > metas;
    std::set< QString > confs;
    std::map< QString, QStringList > note_files; // revision ID -> note files

    const QStringList names = dir.entryList( QDir::Files | QDir::Hidden, QDir::Name );
    for ( const QString & name : names )
    {
        const QRegularExpressionMatch m = revision_re.match( name );
        if ( m.hasMatch() )
        {
            if ( m.captured( 2 ) == QLatin1String( "json" ) )
            {
                metas.insert( m.captured( 1 ) );
            }
            else
            {
                confs.insert( m.captured( 1 ) );
            }
            continue;
        }

        const QRegularExpressionMatch n = note_re.match( name );
        if ( n.hasMatch() )
        {
            note_files[ n.captured( 1 ) ].push_back( name );
        }
        // other files are ignored (S6)
    }

    std::set< QString > valid;
    for ( const QString & id : metas )
    {
        const QString meta_name = id + QStringLiteral( ".json" );
        if ( confs.find( id ) == confs.end() )
        {
            if ( problems )
            {
                problems->push_back( { meta_name, QStringLiteral( "no formation file" ) } );
            }
            continue;
        }

        QJsonObject obj;
        QString error;
        FormationRevision rev;
        if ( ! read_json_object( metaPath( id ), &obj, &error )
             || ! revision_from_json( obj, &rev, &error ) )
        {
            if ( problems )
            {
                problems->push_back( { meta_name, error } );
            }
            continue;
        }

        if ( rev.id_ != id )
        {
            if ( problems )
            {
                problems->push_back( { meta_name, QStringLiteral( "the id differs from the file name" ) } );
            }
            continue;
        }

        valid.insert( id );
        result.push_back( rev );
    }

    if ( problems )
    {
        for ( const QString & id : confs )
        {
            if ( metas.find( id ) == metas.end() )
            {
                problems->push_back( { id + QStringLiteral( ".conf" ), QStringLiteral( "no metadata" ) } );
            }
        }

        for ( const std::pair< const QString, QStringList > & v : note_files )
        {
            if ( valid.find( v.first ) == valid.end() )
            {
                for ( const QString & name : v.second )
                {
                    problems->push_back( { name, QStringLiteral( "no revision" ) } );
                }
            }
        }
    }

    // the revisions recorded at the same time (e.g. the external revision
    // and the save after it) are ordered by the number of the ancestors, so
    // that a parent comes before its children
    std::map< QString, QString > parents;
    for ( const FormationRevision & rev : result )
    {
        parents[rev.id_] = rev.parent_;
    }

    std::map< QString, int > depths;
    for ( const FormationRevision & rev : result )
    {
        int depth = 0;
        std::set< QString > visited;
        QString id = rev.parent_;
        while ( parents.find( id ) != parents.end()
                && visited.insert( id ).second )
        {
            ++depth;
            id = parents[id];
        }
        depths[rev.id_] = depth;
    }

    std::stable_sort( result.begin(), result.end(),
                      [&depths]( const FormationRevision & a,
                                 const FormationRevision & b )
                        {
                            if ( a.created_at_ != b.created_at_ )
                            {
                                return a.created_at_ < b.created_at_;
                            }
                            if ( depths[a.id_] != depths[b.id_] )
                            {
                                return depths[a.id_] < depths[b.id_];
                            }
                            return a.id_ < b.id_;
                        } );
    return result;
}

/*-------------------------------------------------------------------*/
std::optional< FormationRevision >
FormationRevisionStore::find( const QString & id ) const
{
    if ( ! is_valid_id( id )
         || ! QFileInfo( confPath( id ) ).isFile() )
    {
        return std::nullopt;
    }

    QJsonObject obj;
    FormationRevision rev;
    if ( ! read_json_object( metaPath( id ), &obj, nullptr )
         || ! revision_from_json( obj, &rev, nullptr )
         || rev.id_ != id )
    {
        return std::nullopt;
    }

    return rev;
}

/*-------------------------------------------------------------------*/
std::optional< FormationContents >
FormationRevisionStore::readContents( const QString & id ) const
{
    if ( ! is_valid_id( id ) )
    {
        return std::nullopt;
    }

    return FormationContents::create_from_file( QFile::encodeName( confPath( id ) ).toStdString() );
}

/*-------------------------------------------------------------------*/
QString
FormationRevisionStore::makeChangeSummary( const std::vector< FormationRevision > & revisions,
                                           const Change & change ) const
{
    if ( change.revisions_.empty() )
    {
        return QString();
    }

    const FormationRevision & start = revisions[change.start_];
    const FormationRevision & last = revisions[change.revisions_.back()];

    const std::optional< FormationContents > after = readContents( last.id_ );
    if ( ! after )
    {
        return QStringLiteral( "Could not be read as a formation" );
    }

    // the contents before the change: the parent of the revision the change
    // starts at. If the parent was removed, it cannot be read (S17)
    return make_summary_text( readContents( start.parent_ ),
                              ! start.parent_.isEmpty(),
                              *after );
}

/*-------------------------------------------------------------------*/
bool
FormationRevisionStore::add( FormationRevision * revision,
                             const QByteArray & conf,
                             QString * error )
{
    if ( ! revision->created_at_.isValid() )
    {
        revision->created_at_ = QDateTime::currentDateTimeUtc();
    }
    revision->created_at_ = revision->created_at_.toUTC();

    if ( ! QDir().mkpath( M_root ) )
    {
        set_error( error, QStringLiteral( "Could not make the directory %1" ).arg( M_root ) );
        return false;
    }

    if ( revision->id_.isEmpty() )
    {
        for ( int i = 0; i < ID_TRIES; ++i )
        {
            const QString id = make_random_id( revision->created_at_ );
            if ( ! QFileInfo::exists( metaPath( id ) )
                 && ! QFileInfo::exists( confPath( id ) ) )
            {
                revision->id_ = id;
                break;
            }
        }

        if ( revision->id_.isEmpty() )
        {
            set_error( error, QStringLiteral( "Could not make a new revision ID" ) );
            return false;
        }
    }
    else
    {
        if ( ! is_valid_id( revision->id_ ) )
        {
            set_error( error, QStringLiteral( "Illegal revision ID %1" ).arg( revision->id_ ) );
            return false;
        }

        if ( QFileInfo::exists( metaPath( revision->id_ ) )
             || QFileInfo::exists( confPath( revision->id_ ) ) )
        {
            set_error( error, QStringLiteral( "The revision %1 already exists" ).arg( revision->id_ ) );
            return false;
        }
    }

    // the formation file first, the metadata last (S6)
    if ( ! write_file( confPath( revision->id_ ), conf, error ) )
    {
        return false;
    }

    if ( ! write_file( metaPath( revision->id_ ), json_bytes( revision_to_json( *revision ) ), error ) )
    {
        QFile::remove( confPath( revision->id_ ) );
        return false;
    }

    return true;
}

/*-------------------------------------------------------------------*/
bool
FormationRevisionStore::updateMemo( const QString & id,
                                    const QString & memo,
                                    const QDateTime & time,
                                    QString * error )
{
    std::optional< FormationRevision > rev = find( id );
    if ( ! rev )
    {
        set_error( error, QStringLiteral( "No revision %1" ).arg( id ) );
        return false;
    }

    rev->memo_ = memo;
    rev->memo_updated_at_ = time.toUTC();
    return write_file( metaPath( id ), json_bytes( revision_to_json( *rev ) ), error );
}

/*-------------------------------------------------------------------*/
bool
FormationRevisionStore::updateContinues( const QString & id,
                                         const bool continues,
                                         QString * error )
{
    std::optional< FormationRevision > rev = find( id );
    if ( ! rev )
    {
        set_error( error, QStringLiteral( "No revision %1" ).arg( id ) );
        return false;
    }

    rev->continues_ = continues;
    return write_file( metaPath( id ), json_bytes( revision_to_json( *rev ) ), error );
}

/*-------------------------------------------------------------------*/
bool
FormationRevisionStore::remove( const QString & id,
                                QString * error )
{
    if ( ! is_valid_id( id )
         || ( ! QFileInfo::exists( metaPath( id ) )
              && ! QFileInfo::exists( confPath( id ) ) ) )
    {
        set_error( error, QStringLiteral( "No revision %1" ).arg( id ) );
        return false;
    }

    // the metadata first, so that a revision partly removed is not listed (S6)
    if ( QFileInfo::exists( metaPath( id ) )
         && ! QFile::remove( metaPath( id ) ) )
    {
        set_error( error, QStringLiteral( "Could not remove %1" ).arg( metaPath( id ) ) );
        return false;
    }

    QDir dir( M_root );
    const QStringList note_files = dir.entryList( QStringList() << id + QStringLiteral( ".note-*.json" ),
                                                  QDir::Files | QDir::Hidden );
    for ( const QString & name : note_files )
    {
        if ( ! dir.remove( name ) )
        {
            set_error( error, QStringLiteral( "Could not remove %1" ).arg( dir.filePath( name ) ) );
            return false;
        }
    }

    if ( QFileInfo::exists( confPath( id ) )
         && ! QFile::remove( confPath( id ) ) )
    {
        set_error( error, QStringLiteral( "Could not remove %1" ).arg( confPath( id ) ) );
        return false;
    }

    return true;
}

/*-------------------------------------------------------------------*/
bool
FormationRevisionStore::exportConf( const QString & id,
                                    const QString & target,
                                    QString * error ) const
{
    if ( ! find( id ) )
    {
        set_error( error, QStringLiteral( "No revision %1" ).arg( id ) );
        return false;
    }

    QFile file( confPath( id ) );
    if ( ! file.open( QIODevice::ReadOnly ) )
    {
        set_error( error, QStringLiteral( "Could not read %1: %2" ).arg( confPath( id ), file.errorString() ) );
        return false;
    }

    return write_file( target, file.readAll(), error );
}

/*-------------------------------------------------------------------*/
std::vector< FormationRevisionNote >
FormationRevisionStore::notes( const QString & revision_id,
                               std::vector< Problem > * problems ) const
{
    std::vector< FormationRevisionNote > result;
    if ( ! is_valid_id( revision_id )
         || ! exists() )
    {
        return result;
    }

    static const QRegularExpression note_re( QStringLiteral( "^(" ) + ID_PATTERN
                                             + QStringLiteral( ")\\.note-(" ) + ID_PATTERN
                                             + QStringLiteral( ")\\.json$" ) );

    const QDir dir( M_root );
    const QStringList names = dir.entryList( QStringList() << revision_id + QStringLiteral( ".note-*.json" ),
                                             QDir::Files | QDir::Hidden, QDir::Name );
    for ( const QString & name : names )
    {
        const QRegularExpressionMatch m = note_re.match( name );
        if ( ! m.hasMatch()
             || m.captured( 1 ) != revision_id )
        {
            continue;
        }

        QJsonObject obj;
        QString error;
        FormationRevisionNote note;
        if ( ! read_json_object( dir.filePath( name ), &obj, &error )
             || ! note_from_json( obj, &note, &error ) )
        {
            if ( problems )
            {
                problems->push_back( { name, error } );
            }
            continue;
        }

        if ( note.id_ != m.captured( 2 )
             || note.revision_ != revision_id )
        {
            if ( problems )
            {
                problems->push_back( { name, QStringLiteral( "the id differs from the file name" ) } );
            }
            continue;
        }

        result.push_back( note );
    }

    std::stable_sort( result.begin(), result.end(),
                      []( const FormationRevisionNote & a,
                          const FormationRevisionNote & b )
                        {
                            if ( a.created_at_ != b.created_at_ )
                            {
                                return a.created_at_ < b.created_at_;
                            }
                            return a.id_ < b.id_;
                        } );
    return result;
}

/*-------------------------------------------------------------------*/
bool
FormationRevisionStore::addNote( FormationRevisionNote * note,
                                 QString * error )
{
    if ( ! find( note->revision_ ) )
    {
        set_error( error, QStringLiteral( "No revision %1" ).arg( note->revision_ ) );
        return false;
    }

    if ( ! note->created_at_.isValid() )
    {
        note->created_at_ = QDateTime::currentDateTimeUtc();
    }
    note->created_at_ = note->created_at_.toUTC();

    if ( note->id_.isEmpty() )
    {
        for ( int i = 0; i < ID_TRIES; ++i )
        {
            const QString id = make_random_id( note->created_at_ );
            if ( ! QFileInfo::exists( notePath( note->revision_, id ) ) )
            {
                note->id_ = id;
                break;
            }
        }

        if ( note->id_.isEmpty() )
        {
            set_error( error, QStringLiteral( "Could not make a new note ID" ) );
            return false;
        }
    }
    else if ( ! is_valid_id( note->id_ )
              || QFileInfo::exists( notePath( note->revision_, note->id_ ) ) )
    {
        set_error( error, QStringLiteral( "Illegal or used note ID %1" ).arg( note->id_ ) );
        return false;
    }

    return write_file( notePath( note->revision_, note->id_ ),
                       json_bytes( note_to_json( *note ) ),
                       error );
}

/*-------------------------------------------------------------------*/
bool
FormationRevisionStore::updateNote( const QString & revision_id,
                                    const QString & note_id,
                                    const QString & text,
                                    const QDateTime & time,
                                    QString * error )
{
    if ( ! is_valid_id( revision_id )
         || ! is_valid_id( note_id ) )
    {
        set_error( error, QStringLiteral( "Illegal ID" ) );
        return false;
    }

    const QString path = notePath( revision_id, note_id );
    QJsonObject obj;
    FormationRevisionNote note;
    if ( ! read_json_object( path, &obj, error )
         || ! note_from_json( obj, &note, error ) )
    {
        return false;
    }

    note.text_ = text;
    note.updated_at_ = time.toUTC();
    return write_file( path, json_bytes( note_to_json( note ) ), error );
}

/*-------------------------------------------------------------------*/
bool
FormationRevisionStore::removeNote( const QString & revision_id,
                                    const QString & note_id,
                                    QString * error )
{
    if ( ! is_valid_id( revision_id )
         || ! is_valid_id( note_id ) )
    {
        set_error( error, QStringLiteral( "Illegal ID" ) );
        return false;
    }

    const QString path = notePath( revision_id, note_id );
    if ( ! QFile::remove( path ) )
    {
        set_error( error, QStringLiteral( "Could not remove %1" ).arg( path ) );
        return false;
    }

    return true;
}
