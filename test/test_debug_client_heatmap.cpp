// -*-c++-*-

/*!
  \file test_debug_client_heatmap.cpp
  \brief unit test of the heatmaps sent by the debug clients: the messages,
  their holder, the files of the debug clients (.dcl), and the limit of the
  memory (docs/plan/2026-12-25-00_heatmap.md 4.5, S41, S43, S44, S46)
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

#include "agent_id.h"
#include "debug_client_heatmap_holder.h"
#include "debug_view_data.h"
#include "heatmap_holder.h"
#include "main_data.h"
#include "monitor_view_data.h"
#include "options.h"
#include "view_holder.h"

#include <rcsc/game_time.h>
#include <rcsc/rcg/types.h>

#include <iostream>
#include <memory>
#include <sstream>
#include <string>
#include <vector>

#ifndef SOCCERWINDOW2_TEST_DATA_DIR
#error "SOCCERWINDOW2_TEST_DATA_DIR is not defined."
#endif

namespace {

//! the cycles 1, 2 and 4. The left team is HELIOS2022, and the right one is CYRUS.
const std::string LOG = SOCCERWINDOW2_TEST_DATA_DIR "/head_v5.rcg";

using Names = std::vector< std::string >;

//! the standard error while it lives
class ErrorCapture {
private:
    std::ostringstream M_text;
    std::streambuf * M_buf;
public:
    ErrorCapture()
        : M_buf( std::cerr.rdbuf( M_text.rdbuf() ) )
      { }
    ~ErrorCapture()
      {
          std::cerr.rdbuf( M_buf );
      }
    //! the lines written
    QStringList lines() const
      {
          return QString::fromStdString( M_text.str() ).split( '\n', Qt::SkipEmptyParts );
      }
};

//! a message of a heatmap, as rcsc::DebugClient sends it
std::string
heatmap_message( const char * time,
                 const char * agent,
                 const std::string & text )
{
    return std::string( "(debug-heatmap " ) + time + " (" + agent + ") " + text + ")";
}

//! the message of the other data of the left player
std::string
main_message( const int cycle,
              const int unum )
{
    return "((debug (format-version 5)) (time " + std::to_string( cycle ) + ",0)"
        + " (s l " + std::to_string( unum ) + " 0 -10.0 5.0 0.0 0.0 90 0)"
        + " (message \"main " + std::to_string( cycle ) + "\"))";
}

//! the heatmaps of an agent
const HeatmapHolder *
heatmaps_of( const MainData & main_data,
             const rcsc::SideID side,
             const int unum )
{
    return main_data.viewHolder().debugClientHeatmapHolder().find( AgentID( side, unum ) );
}

//! the text of the heatmap of an agent, or "no entry"
std::string
text_of( const MainData & main_data,
         const rcsc::SideID side,
         const int unum,
         const std::string & name,
         const rcsc::GameTime & time )
{
    const HeatmapHolder * holder = heatmaps_of( main_data, side, unum );
    const std::shared_ptr< const HeatmapHolder::Entry > entry = ( holder ? holder->find( name, time ) : nullptr );
    return ( entry ? entry->text_ : std::string( "no entry" ) );
}

//! the lines of a file
QStringList
lines_of( const QString & path )
{
    QFile file( path );
    if ( ! file.open( QIODevice::ReadOnly ) )
    {
        return QStringList( "no file" );
    }
    return QString::fromUtf8( file.readAll() ).split( '\n', Qt::SkipEmptyParts );
}

}

/*!
  \brief unit test of DebugClientParser, DebugClientHeatmapHolder and ViewHolder for the heatmaps
*/
class TestDebugClientHeatmap
    : public QObject {

    Q_OBJECT

private slots:

    void init();

    void received();
    void brokenMessages_data();
    void brokenMessages();
    void toldErrors();
    void withMainMessage();
    void indexNumbers();
    void firstName();
    void saveAndOpen();
    void cleared();
    void limit();
    void ninetyPercent();
    void discardedAll();
    void illegalAgents();
    void frameTime();
};

/*-------------------------------------------------------------------*/
void
TestDebugClientHeatmap::init()
{
    Options::instance().getHeatmapOptions( Options::HEATMAP_DEBUG_CLIENT ) = Options::HeatmapOptions();
}

/*-------------------------------------------------------------------*/
//! the messages of rcsc::DebugClient, and those of the files
void
TestDebugClientHeatmap::received()
{
    MainData main_data;
    const std::string value = "value 1 1 0 0 1 1 0 5 v 5";
    main_data.receiveDebugClientPacket( heatmap_message( "10,2", "l 7", value ).c_str() );
    const HeatmapHolder * holder = heatmaps_of( main_data, rcsc::LEFT, 7 );
    QVERIFY( holder );
    QCOMPARE( holder->names(), Names( { "value" } ) );
    QCOMPARE( text_of( main_data, rcsc::LEFT, 7, "value", rcsc::GameTime( 10, 2 ) ), value );
    // not those of the others
    QVERIFY( ! heatmaps_of( main_data, rcsc::RIGHT, 7 ) );
    QVERIFY( ! heatmaps_of( main_data, rcsc::LEFT, 8 ) );

    // the coach, the time without the stopped cycles, and the spaces
    main_data.receiveDebugClientPacket( heatmap_message( "11", "r 12", value ).c_str() );
    QCOMPARE( text_of( main_data, rcsc::RIGHT, 12, "value", rcsc::GameTime( 11, 0 ) ), value );
    main_data.receiveDebugClientPacket( ( "  (debug-heatmap  12,1  ( r  11 )  " + value + "  )\n" ).c_str() );
    QCOMPARE( text_of( main_data, rcsc::RIGHT, 11, "value", rcsc::GameTime( 12, 1 ) ), value );

    // a line of a file (.dcl) without "%% debug [": "]" at the end
    main_data.receiveDebugClientPacket( ( heatmap_message( "13,0", "l 1", value ) + "]" ).c_str() );
    QCOMPARE( text_of( main_data, rcsc::LEFT, 1, "value", rcsc::GameTime( 13, 0 ) ), value );

    // no other data are made
    QVERIFY( main_data.viewHolder().leftDebugView().empty() );
    QVERIFY( main_data.viewHolder().rightDebugView().empty() );
}

/*-------------------------------------------------------------------*/
void
TestDebugClientHeatmap::brokenMessages_data()
{
    QTest::addColumn< QString >( "message" );
    QTest::addColumn< QString >( "reason" );

    const QString value = "value 1 1 0 0 1 1 0 5 v 5";
    QTest::newRow( "no parenthesis" ) << "(debug-heatmap 1,0 (l 7) " + value << "no closing parenthesis";
    QTest::newRow( "no time" ) << "(debug-heatmap (l 7) " + value + ")" << "illegal time";
    QTest::newRow( "time" ) << "(debug-heatmap x,0 (l 7) " + value + ")" << "illegal time";
    QTest::newRow( "negative time" ) << "(debug-heatmap -1,0 (l 7) " + value + ")" << "illegal time";
    QTest::newRow( "negative stopped" ) << "(debug-heatmap 1,-2 (l 7) " + value + ")" << "illegal time";
    QTest::newRow( "no stopped" ) << "(debug-heatmap 1, (l 7) " + value + ")" << "illegal time";
    QTest::newRow( "no agent" ) << "(debug-heatmap 1,0 " + value + ")" << "illegal agent";
    QTest::newRow( "side" ) << "(debug-heatmap 1,0 (n 7) " + value + ")" << "illegal agent";
    QTest::newRow( "number" ) << "(debug-heatmap 1,0 (l x) " + value + ")" << "illegal agent";
    QTest::newRow( "0" ) << "(debug-heatmap 1,0 (l 0) " + value + ")" << "illegal agent";
    QTest::newRow( "13" ) << "(debug-heatmap 1,0 (l 13) " + value + ")" << "illegal agent";
    QTest::newRow( "agent not closed" ) << "(debug-heatmap 1,0 (l 7 " + value + ")" << "illegal agent";
    QTest::newRow( "no text" ) << "(debug-heatmap 1,0 (l 7) )" << "";
    QTest::newRow( "header" ) << "(debug-heatmap 1,0 (l 7) value 1 1 0 0 1 1)" << "";
    // the data of the first one of a name are checked (S20)
    QTest::newRow( "data" ) << "(debug-heatmap 1,0 (l 7) value 1 1 0 0 1 1 0 5 v 5 6)" << "";
}

/*-------------------------------------------------------------------*/
//! nothing is added, and the reason is told with the beginning of the message
void
TestDebugClientHeatmap::brokenMessages()
{
    QFETCH( QString, message );
    QFETCH( QString, reason );

    MainData main_data;
    QStringList lines;
    {
        ErrorCapture capture;
        main_data.receiveDebugClientPacket( message.toUtf8().constData() );
        lines = capture.lines();
    }
    for ( int unum = 1; unum <= 12; ++unum )
    {
        QVERIFY( ! heatmaps_of( main_data, rcsc::LEFT, unum ) );
        QVERIFY( ! heatmaps_of( main_data, rcsc::RIGHT, unum ) );
    }
    QVERIFY( main_data.viewHolder().leftDebugView().empty() );
    QCOMPARE( main_data.viewHolder().debugClientHeatmapHolder().firstName(), std::string() );
    QCOMPARE( Options::instance().getHeatmapOptions( Options::HEATMAP_DEBUG_CLIENT ).name_, std::string() );

    QCOMPARE( lines.size(), 1 );
    QVERIFY2( lines.front().startsWith( "debug-heatmap: " + reason ), qPrintable( lines.front() ) );
    QVERIFY2( lines.front().endsWith( ": [" + message.left( 64 ) + "]" ), qPrintable( lines.front() ) );
}

/*-------------------------------------------------------------------*/
//! the same broken message may be sent in every cycle: only the first ones
//! are told after the data are cleared
void
TestDebugClientHeatmap::toldErrors()
{
    MainData main_data;
    QVERIFY( main_data.openRCG( LOG ) );
    const auto send_broken = [&]( const int count ) {
        ErrorCapture capture;
        for ( int i = 0; i < count; ++i )
        {
            main_data.receiveDebugClientPacket( "(debug-heatmap x (l 7) value 1 1 0 0 1 1 0 5 v 5)" );
        }
        return capture.lines();
    };

    QStringList lines = send_broken( 12 );
    QCOMPARE( lines.size(), 11 );
    QVERIFY( lines.at( 9 ).startsWith( "debug-heatmap: illegal time" ) );
    QCOMPARE( lines.at( 10 ), QString( "debug-heatmap: more broken messages are not told." ) );
    QCOMPARE( send_broken( 3 ), QStringList() );

    // another game log
    QVERIFY( main_data.openRCG( LOG ) );
    QCOMPARE( send_broken( 3 ).size(), 3 );
}

/*-------------------------------------------------------------------*/
//! the other data of the same time are kept, whichever comes first (S41)
void
TestDebugClientHeatmap::withMainMessage()
{
    MainData main_data;
    const AgentID player( rcsc::LEFT, 7 );
    const std::string value = "value 1 1 0 0 1 1 0 5 v 5";

    // the heatmap first
    main_data.receiveDebugClientPacket( heatmap_message( "1,0", "l 7", value ).c_str() );
    QVERIFY( ! main_data.viewHolder().getDebugView( rcsc::GameTime( 1, 0 ), player ) );
    main_data.receiveDebugClientPacket( main_message( 1, 7 ).c_str() );
    DebugViewData::ConstPtr view = main_data.viewHolder().getDebugView( rcsc::GameTime( 1, 0 ), player );
    QVERIFY( view );
    QCOMPARE( view->message(), std::string( "main 1" ) );
    QCOMPARE( text_of( main_data, rcsc::LEFT, 7, "value", rcsc::GameTime( 1, 0 ) ), value );

    // the other data first
    main_data.receiveDebugClientPacket( main_message( 2, 7 ).c_str() );
    main_data.receiveDebugClientPacket( heatmap_message( "2,0", "l 7", value ).c_str() );
    view = main_data.viewHolder().getDebugView( rcsc::GameTime( 2, 0 ), player );
    QVERIFY( view );
    QCOMPARE( view->message(), std::string( "main 2" ) );
    QCOMPARE( text_of( main_data, rcsc::LEFT, 7, "value", rcsc::GameTime( 2, 0 ) ), value );

    // only the heatmap: the other data may be lost
    main_data.receiveDebugClientPacket( heatmap_message( "3,0", "l 7", value ).c_str() );
    QVERIFY( ! main_data.viewHolder().getDebugView( rcsc::GameTime( 3, 0 ), player ) );
    QCOMPARE( text_of( main_data, rcsc::LEFT, 7, "value", rcsc::GameTime( 3, 0 ) ), value );
}

/*-------------------------------------------------------------------*/
//! the index numbers are sent just after the values (S26)
void
TestDebugClientHeatmap::indexNumbers()
{
    MainData main_data;
    const std::string index = "value#index 1 1 0 0 1 1 3 3 v 3";
    // before the values: ignored
    main_data.receiveDebugClientPacket( heatmap_message( "1,0", "l 7", index ).c_str() );
    QVERIFY( ! heatmaps_of( main_data, rcsc::LEFT, 7 ) );

    main_data.receiveDebugClientPacket( heatmap_message( "1,0", "l 7", "value 1 1 0 0 1 1 0 5 v 5" ).c_str() );
    main_data.receiveDebugClientPacket( heatmap_message( "1,0", "l 7", index ).c_str() );
    const HeatmapHolder * holder = heatmaps_of( main_data, rcsc::LEFT, 7 );
    QVERIFY( holder );
    QCOMPARE( holder->names(), Names( { "value" } ) );
    QCOMPARE( holder->find( "value", rcsc::GameTime( 1, 0 ) )->index_text_, index );
    // those of another agent are not used
    main_data.receiveDebugClientPacket( heatmap_message( "1,0", "l 8", index ).c_str() );
    QVERIFY( ! heatmaps_of( main_data, rcsc::LEFT, 8 ) );
}

/*-------------------------------------------------------------------*/
//! the first name received is chosen if none is chosen (S44)
void
TestDebugClientHeatmap::firstName()
{
    MainData main_data;
    const std::string & chosen = Options::instance().getHeatmapOptions( Options::HEATMAP_DEBUG_CLIENT ).name_;
    const std::string & of_log = Options::instance().getHeatmapOptions( Options::HEATMAP_DEBUG_LOG ).name_;
    const std::string of_log_before = of_log;
    main_data.receiveDebugClientPacket( main_message( 1, 7 ).c_str() );
    QCOMPARE( chosen, std::string() );
    main_data.receiveDebugClientPacket( heatmap_message( "1,0", "r 3", "first 1 1 0 0 1 1 0 5 v 5" ).c_str() );
    QCOMPARE( chosen, std::string( "first" ) );
    QCOMPARE( main_data.viewHolder().debugClientHeatmapHolder().firstName(), std::string( "first" ) );

    // kept
    Options::instance().getHeatmapOptions( Options::HEATMAP_DEBUG_CLIENT ).name_ = "mine";
    main_data.receiveDebugClientPacket( heatmap_message( "1,0", "l 7", "second 1 1 0 0 1 1 0 5 v 5" ).c_str() );
    QCOMPARE( chosen, std::string( "mine" ) );
    // the first of all the agents
    Options::instance().getHeatmapOptions( Options::HEATMAP_DEBUG_CLIENT ).name_.clear();
    main_data.receiveDebugClientPacket( heatmap_message( "2,0", "l 7", "third 1 1 0 0 1 1 0 5 v 5" ).c_str() );
    QCOMPARE( chosen, std::string( "first" ) );
    // the options of the debug logs are not changed (D11)
    QCOMPARE( of_log, of_log_before );
}

/*-------------------------------------------------------------------*/
//! "Save debug view" and "Open debug view": the heatmaps after the other
//! data of the same time, as rcsc::DebugClient writes them (S46)
void
TestDebugClientHeatmap::saveAndOpen()
{
    MainData main_data;
    QVERIFY( main_data.openRCG( LOG ) );
    const std::string value1 = "value 1 1 0 0 1 1 0 5 v 5";
    const std::string index1 = "value#index 1 1 0 0 1 1 3 3 v 3";
    const std::string other2 = "other 1 1 0 0 1 1 0 2 v 2";
    const std::string value2 = "value 1 1 0 0 1 1 0 6 v 6";
    const std::string right = "right 1 1 0 0 1 1 0 9 v 9";
    main_data.receiveDebugClientPacket( main_message( 1, 7 ).c_str() );
    main_data.receiveDebugClientPacket( heatmap_message( "1,0", "l 7", value1 ).c_str() );
    main_data.receiveDebugClientPacket( heatmap_message( "1,0", "l 7", index1 ).c_str() );
    // without the other data. The order of the names is that of the first ones received.
    main_data.receiveDebugClientPacket( heatmap_message( "2,0", "l 7", other2 ).c_str() );
    main_data.receiveDebugClientPacket( heatmap_message( "2,0", "l 7", value2 ).c_str() );
    main_data.receiveDebugClientPacket( main_message( 4, 7 ).c_str() );
    // after the last frame (4): not written, as the other data are not
    main_data.receiveDebugClientPacket( heatmap_message( "5,0", "l 7", value1 ).c_str() );
    // the right team, which has only the heatmaps
    main_data.receiveDebugClientPacket( heatmap_message( "2,0", "r 11", right ).c_str() );

    QTemporaryDir dir;
    QVERIFY( dir.isValid() );
    main_data.saveDebugView( dir.path().toStdString() );

    const QStringList left = lines_of( dir.path() + "/HELIOS2022-7.dcl" );
    QCOMPARE( left.size(), 9 );
    QCOMPARE( left.at( 0 ), QString( "%% step 1,0" ) );
    QVERIFY( left.at( 1 ).startsWith( "%% debug [((debug (format-version 5)) (time 1,0)" ) );
    QCOMPARE( left.at( 2 ), QString::fromStdString( "%% debug [(debug-heatmap 1,0 (l 7) " + value1 + ")]" ) );
    QCOMPARE( left.at( 3 ), QString::fromStdString( "%% debug [(debug-heatmap 1,0 (l 7) " + index1 + ")]" ) );
    QCOMPARE( left.at( 4 ), QString( "%% step 2,0" ) );
    QCOMPARE( left.at( 5 ), QString::fromStdString( "%% debug [(debug-heatmap 2,0 (l 7) " + value2 + ")]" ) );
    QCOMPARE( left.at( 6 ), QString::fromStdString( "%% debug [(debug-heatmap 2,0 (l 7) " + other2 + ")]" ) );
    QCOMPARE( left.at( 7 ), QString( "%% step 4,0" ) );
    QVERIFY( left.at( 8 ).startsWith( "%% debug [((debug (format-version 5)) (time 4,0)" ) );
    QCOMPARE( lines_of( dir.path() + "/CYRUS-11.dcl" ),
              QStringList( { "%% step 2,0",
                             QString::fromStdString( "%% debug [(debug-heatmap 2,0 (r 11) " + right + ")]" ) } ) );
    QCOMPARE( lines_of( dir.path() + "/CYRUS-10.dcl" ), QStringList() );

    // read again
    MainData opened;
    QVERIFY( opened.openRCG( LOG ) );
    opened.openDebugView( dir.path().toStdString() );
    const HeatmapHolder * holder = heatmaps_of( opened, rcsc::LEFT, 7 );
    QVERIFY( holder );
    QCOMPARE( holder->names(), Names( { "value", "other" } ) );
    QCOMPARE( text_of( opened, rcsc::LEFT, 7, "value", rcsc::GameTime( 1, 0 ) ), value1 );
    QCOMPARE( holder->find( "value", rcsc::GameTime( 1, 0 ) )->index_text_, index1 );
    QCOMPARE( text_of( opened, rcsc::LEFT, 7, "value", rcsc::GameTime( 2, 0 ) ), value2 );
    QCOMPARE( text_of( opened, rcsc::LEFT, 7, "other", rcsc::GameTime( 2, 0 ) ), other2 );
    QCOMPARE( text_of( opened, rcsc::LEFT, 7, "value", rcsc::GameTime( 5, 0 ) ), std::string( "no entry" ) );
    QCOMPARE( text_of( opened, rcsc::RIGHT, 11, "right", rcsc::GameTime( 2, 0 ) ), right );
    const AgentID player( rcsc::LEFT, 7 );
    QCOMPARE( opened.viewHolder().getDebugView( rcsc::GameTime( 1, 0 ), player )->message(), std::string( "main 1" ) );
    QCOMPARE( opened.viewHolder().getDebugView( rcsc::GameTime( 4, 0 ), player )->message(), std::string( "main 4" ) );
    QVERIFY( ! opened.viewHolder().getDebugView( rcsc::GameTime( 2, 0 ), player ) );

    // opened again: those before are removed
    opened.receiveDebugClientPacket( heatmap_message( "1,0", "l 3", value1 ).c_str() );
    opened.openDebugView( dir.path().toStdString() );
    QVERIFY( ! heatmaps_of( opened, rcsc::LEFT, 3 ) );
    QVERIFY( heatmaps_of( opened, rcsc::LEFT, 7 ) );
}

/*-------------------------------------------------------------------*/
//! removed with the other data: another game log, or the connection to a server (MainData::clear())
void
TestDebugClientHeatmap::cleared()
{
    MainData main_data;
    QVERIFY( main_data.openRCG( LOG ) );
    main_data.receiveDebugClientPacket( heatmap_message( "1,0", "l 7", "value 1 1 0 0 1 1 0 5 v 5" ).c_str() );
    QVERIFY( heatmaps_of( main_data, rcsc::LEFT, 7 ) );
    QVERIFY( main_data.openRCG( LOG ) );
    QVERIFY( ! heatmaps_of( main_data, rcsc::LEFT, 7 ) );
    QCOMPARE( main_data.viewHolder().debugClientHeatmapHolder().size(), std::size_t( 0 ) );
    QCOMPARE( main_data.viewHolder().debugClientHeatmapHolder().firstName(), std::string() );
}

/*-------------------------------------------------------------------*/
//! the oldest ones of all the agents are discarded, until the texts are
//! 90 % of the limit (S43)
void
TestDebugClientHeatmap::limit()
{
    // 21 bytes each
    const auto text = []( const char * name, const int v ) {
        return std::string( name ) + " 1 1 0 0 1 1 " + std::to_string( v ) + ' ' + std::to_string( v ) + " v " + std::to_string( v );
    };
    QCOMPARE( text( "a", 5 ).size(), std::size_t( 21 ) );
    const AgentID left7( rcsc::LEFT, 7 );
    const AgentID right3( rcsc::RIGHT, 3 );
    const AgentID right5( rcsc::RIGHT, 5 );

    DebugClientHeatmapHolder holder( 100 );
    QCOMPARE( DebugClientHeatmapHolder::MAX_SIZE, std::size_t( 1024 * 1024 * 1024 ) );
    QCOMPARE( holder.maxSize(), std::size_t( 100 ) );
    std::string error;
    const auto add = [&]( const int cycle, const AgentID & agent, const std::string & t ) {
        return holder.add( rcsc::GameTime( cycle, 0 ), agent, t, &error );
    };
    QStringList lines;
    {
        ErrorCapture capture;
        QVERIFY( add( 1, left7, text( "a", 1 ) ) );
        QVERIFY( add( 1, right5, text( "b", 9 ) ) );
        QVERIFY( add( 2, left7, text( "a", 5 ) ) );
        QVERIFY( add( 2, right3, text( "b", 2 ) ) );
        QCOMPARE( holder.size(), std::size_t( 84 ) );
        QVERIFY( ! holder.discardedTime() );
        // 105 bytes: the cycle 1 is discarded
        QVERIFY( add( 3, left7, text( "a", 6 ) ) );
        lines = capture.lines();
    }
    QCOMPARE( holder.size(), std::size_t( 63 ) );
    QCOMPARE( holder.discardedTime(), std::optional< rcsc::GameTime >( rcsc::GameTime( 2, 0 ) ) );
    QVERIFY( ! holder.find( left7 )->find( "a", rcsc::GameTime( 1, 0 ) ) );
    QVERIFY( holder.find( left7 )->find( "a", rcsc::GameTime( 2, 0 ) ) );
    QCOMPARE( holder.find( left7 )->range( "a" )->min_, 5.0 );
    // no heatmap of the agent is left
    QVERIFY( ! holder.find( right5 ) );
    QCOMPARE( holder.firstName(), std::string( "a" ) );
    QCOMPARE( lines.size(), 1 );
    QVERIFY2( lines.front().startsWith( "debug-heatmap: the heatmaps before the time 2,0 are discarded,"
                                        " because they are more than 0 MB." ),
              qPrintable( lines.front() ) );

    // told only once
    {
        ErrorCapture capture;
        QVERIFY( add( 3, right3, text( "b", 3 ) ) );
        QVERIFY( add( 4, left7, text( "a", 7 ) ) );
        lines = capture.lines();
    }
    QCOMPARE( lines, QStringList() );
    QCOMPARE( holder.size(), std::size_t( 63 ) );
    QCOMPARE( holder.discardedTime(), std::optional< rcsc::GameTime >( rcsc::GameTime( 3, 0 ) ) );

    // one before the discarded time is not kept
    QVERIFY( add( 2, right3, text( "c", 1 ) ) );
    QCOMPARE( holder.size(), std::size_t( 63 ) );
    QCOMPARE( holder.find( right3 )->names(), Names( { "b" } ) );
    // it is still checked
    QVERIFY( ! add( 2, right3, "c 1 1" ) );

    // replaced: the length of the one before is subtracted
    QVERIFY( add( 4, left7, text( "a", 8 ) ) );
    QCOMPARE( holder.size(), std::size_t( 63 ) );

    holder.clear();
    QCOMPARE( holder.size(), std::size_t( 0 ) );
    QVERIFY( ! holder.discardedTime() );
    QCOMPARE( holder.firstName(), std::string() );
    QVERIFY( ! holder.find( left7 ) );
    QCOMPARE( holder.maxSize(), std::size_t( 100 ) );
}

/*-------------------------------------------------------------------*/
//! not only to the limit: the heatmaps of the times are discarded until the
//! texts are 90 % of the limit, so that they are not discarded in every cycle
void
TestDebugClientHeatmap::ninetyPercent()
{
    DebugClientHeatmapHolder holder( 200 );
    std::string error;
    // 21 bytes each
    const auto add = [&]( const int cycle, const int unum, const char * text ) {
        return holder.add( rcsc::GameTime( cycle, 0 ), AgentID( rcsc::LEFT, unum ), text, &error );
    };
    ErrorCapture capture;
    QVERIFY( add( 1, 1, "a 1 1 0 0 1 1 1 1 v 1" ) );
    for ( int cycle = 2; cycle <= 3; ++cycle )
    {
        QVERIFY( add( cycle, 1, "a 1 1 0 0 1 1 1 1 v 1" ) );
        QVERIFY( add( cycle, 2, "b 1 1 0 0 1 1 1 1 v 1" ) );
        QVERIFY( add( cycle, 3, "c 1 1 0 0 1 1 1 1 v 1" ) );
    }
    QVERIFY( add( 4, 1, "a 1 1 0 0 1 1 1 1 v 1" ) );
    QVERIFY( add( 4, 2, "b 1 1 0 0 1 1 1 1 v 1" ) );
    QCOMPARE( holder.size(), std::size_t( 189 ) );
    QVERIFY( ! holder.discardedTime() );

    // 210 bytes: 189 without the cycle 1, which is more than 180
    QVERIFY( add( 4, 3, "c 1 1 0 0 1 1 1 1 v 1" ) );
    QCOMPARE( holder.discardedTime(), std::optional< rcsc::GameTime >( rcsc::GameTime( 3, 0 ) ) );
    QCOMPARE( holder.size(), std::size_t( 126 ) );
}

/*-------------------------------------------------------------------*/
//! a heatmap larger than the limit: all are discarded
void
TestDebugClientHeatmap::discardedAll()
{
    DebugClientHeatmapHolder holder( 10 );
    std::string error;
    ErrorCapture capture;
    QVERIFY( holder.add( rcsc::GameTime( 7, 2 ), AgentID( rcsc::LEFT, 1 ), "a 1 1 0 0 1 1 5 5 v 5", &error ) );
    QCOMPARE( holder.size(), std::size_t( 0 ) );
    QVERIFY( ! holder.find( AgentID( rcsc::LEFT, 1 ) ) );
    QCOMPARE( holder.discardedTime(), std::optional< rcsc::GameTime >( rcsc::GameTime( 7, 3 ) ) );
    // the first name is kept
    QCOMPARE( holder.firstName(), std::string( "a" ) );
}

/*-------------------------------------------------------------------*/
void
TestDebugClientHeatmap::illegalAgents()
{
    DebugClientHeatmapHolder holder;
    const std::string text = "a 1 1 0 0 1 1 5 5 v 5";
    for ( const AgentID & agent : { AgentID(), AgentID( rcsc::NEUTRAL, 1 ), AgentID( rcsc::LEFT, 0 ),
                                    AgentID( rcsc::LEFT, 13 ), AgentID( rcsc::RIGHT, -1 ) } )
    {
        std::string error;
        QVERIFY( ! holder.add( rcsc::GameTime( 1, 0 ), agent, text, &error ) );
        QCOMPARE( error, std::string( "illegal agent" ) );
        QVERIFY( ! holder.find( agent ) );
    }
    QCOMPARE( holder.size(), std::size_t( 0 ) );

    // the ends
    std::string error;
    QVERIFY( holder.add( rcsc::GameTime( 1, 0 ), AgentID( rcsc::LEFT, 1 ), text, &error ) );
    QVERIFY( holder.add( rcsc::GameTime( 1, 0 ), AgentID( rcsc::RIGHT, 12 ), text, &error ) );
    QVERIFY( holder.find( AgentID( rcsc::LEFT, 1 ) ) );
    QVERIFY( holder.find( AgentID( rcsc::RIGHT, 12 ) ) );
    QVERIFY( ! holder.find( AgentID( rcsc::LEFT, 12 ) ) );
    QVERIFY( ! holder.find( AgentID( rcsc::RIGHT, 1 ) ) );
}

/*-------------------------------------------------------------------*/
//! the time of the heatmaps drawn in a frame: the stopped cycles are 0
//! before the kick-off, as DebugPainter does (S42)
void
TestDebugClientHeatmap::frameTime()
{
    rcsc::rcg::ShowInfoT show;
    const rcsc::rcg::TeamT team;
    show.time_ = 0;
    MonitorViewData before( show, rcsc::PM_BeforeKickOff, team, team );
    before.setStoppageTime( 3 );
    QCOMPARE( before.time(), rcsc::GameTime( 0, 3 ) );
    QCOMPARE( MainData::get_debug_client_time( before ), rcsc::GameTime( 0, 0 ) );

    show.time_ = 100;
    MonitorViewData stopped( show, rcsc::PM_FreeKick_Left, team, team );
    stopped.setStoppageTime( 2 );
    QCOMPARE( MainData::get_debug_client_time( stopped ), rcsc::GameTime( 100, 2 ) );
}

QTEST_GUILESS_MAIN( TestDebugClientHeatmap )
#include "test_debug_client_heatmap.moc"
