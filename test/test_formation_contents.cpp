// -*-c++-*-

/*!
  \file test_formation_contents.cpp
  \brief tests of the contents of a formation, their canonical text and the
  summary of the changes (docs/plan/2026-11-30-00_formation-revision-history.md
  4.1, §6)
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
#include "formation_edit_data.h"
#include "options.h"

#include <rcsc/formation/formation_data.h>
#include <rcsc/formation/role_type.h>

#include <functional>
#include <memory>
#include <optional>
#include <string>
#include <vector>

#ifndef SOCCERWINDOW2_TEST_DATA_DIR
#error "SOCCERWINDOW2_TEST_DATA_DIR is not defined."
#endif

using rcsc::FormationData;
using rcsc::RoleType;
using rcsc::Vector2D;

namespace {

//! the test formation: 5 data, the pair of 3 is -1 after 2 (§6)
const std::string CONF = SOCCERWINDOW2_TEST_DATA_DIR "/formation_undo.conf";

/*!
  a copy of the contents whose training data are changed by the function.
  The data of the original are not changed.
*/
FormationContents
withData( const FormationContents & contents,
          const std::function< void( FormationData & ) > & change )
{
    FormationContents result = contents;
    std::shared_ptr< FormationData > data = std::make_shared< FormationData >( *contents.state_.data_ );
    change( *data );
    result.state_.data_ = data;
    return result;
}

//! a copy of the data at the index
FormationData::Data
dataAt( const FormationData & data,
        const std::size_t idx )
{
    return *data.data( idx );
}

//! replace the data at the index by the function
std::function< void( FormationData & ) >
replaceAt( const std::size_t idx,
           const std::function< void( FormationData::Data & ) > & change )
{
    return [idx, change]( FormationData & data )
             {
                 FormationData::Data d = dataAt( data, idx );
                 change( d );
                 const std::string err = data.replaceData( idx, d );
                 QVERIFY2( err.empty(), err.c_str() );
             };
}

//! write the bytes to a file
bool
writeFile( const QString & path,
           const QByteArray & bytes )
{
    QFile file( path );
    return file.open( QIODevice::WriteOnly )
        && file.write( bytes ) == bytes.size();
}

}

/*-------------------------------------------------------------------*/
class TestFormationContents
    : public QObject {

    Q_OBJECT

private:

    QTemporaryDir M_tmp_dir;

    //! the contents of the test formation
    FormationContents testContents()
      {
          std::optional< FormationContents > contents = read_formation_contents( CONF );
          if ( ! contents )
          {
              qFatal( "could not read the test formation" );
          }
          return *contents;
      }

private slots:

    void initTestCase()
      {
          QVERIFY( M_tmp_dir.isValid() );
      }

    void init()
      {
          Options & opt = Options::instance();
          opt.setFeditPairMode( false );
          opt.setFeditSnapMode( false );
          opt.setFeditPlayerAutoMove( false );
          opt.setFeditDataAutoSelect( false );
          opt.setFeditBallSyncMove( false );
      }

    void readContents();
    void textIgnoresVersion();
    void textWithoutSignOfZero();
    void textMatchesSameContents();
    void diffIdentical();
    void diffFirstRevision();
    void diffData();
    void diffRoles();
    void diffMethod();
    void diffText();
    void editDataContents();
};

/*-------------------------------------------------------------------*/
void
TestFormationContents::readContents()
{
    const std::optional< FormationContents > contents = read_formation_contents( CONF );
    QVERIFY( contents );
    QCOMPARE( contents->method_, std::string( "DelaunayTriangulation" ) );
    QVERIFY( contents->state_.data_ );
    QCOMPARE( contents->state_.data_->dataCont().size(), std::size_t( 5 ) );
    QCOMPARE( contents->state_.role_names_[0], std::string( "Goalie" ) );
    QCOMPARE( contents->state_.role_types_[6].type(), RoleType::MidFielder );
    QCOMPARE( contents->state_.role_types_[6].side(), RoleType::Left );
    // the pair -1 of 3 is read as 2 by librcsc (L4 of the undo plan)
    QCOMPARE( contents->state_.position_pairs_[1], 3 );
    QCOMPARE( contents->state_.position_pairs_[2], 2 );

    QVERIFY( ! read_formation_contents( M_tmp_dir.filePath( "no-such-file.conf" ).toStdString() ) );

    const QString broken = M_tmp_dir.filePath( "broken.conf" );
    QVERIFY( writeFile( broken, "{ \"version\" : \"x\", \"method\" : " ) );
    QVERIFY( ! read_formation_contents( broken.toStdString() ) );

    const QString text = M_tmp_dir.filePath( "text.conf" );
    QVERIFY( writeFile( text, "not a formation\n" ) );
    QVERIFY( ! read_formation_contents( text.toStdString() ) );
}

/*-------------------------------------------------------------------*/
void
TestFormationContents::textIgnoresVersion()
{
    // the same formation with another version and other serial numbers
    QFile file( QString::fromStdString( CONF ) );
    QVERIFY( file.open( QIODevice::ReadOnly ) );
    QByteArray bytes = file.readAll();
    QVERIFY( bytes.contains( "\"version\" : \"test\"" ) );
    QVERIFY( bytes.contains( "\"index\" : 4" ) );
    bytes.replace( "\"version\" : \"test\"", "\"version\" : \"20261130-123456\"" );
    bytes.replace( "\"index\" : 4", "\"index\" : 40" );

    const QString other = M_tmp_dir.filePath( "other-version.conf" );
    QVERIFY( writeFile( other, bytes ) );

    const std::optional< FormationContents > a = read_formation_contents( CONF );
    const std::optional< FormationContents > b = read_formation_contents( other.toStdString() );
    QVERIFY( a );
    QVERIFY( b );

    const std::string text = formation_contents_text( *a );
    QCOMPARE( formation_contents_text( *b ), text );
    QVERIFY( a->hasSameContents( *b ) );

    // the form of the text
    QVERIFY( text.find( "formation-contents 1\n"
                        "method DelaunayTriangulation\n"
                        "role 1 \"Goalie\" G C 0\n"
                        "role 2 \"CenterBack\" DF L 3\n"
                        "role 3 \"CenterBack\" DF R 2\n" ) == 0 );
    QVERIFY( text.find( "\ndata-size 5\n"
                        "data 0.00 0.00 -50.00 0.00 -20.00 -8.00 -20.00 8.00 " ) != std::string::npos );
    QVERIFY( text.find( "test" ) == std::string::npos );
}

/*-------------------------------------------------------------------*/
void
TestFormationContents::textWithoutSignOfZero()
{
    const FormationContents base = testContents();

    // the goalie of the first data at y = -0.004 is at 0.00 in a file
    const FormationContents negative = withData( base, replaceAt( 0, []( FormationData::Data & d )
                                                                    {
                                                                        d.players_[0].y = -0.004;
                                                                    } ) );
    const FormationContents zero = withData( base, replaceAt( 0, []( FormationData::Data & d )
                                                                {
                                                                    d.players_[0].y = 0.0;
                                                                } ) );

    QVERIFY( FormationData::round_xy( -0.004 ) == 0.0 ); // -0.0 == 0.0
    QVERIFY( negative.hasSameContents( zero ) );
    QCOMPARE( formation_contents_text( negative ), formation_contents_text( zero ) );
    QVERIFY( formation_contents_text( negative ).find( "-0.00" ) == std::string::npos );
}

/*-------------------------------------------------------------------*/
void
TestFormationContents::textMatchesSameContents()
{
    const FormationContents base = testContents();

    struct Case {
        const char * name;
        std::function< FormationContents() > a;
        std::function< FormationContents() > b;
        bool same;
    };

    const auto movePlayer2 = [&]( const double dx )
        {
            return withData( base, replaceAt( 1, [dx]( FormationData::Data & d )
                                                 {
                                                     d.players_[1].x += dx;
                                                 } ) );
        };
    const auto setPlayer7X = [&]( const double x )
        {
            return withData( base, replaceAt( 0, [x]( FormationData::Data & d )
                                                 {
                                                     d.players_[6].x = x;
                                                 } ) );
        };
    const auto baseOf = [&]() { return base; };

    const std::vector< Case > cases = {
        { "less than the precision", baseOf, [&]() { return movePlayer2( 0.004 ); }, true },
        { "rounded to the next", baseOf, [&]() { return movePlayer2( 0.006 ); }, false },
        { "the precision", baseOf, [&]() { return movePlayer2( 0.01 ); }, false },
        // a position snapped to the grid differs in the last bits (S22 of the undo plan)
        { "grid", [&]() { return setPlayer7X( 3 * 0.1 ); }, [&]() { return setPlayer7X( 0.3 ); }, true },
        { "ball",
          baseOf,
          [&]() { return withData( base, replaceAt( 1, []( FormationData::Data & d ) { d.ball_.x += 0.01; } ) ); },
          false },
        { "order",
          baseOf,
          [&]() { return withData( base, []( FormationData & d ) { QVERIFY( d.changeDataIndex( 4, 0 ).empty() ); } ); },
          false },
        { "role name",
          baseOf,
          [&]() { FormationContents c = base; c.state_.role_names_[6] = "SideHalf"; return c; },
          false },
        { "role type",
          baseOf,
          [&]() { FormationContents c = base; c.state_.role_types_[5].setType( RoleType::Forward ); return c; },
          false },
        { "role side",
          baseOf,
          [&]() { FormationContents c = base; c.state_.role_types_[0].setSide( RoleType::Left ); return c; },
          false },
        { "pair",
          baseOf,
          [&]() { FormationContents c = base; c.state_.position_pairs_ = { 0, 4, 5, 2, 3, 0, 8, 7, 10, 9, 0 }; return c; },
          false },
        { "method",
          baseOf,
          [&]() { FormationContents c = base; c.method_ = "Static"; return c; },
          false },
    };

    for ( const Case & c : cases )
    {
        const FormationContents a = c.a();
        const FormationContents b = c.b();
        const bool same_text = ( formation_contents_text( a ) == formation_contents_text( b ) );
        QVERIFY2( a.hasSameContents( b ) == c.same, c.name );
        QVERIFY2( same_text == c.same, c.name );
    }
}

/*-------------------------------------------------------------------*/
void
TestFormationContents::diffIdentical()
{
    const FormationContents base = testContents();
    const FormationContents copy = withData( base, []( FormationData & ) {} );

    const FormationContentsDiff diff = diff_formation_contents( &base, copy );
    QVERIFY( diff.has_before_ );
    QVERIFY( diff.empty() );
    QCOMPARE( diff.data_before_, 5 );
    QCOMPARE( diff.data_after_, 5 );
    QCOMPARE( formation_diff_text( diff ), std::string( "No changes" ) );
}

/*-------------------------------------------------------------------*/
void
TestFormationContents::diffFirstRevision()
{
    const FormationContents base = testContents();

    const FormationContentsDiff diff = diff_formation_contents( nullptr, base );
    QVERIFY( ! diff.has_before_ );
    QVERIFY( ! diff.empty() );
    QCOMPARE( diff.data_after_, 5 );
    QCOMPARE( formation_diff_text( diff ), std::string( "First revision: 5 data" ) );
}

/*-------------------------------------------------------------------*/
void
TestFormationContents::diffData()
{
    const FormationContents base = testContents();

    // added
    {
        const FormationContents after = withData( base, []( FormationData & d )
                                                    {
                                                        FormationData::Data n = dataAt( d, 0 );
                                                        n.ball_.assign( 10.0, 10.0 );
                                                        QVERIFY( d.addData( n ).empty() );
                                                    } );
        const FormationContentsDiff diff = diff_formation_contents( &base, after );
        QCOMPARE( diff.added_, 1 );
        QCOMPARE( diff.removed_, 0 );
        QCOMPARE( diff.changed_, 0 );
        QCOMPARE( diff.moved_, 0 );
        QCOMPARE( diff.ball_moved_, 0 );
        QCOMPARE( formation_diff_text( diff ), std::string( "Data 5 -> 6: +1" ) );
    }

    // removed
    {
        const FormationContents after = withData( base, []( FormationData & d )
                                                    {
                                                        QVERIFY( d.removeData( 2 ).empty() );
                                                    } );
        const FormationContentsDiff diff = diff_formation_contents( &base, after );
        QCOMPARE( diff.removed_, 1 );
        QCOMPARE( diff.added_, 0 );
        QCOMPARE( diff.moved_, 0 );
        QCOMPARE( formation_diff_text( diff ), std::string( "Data 5 -> 4: -1" ) );
    }

    // a player changed
    {
        const FormationContents after = withData( base, replaceAt( 3, []( FormationData::Data & d )
                                                                     {
                                                                         d.players_[6].y += 1.0;
                                                                     } ) );
        const FormationContentsDiff diff = diff_formation_contents( &base, after );
        QCOMPARE( diff.changed_, 1 );
        QCOMPARE( diff.added_, 0 );
        QCOMPARE( diff.removed_, 0 );
        QCOMPARE( formation_diff_text( diff ), std::string( "Data 5: 1 changed" ) );
    }

    // reordered: the last data moved to the first
    {
        const FormationContents after = withData( base, []( FormationData & d )
                                                    {
                                                        QVERIFY( d.changeDataIndex( 4, 0 ).empty() );
                                                    } );
        const FormationContentsDiff diff = diff_formation_contents( &base, after );
        QCOMPARE( diff.moved_, 1 );
        QCOMPARE( diff.changed_, 0 );
        QCOMPARE( formation_diff_text( diff ), std::string( "Data 5: 1 moved" ) );
    }

    // reversed: 4 of 5 data moved
    {
        const FormationContents after = withData( base, []( FormationData & d )
                                                    {
                                                        for ( std::size_t i = 0; i < 4; ++i )
                                                        {
                                                            QVERIFY( d.changeDataIndex( 4, i ).empty() );
                                                        }
                                                    } );
        const FormationContentsDiff diff = diff_formation_contents( &base, after );
        QCOMPARE( diff.moved_, 4 );
    }

    // only the ball moved
    {
        const FormationContents after = withData( base, replaceAt( 3, []( FormationData::Data & d )
                                                                     {
                                                                         d.ball_.x += 2.0;
                                                                     } ) );
        const FormationContentsDiff diff = diff_formation_contents( &base, after );
        QCOMPARE( diff.ball_moved_, 1 );
        QCOMPARE( diff.added_, 0 );
        QCOMPARE( diff.removed_, 0 );
        QCOMPARE( diff.changed_, 0 );
        QCOMPARE( formation_diff_text( diff ), std::string( "Data 5: 1 ball moved" ) );
    }

    // the ball and a player moved: removed and added
    {
        const FormationContents after = withData( base, replaceAt( 3, []( FormationData::Data & d )
                                                                     {
                                                                         d.ball_.x += 2.0;
                                                                         d.players_[10].x += 1.0;
                                                                     } ) );
        const FormationContentsDiff diff = diff_formation_contents( &base, after );
        QCOMPARE( diff.ball_moved_, 0 );
        QCOMPARE( diff.added_, 1 );
        QCOMPARE( diff.removed_, 1 );
        QCOMPARE( formation_diff_text( diff ), std::string( "Data 5: +1, -1" ) );
    }

    // all together
    {
        const FormationContents after = withData( base, []( FormationData & d )
                                                    {
                                                        FormationData::Data n = dataAt( d, 0 );
                                                        n.ball_.assign( 10.0, 10.0 );
                                                        QVERIFY( d.addData( n ).empty() ); // +1
                                                        QVERIFY( d.removeData( 2 ).empty() ); // -1
                                                        FormationData::Data c = dataAt( d, 1 );
                                                        c.players_[3].x -= 2.0;
                                                        QVERIFY( d.replaceData( 1, c ).empty() ); // 1 changed
                                                        QVERIFY( d.changeDataIndex( 3, 0 ).empty() ); // 1 moved
                                                    } );
        const FormationContentsDiff diff = diff_formation_contents( &base, after );
        QCOMPARE( diff.data_before_, 5 );
        QCOMPARE( diff.data_after_, 5 );
        QCOMPARE( diff.added_, 1 );
        QCOMPARE( diff.removed_, 1 );
        QCOMPARE( diff.changed_, 1 );
        QCOMPARE( diff.moved_, 1 );
        QCOMPARE( formation_diff_text( diff ), std::string( "Data 5: +1, -1, 1 changed, 1 moved" ) );
    }
}

/*-------------------------------------------------------------------*/
void
TestFormationContents::diffRoles()
{
    const FormationContents base = testContents();

    {
        FormationContents after = base;
        after.state_.role_names_[6] = "SideHalf";
        const FormationContentsDiff diff = diff_formation_contents( &base, after );
        QCOMPARE( diff.roles_.size(), std::size_t( 1 ) );
        QCOMPARE( diff.roles_[0].number_, 7 );
        QCOMPARE( diff.roles_[0].name_before_, std::string( "OffensiveHalf" ) );
        QCOMPARE( diff.roles_[0].name_after_, std::string( "SideHalf" ) );
        QCOMPARE( formation_diff_text( diff ), std::string( "Roles: #7 name OffensiveHalf -> SideHalf" ) );
    }

    {
        FormationContents after = base;
        after.state_.role_types_[5] = RoleType( RoleType::Forward, RoleType::Left );
        const FormationContentsDiff diff = diff_formation_contents( &base, after );
        QCOMPARE( diff.roles_.size(), std::size_t( 1 ) );
        QCOMPARE( formation_diff_text( diff ), std::string( "Roles: #6 type MF -> FW, side C -> L" ) );
    }

    // the pairs exchanged: 2-3, 4-5 to 2-4, 3-5
    {
        FormationContents after = base;
        after.state_.position_pairs_ = { 0, 4, 5, 2, 3, 0, 8, 7, 10, 9, 0 };
        const FormationContentsDiff diff = diff_formation_contents( &base, after );
        QCOMPARE( diff.roles_.size(), std::size_t( 4 ) );
        QCOMPARE( formation_diff_text( diff ),
                  std::string( "Roles: #2 pair 3 -> 4; #3 pair 2 -> 5; #4 pair 5 -> 2; #5 pair 4 -> 3" ) );
    }
}

/*-------------------------------------------------------------------*/
void
TestFormationContents::diffMethod()
{
    const FormationContents base = testContents();
    FormationContents after = base;
    after.method_ = "Static";

    const FormationContentsDiff diff = diff_formation_contents( &base, after );
    QVERIFY( diff.methodChanged() );
    QVERIFY( ! diff.empty() );
    QCOMPARE( formation_diff_text( diff ), std::string( "Method DelaunayTriangulation -> Static" ) );
}

/*-------------------------------------------------------------------*/
void
TestFormationContents::diffText()
{
    const FormationContents base = testContents();
    FormationContents after = withData( base, []( FormationData & d )
                                          {
                                              FormationData::Data n = dataAt( d, 0 );
                                              n.ball_.assign( 10.0, 10.0 );
                                              QVERIFY( d.addData( n ).empty() );
                                          } );
    after.state_.role_names_[6] = "SideHalf";
    after.state_.position_pairs_[3] = 0;
    after.state_.position_pairs_[4] = 0;

    QCOMPARE( formation_diff_text( diff_formation_contents( &base, after ) ),
              std::string( "Data 5 -> 6: +1. Roles: #4 pair 5 -> 0; #5 pair 4 -> 0; #7 name OffensiveHalf -> SideHalf" ) );
}

/*-------------------------------------------------------------------*/
void
TestFormationContents::editDataContents()
{
    {
        FormationEditData edit;
        QVERIFY( ! edit.contents() );
        QVERIFY( ! edit.savedContents() );

        // a new formation has no contents saved
        QVERIFY( edit.newFormation( "DelaunayTriangulation" ) );
        QVERIFY( edit.contents() );
        QCOMPARE( edit.contents()->method_, std::string( "DelaunayTriangulation" ) );
        QVERIFY( ! edit.savedContents() );
    }

    const FormationContents file = testContents();

    FormationEditData edit;
    QVERIFY( edit.openConf( CONF ) );
    QVERIFY( edit.contents() );
    QVERIFY( edit.savedContents() );
    QVERIFY( edit.contents()->hasSameContents( file ) );
    QVERIFY( edit.savedContents()->hasSameContents( file ) );
    QCOMPARE( formation_contents_text( *edit.contents() ), formation_contents_text( file ) );

    // an edit changes the contents, not the contents opened
    edit.moveBallTo( 10.0, 10.0 );
    QVERIFY( edit.addData().empty() );
    QVERIFY( ! edit.contents()->hasSameContents( file ) );
    QVERIFY( edit.savedContents()->hasSameContents( file ) );

    const std::optional< FormationContents > saved = edit.savedContents();
    const FormationContentsDiff diff = diff_formation_contents( &*saved, *edit.contents() );
    QCOMPARE( formation_diff_text( diff ), std::string( "Data 5 -> 6: +1" ) );
}

QTEST_GUILESS_MAIN( TestFormationContents )
#include "test_formation_contents.moc"
