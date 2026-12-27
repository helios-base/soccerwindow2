// -*-c++-*-

/*!
  \file test_debug_server.cpp
  \brief unit test of DebugServer: the size of the messages received, and
  the errors of DebugClientParser

  docs/plan/2026-12-25-00_heatmap.md 4.1, 4.5. The messages are sent over
  UDP to the server in the same process, and looked up in MainData. The
  broken messages are given to the parser directly.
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

#include <QtNetwork>
#include <QtTest>

#include "agent_id.h"
#include "debug_client_parser.h"
#include "debug_server.h"
#include "debug_client_heatmap_holder.h"
#include "debug_view_data.h"
#include "heatmap_holder.h"
#include "main_data.h"
#include "view_holder.h"

#include <rcsc/game_time.h>

#include <iostream>
#include <memory>
#include <sstream>
#include <string>

namespace {

//! the last token of the messages: found only if the whole message is read
const char * const LAST = "(message \"the end\"))";

/*!
  a message of the left player 7 at the cycle, filled with lines and spaces
  to the size
  \param lines the number of the lines in the message
*/
QByteArray
create_message( const int cycle,
                const int size,
                int * lines )
{
    const QByteArray line = "(line 1.00 2.00 3.00 4.00 \"red\")";
    const QByteArray last = LAST;

    QByteArray msg = "((debug (format-version 5)) (time "
        + QByteArray::number( cycle )
        + ",0) (s l 7 0 -10.0 5.0 0.0 0.0 90 0)";

    *lines = 0;
    while ( msg.size() + line.size() + last.size() <= size )
    {
        msg += line;
        ++*lines;
    }
    msg += QByteArray( size - msg.size() - last.size(), ' ' );
    msg += last;
    return msg;
}

}

/*!
  \brief unit test of DebugServer
*/
class TestDebugServer
    : public QObject {

    Q_OBJECT

private slots:

    void messageSize_data();
    void messageSize();
    void longId();
    void errorMessage_data();
    void errorMessage();
    void time_data();
    void time();
    void hear();
    void heatmap();
};

/*-------------------------------------------------------------------*/
void
TestDebugServer::messageSize_data()
{
    QTest::addColumn< int >( "size" );

    // 8192 was the size of the receive buffer
    QTest::newRow( "short" ) << 200;
    QTest::newRow( "8191" ) << 8191;
    QTest::newRow( "8192" ) << 8192;
    QTest::newRow( "8193" ) << 8193;
    QTest::newRow( "60000" ) << 60000;
    // the largest payload of a UDP datagram over IPv4
    QTest::newRow( "65507" ) << 65507;
}

/*-------------------------------------------------------------------*/
//! the whole message is read, and the next message is also read
void
TestDebugServer::messageSize()
{
    QFETCH( int, size );

    MainData main_data;
    DebugServer server( nullptr, main_data, 0 );
    QVERIFY( server.isConnected() );
    const QUdpSocket * socket = server.findChild< QUdpSocket * >();
    QVERIFY( socket );

    int lines = 0;
    const QByteArray msg = create_message( 100, size, &lines );
    QCOMPARE( static_cast< int >( msg.size() ), size );

    QUdpSocket agent;
    QCOMPARE( agent.writeDatagram( msg, QHostAddress::LocalHost, socket->localPort() ),
              static_cast< qint64 >( size ) );

    const AgentID player( rcsc::LEFT, 7 );
    const rcsc::GameTime time( 100, 0 );
    QTRY_VERIFY( main_data.viewHolder().getDebugView( time, player ) );
    const DebugViewData::ConstPtr view = main_data.viewHolder().getDebugView( time, player );
    QCOMPARE( view->lines().size(), static_cast< std::size_t >( lines ) );
    QCOMPARE( view->message(), std::string( "the end" ) );

    // a short message after it has nothing left of the long one
    int next_lines = 0;
    const QByteArray next = create_message( 101, 200, &next_lines );
    QCOMPARE( agent.writeDatagram( next, QHostAddress::LocalHost, socket->localPort() ),
              static_cast< qint64 >( next.size() ) );
    const rcsc::GameTime next_time( 101, 0 );
    QTRY_VERIFY( main_data.viewHolder().getDebugView( next_time, player ) );
    QCOMPARE( main_data.viewHolder().getDebugView( next_time, player )->lines().size(),
              static_cast< std::size_t >( next_lines ) );
}

/*-------------------------------------------------------------------*/
//! an unknown token whose ID is longer than the buffer of the ID is skipped
void
TestDebugServer::longId()
{
    MainData main_data;
    DebugServer server( nullptr, main_data, 0 );
    QVERIFY( server.isConnected() );
    const QUdpSocket * socket = server.findChild< QUdpSocket * >();
    QVERIFY( socket );

    const QByteArray msg = "((debug (format-version 5)) (time 100,0) (s l 7 0 -10.0 5.0 0.0 0.0 90 0)("
        + QByteArray( 1000, 'x' ) + " 1)" + LAST;

    QUdpSocket agent;
    QCOMPARE( agent.writeDatagram( msg, QHostAddress::LocalHost, socket->localPort() ),
              static_cast< qint64 >( msg.size() ) );

    const AgentID player( rcsc::LEFT, 7 );
    const rcsc::GameTime time( 100, 0 );
    QTRY_VERIFY( main_data.viewHolder().getDebugView( time, player ) );
    QCOMPARE( main_data.viewHolder().getDebugView( time, player )->message(),
              std::string( "the end" ) );
}

/*-------------------------------------------------------------------*/
void
TestDebugServer::errorMessage_data()
{
    // the end of a broken message, and the part of it in the error message
    QTest::addColumn< QByteArray >( "broken" );
    QTest::addColumn< QByteArray >( "shown" );

    const auto add_row = []( const char * name,
                             const QByteArray & broken,
                             const QByteArray & shown )
      {
          QTest::newRow( name ) << broken << shown;
      };

    // shorter than the length to show: up to the end of the message
    add_row( "not a token", "abc", "[abc]" );
    add_row( "no id", "(", "[(]" );
    add_row( "line", "(line 1e999", "[(line 1e999]" );
    add_row( "tri", "(tri 1e999", "[(tri 1e999]" );
    add_row( "rect", "(rect 1e999", "[(rect 1e999]" );
    add_row( "circle", "(circle 1e999", "[(circle 1e999]" );
    add_row( "time", "(time x", "[(time x]" );
    add_row( "player", "(t 7 0 1 2 (x", "[(x]" );
    add_row( "target-point", "(target-point", "[(target-point]" );
    add_row( "message", "(message", "[(message]" );
    add_row( "say", "(say", "[(say]" );
    add_row( "hear", "(hear x", "[(hear x]" );
    // these made an endless loop
    add_row( "hear: not closed", "(hear (7 \"abc", "[(hear (7 \"abc]" );
    add_row( "hear: too long", "(hear (7 \"" + QByteArray( 300, 'x' ) + "\")))", "[(hear (7 \"xxxxxx]" );

    // longer than it: cut
    add_row( "cut: not a token", "abcdefghijklmnopqrstuvwxyz", "[abcdefghijklmnop]" );
    add_row( "cut: line", "(line 1e999 1 2 3 \"0123456789abcdef\")", "[(line 1e999 1 2 3 \"0123456789abc]" );
    add_row( "cut: target-teammate", "(target-teammate x)", "[(target-teammate]" );
}

/*-------------------------------------------------------------------*/
//! the error messages show nothing beyond the end of the broken message
void
TestDebugServer::errorMessage()
{
    QFETCH( QByteArray, broken );
    QFETCH( QByteArray, shown );

    const std::string msg = "((debug (format-version 5)) " + broken.toStdString();

    std::ostringstream err;
    std::streambuf * const cerr_buf = std::cerr.rdbuf( err.rdbuf() );
    ViewHolder holder;
    DebugClientParser parser;
    parser.parse( msg.c_str(), holder );
    std::cerr.rdbuf( cerr_buf );

    const std::string output = err.str();
    QVERIFY2( output.find( shown.toStdString() ) != std::string::npos, output.c_str() );
    QCOMPARE( output.find( '\0' ), std::string::npos );
}

/*-------------------------------------------------------------------*/
void
TestDebugServer::time_data()
{
    QTest::addColumn< QByteArray >( "token" );
    QTest::addColumn< int >( "cycle" );
    QTest::addColumn< int >( "stopped" );

    QTest::newRow( "cycle and stopped" ) << QByteArray( "(time 100,5)" ) << 100 << 5;
    QTest::newRow( "cycle only" ) << QByteArray( "(time 100)" ) << 100 << 0;
}

/*-------------------------------------------------------------------*/
//! the stopped cycle of the time can be omitted
void
TestDebugServer::time()
{
    QFETCH( QByteArray, token );
    QFETCH( int, cycle );
    QFETCH( int, stopped );

    const std::string msg = "((debug (format-version 5)) " + token.toStdString()
        + " (s l 7 0 -10.0 5.0 0.0 0.0 90 0))";

    ViewHolder holder;
    DebugClientParser parser;
    QVERIFY( parser.parse( msg.c_str(), holder ) );
    QVERIFY( holder.getDebugView( rcsc::GameTime( cycle, stopped ),
                                  AgentID( rcsc::LEFT, 7 ) ) );
}

/*-------------------------------------------------------------------*/
//! all the heard messages are read
void
TestDebugServer::hear()
{
    const std::string longest( 255, 'x' );
    const std::string msg = "((debug (format-version 5)) (time 100,0) (s l 7 0 -10.0 5.0 0.0 0.0 90 0)"
        " (hear (7 \"Ball\")(10 \"" + longest + "\")) (message \"the end\"))";

    ViewHolder holder;
    DebugClientParser parser;
    QVERIFY( parser.parse( msg.c_str(), holder ) );
    const DebugViewData::ConstPtr view = holder.getDebugView( rcsc::GameTime( 100, 0 ),
                                                              AgentID( rcsc::LEFT, 7 ) );
    QVERIFY( view );
    QCOMPARE( view->hearMessages().size(), std::size_t( 2 ) );
    // DebugViewData puts a space before each message
    QCOMPARE( view->hearMessages().at( 10 ), " " + longest );
    QCOMPARE( view->message(), std::string( "the end" ) );
}

/*-------------------------------------------------------------------*/
//! the largest message of a heatmap that rcsc::DebugClient sends: 65506
//! bytes and the null character (docs/plan/2026-12-25-00_heatmap.md 4.5, S13)
void
TestDebugServer::heatmap()
{
    MainData main_data;
    DebugServer server( nullptr, main_data, 0 );
    QVERIFY( server.isConnected() );
    const QUdpSocket * socket = server.findChild< QUdpSocket * >();
    QVERIFY( socket );

    // the values of the cells written as they are, and the last one differs
    constexpr int cells = 30000;
    QByteArray text = "a " + QByteArray::number( cells ) + " 1 0 0 1 1 0 2 v";
    for ( int i = 1; i < cells; ++i ) text += " 1";
    text += " 2";
    const QByteArray head = "(debug-heatmap 100,0 (l 7) ";
    QByteArray msg = head + text;
    msg += QByteArray( 65506 - msg.size() - 1, ' ' ) + ')';
    QCOMPARE( msg.size(), 65506 );
    msg += '\0';

    QUdpSocket agent;
    QCOMPARE( agent.writeDatagram( msg, QHostAddress::LocalHost, socket->localPort() ),
              static_cast< qint64 >( msg.size() ) );

    const AgentID player( rcsc::LEFT, 7 );
    const auto find = [&]() { return main_data.viewHolder().debugClientHeatmapHolder().find( player ); };
    QTRY_VERIFY( find() );
    const std::shared_ptr< const HeatmapHolder::Entry > entry = find()->find( "a", rcsc::GameTime( 100, 0 ) );
    QVERIFY( entry );
    QCOMPARE( QByteArray::fromStdString( entry->text_ ), text );
    QVERIFY( find()->range( "a" ) );
    QCOMPARE( find()->range( "a" )->max_, 2.0 );

    // the other data of the same time after it
    int lines = 0;
    const QByteArray next = create_message( 100, 200, &lines );
    QCOMPARE( agent.writeDatagram( next, QHostAddress::LocalHost, socket->localPort() ),
              static_cast< qint64 >( next.size() ) );
    QTRY_VERIFY( main_data.viewHolder().getDebugView( rcsc::GameTime( 100, 0 ), player ) );
    QCOMPARE( main_data.viewHolder().getDebugView( rcsc::GameTime( 100, 0 ), player )->message(),
              std::string( "the end" ) );
}

QTEST_GUILESS_MAIN( TestDebugServer )
#include "test_debug_server.moc"
