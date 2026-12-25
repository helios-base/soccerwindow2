// -*-c++-*-

/*!
  \file test_debug_log.cpp
  \brief unit test of DebugLogHolder and DebugLogData: long lines and the
  lines of the heatmaps

  docs/plan/2026-12-25-00_heatmap.md 4.1. The debug log files are written in
  a temporary directory.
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

#include <QtCore>
#include <QtTest>

#include "debug_log_data.h"
#include "debug_log_holder.h"

#include <rcsc/game_time.h>
#include <rcsc/types.h>

#include <memory>
#include <string>

namespace {

const std::string TEAM = "Test";
constexpr int UNUM = 7;

//! write the debug log file of the player
bool
write_log( const QTemporaryDir & dir,
           const QByteArray & text )
{
    QFile file( dir.path() + QString( "/%1-%2.log" ).arg( QString::fromStdString( TEAM ) ).arg( UNUM ) );
    return file.open( QIODevice::WriteOnly )
        && file.write( text ) == text.size();
}

//! the messages of the cycle read now
QStringList
messages_of( const DebugLogHolder & holder )
{
    QStringList result;
    if ( const std::shared_ptr< const DebugLogData > data = holder.getData( UNUM ) )
    {
        for ( const DebugLogData::TextT & text : data->textCont() )
        {
            // (each message has a newline at its end)
            result += QString::fromStdString( text.msg_ ).chopped( 1 );
        }
    }
    return result;
}

}

/*!
  \brief unit test of the debug log
*/
class TestDebugLog
    : public QObject {

    Q_OBJECT

private slots:

    void lineLength_data();
    void lineLength();
    void heatmapLine();
    void unknownType();
};

/*-------------------------------------------------------------------*/
void
TestDebugLog::lineLength_data()
{
    QTest::addColumn< int >( "length" );

    // 8192 was the size of the buffer of a line, including the NUL
    QTest::newRow( "short" ) << 100;
    QTest::newRow( "8191" ) << 8191;
    QTest::newRow( "8192" ) << 8192;
    QTest::newRow( "8193" ) << 8193;
    QTest::newRow( "300000" ) << 300000;
}

/*-------------------------------------------------------------------*/
//! the lines of a cycle are read to the end after a line of any length
void
TestDebugLog::lineLength()
{
    QFETCH( int, length );

    const QByteArray head = "100,0 1 M ";
    const QByteArray filler( length - head.size(), 'x' );

    QTemporaryDir dir;
    QVERIFY( dir.isValid() );
    QVERIFY( write_log( dir,
                        "99,0 1 M previous\n"
                        "100,0 1 M before\n"
                        + head + filler + "\n"
                        "100,0 1 M after\n"
                        "100,0 4 c 1.0 2.0 3.0 red\n"
                        "101,0 1 M next\n" ) );

    DebugLogHolder holder;
    QVERIFY( holder.setDir( TEAM, rcsc::LEFT, UNUM, dir.path().toStdString() ) );

    QVERIFY( holder.seekData( UNUM, rcsc::GameTime( 100, 0 ) ) );
    const QStringList messages = messages_of( holder );
    QCOMPARE( messages.size(), 3 );
    QCOMPARE( messages[0], QString( "before" ) );
    QVERIFY( messages[1] == QString::fromLatin1( filler ) );
    QCOMPARE( messages[2], QString( "after" ) );
    QCOMPARE( holder.getData( UNUM )->circleCont().size(), std::size_t( 1 ) );

    // the other cycles
    QVERIFY( holder.incrementCycle( UNUM ) );
    QCOMPARE( messages_of( holder ), QStringList( "next" ) );
    QVERIFY( holder.seekData( UNUM, rcsc::GameTime( 99, 0 ) ) );
    QCOMPARE( messages_of( holder ), QStringList( "previous" ) );
}

/*-------------------------------------------------------------------*/
//! the lines of the heatmaps, short and long, are skipped without an error
void
TestDebugLog::heatmapLine()
{
    const QByteArray heatmap = "262144 h value 2 1 -52.5 -34 1 1 0 1 b8 AP4=";

    DebugLogData data( rcsc::GameTime( 100, 0 ) );
    QVERIFY( data.parse( heatmap.constData() ) );
    QVERIFY( data.textCont().empty() );
    QVERIFY( data.messageCont().empty() );

    QTemporaryDir dir;
    QVERIFY( dir.isValid() );
    QVERIFY( write_log( dir,
                        "100,0 1 M before\n"
                        "100,0 " + heatmap + "\n"
                        "100,0 1 M between\n"
                        "100,0 262144 h long 300 200 -52.5 -34 0.35 0.34 0 1 b8 " + QByteArray( 80000, 'A' ) + "\n"
                        "100,0 1 M after\n" ) );

    DebugLogHolder holder;
    QVERIFY( holder.setDir( TEAM, rcsc::RIGHT, UNUM, dir.path().toStdString() ) );
    QVERIFY( holder.seekData( UNUM, rcsc::GameTime( 100, 0 ) ) );
    QCOMPARE( messages_of( holder ), QStringList( { "before", "between", "after" } ) );
}

/*-------------------------------------------------------------------*/
//! the other unknown types are still errors
void
TestDebugLog::unknownType()
{
    DebugLogData data( rcsc::GameTime( 100, 0 ) );
    QVERIFY( ! data.parse( "1 z 1 2 3" ) );
}

QTEST_GUILESS_MAIN( TestDebugLog )
#include "test_debug_log.moc"
