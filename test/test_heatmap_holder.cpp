// -*-c++-*-

/*!
  \file test_heatmap_holder.cpp
  \brief unit test of reading and finding the heatmaps
  (docs/plan/2026-12-25-00_heatmap.md 4.2, docs/heatmap.md)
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

#include <QtCore>
#include <QtTest>

#include "heatmap_holder.h"

#include <rcsc/common/heatmap.h>
#include <rcsc/game_time.h>
#ifdef HAVE_LIBZ
#include <rcsc/gz/gzfstream.h>
#endif

#include <cmath>
#include <iostream>
#include <optional>
#include <sstream>
#include <string>

#ifndef SOCCERWINDOW2_TEST_DATA_DIR
#error "SOCCERWINDOW2_TEST_DATA_DIR is not defined."
#endif

namespace {

using Names = std::vector< std::string >;

//! write a file in the directory
std::string
write_file( const QTemporaryDir & dir,
            const QByteArray & text )
{
    QFile file( dir.path() + "/heatmaps.txt" );
    if ( ! file.open( QIODevice::WriteOnly )
         || file.write( text ) != text.size() )
    {
        return std::string();
    }
    return QFile::encodeName( file.fileName() ).toStdString();
}

//! the values row by row, "-" for a cell without a value
QString
values_of( const std::shared_ptr< const HeatmapHolder::Entry > & entry )
{
    if ( ! entry )
    {
        return QStringLiteral( "no entry" );
    }
    const std::optional< rcsc::Heatmap > heatmap = rcsc::Heatmap::parse( entry->text_ );
    if ( ! heatmap )
    {
        return QStringLiteral( "broken" );
    }
    QStringList result;
    for ( int row = 0; row < heatmap->rows(); ++row )
    {
        for ( int col = 0; col < heatmap->cols(); ++col )
        {
            const double v = heatmap->value( col, row );
            // rounded: the step of the values of 8 bits is up to 6/254 in the data
            result += ( std::isnan( v ) ? QStringLiteral( "-" ) : QString::number( std::round( v * 10.0 ) / 10.0 ) );
        }
    }
    return result.join( ' ' );
}

//! the values of the heatmap of the file at the time
QString
values_of( const HeatmapHolder & holder,
           const std::string & name,
           const int cycle,
           const int stopped = 0 )
{
    return values_of( holder.find( { AgentID(), name }, rcsc::GameTime( cycle, stopped ) ) );
}

//! the range as a text
QString
range_of( const HeatmapHolder & holder,
          const std::string & name,
          const AgentID & agent = AgentID() )
{
    const std::optional< rcsc::Heatmap::Range > range = holder.range( { agent, name } );
    return ( range
             ? QString( "%1 to %2" ).arg( range->min_ ).arg( range->max_ )
             : QStringLiteral( "none" ) );
}

}

/*!
  \brief unit test of HeatmapHolder
*/
class TestHeatmapHolder
    : public QObject {

    Q_OBJECT

private:

    QTemporaryDir M_dir;

private slots:

    void initTestCase();

    void pythonFile();
    void otherLines();
    void times();
    void sameTime();
    void brokenLines();
    void toldLines();
    void unusableFile_data();
    void unusableFile();
    void openAgain();
    void gzipFile();
    void agents();
    void last();
    void indexNumbers();
};

/*-------------------------------------------------------------------*/
void
TestHeatmapHolder::initTestCase()
{
    QVERIFY( M_dir.isValid() );
}

/*-------------------------------------------------------------------*/
//! the file written by the standard library of Python (test/data/heatmap_python.py)
void
TestHeatmapHolder::pythonFile()
{
    HeatmapHolder holder;
    std::string error;
    QVERIFY2( holder.openFile( SOCCERWINDOW2_TEST_DATA_DIR "/heatmap_python.txt", &error ), error.c_str() );

    QCOMPARE( holder.names( AgentID() ), Names( { "whole", "frame", "numbers", "empty" } ) );

    // the whole game: at any time
    QCOMPARE( values_of( holder, "whole", 0 ), QString( "0 1 2 - 3 4 5 6" ) );
    QCOMPARE( values_of( holder, "whole", 6000, 3 ), QString( "0 1 2 - 3 4 5 6" ) );
    QCOMPARE( range_of( holder, "whole" ), QString( "0 to 6" ) );

    // only the times written, and the range of all of them
    QCOMPARE( values_of( holder, "frame", 1 ), QString( "-1 1" ) );
    QCOMPARE( values_of( holder, "frame", 2 ), QString( "0.5 - 3" ) );
    QCOMPARE( values_of( holder, "frame", 2, 1 ), QString( "no entry" ) );
    QCOMPARE( values_of( holder, "frame", 4 ), QString( "no entry" ) );
    QCOMPARE( range_of( holder, "frame" ), QString( "-1 to 3" ) );

    QCOMPARE( values_of( holder, "numbers", 1 ), QString( "2 - -0.5" ) );
    QCOMPARE( values_of( holder, "empty", 1 ), QString( "- -" ) );
    QCOMPARE( range_of( holder, "empty" ), QString( "none" ) );

    QCOMPARE( values_of( holder, "unknown", 1 ), QString( "no entry" ) );
    QCOMPARE( range_of( holder, "unknown" ), QString( "none" ) );
}

/*-------------------------------------------------------------------*/
//! the lines that are not a heatmap: the debug logs of the agents can be opened
void
TestHeatmapHolder::otherLines()
{
    const std::string path = write_file( M_dir,
                                         "# comment\r\n"
                                         "\r\n"
                                         "   \n"
                                         "10,0 1 M message h\n"
                                         "10,0 262144 h a 2 1 0 0 1 1 0 1 v 0 1 \r\n"
                                         "10,0 262144 h a#index 2 1 0 0 1 1 1 2 v 1 2\n"
                                         "10,0 2 l 0 0 1 1\n"
                                         "broken\n"
                                         "11,0   1\t h  a  2 1 0 0 1 1 5 6 v 5 6" );
    HeatmapHolder holder;
    std::string error;
    QVERIFY2( holder.openFile( path, &error ), error.c_str() );
    QCOMPARE( error, std::string() );
    QCOMPARE( holder.names( AgentID() ), Names( { "a" } ) );
    QCOMPARE( values_of( holder, "a", 10 ), QString( "0 1" ) );
    QCOMPARE( values_of( holder, "a", 11 ), QString( "5 6" ) );
    QCOMPARE( range_of( holder, "a" ), QString( "0 to 6" ) );
    QCOMPARE( holder.find( { AgentID(), "a" }, rcsc::GameTime( 11, 0 ) )->line_, 9 );
}

/*-------------------------------------------------------------------*/
//! a time and "*" for the same name: "*" is for the other times
void
TestHeatmapHolder::times()
{
    const std::string path = write_file( M_dir,
                                         "* 0 h a 1 1 0 0 1 1 1 1 v 1\n"
                                         "0,5 0 h a 1 1 0 0 1 1 2 2 v 2\n"
                                         "0 0 h a 1 1 0 0 1 1 3 3 v 3\n"
                                         "-1 0 h a 1 1 0 0 1 1 4 4 v 4\n"
                                         "1.5 0 h a 1 1 0 0 1 1 5 5 v 5\n"
                                         "1, 0 h a 1 1 0 0 1 1 6 6 v 6\n"
                                         "x 0 h a 1 1 0 0 1 1 7 7 v 7\n" );
    HeatmapHolder holder;
    std::string error;
    QVERIFY2( holder.openFile( path, &error ), error.c_str() );
    QCOMPARE( values_of( holder, "a", 0, 5 ), QString( "2" ) );
    QCOMPARE( values_of( holder, "a", 0 ), QString( "3" ) );
    QCOMPARE( values_of( holder, "a", 1 ), QString( "1" ) );
    // the illegal times are skipped
    QCOMPARE( range_of( holder, "a" ), QString( "1 to 3" ) );
}

/*-------------------------------------------------------------------*/
//! the last one of the same time is used, and also for the range
void
TestHeatmapHolder::sameTime()
{
    const std::string path = write_file( M_dir,
                                         "1 0 h a 1 1 0 0 1 1 100 100 v 100\n"
                                         "2 0 h a 1 1 0 0 1 1 2 2 v 2\n"
                                         "1 0 h a 1 1 0 0 1 1 1 1 v 1\n" );
    HeatmapHolder holder;
    std::string error;
    QVERIFY2( holder.openFile( path, &error ), error.c_str() );
    QCOMPARE( values_of( holder, "a", 1 ), QString( "1" ) );
    QCOMPARE( range_of( holder, "a" ), QString( "1 to 2" ) );
}

/*-------------------------------------------------------------------*/
//! the broken lines are skipped
void
TestHeatmapHolder::brokenLines()
{
    const std::string path = write_file( M_dir,
                                         "1 0 h a 2 1 0 0 1 1 0 1 v 0\n" // the first one of the name: the data are checked
                                         "2 0 h a 2 1 0 0 1 1 0 1 v 0 1\n"
                                         "3 0 h a 2 1 0 0 1 1 9 0 v 0 1\n" // the maximum is less than the minimum
                                         "4 0 h a 0 1 0 0 1 1 0 1 v 0 1\n"
                                         "5 0 h a 100000 100000 0 0 1 1 0 1 z8 AAAA\n"
                                         "6 0 h b(c) 2 1 0 0 1 1 0 1 v 0 1\n"
                                         "7 0 h a 2 1 0 0 1 1 0 1 z9 AAAA\n"
                                         "8 0 h\n"
                                         "9 0 h a 2 1 0 0 1 1 2 3 v 2 3\n" );
    HeatmapHolder holder;
    std::string error;
    QVERIFY2( holder.openFile( path, &error ), error.c_str() );
    QCOMPARE( holder.names( AgentID() ), Names( { "a" } ) );
    QCOMPARE( values_of( holder, "a", 1 ), QString( "no entry" ) );
    QCOMPARE( values_of( holder, "a", 2 ), QString( "0 1" ) );
    for ( int cycle = 3; cycle <= 8; ++cycle )
    {
        QCOMPARE( values_of( holder, "a", cycle ), QString( "no entry" ) );
    }
    QCOMPARE( values_of( holder, "a", 9 ), QString( "2 3" ) );
    QCOMPARE( range_of( holder, "a" ), QString( "0 to 3" ) );
}

/*-------------------------------------------------------------------*/
//! the broken lines are told with their numbers: 10 of them, and how many there are
void
TestHeatmapHolder::toldLines()
{
    const std::string path = write_file( M_dir,
                                         "1 0 h a 1 1 0 0 1 1 1 1 v 1\n" + QByteArray( "x 0 h a 1 1 0 0 1 1 1 1 v 1\n" ).repeated( 12 ) );
    HeatmapHolder holder;
    std::string error;
    std::ostringstream err;
    std::streambuf * const cerr_buf = std::cerr.rdbuf( err.rdbuf() );
    const bool result = holder.openFile( path, &error );
    std::cerr.rdbuf( cerr_buf );
    QVERIFY2( result, error.c_str() );

    const QString file = QString::fromStdString( path );
    QStringList expected;
    for ( int line = 2; line <= 11; ++line )
    {
        expected += QString( "%1: line %2: illegal time" ).arg( file ).arg( line );
    }
    expected += QString( "%1: 12 broken lines in all" ).arg( file );
    QCOMPARE( QString::fromStdString( err.str() ), expected.join( '\n' ) + '\n' );
}

/*-------------------------------------------------------------------*/
void
TestHeatmapHolder::unusableFile_data()
{
    QTest::addColumn< QByteArray >( "text" );
    QTest::addColumn< QString >( "error" );

    QTest::newRow( "empty" ) << QByteArray() << "no line of a heatmap";
    QTest::newRow( "no heatmap" ) << QByteArray( "# comment\n1 0 M message\n" ) << "no line of a heatmap";
    QTest::newRow( "a heatmap in a comment" ) << QByteArray( "#1 0 h a 1 1 0 0 1 1 0 0 v 0\n" ) << "no line of a heatmap";
    QTest::newRow( "without the level" ) << QByteArray( "1 h a 1 1 0 0 1 1 0 0 v 0\n" ) << "no line of a heatmap";
    QTest::newRow( "only the index numbers" ) << QByteArray( "1 0 h a#index 1 1 0 0 1 1 0 0 v 0\n" ) << "no line of a heatmap";
    // the reason of the first one of the broken lines
    QTest::newRow( "wrong data" ) << QByteArray( "#\n1 0 h a 2 1 0 0 1 1 0 1 z8 AAAA\n2 0 h a 1 1 0 0 1 1 9 0 v 0\n" ) << "line 2: ";
    QTest::newRow( "many" ) << QByteArray( "1 0 h a\n" ).repeated( 100 ) << "line 1: ";
}

/*-------------------------------------------------------------------*/
//! a file without any heatmap to use: the heatmaps read before are kept
void
TestHeatmapHolder::unusableFile()
{
    QFETCH( QByteArray, text );
    QFETCH( QString, error );

    HeatmapHolder holder;
    std::string reason;
    QVERIFY( holder.openFile( SOCCERWINDOW2_TEST_DATA_DIR "/heatmap_python.txt", &reason ) );

    QVERIFY( ! holder.openFile( write_file( M_dir, text ), &reason ) );
    QVERIFY2( QString::fromStdString( reason ).contains( error ), reason.c_str() );
    QCOMPARE( holder.names( AgentID() ).size(), std::size_t( 4 ) );

    reason.clear();
    QVERIFY( ! holder.openFile( M_dir.path().toStdString() + "/none.txt", &reason ) );
    QVERIFY( ! reason.empty() );
    QCOMPARE( holder.names( AgentID() ).size(), std::size_t( 4 ) );
}

/*-------------------------------------------------------------------*/
//! another file replaces the heatmaps; the one found before can still be used
void
TestHeatmapHolder::openAgain()
{
    HeatmapHolder holder;
    std::string error;
    QVERIFY( holder.openFile( SOCCERWINDOW2_TEST_DATA_DIR "/heatmap_python.txt", &error ) );
    const std::shared_ptr< const HeatmapHolder::Entry > found = holder.find( { AgentID(), "whole" }, rcsc::GameTime( 1, 0 ) );

    QVERIFY( holder.openFile( write_file( M_dir, "* 0 h whole 1 1 0 0 1 1 9 9 v 9\n" ), &error ) );
    QCOMPARE( holder.names( AgentID() ), Names( { "whole" } ) );
    QCOMPARE( values_of( holder, "whole", 1 ), QString( "9" ) );
    QCOMPARE( range_of( holder, "whole" ), QString( "9 to 9" ) );
    QCOMPARE( values_of( found ), QString( "0 1 2 - 3 4 5 6" ) );
}

/*-------------------------------------------------------------------*/
void
TestHeatmapHolder::gzipFile()
{
#ifdef HAVE_LIBZ
    const std::string path = M_dir.path().toStdString() + "/heatmaps.txt.gz";
    {
        rcsc::gzofstream fout( path.c_str() );
        fout << "* 0 h a 2 1 0 0 1 1 0 1 v 0 1\n";
    }
    HeatmapHolder holder;
    std::string error;
    QVERIFY2( holder.openFile( path, &error ), error.c_str() );
    QCOMPARE( values_of( holder, "a", 1 ), QString( "0 1" ) );
#else
    QSKIP( "zlib is not used" );
#endif
}

/*-------------------------------------------------------------------*/
//! the heatmaps of the agents: found apart from those of the file, and kept when a file is opened
void
TestHeatmapHolder::agents()
{
    const AgentID left( rcsc::LEFT, 7 );
    const AgentID right( rcsc::RIGHT, 7 );

    HeatmapHolder holder;
    std::string error;
    QVERIFY( holder.add( left, rcsc::GameTime( 1, 0 ), "whole 1 1 0 0 1 1 1 1 v 1", 0, &error ) );
    QVERIFY( holder.add( right, rcsc::GameTime( 1, 0 ), "whole 1 1 0 0 1 1 2 2 v 2", 0, &error ) );
    QVERIFY( ! holder.add( right, rcsc::GameTime( 2, 0 ), "whole 1 1", 0, &error ) );
    QVERIFY( holder.openFile( SOCCERWINDOW2_TEST_DATA_DIR "/heatmap_python.txt", &error ) );

    const rcsc::GameTime time( 1, 0 );
    QCOMPARE( values_of( holder.find( { left, "whole" }, time ) ), QString( "1" ) );
    QCOMPARE( values_of( holder.find( { right, "whole" }, time ) ), QString( "2" ) );
    QCOMPARE( values_of( holder.find( { AgentID(), "whole" }, time ) ), QString( "0 1 2 - 3 4 5 6" ) );
    QCOMPARE( values_of( holder.find( { right, "whole" }, rcsc::GameTime( 2, 0 ) ) ), QString( "no entry" ) );
    QCOMPARE( holder.names( right ), Names( { "whole" } ) );
    QCOMPARE( range_of( holder, "whole", right ), QString( "2 to 2" ) );
}

/*-------------------------------------------------------------------*/
//! the heatmap of the time, the last one before it, or that of the whole game (S27)
void
TestHeatmapHolder::last()
{
    HeatmapHolder holder;
    std::string error;
    const auto last = [&]( const std::string & name, const int cycle, const int stopped = 0 ) {
        const std::shared_ptr< const HeatmapHolder::Entry > entry = holder.findLast( { AgentID(), name }, rcsc::GameTime( cycle, stopped ) );
        QString time = QStringLiteral( "*" );
        if ( entry && entry->time_ )
        {
            time = QString( "%1,%2" ).arg( entry->time_->cycle() ).arg( entry->time_->stopped() );
        }
        return time + QStringLiteral( ": " ) + values_of( entry );
    };
    QVERIFY2( holder.openFile( write_file( M_dir,
                                           "20 0 h a 1 1 0 0 1 1 3 3 v 3\n"
                                           "10 0 h a 1 1 0 0 1 1 1 1 v 1\n"
                                           "10,2 0 h a 1 1 0 0 1 1 2 2 v 2\n"
                                           "10 0 h b 1 1 0 0 1 1 4 4 v 4\n"
                                           "* 0 h b 1 1 0 0 1 1 5 5 v 5\n"
                                           "* 0 h c 1 1 0 0 1 1 6 6 v 6\n" ), &error ), error.c_str() );
    QCOMPARE( last( "a", 9 ), QString( "*: no entry" ) );
    QCOMPARE( last( "a", 10 ), QString( "10,0: 1" ) );
    QCOMPARE( last( "a", 10, 1 ), QString( "10,0: 1" ) );
    QCOMPARE( last( "a", 10, 2 ), QString( "10,2: 2" ) );
    QCOMPARE( last( "a", 19 ), QString( "10,2: 2" ) );
    QCOMPARE( last( "a", 20 ), QString( "20,0: 3" ) );
    QCOMPARE( last( "a", 6000 ), QString( "20,0: 3" ) );
    QCOMPARE( last( "b", 9 ), QString( "*: 5" ) );
    QCOMPARE( last( "b", 6000 ), QString( "10,0: 4" ) );
    QCOMPARE( last( "c", 1 ), QString( "*: 6" ) );
    QCOMPARE( last( "unknown", 10 ), QString( "*: no entry" ) );
}

/*-------------------------------------------------------------------*/
//! the index numbers are put in the heatmap of the same agent, name and time written before them (S26)
void
TestHeatmapHolder::indexNumbers()
{
    const AgentID agent( rcsc::LEFT, 7 );
    HeatmapHolder holder;
    std::string error;
    const auto add = [&]( const AgentID & who, const std::optional< rcsc::GameTime > & time, const char * text ) {
        return holder.add( who, time, text, 0, &error );
    };
    const auto index_of = [&]( const AgentID & who, const char * name, const int cycle ) {
        const std::shared_ptr< const HeatmapHolder::Entry > entry = holder.find( { who, name }, rcsc::GameTime( cycle, 0 ) );
        return ( entry ? QString::fromStdString( entry->index_text_ ) : QStringLiteral( "no entry" ) );
    };
    const char * const values = "a 1 1 0 0 1 1 5 5 v 5";
    const char * const index = "a#index 1 1 0 0 1 1 7 7 v 7";
    const rcsc::GameTime one( 1, 0 );
    const rcsc::GameTime two( 2, 0 );

    // before the values: ignored
    QVERIFY( add( agent, one, index ) );
    QCOMPARE( holder.names( agent ), Names() );
    QVERIFY( add( agent, one, values ) );
    QCOMPARE( index_of( agent, "a", 1 ), QString() );

    QVERIFY( add( agent, two, values ) );
    QVERIFY( add( AgentID(), one, values ) );
    const std::shared_ptr< const HeatmapHolder::Entry > before = holder.find( { agent, "a" }, one );
    QVERIFY( add( agent, one, index ) );
    QCOMPARE( index_of( agent, "a", 1 ), QString( index ) );
    QCOMPARE( index_of( agent, "a", 2 ), QString() );
    QCOMPARE( index_of( AgentID(), "a", 1 ), QString() );
    QCOMPARE( values_of( holder.find( { agent, "a" }, one ) ), QString( "5" ) );
    QCOMPARE( holder.names( agent ), Names( { "a" } ) );
    // another object, so that what was decoded from the one before is not used
    QVERIFY( holder.find( { agent, "a" }, one ) != before );
    QCOMPARE( before->index_text_, std::string() );

    // another name, and the times without the values
    const char * const other = "a#index 1 1 0 0 1 1 9 9 v 9";
    QVERIFY( add( agent, one, "b#index 1 1 0 0 1 1 8 8 v 8" ) );
    QVERIFY( add( agent, rcsc::GameTime( 3, 0 ), other ) );
    QVERIFY( add( agent, std::nullopt, other ) );
    QCOMPARE( holder.names( agent ), Names( { "a" } ) );
    QCOMPARE( index_of( agent, "a", 3 ), QString( "no entry" ) );
    QCOMPARE( index_of( agent, "a", 2 ), QString() );
    QVERIFY( add( agent, two, other ) );
    QCOMPARE( index_of( agent, "a", 2 ), QString( other ) );
    QCOMPARE( index_of( agent, "a", 1 ), QString( index ) );

    // the whole game
    QVERIFY( add( agent, std::nullopt, values ) );
    QVERIFY( add( agent, std::nullopt, index ) );
    QCOMPARE( index_of( agent, "a", 3 ), QString( index ) );

    // the values written again
    QVERIFY( add( agent, one, values ) );
    QCOMPARE( index_of( agent, "a", 1 ), QString() );
}

QTEST_GUILESS_MAIN( TestHeatmapHolder )
#include "test_heatmap_holder.moc"
