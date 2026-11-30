// -*-c++-*-

/*!
  \file test_formation_revision_store.cpp
  \brief tests of the store of the revisions of a formation file
  (docs/plan/2026-11-30-00_formation-revision-history.md 4.1, §6)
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

#include <QtTest>

#include "formation_contents.h"
#include "formation_revision_store.h"

#include <optional>
#include <set>
#include <string>
#include <vector>

#ifndef SOCCERWINDOW2_TEST_DATA_DIR
#error "SOCCERWINDOW2_TEST_DATA_DIR is not defined."
#endif

namespace {

//! the test formation
const std::string CONF = SOCCERWINDOW2_TEST_DATA_DIR "/formation_undo.conf";

//! a time in UTC from an ISO 8601 string
QDateTime
utc( const char * str )
{
    const QDateTime time = QDateTime::fromString( QString::fromLatin1( str ), Qt::ISODateWithMs );
    if ( ! time.isValid() )
    {
        qFatal( "invalid time %s", str );
    }
    return time.toUTC();
}

//! a revision with the values of a save
FormationRevision
saveRevision( const char * created )
{
    FormationRevision rev;
    rev.kind = QStringLiteral( "save" );
    rev.created = utc( created );
    rev.author = QStringLiteral( "tester" );
    rev.file = QStringLiteral( "normal-formation.conf" );
    rev.confVersion = QStringLiteral( "20261130-123456" );
    rev.method = QStringLiteral( "DelaunayTriangulation" );
    rev.contentsHash = QStringLiteral( "c1:0123" );
    return rev;
}

QByteArray
readFile( const QString & path )
{
    QFile file( path );
    if ( ! file.open( QIODevice::ReadOnly ) )
    {
        return QByteArray();
    }
    return file.readAll();
}

bool
writeFile( const QString & path,
           const QByteArray & bytes )
{
    QFile file( path );
    return file.open( QIODevice::WriteOnly )
        && file.write( bytes ) == bytes.size();
}

//! the IDs of the revisions
QStringList
idsOf( const std::vector< FormationRevision > & revisions )
{
    QStringList ids;
    for ( const FormationRevision & rev : revisions )
    {
        ids.push_back( rev.id );
    }
    return ids;
}

//! the file names in the directory
QStringList
filesIn( const QString & dir )
{
    return QDir( dir ).entryList( QDir::Files | QDir::Hidden, QDir::Name );
}

}

/*-------------------------------------------------------------------*/
class TestFormationRevisionStore
    : public QObject {

    Q_OBJECT

private:

    QTemporaryDir M_tmp_dir;
    int M_count = 0;

    //! a new directory for a store
    QString newRoot()
      {
          ++M_count;
          return M_tmp_dir.filePath( QStringLiteral( "history-%1" ).arg( M_count ) );
      }

private slots:

    void initTestCase()
      {
          QVERIFY( M_tmp_dir.isValid() );
      }

    void ids();
    void defaultRoot();
    void hashes();
    void addAndList();
    void jsonBytes();
    void memoKeepsUnknownKeys();
    void notes();
    void remove();
    void problems();
    void explicitDuplicateId();
    void mergeTwoStores();
    void exportConf();
    void noTemporaryFiles();
};

/*-------------------------------------------------------------------*/
void
TestFormationRevisionStore::ids()
{
    const QDateTime time = utc( "2026-11-30T03:34:56.789Z" );
    QCOMPARE( FormationRevisionStore::makeId( time, 0x3f9a2c7eu ),
              QStringLiteral( "20261130T033456Z-3f9a2c7e" ) );
    QCOMPARE( FormationRevisionStore::makeId( time, 0x1u ),
              QStringLiteral( "20261130T033456Z-00000001" ) );
    // a local time is written in UTC
    QCOMPARE( FormationRevisionStore::makeId( time.toLocalTime(), 0x1u ),
              QStringLiteral( "20261130T033456Z-00000001" ) );

    QVERIFY( FormationRevisionStore::isValidId( QStringLiteral( "20261130T033456Z-3f9a2c7e" ) ) );
    QVERIFY( ! FormationRevisionStore::isValidId( QString() ) );
    QVERIFY( ! FormationRevisionStore::isValidId( QStringLiteral( "20261130T033456Z-3f9a2c7" ) ) );
    QVERIFY( ! FormationRevisionStore::isValidId( QStringLiteral( "20261130T033456Z-3F9A2C7E" ) ) );
    QVERIFY( ! FormationRevisionStore::isValidId( QStringLiteral( "20261130T033456-3f9a2c7e" ) ) );
    QVERIFY( ! FormationRevisionStore::isValidId( QStringLiteral( "../20261130T033456Z-3f9a2c7e" ) ) );

    // the IDs of the same second do not collide
    QSet< QString > made;
    for ( int i = 0; i < 1000; ++i )
    {
        const QString id = FormationRevisionStore::newId( time );
        QVERIFY( FormationRevisionStore::isValidId( id ) );
        QVERIFY( id.startsWith( QStringLiteral( "20261130T033456Z-" ) ) );
        made.insert( id );
    }
    QCOMPARE( made.size(), 1000 );
}

/*-------------------------------------------------------------------*/
void
TestFormationRevisionStore::defaultRoot()
{
    QCOMPARE( FormationRevisionStore::defaultRoot( QStringLiteral( "/a/b/normal-formation.conf" ) ),
              QStringLiteral( "/a/b/.formation-history/normal-formation.conf" ) );
    QCOMPARE( FormationRevisionStore::defaultRoot( QStringLiteral( "formations/offense.conf" ) ),
              QDir::current().absoluteFilePath( QStringLiteral( "formations" ) )
              + QStringLiteral( "/.formation-history/offense.conf" ) );
}

/*-------------------------------------------------------------------*/
void
TestFormationRevisionStore::hashes()
{
    const std::optional< FormationContents > contents = read_formation_contents( CONF );
    QVERIFY( contents );

    const QString hash = FormationRevisionStore::contentsHash( *contents );
    QVERIFY( hash.startsWith( QStringLiteral( "c1:" ) ) );
    QCOMPARE( hash.size(), 3 + 64 );
    QCOMPARE( FormationRevisionStore::contentsHash( *contents ), hash );

    FormationContents other = *contents;
    other.state_.role_names_[6] = "SideHalf";
    QVERIFY( FormationRevisionStore::contentsHash( other ) != hash );

    // the SHA-256 of "abc"
    QCOMPARE( FormationRevisionStore::rawHash( "abc" ),
              QStringLiteral( "raw:ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad" ) );
}

/*-------------------------------------------------------------------*/
void
TestFormationRevisionStore::addAndList()
{
    const QString root = newRoot();
    FormationRevisionStore store( root );

    // nothing is made until a revision is added
    QVERIFY( ! store.exists() );
    QVERIFY( store.list().empty() );
    QVERIFY( ! store.find( QStringLiteral( "20261130T033456Z-3f9a2c7e" ) ) );
    QVERIFY( store.notes( QStringLiteral( "20261130T033456Z-3f9a2c7e" ) ).empty() );
    QVERIFY( ! QFileInfo::exists( root ) );

    // all the keys
    FormationRevision full = saveRevision( "2026-11-30T03:00:00.000Z" );
    full.parent = QStringLiteral( "20261130T010000Z-00000001" );
    full.memo = QStringLiteral( "意図: 守備のラインを下げる\n2 行目 \"引用\"" );
    full.memoUpdated = utc( "2026-11-30T04:00:00.500Z" );
    full.summary = QStringLiteral( "Data 5 -> 6: +1" );
    full.summaryAgainst = full.parent;
    full.continues = true;
    full.restoredFrom = QStringLiteral( "20261129T000000Z-0000000a" );
    full.originFile = QStringLiteral( "../offense.conf" );
    full.originRevision = QStringLiteral( "20261128T000000Z-0000000b" );
    full.source = QStringLiteral( "normal-formation.conf_20261128-090000" );

    const QByteArray conf = "{ \"version\" : \"20261130-120000\" }\n";
    QString error;
    QVERIFY2( store.add( &full, conf, &error ), qPrintable( error ) );
    QVERIFY( FormationRevisionStore::isValidId( full.id ) );
    QVERIFY( full.id.startsWith( QStringLiteral( "20261130T030000Z-" ) ) );
    QVERIFY( store.exists() );
    QCOMPARE( readFile( store.confPath( full.id ) ), conf );

    // the minimum, earlier
    FormationRevision first = saveRevision( "2026-11-30T01:00:00.000Z" );
    QVERIFY( store.add( &first, "first", &error ) );

    // the same time as the first, with an explicit ID after it
    FormationRevision second = saveRevision( "2026-11-30T01:00:00.000Z" );
    second.kind = QStringLiteral( "external" );
    second.id = QStringLiteral( "20261130T010000Z-ffffffff" );
    QVERIFY( store.add( &second, "second", &error ) );

    std::vector< FormationRevisionProblem > problems;
    const std::vector< FormationRevision > revisions = store.list( &problems );
    QVERIFY( problems.empty() );
    QCOMPARE( idsOf( revisions ), QStringList() << first.id << second.id << full.id );

    const FormationRevision & r = revisions[2];
    QCOMPARE( r.id, full.id );
    QCOMPARE( r.kind, QStringLiteral( "save" ) );
    QCOMPARE( r.created, full.created );
    QCOMPARE( r.author, QStringLiteral( "tester" ) );
    QCOMPARE( r.file, QStringLiteral( "normal-formation.conf" ) );
    QCOMPARE( r.confVersion, QStringLiteral( "20261130-123456" ) );
    QCOMPARE( r.method, QStringLiteral( "DelaunayTriangulation" ) );
    QCOMPARE( r.contentsHash, QStringLiteral( "c1:0123" ) );
    QCOMPARE( r.parent, full.parent );
    QCOMPARE( r.memo, full.memo );
    QCOMPARE( r.memoUpdated, full.memoUpdated );
    QCOMPARE( r.summary, full.summary );
    QCOMPARE( r.summaryAgainst, full.summaryAgainst );
    QCOMPARE( r.continues, true );
    QCOMPARE( r.restoredFrom, full.restoredFrom );
    QCOMPARE( r.originFile, full.originFile );
    QCOMPARE( r.originRevision, full.originRevision );
    QCOMPARE( r.source, full.source );
    QVERIFY( r.unknown.isEmpty() );

    // the optional keys are not written when they are empty
    const std::optional< FormationRevision > f = store.find( first.id );
    QVERIFY( f );
    QCOMPARE( f->continues, false );
    QVERIFY( ! f->memoUpdated.isValid() );
    const QByteArray first_json = readFile( store.metaPath( first.id ) );
    QVERIFY( ! first_json.contains( "memo_updated" ) );
    QVERIFY( ! first_json.contains( "restored_from" ) );
    QVERIFY( ! first_json.contains( "origin" ) );
    QVERIFY( ! first_json.contains( "source" ) );
}

/*-------------------------------------------------------------------*/
void
TestFormationRevisionStore::jsonBytes()
{
    // the same bytes with Qt5 and Qt6: the keys in order, no floating point numbers
    FormationRevisionStore store( newRoot() );

    FormationRevision rev = saveRevision( "2026-11-30T03:34:56.789Z" );
    rev.id = QStringLiteral( "20261130T033456Z-3f9a2c7e" );
    rev.memo = QStringLiteral( "意図" );
    rev.summary = QStringLiteral( "First revision: 5 data" );
    QVERIFY( store.add( &rev, "conf" ) );

    const QByteArray expected =
        "{\n"
        "    \"author\": \"tester\",\n"
        "    \"conf_version\": \"20261130-123456\",\n"
        "    \"contents_hash\": \"c1:0123\",\n"
        "    \"continues\": false,\n"
        "    \"created\": \"2026-11-30T03:34:56.789Z\",\n"
        "    \"file\": \"normal-formation.conf\",\n"
        "    \"format\": 1,\n"
        "    \"id\": \"20261130T033456Z-3f9a2c7e\",\n"
        "    \"kind\": \"save\",\n"
        "    \"memo\": \"\xe6\x84\x8f\xe5\x9b\xb3\",\n"
        "    \"method\": \"DelaunayTriangulation\",\n"
        "    \"parent\": \"\",\n"
        "    \"summary\": {\n"
        "        \"against\": \"\",\n"
        "        \"text\": \"First revision: 5 data\"\n"
        "    }\n"
        "}\n";
    QCOMPARE( readFile( store.metaPath( rev.id ) ), expected );

    FormationRevisionNote note;
    note.revision = rev.id;
    note.id = QStringLiteral( "20261201T000000Z-0000000c" );
    note.author = QStringLiteral( "tester" );
    note.created = utc( "2026-12-01T00:00:00.000Z" );
    note.text = QStringLiteral( "Won 3-0" );
    QVERIFY( store.addNote( &note ) );

    const QByteArray expected_note =
        "{\n"
        "    \"author\": \"tester\",\n"
        "    \"created\": \"2026-12-01T00:00:00.000Z\",\n"
        "    \"format\": 1,\n"
        "    \"id\": \"20261201T000000Z-0000000c\",\n"
        "    \"revision\": \"20261130T033456Z-3f9a2c7e\",\n"
        "    \"text\": \"Won 3-0\"\n"
        "}\n";
    QCOMPARE( readFile( store.notePath( rev.id, note.id ) ), expected_note );
}

/*-------------------------------------------------------------------*/
void
TestFormationRevisionStore::memoKeepsUnknownKeys()
{
    FormationRevisionStore store( newRoot() );

    FormationRevision rev = saveRevision( "2026-11-30T03:00:00.000Z" );
    rev.memo = QStringLiteral( "before" );
    QVERIFY( store.add( &rev, "conf" ) );

    // a newer program wrote a newer format with a new key
    QJsonObject obj = QJsonDocument::fromJson( readFile( store.metaPath( rev.id ) ) ).object();
    obj.insert( QStringLiteral( "format" ), 2 );
    obj.insert( QStringLiteral( "future_key" ), QJsonObject{ { QStringLiteral( "a" ), 1 } } );
    QVERIFY( writeFile( store.metaPath( rev.id ), QJsonDocument( obj ).toJson() ) );

    const std::optional< FormationRevision > read = store.find( rev.id );
    QVERIFY( read );
    QCOMPARE( read->memo, QStringLiteral( "before" ) );
    QVERIFY( read->unknown.contains( QStringLiteral( "future_key" ) ) );

    QString error;
    QVERIFY2( store.updateMemo( rev.id, QStringLiteral( "after" ), utc( "2026-11-30T05:00:00.000Z" ), &error ),
              qPrintable( error ) );

    const QJsonObject updated = QJsonDocument::fromJson( readFile( store.metaPath( rev.id ) ) ).object();
    QCOMPARE( updated.value( QStringLiteral( "memo" ) ).toString(), QStringLiteral( "after" ) );
    QCOMPARE( updated.value( QStringLiteral( "memo_updated" ) ).toString(),
              QStringLiteral( "2026-11-30T05:00:00.000Z" ) );
    QCOMPARE( updated.value( QStringLiteral( "format" ) ).toInt(), 2 );
    QCOMPARE( updated.value( QStringLiteral( "future_key" ) ).toObject().value( QStringLiteral( "a" ) ).toInt(), 1 );
    QCOMPARE( updated.value( QStringLiteral( "id" ) ).toString(), rev.id );

    QVERIFY( ! store.updateMemo( QStringLiteral( "20261130T000000Z-00000000" ), QStringLiteral( "x" ) ) );
}

/*-------------------------------------------------------------------*/
void
TestFormationRevisionStore::notes()
{
    FormationRevisionStore store( newRoot() );

    FormationRevision rev = saveRevision( "2026-11-30T03:00:00.000Z" );
    QVERIFY( store.add( &rev, "conf" ) );

    FormationRevisionNote later;
    later.revision = rev.id;
    later.author = QStringLiteral( "tester" );
    later.created = utc( "2026-12-01T10:00:00.000Z" );
    later.text = QStringLiteral( "効果: 3-0 で勝った" );
    QString error;
    QVERIFY2( store.addNote( &later, &error ), qPrintable( error ) );
    QVERIFY( FormationRevisionStore::isValidId( later.id ) );

    FormationRevisionNote earlier = later;
    earlier.id.clear();
    earlier.created = utc( "2026-12-01T09:00:00.000Z" );
    earlier.text = QStringLiteral( "first note" );
    QVERIFY( store.addNote( &earlier ) );

    // one file for each note (S4)
    QVERIFY( QFileInfo::exists( store.notePath( rev.id, later.id ) ) );
    QVERIFY( QFileInfo::exists( store.notePath( rev.id, earlier.id ) ) );
    QVERIFY( readFile( store.metaPath( rev.id ) ).indexOf( "first note" ) < 0 );

    std::vector< FormationRevisionNote > notes = store.notes( rev.id );
    QCOMPARE( notes.size(), std::size_t( 2 ) );
    QCOMPARE( notes[0].id, earlier.id );
    QCOMPARE( notes[1].id, later.id );
    QCOMPARE( notes[1].text, QStringLiteral( "効果: 3-0 で勝った" ) );
    QCOMPARE( notes[1].author, QStringLiteral( "tester" ) );
    QVERIFY( ! notes[1].updated.isValid() );

    QVERIFY( store.updateNote( rev.id, later.id, QStringLiteral( "changed" ), utc( "2026-12-02T00:00:00.000Z" ) ) );
    notes = store.notes( rev.id );
    QCOMPARE( notes[1].text, QStringLiteral( "changed" ) );
    QCOMPARE( notes[1].updated, utc( "2026-12-02T00:00:00.000Z" ) );
    QCOMPARE( notes[1].created, later.created );

    QVERIFY( store.removeNote( rev.id, earlier.id ) );
    QVERIFY( ! QFileInfo::exists( store.notePath( rev.id, earlier.id ) ) );
    notes = store.notes( rev.id );
    QCOMPARE( notes.size(), std::size_t( 1 ) );
    QCOMPARE( notes[0].id, later.id );

    QVERIFY( ! store.removeNote( rev.id, earlier.id ) );
    QVERIFY( ! store.updateNote( rev.id, earlier.id, QStringLiteral( "x" ) ) );

    // a note needs its revision
    FormationRevisionNote orphan;
    orphan.revision = QStringLiteral( "20261130T000000Z-00000000" );
    orphan.text = QStringLiteral( "x" );
    QVERIFY( ! store.addNote( &orphan, &error ) );
    QVERIFY( ! error.isEmpty() );
}

/*-------------------------------------------------------------------*/
void
TestFormationRevisionStore::remove()
{
    FormationRevisionStore store( newRoot() );

    FormationRevision a = saveRevision( "2026-11-30T01:00:00.000Z" );
    QVERIFY( store.add( &a, "a" ) );
    FormationRevision b = saveRevision( "2026-11-30T02:00:00.000Z" );
    b.parent = a.id;
    QVERIFY( store.add( &b, "b" ) );

    FormationRevisionNote note;
    note.revision = a.id;
    note.text = QStringLiteral( "note" );
    QVERIFY( store.addNote( &note ) );

    FormationRevisionNote note_b;
    note_b.revision = b.id;
    note_b.text = QStringLiteral( "note of b" );
    QVERIFY( store.addNote( &note_b ) );

    QString error;
    QVERIFY2( store.remove( a.id, &error ), qPrintable( error ) );
    QVERIFY( ! QFileInfo::exists( store.metaPath( a.id ) ) );
    QVERIFY( ! QFileInfo::exists( store.confPath( a.id ) ) );
    QVERIFY( ! QFileInfo::exists( store.notePath( a.id, note.id ) ) );

    // the other revision is not changed
    QCOMPARE( readFile( store.confPath( b.id ) ), QByteArray( "b" ) );
    QVERIFY( QFileInfo::exists( store.notePath( b.id, note_b.id ) ) );
    std::vector< FormationRevisionProblem > problems;
    const std::vector< FormationRevision > revisions = store.list( &problems );
    QVERIFY( problems.empty() );
    QCOMPARE( idsOf( revisions ), QStringList() << b.id );
    QCOMPARE( revisions[0].parent, a.id ); // not rewritten (S17)

    QVERIFY( ! store.remove( a.id ) );
}

/*-------------------------------------------------------------------*/
void
TestFormationRevisionStore::problems()
{
    const QString root = newRoot();
    FormationRevisionStore store( root );

    FormationRevision good = saveRevision( "2026-11-30T01:00:00.000Z" );
    QVERIFY( store.add( &good, "good" ) );

    // broken JSON
    const QString broken = QStringLiteral( "20261130T020000Z-00000002" );
    QVERIFY( writeFile( store.confPath( broken ), "conf" ) );
    QVERIFY( writeFile( store.metaPath( broken ), "{ \"format\" : 1, " ) );

    // the ID differs from the file name (e.g. copied by hand)
    const QString copied = QStringLiteral( "20261130T030000Z-00000003" );
    QVERIFY( writeFile( store.confPath( copied ), "conf" ) );
    QVERIFY( QFile::copy( store.metaPath( good.id ), store.metaPath( copied ) ) );

    // no metadata
    const QString no_meta = QStringLiteral( "20261130T040000Z-00000004" );
    QVERIFY( writeFile( store.confPath( no_meta ), "conf" ) );

    // no formation file
    FormationRevision no_conf = saveRevision( "2026-11-30T05:00:00.000Z" );
    QVERIFY( store.add( &no_conf, "conf" ) );
    QVERIFY( QFile::remove( store.confPath( no_conf.id ) ) );

    // a note without its revision
    const QString orphan_note = no_meta + QStringLiteral( ".note-20261130T060000Z-00000006.json" );
    QVERIFY( writeFile( QDir( root ).filePath( orphan_note ), "{}" ) );

    // unknown files are ignored
    QVERIFY( writeFile( QDir( root ).filePath( QStringLiteral( "README.txt" ) ), "readme" ) );
    QVERIFY( writeFile( QDir( root ).filePath( QStringLiteral( "other.json" ) ), "{" ) );
    QVERIFY( writeFile( QDir( root ).filePath( good.id + QStringLiteral( ".conf~" ) ), "backup" ) );

    std::vector< FormationRevisionProblem > problems;
    const std::vector< FormationRevision > revisions = store.list( &problems );
    QCOMPARE( idsOf( revisions ), QStringList() << good.id );

    QStringList files;
    for ( const FormationRevisionProblem & p : problems )
    {
        QVERIFY( ! p.reason.isEmpty() );
        files.push_back( p.file );
    }
    files.sort();
    QStringList expected;
    expected << broken + QStringLiteral( ".json" )
             << copied + QStringLiteral( ".json" )
             << no_meta + QStringLiteral( ".conf" )
             << no_conf.id + QStringLiteral( ".json" )
             << orphan_note;
    expected.sort();
    QCOMPARE( files, expected );

    QVERIFY( ! store.find( broken ) );
    QVERIFY( ! store.find( copied ) );
    QVERIFY( ! store.find( no_conf.id ) );
}

/*-------------------------------------------------------------------*/
void
TestFormationRevisionStore::explicitDuplicateId()
{
    FormationRevisionStore store( newRoot() );

    FormationRevision rev = saveRevision( "2026-11-30T01:00:00.000Z" );
    rev.id = QStringLiteral( "20261130T010000Z-00000001" );
    rev.memo = QStringLiteral( "first" );
    QVERIFY( store.add( &rev, "first" ) );
    const QByteArray meta = readFile( store.metaPath( rev.id ) );

    FormationRevision again = rev;
    again.memo = QStringLiteral( "second" );
    QString error;
    QVERIFY( ! store.add( &again, "second", &error ) );
    QVERIFY( ! error.isEmpty() );
    QCOMPARE( readFile( store.confPath( rev.id ) ), QByteArray( "first" ) );
    QCOMPARE( readFile( store.metaPath( rev.id ) ), meta );

    FormationRevision illegal = rev;
    illegal.id = QStringLiteral( "../x" );
    QVERIFY( ! store.add( &illegal, "x" ) );
}

/*-------------------------------------------------------------------*/
void
TestFormationRevisionStore::mergeTwoStores()
{
    // two histories of the same file, made by two users, merged by copying
    // the files (as Git merges them)
    const QString root_a = newRoot();
    const QString root_b = newRoot();
    FormationRevisionStore a( root_a );
    FormationRevisionStore b( root_b );

    FormationRevision a1 = saveRevision( "2026-11-30T01:00:00.000Z" );
    FormationRevision a2 = saveRevision( "2026-11-30T03:00:00.000Z" );
    FormationRevision b1 = saveRevision( "2026-11-30T01:00:00.000Z" ); // the same second as a1
    FormationRevision b2 = saveRevision( "2026-11-30T02:00:00.000Z" );
    QVERIFY( a.add( &a1, "a1" ) );
    QVERIFY( a.add( &a2, "a2" ) );
    QVERIFY( b.add( &b1, "b1" ) );
    QVERIFY( b.add( &b2, "b2" ) );

    FormationRevisionNote note;
    note.revision = b1.id;
    note.text = QStringLiteral( "note of b1" );
    QVERIFY( b.addNote( &note ) );

    for ( const QString & name : filesIn( root_b ) )
    {
        QVERIFY( ! QFileInfo::exists( QDir( root_a ).filePath( name ) ) );
        QVERIFY( QFile::copy( QDir( root_b ).filePath( name ), QDir( root_a ).filePath( name ) ) );
    }

    std::vector< FormationRevisionProblem > problems;
    const std::vector< FormationRevision > revisions = a.list( &problems );
    QVERIFY( problems.empty() );
    QCOMPARE( revisions.size(), std::size_t( 4 ) );

    const std::set< QString > ids = { a1.id, a2.id, b1.id, b2.id };
    QCOMPARE( ids.size(), std::size_t( 4 ) );
    for ( const FormationRevision & rev : revisions )
    {
        QVERIFY( ids.count( rev.id ) == 1 );
    }
    QCOMPARE( revisions[3].id, a2.id );
    QCOMPARE( revisions[2].id, b2.id );
    QCOMPARE( a.notes( b1.id ).size(), std::size_t( 1 ) );
}

/*-------------------------------------------------------------------*/
void
TestFormationRevisionStore::exportConf()
{
    FormationRevisionStore store( newRoot() );

    const QByteArray conf = "{\r\n  \"version\" : \"\xe3\x81\x82\"\r\n}";
    FormationRevision rev = saveRevision( "2026-11-30T01:00:00.000Z" );
    QVERIFY( store.add( &rev, conf ) );

    const QString target = M_tmp_dir.filePath( QStringLiteral( "exported.conf" ) );
    QVERIFY( writeFile( target, "old contents" ) );
    QString error;
    QVERIFY2( store.exportConf( rev.id, target, &error ), qPrintable( error ) );
    QCOMPARE( readFile( target ), conf );

    QVERIFY( ! store.exportConf( QStringLiteral( "20261130T000000Z-00000000" ), target, &error ) );
    QCOMPARE( readFile( target ), conf );
}

/*-------------------------------------------------------------------*/
void
TestFormationRevisionStore::noTemporaryFiles()
{
    const QString root = newRoot();
    FormationRevisionStore store( root );

    FormationRevision rev = saveRevision( "2026-11-30T01:00:00.000Z" );
    QVERIFY( store.add( &rev, "conf" ) );
    QVERIFY( store.updateMemo( rev.id, QStringLiteral( "memo" ) ) );

    FormationRevisionNote note;
    note.revision = rev.id;
    note.text = QStringLiteral( "note" );
    QVERIFY( store.addNote( &note ) );
    QVERIFY( store.updateNote( rev.id, note.id, QStringLiteral( "changed" ) ) );

    QCOMPARE( filesIn( root ),
              QStringList() << rev.id + QStringLiteral( ".conf" )
              << rev.id + QStringLiteral( ".json" )
              << rev.id + QStringLiteral( ".note-" ) + note.id + QStringLiteral( ".json" ) );
}

QTEST_GUILESS_MAIN( TestFormationRevisionStore )
#include "test_formation_revision_store.moc"
