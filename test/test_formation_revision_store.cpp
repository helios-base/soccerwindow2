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

#include <map>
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
    rev.kind_ = QStringLiteral( "save" );
    rev.created_at_ = utc( created );
    rev.author_ = QStringLiteral( "tester" );
    rev.file_ = QStringLiteral( "normal-formation.conf" );
    rev.conf_version_ = QStringLiteral( "20261130-123456" );
    rev.method_ = QStringLiteral( "DelaunayTriangulation" );
    rev.contents_hash_ = QStringLiteral( "c1:0123" );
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
        ids.push_back( rev.id_ );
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
    void sameTimeParentFirst();
    void problems();
    void explicitDuplicateId();
    void mergeTwoStores();
    void exportConf();
    void noTemporaryFiles();
    void changes();
    void regroup();
    void changeSummary();
};

/*-------------------------------------------------------------------*/
void
TestFormationRevisionStore::ids()
{
    const QDateTime time = utc( "2026-11-30T03:34:56.789Z" );
    QCOMPARE( FormationRevisionStore::make_id( time, 0x3f9a2c7eu ),
              QStringLiteral( "20261130T033456Z-3f9a2c7e" ) );
    QCOMPARE( FormationRevisionStore::make_id( time, 0x1u ),
              QStringLiteral( "20261130T033456Z-00000001" ) );
    // a local time is written in UTC
    QCOMPARE( FormationRevisionStore::make_id( time.toLocalTime(), 0x1u ),
              QStringLiteral( "20261130T033456Z-00000001" ) );

    QVERIFY( FormationRevisionStore::is_valid_id( QStringLiteral( "20261130T033456Z-3f9a2c7e" ) ) );
    QVERIFY( ! FormationRevisionStore::is_valid_id( QString() ) );
    QVERIFY( ! FormationRevisionStore::is_valid_id( QStringLiteral( "20261130T033456Z-3f9a2c7" ) ) );
    QVERIFY( ! FormationRevisionStore::is_valid_id( QStringLiteral( "20261130T033456Z-3F9A2C7E" ) ) );
    QVERIFY( ! FormationRevisionStore::is_valid_id( QStringLiteral( "20261130T033456-3f9a2c7e" ) ) );
    QVERIFY( ! FormationRevisionStore::is_valid_id( QStringLiteral( "../20261130T033456Z-3f9a2c7e" ) ) );

    // the IDs of the same second differ by the random numbers. Whether they
    // all differ is not checked: the 32 bits of the random numbers can
    // collide (about once in 10000 for 1000 IDs), and add() makes another
    // ID if it is used. All of 10 IDs are the same only if the random
    // numbers are not used.
    QSet< QString > made;
    for ( int i = 0; i < 10; ++i )
    {
        const QString id = FormationRevisionStore::make_random_id( time );
        QVERIFY( FormationRevisionStore::is_valid_id( id ) );
        QVERIFY( id.startsWith( QStringLiteral( "20261130T033456Z-" ) ) );
        made.insert( id );
    }
    QVERIFY( made.size() > 1 );
}

/*-------------------------------------------------------------------*/
void
TestFormationRevisionStore::defaultRoot()
{
    QCOMPARE( FormationRevisionStore::make_default_root( QStringLiteral( "/a/b/normal-formation.conf" ) ),
              QStringLiteral( "/a/b/.formation-history/normal-formation.conf" ) );
    QCOMPARE( FormationRevisionStore::make_default_root( QStringLiteral( "formations/offense.conf" ) ),
              QDir::current().absoluteFilePath( QStringLiteral( "formations" ) )
              + QStringLiteral( "/.formation-history/offense.conf" ) );
}

/*-------------------------------------------------------------------*/
void
TestFormationRevisionStore::hashes()
{
    const std::optional< FormationContents > contents = FormationContents::create_from_file( CONF );
    QVERIFY( contents );

    const QString hash = FormationRevisionStore::make_contents_hash( *contents );
    QVERIFY( hash.startsWith( QStringLiteral( "c1:" ) ) );
    QCOMPARE( hash.size(), 3 + 64 );
    QCOMPARE( FormationRevisionStore::make_contents_hash( *contents ), hash );

    FormationContents other = *contents;
    other.state_.role_names_[6] = "SideHalf";
    QVERIFY( FormationRevisionStore::make_contents_hash( other ) != hash );

    // the SHA-256 of "abc"
    QCOMPARE( FormationRevisionStore::make_raw_hash( "abc" ),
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
    full.parent_ = QStringLiteral( "20261130T010000Z-00000001" );
    full.memo_ = QStringLiteral( "意図: 守備のラインを下げる\n2 行目 \"引用\"" );
    full.memo_updated_at_ = utc( "2026-11-30T04:00:00.500Z" );
    full.summary_ = QStringLiteral( "Data 5 -> 6: +1" );
    full.summary_against_ = full.parent_;
    full.continues_ = true;
    full.restored_from_ = QStringLiteral( "20261129T000000Z-0000000a" );
    full.origin_file_ = QStringLiteral( "../offense.conf" );
    full.origin_revision_ = QStringLiteral( "20261128T000000Z-0000000b" );
    full.source_ = QStringLiteral( "normal-formation.conf_20261128-090000" );

    const QByteArray conf = "{ \"version\" : \"20261130-120000\" }\n";
    QString error;
    QVERIFY2( store.add( &full, conf, &error ), qPrintable( error ) );
    QVERIFY( FormationRevisionStore::is_valid_id( full.id_ ) );
    QVERIFY( full.id_.startsWith( QStringLiteral( "20261130T030000Z-" ) ) );
    QVERIFY( store.exists() );
    QCOMPARE( readFile( store.confPath( full.id_ ) ), conf );

    // the minimum, earlier
    FormationRevision first = saveRevision( "2026-11-30T01:00:00.000Z" );
    QVERIFY( store.add( &first, "first", &error ) );

    // the same time as the first, with an explicit ID after it
    FormationRevision second = saveRevision( "2026-11-30T01:00:00.000Z" );
    second.kind_ = QStringLiteral( "external" );
    second.id_ = QStringLiteral( "20261130T010000Z-ffffffff" );
    QVERIFY( store.add( &second, "second", &error ) );

    std::vector< FormationRevisionStore::Problem > problems;
    const std::vector< FormationRevision > revisions = store.list( &problems );
    QVERIFY( problems.empty() );
    QCOMPARE( idsOf( revisions ), QStringList() << first.id_ << second.id_ << full.id_ );

    const FormationRevision & r = revisions[2];
    QCOMPARE( r.id_, full.id_ );
    QCOMPARE( r.kind_, QStringLiteral( "save" ) );
    QCOMPARE( r.created_at_, full.created_at_ );
    QCOMPARE( r.author_, QStringLiteral( "tester" ) );
    QCOMPARE( r.file_, QStringLiteral( "normal-formation.conf" ) );
    QCOMPARE( r.conf_version_, QStringLiteral( "20261130-123456" ) );
    QCOMPARE( r.method_, QStringLiteral( "DelaunayTriangulation" ) );
    QCOMPARE( r.contents_hash_, QStringLiteral( "c1:0123" ) );
    QCOMPARE( r.parent_, full.parent_ );
    QCOMPARE( r.memo_, full.memo_ );
    QCOMPARE( r.memo_updated_at_, full.memo_updated_at_ );
    QCOMPARE( r.summary_, full.summary_ );
    QCOMPARE( r.summary_against_, full.summary_against_ );
    QCOMPARE( r.continues_, true );
    QCOMPARE( r.restored_from_, full.restored_from_ );
    QCOMPARE( r.origin_file_, full.origin_file_ );
    QCOMPARE( r.origin_revision_, full.origin_revision_ );
    QCOMPARE( r.source_, full.source_ );
    QVERIFY( r.unknown_.isEmpty() );

    // the optional keys are not written when they are empty
    const std::optional< FormationRevision > f = store.find( first.id_ );
    QVERIFY( f );
    QCOMPARE( f->continues_, false );
    QVERIFY( ! f->memo_updated_at_.isValid() );
    const QByteArray first_json = readFile( store.metaPath( first.id_ ) );
    QVERIFY( ! first_json.contains( "memo_updated_at" ) );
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
    rev.id_ = QStringLiteral( "20261130T033456Z-3f9a2c7e" );
    rev.memo_ = QStringLiteral( "意図" );
    rev.summary_ = QStringLiteral( "First revision: 5 data" );
    QVERIFY( store.add( &rev, "conf" ) );

    const QByteArray expected =
        "{\n"
        "    \"author\": \"tester\",\n"
        "    \"conf_version\": \"20261130-123456\",\n"
        "    \"contents_hash\": \"c1:0123\",\n"
        "    \"continues\": false,\n"
        "    \"created_at\": \"2026-11-30T03:34:56.789Z\",\n"
        "    \"file\": \"normal-formation.conf\",\n"
        "    \"id\": \"20261130T033456Z-3f9a2c7e\",\n"
        "    \"kind\": \"save\",\n"
        "    \"memo\": \"\xe6\x84\x8f\xe5\x9b\xb3\",\n"
        "    \"method\": \"DelaunayTriangulation\",\n"
        "    \"parent\": \"\",\n"
        "    \"schema_version\": 1,\n"
        "    \"summary\": {\n"
        "        \"against\": \"\",\n"
        "        \"text\": \"First revision: 5 data\"\n"
        "    }\n"
        "}\n";
    QCOMPARE( readFile( store.metaPath( rev.id_ ) ), expected );

    FormationRevisionNote note;
    note.revision_ = rev.id_;
    note.id_ = QStringLiteral( "20261201T000000Z-0000000c" );
    note.author_ = QStringLiteral( "tester" );
    note.created_at_ = utc( "2026-12-01T00:00:00.000Z" );
    note.text_ = QStringLiteral( "Won 3-0" );
    QVERIFY( store.addNote( &note ) );

    const QByteArray expected_note =
        "{\n"
        "    \"author\": \"tester\",\n"
        "    \"created_at\": \"2026-12-01T00:00:00.000Z\",\n"
        "    \"id\": \"20261201T000000Z-0000000c\",\n"
        "    \"revision\": \"20261130T033456Z-3f9a2c7e\",\n"
        "    \"schema_version\": 1,\n"
        "    \"text\": \"Won 3-0\"\n"
        "}\n";
    QCOMPARE( readFile( store.notePath( rev.id_, note.id_ ) ), expected_note );
}

/*-------------------------------------------------------------------*/
void
TestFormationRevisionStore::memoKeepsUnknownKeys()
{
    FormationRevisionStore store( newRoot() );

    FormationRevision rev = saveRevision( "2026-11-30T03:00:00.000Z" );
    rev.memo_ = QStringLiteral( "before" );
    QVERIFY( store.add( &rev, "conf" ) );

    // a newer program wrote a newer schema version with a new key
    QJsonObject obj = QJsonDocument::fromJson( readFile( store.metaPath( rev.id_ ) ) ).object();
    obj.insert( QStringLiteral( "schema_version" ), 2 );
    obj.insert( QStringLiteral( "future_key" ), QJsonObject{ { QStringLiteral( "a" ), 1 } } );
    QVERIFY( writeFile( store.metaPath( rev.id_ ), QJsonDocument( obj ).toJson() ) );

    const std::optional< FormationRevision > read = store.find( rev.id_ );
    QVERIFY( read );
    QCOMPARE( read->memo_, QStringLiteral( "before" ) );
    QVERIFY( read->unknown_.contains( QStringLiteral( "future_key" ) ) );

    QString error;
    QVERIFY2( store.updateMemo( rev.id_, QStringLiteral( "after" ), utc( "2026-11-30T05:00:00.000Z" ), &error ),
              qPrintable( error ) );

    const QJsonObject updated = QJsonDocument::fromJson( readFile( store.metaPath( rev.id_ ) ) ).object();
    QCOMPARE( updated.value( QStringLiteral( "memo" ) ).toString(), QStringLiteral( "after" ) );
    QCOMPARE( updated.value( QStringLiteral( "memo_updated_at" ) ).toString(),
              QStringLiteral( "2026-11-30T05:00:00.000Z" ) );
    QCOMPARE( updated.value( QStringLiteral( "schema_version" ) ).toInt(), 2 );
    QCOMPARE( updated.value( QStringLiteral( "future_key" ) ).toObject().value( QStringLiteral( "a" ) ).toInt(), 1 );
    QCOMPARE( updated.value( QStringLiteral( "id" ) ).toString(), rev.id_ );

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
    later.revision_ = rev.id_;
    later.author_ = QStringLiteral( "tester" );
    later.created_at_ = utc( "2026-12-01T10:00:00.000Z" );
    later.text_ = QStringLiteral( "効果: 3-0 で勝った" );
    QString error;
    QVERIFY2( store.addNote( &later, &error ), qPrintable( error ) );
    QVERIFY( FormationRevisionStore::is_valid_id( later.id_ ) );

    FormationRevisionNote earlier = later;
    earlier.id_.clear();
    earlier.created_at_ = utc( "2026-12-01T09:00:00.000Z" );
    earlier.text_ = QStringLiteral( "first note" );
    QVERIFY( store.addNote( &earlier ) );

    // one file for each note (S4)
    QVERIFY( QFileInfo::exists( store.notePath( rev.id_, later.id_ ) ) );
    QVERIFY( QFileInfo::exists( store.notePath( rev.id_, earlier.id_ ) ) );
    QVERIFY( readFile( store.metaPath( rev.id_ ) ).indexOf( "first note" ) < 0 );

    std::vector< FormationRevisionNote > notes = store.notes( rev.id_ );
    QCOMPARE( notes.size(), std::size_t( 2 ) );
    QCOMPARE( notes[0].id_, earlier.id_ );
    QCOMPARE( notes[1].id_, later.id_ );
    QCOMPARE( notes[1].text_, QStringLiteral( "効果: 3-0 で勝った" ) );
    QCOMPARE( notes[1].author_, QStringLiteral( "tester" ) );
    QVERIFY( ! notes[1].updated_at_.isValid() );

    QVERIFY( store.updateNote( rev.id_, later.id_, QStringLiteral( "changed" ), utc( "2026-12-02T00:00:00.000Z" ) ) );
    notes = store.notes( rev.id_ );
    QCOMPARE( notes[1].text_, QStringLiteral( "changed" ) );
    QCOMPARE( notes[1].updated_at_, utc( "2026-12-02T00:00:00.000Z" ) );
    QCOMPARE( notes[1].created_at_, later.created_at_ );

    QVERIFY( store.removeNote( rev.id_, earlier.id_ ) );
    QVERIFY( ! QFileInfo::exists( store.notePath( rev.id_, earlier.id_ ) ) );
    notes = store.notes( rev.id_ );
    QCOMPARE( notes.size(), std::size_t( 1 ) );
    QCOMPARE( notes[0].id_, later.id_ );

    QVERIFY( ! store.removeNote( rev.id_, earlier.id_ ) );
    QVERIFY( ! store.updateNote( rev.id_, earlier.id_, QStringLiteral( "x" ) ) );

    // a note needs its revision
    FormationRevisionNote orphan;
    orphan.revision_ = QStringLiteral( "20261130T000000Z-00000000" );
    orphan.text_ = QStringLiteral( "x" );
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
    b.parent_ = a.id_;
    QVERIFY( store.add( &b, "b" ) );

    FormationRevisionNote note;
    note.revision_ = a.id_;
    note.text_ = QStringLiteral( "note" );
    QVERIFY( store.addNote( &note ) );

    FormationRevisionNote note_b;
    note_b.revision_ = b.id_;
    note_b.text_ = QStringLiteral( "note of b" );
    QVERIFY( store.addNote( &note_b ) );

    QString error;
    QVERIFY2( store.remove( a.id_, &error ), qPrintable( error ) );
    QVERIFY( ! QFileInfo::exists( store.metaPath( a.id_ ) ) );
    QVERIFY( ! QFileInfo::exists( store.confPath( a.id_ ) ) );
    QVERIFY( ! QFileInfo::exists( store.notePath( a.id_, note.id_ ) ) );

    // the other revision is not changed
    QCOMPARE( readFile( store.confPath( b.id_ ) ), QByteArray( "b" ) );
    QVERIFY( QFileInfo::exists( store.notePath( b.id_, note_b.id_ ) ) );
    std::vector< FormationRevisionStore::Problem > problems;
    const std::vector< FormationRevision > revisions = store.list( &problems );
    QVERIFY( problems.empty() );
    QCOMPARE( idsOf( revisions ), QStringList() << b.id_ );
    QCOMPARE( revisions[0].parent_, a.id_ ); // not rewritten (S17)

    QVERIFY( ! store.remove( a.id_ ) );
}

/*-------------------------------------------------------------------*/
void
TestFormationRevisionStore::sameTimeParentFirst()
{
    // the external revision and the save after it can be recorded in the
    // same millisecond: the parent comes first, whatever the IDs are
    FormationRevisionStore store( newRoot() );

    FormationRevision parent = saveRevision( "2026-11-30T01:00:00.000Z" );
    parent.id_ = QStringLiteral( "20261130T010000Z-ffffffff" );
    QVERIFY( store.add( &parent, "parent" ) );

    FormationRevision child = saveRevision( "2026-11-30T01:00:00.000Z" );
    child.id_ = QStringLiteral( "20261130T010000Z-00000001" );
    child.parent_ = parent.id_;
    QVERIFY( store.add( &child, "child" ) );

    FormationRevision grandchild = saveRevision( "2026-11-30T01:00:00.000Z" );
    grandchild.id_ = QStringLiteral( "20261130T010000Z-00000000" );
    grandchild.parent_ = child.id_;
    QVERIFY( store.add( &grandchild, "grandchild" ) );

    // the time first
    FormationRevision earlier = saveRevision( "2026-11-30T00:59:59.999Z" );
    earlier.id_ = QStringLiteral( "20261130T005959Z-fffffffe" );
    earlier.parent_ = grandchild.id_;
    QVERIFY( store.add( &earlier, "earlier" ) );

    QCOMPARE( idsOf( store.list() ),
              QStringList() << earlier.id_ << parent.id_ << child.id_ << grandchild.id_ );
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
    QVERIFY( writeFile( store.metaPath( broken ), "{ \"schema_version\" : 1, " ) );

    // the ID differs from the file name (e.g. copied by hand)
    const QString copied = QStringLiteral( "20261130T030000Z-00000003" );
    QVERIFY( writeFile( store.confPath( copied ), "conf" ) );
    QVERIFY( QFile::copy( store.metaPath( good.id_ ), store.metaPath( copied ) ) );

    // no metadata
    const QString no_meta = QStringLiteral( "20261130T040000Z-00000004" );
    QVERIFY( writeFile( store.confPath( no_meta ), "conf" ) );

    // no formation file
    FormationRevision no_conf = saveRevision( "2026-11-30T05:00:00.000Z" );
    QVERIFY( store.add( &no_conf, "conf" ) );
    QVERIFY( QFile::remove( store.confPath( no_conf.id_ ) ) );

    // a note without its revision
    const QString orphan_note = no_meta + QStringLiteral( ".note-20261130T060000Z-00000006.json" );
    QVERIFY( writeFile( QDir( root ).filePath( orphan_note ), "{}" ) );

    // unknown files are ignored
    QVERIFY( writeFile( QDir( root ).filePath( QStringLiteral( "README.txt" ) ), "readme" ) );
    QVERIFY( writeFile( QDir( root ).filePath( QStringLiteral( "other.json" ) ), "{" ) );
    QVERIFY( writeFile( QDir( root ).filePath( good.id_ + QStringLiteral( ".conf~" ) ), "backup" ) );

    std::vector< FormationRevisionStore::Problem > problems;
    const std::vector< FormationRevision > revisions = store.list( &problems );
    QCOMPARE( idsOf( revisions ), QStringList() << good.id_ );

    QStringList files;
    for ( const FormationRevisionStore::Problem & p : problems )
    {
        QVERIFY( ! p.reason_.isEmpty() );
        files.push_back( p.file_ );
    }
    files.sort();
    QStringList expected;
    expected << broken + QStringLiteral( ".json" )
             << copied + QStringLiteral( ".json" )
             << no_meta + QStringLiteral( ".conf" )
             << no_conf.id_ + QStringLiteral( ".json" )
             << orphan_note;
    expected.sort();
    QCOMPARE( files, expected );

    QVERIFY( ! store.find( broken ) );
    QVERIFY( ! store.find( copied ) );
    QVERIFY( ! store.find( no_conf.id_ ) );
}

/*-------------------------------------------------------------------*/
void
TestFormationRevisionStore::explicitDuplicateId()
{
    FormationRevisionStore store( newRoot() );

    FormationRevision rev = saveRevision( "2026-11-30T01:00:00.000Z" );
    rev.id_ = QStringLiteral( "20261130T010000Z-00000001" );
    rev.memo_ = QStringLiteral( "first" );
    QVERIFY( store.add( &rev, "first" ) );
    const QByteArray meta = readFile( store.metaPath( rev.id_ ) );

    FormationRevision again = rev;
    again.memo_ = QStringLiteral( "second" );
    QString error;
    QVERIFY( ! store.add( &again, "second", &error ) );
    QVERIFY( ! error.isEmpty() );
    QCOMPARE( readFile( store.confPath( rev.id_ ) ), QByteArray( "first" ) );
    QCOMPARE( readFile( store.metaPath( rev.id_ ) ), meta );

    FormationRevision illegal = rev;
    illegal.id_ = QStringLiteral( "../x" );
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
    note.revision_ = b1.id_;
    note.text_ = QStringLiteral( "note of b1" );
    QVERIFY( b.addNote( &note ) );

    for ( const QString & name : filesIn( root_b ) )
    {
        QVERIFY( ! QFileInfo::exists( QDir( root_a ).filePath( name ) ) );
        QVERIFY( QFile::copy( QDir( root_b ).filePath( name ), QDir( root_a ).filePath( name ) ) );
    }

    std::vector< FormationRevisionStore::Problem > problems;
    const std::vector< FormationRevision > revisions = a.list( &problems );
    QVERIFY( problems.empty() );
    QCOMPARE( revisions.size(), std::size_t( 4 ) );

    const std::set< QString > ids = { a1.id_, a2.id_, b1.id_, b2.id_ };
    QCOMPARE( ids.size(), std::size_t( 4 ) );
    for ( const FormationRevision & rev : revisions )
    {
        QVERIFY( ids.count( rev.id_ ) == 1 );
    }
    QCOMPARE( revisions[3].id_, a2.id_ );
    QCOMPARE( revisions[2].id_, b2.id_ );
    QCOMPARE( a.notes( b1.id_ ).size(), std::size_t( 1 ) );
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
    QVERIFY2( store.exportConf( rev.id_, target, &error ), qPrintable( error ) );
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
    QVERIFY( store.updateMemo( rev.id_, QStringLiteral( "memo" ) ) );

    FormationRevisionNote note;
    note.revision_ = rev.id_;
    note.text_ = QStringLiteral( "note" );
    QVERIFY( store.addNote( &note ) );
    QVERIFY( store.updateNote( rev.id_, note.id_, QStringLiteral( "changed" ) ) );

    QCOMPARE( filesIn( root ),
              QStringList() << rev.id_ + QStringLiteral( ".conf" )
              << rev.id_ + QStringLiteral( ".json" )
              << rev.id_ + QStringLiteral( ".note-" ) + note.id_ + QStringLiteral( ".json" ) );
}

/*-------------------------------------------------------------------*/
void
TestFormationRevisionStore::changes()
{
    // a revision of the list: the ID, the parent, and "continues"
    const auto revision = []( const char * id,
                              const char * parent,
                              const bool continues )
      {
          FormationRevision rev;
          rev.id_ = QString::fromLatin1( id );
          rev.parent_ = QString::fromLatin1( parent );
          rev.continues_ = continues;
          return rev;
      };

    // the indices of the revisions of the changes
    const auto indicesOf = []( const std::vector< FormationRevisionStore::Change > & changes )
      {
          std::vector< std::vector< std::size_t > > result;
          for ( const FormationRevisionStore::Change & change : changes )
          {
              result.push_back( change.revisions_ );
          }
          return result;
      };

    QVERIFY( FormationRevisionStore::make_changes( std::vector< FormationRevision >() ).empty() );

    // (S25) a change continued by the next save, a new change with two
    // revisions that continue the same parent, a change that starts at a
    // revision whose parent was removed, and a revision without a parent
    // (e.g. the first revision after Save As, which has only the origin)
    const std::vector< FormationRevision > revisions = {
        revision( "r0", "", false ),
        revision( "r1", "r0", true ),
        revision( "r2", "r1", false ),
        revision( "r3", "r2", true ),
        revision( "r4", "r2", true ),
        revision( "r5", "removed", true ),
        revision( "r6", "r5", true ),
        revision( "r7", "", false ),
    };
    const std::vector< FormationRevisionStore::Change > changes = FormationRevisionStore::make_changes( revisions );
    QCOMPARE( indicesOf( changes ),
              ( std::vector< std::vector< std::size_t > >{ { 0, 1 }, { 2, 3, 4 }, { 5, 6 }, { 7 } } ) );
    QCOMPARE( changes[0].start_, std::size_t( 0 ) );
    QCOMPARE( changes[1].start_, std::size_t( 2 ) );
    QCOMPARE( changes[2].start_, std::size_t( 5 ) );
    QCOMPARE( changes[3].start_, std::size_t( 7 ) );

    // a child listed before its parent (the clocks of two computers differ):
    // the change starts at the parent
    const std::vector< FormationRevisionStore::Change > skewed
        = FormationRevisionStore::make_changes( { revision( "child", "parent", true ),
                                                  revision( "parent", "", false ) } );
    QCOMPARE( skewed.size(), std::size_t( 1 ) );
    QCOMPARE( skewed[0].start_, std::size_t( 1 ) );
    QCOMPARE( skewed[0].revisions_, ( std::vector< std::size_t >{ 0, 1 } ) );

    // broken parents in a loop do not stop it
    const std::vector< FormationRevisionStore::Change > loop
        = FormationRevisionStore::make_changes( { revision( "a", "b", true ),
                                                  revision( "b", "a", true ) } );
    QCOMPARE( loop.size(), std::size_t( 2 ) );
}

/*-------------------------------------------------------------------*/
void
TestFormationRevisionStore::regroup()
{
    const QString root = newRoot();
    FormationRevisionStore store( root );

    FormationRevision r1 = saveRevision( "2026-11-30T01:00:00.000Z" );
    QVERIFY( store.add( &r1, "r1" ) );
    FormationRevision r2 = saveRevision( "2026-11-30T02:00:00.000Z" );
    r2.parent_ = r1.id_;
    r2.unknown_.insert( QStringLiteral( "future_key" ), QStringLiteral( "kept" ) );
    QVERIFY( store.add( &r2, "r2" ) );
    FormationRevision r3 = saveRevision( "2026-11-30T03:00:00.000Z" );
    r3.parent_ = r2.id_;
    r3.continues_ = true;
    QVERIFY( store.add( &r3, "r3" ) );

    // the bytes of all the files
    const auto bytesOfFiles = [&]()
      {
          std::map< QString, QByteArray > bytes;
          for ( const QString & name : filesIn( root ) )
          {
              bytes[name] = readFile( QDir( root ).filePath( name ) );
          }
          return bytes;
      };
    // the sizes of the changes
    const auto sizesOfChanges = [&]()
      {
          std::vector< std::size_t > sizes;
          for ( const FormationRevisionStore::Change & change : FormationRevisionStore::make_changes( store.list() ) )
          {
              sizes.push_back( change.revisions_.size() );
          }
          return sizes;
      };

    const std::map< QString, QByteArray > original = bytesOfFiles();
    QCOMPARE( sizesOfChanges(), ( std::vector< std::size_t >{ 1, 2 } ) );

    // Merge with Previous: the change of r2 joins that of r1. Only the
    // metadata of r2 is rewritten (S29)
    QString error;
    QVERIFY2( store.updateContinues( r2.id_, true, &error ), qPrintable( error ) );
    QCOMPARE( sizesOfChanges(), ( std::vector< std::size_t >{ 3 } ) );
    std::map< QString, QByteArray > merged = bytesOfFiles();
    QVERIFY( merged[r2.id_ + QStringLiteral( ".json" )] != original.at( r2.id_ + QStringLiteral( ".json" ) ) );
    merged[r2.id_ + QStringLiteral( ".json" )] = original.at( r2.id_ + QStringLiteral( ".json" ) );
    QVERIFY( merged == original );
    QVERIFY( store.find( r2.id_ )->continues_ );
    QCOMPARE( store.find( r2.id_ )->unknown_.value( QStringLiteral( "future_key" ) ).toString(),
              QStringLiteral( "kept" ) );

    // Split Here at r3
    QVERIFY( store.updateContinues( r3.id_, false ) );
    QCOMPARE( sizesOfChanges(), ( std::vector< std::size_t >{ 2, 1 } ) );

    // the reverse operations restore the files
    QVERIFY( store.updateContinues( r3.id_, true ) );
    QVERIFY( store.updateContinues( r2.id_, false ) );
    QVERIFY( bytesOfFiles() == original );

    QVERIFY( ! store.updateContinues( QStringLiteral( "20261130T000000Z-00000000" ), true, &error ) );
    QVERIFY( ! error.isEmpty() );
}

/*-------------------------------------------------------------------*/
void
TestFormationRevisionStore::changeSummary()
{
    FormationRevisionStore store( newRoot() );

    const QByteArray original = readFile( QString::fromStdString( CONF ) );
    QByteArray changed = original;
    changed.replace( "\"OffensiveHalf\"", "\"SideHalf\"" );
    QByteArray changed_more = changed;
    changed_more.replace( "\"DefensiveHalf\"", "\"CenterHalf\"" );

    // r1 | r2 r3: the change of r2 and r3 starts at r2, after r1
    FormationRevision r1 = saveRevision( "2026-11-30T01:00:00.000Z" );
    QVERIFY( store.add( &r1, original ) );
    FormationRevision r2 = saveRevision( "2026-11-30T02:00:00.000Z" );
    r2.parent_ = r1.id_;
    QVERIFY( store.add( &r2, changed ) );
    FormationRevision r3 = saveRevision( "2026-11-30T03:00:00.000Z" );
    r3.parent_ = r2.id_;
    r3.continues_ = true;
    QVERIFY( store.add( &r3, changed_more ) );

    const std::optional< FormationContents > contents = store.readContents( r1.id_ );
    QVERIFY( contents );
    QCOMPARE( contents->method_, std::string( "DelaunayTriangulation" ) );
    QVERIFY( ! store.readContents( QString() ) );

    std::vector< FormationRevision > revisions = store.list();
    std::vector< FormationRevisionStore::Change > changes = FormationRevisionStore::make_changes( revisions );
    QCOMPARE( changes.size(), std::size_t( 2 ) );
    QCOMPARE( store.makeChangeSummary( revisions, changes[0] ), QStringLiteral( "First revision: 5 data" ) );
    // from r1 (the parent of r2) to r3 (S28)
    QCOMPARE( store.makeChangeSummary( revisions, changes[1] ),
              QStringLiteral( "Roles: #6 name DefensiveHalf -> CenterHalf;"
                              " #7 name OffensiveHalf -> SideHalf;"
                              " #8 name OffensiveHalf -> SideHalf" ) );

    // the last revision could not be read
    FormationRevision broken = saveRevision( "2026-11-30T04:00:00.000Z" );
    broken.parent_ = r3.id_;
    broken.continues_ = true;
    QVERIFY( store.add( &broken, "broken" ) );
    revisions = store.list();
    changes = FormationRevisionStore::make_changes( revisions );
    QCOMPARE( store.makeChangeSummary( revisions, changes[1] ), QStringLiteral( "Could not be read as a formation" ) );
    QVERIFY( store.remove( broken.id_ ) );

    // the parent of the change was removed (S17)
    QVERIFY( store.remove( r1.id_ ) );
    revisions = store.list();
    changes = FormationRevisionStore::make_changes( revisions );
    QCOMPARE( changes.size(), std::size_t( 1 ) );
    QCOMPARE( store.makeChangeSummary( revisions, changes[0] ),
              QStringLiteral( "The previous contents could not be read: 5 data" ) );
}

QTEST_GUILESS_MAIN( TestFormationRevisionStore )
#include "test_formation_revision_store.moc"
