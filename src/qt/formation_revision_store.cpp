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

//! the keys of the metadata of a revision (S3)
const QStringList REVISION_KEYS = {
    QStringLiteral( "author" ),
    QStringLiteral( "conf_version" ),
    QStringLiteral( "contents_hash" ),
    QStringLiteral( "continues" ),
    QStringLiteral( "created" ),
    QStringLiteral( "file" ),
    QStringLiteral( "format" ),
    QStringLiteral( "id" ),
    QStringLiteral( "kind" ),
    QStringLiteral( "memo" ),
    QStringLiteral( "memo_updated" ),
    QStringLiteral( "method" ),
    QStringLiteral( "origin" ),
    QStringLiteral( "parent" ),
    QStringLiteral( "restored_from" ),
    QStringLiteral( "source" ),
    QStringLiteral( "summary" ),
};

//! the keys of a note (S4)
const QStringList NOTE_KEYS = {
    QStringLiteral( "author" ),
    QStringLiteral( "created" ),
    QStringLiteral( "format" ),
    QStringLiteral( "id" ),
    QStringLiteral( "revision" ),
    QStringLiteral( "text" ),
    QStringLiteral( "updated" ),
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
  the unknown keys of a JSON object, and the format if it is newer than
  FORMAT: a newer format is kept when the object is written back (S3)
*/
QJsonObject
unknown_keys_and_format( const QJsonObject & obj,
                         const QStringList & known )
{
    QJsonObject result = unknown_keys( obj, known );
    const QJsonValue format = obj.value( QStringLiteral( "format" ) );
    if ( format.toInt() > FormationRevisionStore::FORMAT )
    {
        result.insert( QStringLiteral( "format" ), format );
    }
    return result;
}

//! insert the format, unless a newer one is kept in the unknown keys
void
insert_format( QJsonObject * obj )
{
    if ( ! obj->contains( QStringLiteral( "format" ) ) )
    {
        obj->insert( QStringLiteral( "format" ), FormationRevisionStore::FORMAT );
    }
}

//! the metadata of a revision as a JSON object (S3)
QJsonObject
revision_to_json( const FormationRevision & rev )
{
    // the unknown keys first, then the known keys over them
    QJsonObject obj = rev.unknown;

    insert_format( &obj );
    obj.insert( QStringLiteral( "id" ), rev.id );
    obj.insert( QStringLiteral( "kind" ), rev.kind );
    obj.insert( QStringLiteral( "created" ), time_string( rev.created ) );
    obj.insert( QStringLiteral( "author" ), rev.author );
    obj.insert( QStringLiteral( "file" ), rev.file );
    obj.insert( QStringLiteral( "conf_version" ), rev.confVersion );
    obj.insert( QStringLiteral( "method" ), rev.method );
    obj.insert( QStringLiteral( "contents_hash" ), rev.contentsHash );
    obj.insert( QStringLiteral( "parent" ), rev.parent );
    obj.insert( QStringLiteral( "memo" ), rev.memo );
    obj.insert( QStringLiteral( "continues" ), rev.continues );

    QJsonObject summary;
    summary.insert( QStringLiteral( "against" ), rev.summaryAgainst );
    summary.insert( QStringLiteral( "text" ), rev.summary );
    obj.insert( QStringLiteral( "summary" ), summary );

    // the optional keys
    obj.remove( QStringLiteral( "memo_updated" ) );
    if ( rev.memoUpdated.isValid() )
    {
        obj.insert( QStringLiteral( "memo_updated" ), time_string( rev.memoUpdated ) );
    }

    obj.remove( QStringLiteral( "restored_from" ) );
    if ( ! rev.restoredFrom.isEmpty() )
    {
        obj.insert( QStringLiteral( "restored_from" ), rev.restoredFrom );
    }

    obj.remove( QStringLiteral( "origin" ) );
    if ( ! rev.originFile.isEmpty()
         || ! rev.originRevision.isEmpty() )
    {
        QJsonObject origin;
        origin.insert( QStringLiteral( "file" ), rev.originFile );
        origin.insert( QStringLiteral( "revision" ), rev.originRevision );
        obj.insert( QStringLiteral( "origin" ), origin );
    }

    obj.remove( QStringLiteral( "source" ) );
    if ( ! rev.source.isEmpty() )
    {
        obj.insert( QStringLiteral( "source" ), rev.source );
    }

    return obj;
}

//! read the metadata of a revision. false if the required keys are wrong
bool
revision_from_json( const QJsonObject & obj,
                    FormationRevision * rev,
                    QString * error )
{
    if ( ! obj.value( QStringLiteral( "format" ) ).isDouble()
         || obj.value( QStringLiteral( "format" ) ).toInt() < 1 )
    {
        set_error( error, QStringLiteral( "no format" ) );
        return false;
    }

    rev->id = obj.value( QStringLiteral( "id" ) ).toString();
    rev->created = read_time( obj.value( QStringLiteral( "created" ) ) );
    if ( ! FormationRevisionStore::isValidId( rev->id ) )
    {
        set_error( error, QStringLiteral( "no valid id" ) );
        return false;
    }
    if ( ! rev->created.isValid() )
    {
        set_error( error, QStringLiteral( "no valid created time" ) );
        return false;
    }

    rev->kind = obj.value( QStringLiteral( "kind" ) ).toString();
    rev->author = obj.value( QStringLiteral( "author" ) ).toString();
    rev->file = obj.value( QStringLiteral( "file" ) ).toString();
    rev->confVersion = obj.value( QStringLiteral( "conf_version" ) ).toString();
    rev->method = obj.value( QStringLiteral( "method" ) ).toString();
    rev->contentsHash = obj.value( QStringLiteral( "contents_hash" ) ).toString();
    rev->parent = obj.value( QStringLiteral( "parent" ) ).toString();
    rev->memo = obj.value( QStringLiteral( "memo" ) ).toString();
    rev->memoUpdated = read_time( obj.value( QStringLiteral( "memo_updated" ) ) );
    rev->continues = obj.value( QStringLiteral( "continues" ) ).toBool( false );

    const QJsonObject summary = obj.value( QStringLiteral( "summary" ) ).toObject();
    rev->summary = summary.value( QStringLiteral( "text" ) ).toString();
    rev->summaryAgainst = summary.value( QStringLiteral( "against" ) ).toString();

    rev->restoredFrom = obj.value( QStringLiteral( "restored_from" ) ).toString();

    const QJsonObject origin = obj.value( QStringLiteral( "origin" ) ).toObject();
    rev->originFile = origin.value( QStringLiteral( "file" ) ).toString();
    rev->originRevision = origin.value( QStringLiteral( "revision" ) ).toString();

    rev->source = obj.value( QStringLiteral( "source" ) ).toString();

    rev->unknown = unknown_keys_and_format( obj, REVISION_KEYS );
    return true;
}

//! a note as a JSON object (S4)
QJsonObject
note_to_json( const FormationRevisionNote & note )
{
    QJsonObject obj = note.unknown;

    insert_format( &obj );
    obj.insert( QStringLiteral( "id" ), note.id );
    obj.insert( QStringLiteral( "revision" ), note.revision );
    obj.insert( QStringLiteral( "author" ), note.author );
    obj.insert( QStringLiteral( "created" ), time_string( note.created ) );
    obj.insert( QStringLiteral( "text" ), note.text );

    obj.remove( QStringLiteral( "updated" ) );
    if ( note.updated.isValid() )
    {
        obj.insert( QStringLiteral( "updated" ), time_string( note.updated ) );
    }

    return obj;
}

//! read a note. false if the required keys are wrong
bool
note_from_json( const QJsonObject & obj,
                FormationRevisionNote * note,
                QString * error )
{
    if ( ! obj.value( QStringLiteral( "format" ) ).isDouble()
         || obj.value( QStringLiteral( "format" ) ).toInt() < 1 )
    {
        set_error( error, QStringLiteral( "no format" ) );
        return false;
    }

    note->id = obj.value( QStringLiteral( "id" ) ).toString();
    note->revision = obj.value( QStringLiteral( "revision" ) ).toString();
    note->created = read_time( obj.value( QStringLiteral( "created" ) ) );
    if ( ! FormationRevisionStore::isValidId( note->id )
         || ! FormationRevisionStore::isValidId( note->revision ) )
    {
        set_error( error, QStringLiteral( "no valid id" ) );
        return false;
    }
    if ( ! note->created.isValid() )
    {
        set_error( error, QStringLiteral( "no valid created time" ) );
        return false;
    }

    note->author = obj.value( QStringLiteral( "author" ) ).toString();
    note->updated = read_time( obj.value( QStringLiteral( "updated" ) ) );
    note->text = obj.value( QStringLiteral( "text" ) ).toString();
    note->unknown = unknown_keys_and_format( obj, NOTE_KEYS );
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

const int FormationRevisionStore::FORMAT = 1;

/*-------------------------------------------------------------------*/
QString
FormationRevisionStore::historyDirName()
{
    return QStringLiteral( ".formation-history" );
}

/*-------------------------------------------------------------------*/
QString
FormationRevisionStore::defaultRoot( const QString & conf_path )
{
    const QFileInfo info( conf_path );
    return info.absolutePath() + QLatin1Char( '/' ) + historyDirName()
        + QLatin1Char( '/' ) + info.fileName();
}

/*-------------------------------------------------------------------*/
QString
FormationRevisionStore::makeId( const QDateTime & time,
                                const quint32 random )
{
    return time.toUTC().toString( QStringLiteral( "yyyyMMdd'T'HHmmss'Z'" ) )
        + QLatin1Char( '-' )
        + QStringLiteral( "%1" ).arg( random, 8, 16, QLatin1Char( '0' ) );
}

/*-------------------------------------------------------------------*/
QString
FormationRevisionStore::newId( const QDateTime & time )
{
    return makeId( time, QRandomGenerator::global()->generate() );
}

/*-------------------------------------------------------------------*/
bool
FormationRevisionStore::isValidId( const QString & id )
{
    static const QRegularExpression re( QStringLiteral( "^" ) + ID_PATTERN + QStringLiteral( "$" ) );
    return re.match( id ).hasMatch();
}

/*-------------------------------------------------------------------*/
QString
FormationRevisionStore::contentsHash( const FormationContents & contents )
{
    return QStringLiteral( "c1:" )
        + sha256_hex( QByteArray::fromStdString( formation_contents_text( contents ) ) );
}

/*-------------------------------------------------------------------*/
QString
FormationRevisionStore::rawHash( const QByteArray & bytes )
{
    return QStringLiteral( "raw:" ) + sha256_hex( bytes );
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
FormationRevisionStore::list( std::vector< FormationRevisionProblem > * problems ) const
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

        if ( rev.id != id )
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

    std::stable_sort( result.begin(), result.end(),
                      []( const FormationRevision & a,
                          const FormationRevision & b )
                        {
                            if ( a.created != b.created )
                            {
                                return a.created < b.created;
                            }
                            return a.id < b.id;
                        } );
    return result;
}

/*-------------------------------------------------------------------*/
std::optional< FormationRevision >
FormationRevisionStore::find( const QString & id ) const
{
    if ( ! isValidId( id )
         || ! QFileInfo( confPath( id ) ).isFile() )
    {
        return std::nullopt;
    }

    QJsonObject obj;
    FormationRevision rev;
    if ( ! read_json_object( metaPath( id ), &obj, nullptr )
         || ! revision_from_json( obj, &rev, nullptr )
         || rev.id != id )
    {
        return std::nullopt;
    }

    return rev;
}

/*-------------------------------------------------------------------*/
bool
FormationRevisionStore::add( FormationRevision * revision,
                             const QByteArray & conf,
                             QString * error )
{
    if ( ! revision->created.isValid() )
    {
        revision->created = QDateTime::currentDateTimeUtc();
    }
    revision->created = revision->created.toUTC();

    if ( ! QDir().mkpath( M_root ) )
    {
        set_error( error, QStringLiteral( "Could not make the directory %1" ).arg( M_root ) );
        return false;
    }

    if ( revision->id.isEmpty() )
    {
        for ( int i = 0; i < ID_TRIES; ++i )
        {
            const QString id = newId( revision->created );
            if ( ! QFileInfo::exists( metaPath( id ) )
                 && ! QFileInfo::exists( confPath( id ) ) )
            {
                revision->id = id;
                break;
            }
        }

        if ( revision->id.isEmpty() )
        {
            set_error( error, QStringLiteral( "Could not make a new revision ID" ) );
            return false;
        }
    }
    else
    {
        if ( ! isValidId( revision->id ) )
        {
            set_error( error, QStringLiteral( "Illegal revision ID %1" ).arg( revision->id ) );
            return false;
        }

        if ( QFileInfo::exists( metaPath( revision->id ) )
             || QFileInfo::exists( confPath( revision->id ) ) )
        {
            set_error( error, QStringLiteral( "The revision %1 already exists" ).arg( revision->id ) );
            return false;
        }
    }

    // the formation file first, the metadata last (S6)
    if ( ! write_file( confPath( revision->id ), conf, error ) )
    {
        return false;
    }

    if ( ! write_file( metaPath( revision->id ), json_bytes( revision_to_json( *revision ) ), error ) )
    {
        QFile::remove( confPath( revision->id ) );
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

    rev->memo = memo;
    rev->memoUpdated = time.toUTC();
    return write_file( metaPath( id ), json_bytes( revision_to_json( *rev ) ), error );
}

/*-------------------------------------------------------------------*/
bool
FormationRevisionStore::remove( const QString & id,
                                QString * error )
{
    if ( ! isValidId( id )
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
                               std::vector< FormationRevisionProblem > * problems ) const
{
    std::vector< FormationRevisionNote > result;
    if ( ! isValidId( revision_id )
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

        if ( note.id != m.captured( 2 )
             || note.revision != revision_id )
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
                            if ( a.created != b.created )
                            {
                                return a.created < b.created;
                            }
                            return a.id < b.id;
                        } );
    return result;
}

/*-------------------------------------------------------------------*/
bool
FormationRevisionStore::addNote( FormationRevisionNote * note,
                                 QString * error )
{
    if ( ! find( note->revision ) )
    {
        set_error( error, QStringLiteral( "No revision %1" ).arg( note->revision ) );
        return false;
    }

    if ( ! note->created.isValid() )
    {
        note->created = QDateTime::currentDateTimeUtc();
    }
    note->created = note->created.toUTC();

    if ( note->id.isEmpty() )
    {
        for ( int i = 0; i < ID_TRIES; ++i )
        {
            const QString id = newId( note->created );
            if ( ! QFileInfo::exists( notePath( note->revision, id ) ) )
            {
                note->id = id;
                break;
            }
        }

        if ( note->id.isEmpty() )
        {
            set_error( error, QStringLiteral( "Could not make a new note ID" ) );
            return false;
        }
    }
    else if ( ! isValidId( note->id )
              || QFileInfo::exists( notePath( note->revision, note->id ) ) )
    {
        set_error( error, QStringLiteral( "Illegal or used note ID %1" ).arg( note->id ) );
        return false;
    }

    return write_file( notePath( note->revision, note->id ),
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
    if ( ! isValidId( revision_id )
         || ! isValidId( note_id ) )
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

    note.text = text;
    note.updated = time.toUTC();
    return write_file( path, json_bytes( note_to_json( note ) ), error );
}

/*-------------------------------------------------------------------*/
bool
FormationRevisionStore::removeNote( const QString & revision_id,
                                    const QString & note_id,
                                    QString * error )
{
    if ( ! isValidId( revision_id )
         || ! isValidId( note_id ) )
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
