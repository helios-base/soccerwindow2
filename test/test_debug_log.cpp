// -*-c++-*-

/*!
  \file test_debug_log.cpp
  \brief unit test of DebugLogHolder and DebugLogData: long lines and the
  lines of the heatmaps

  docs/plan/2026-12-25-00_heatmap.md 4.1, 4.4. The debug log files are
  written in a temporary directory.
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

//! the heatmaps of a cycle: "<level>:<name>:<range>:<the head of the text>:<the head of the index text>"
QStringList
heatmaps_of( const DebugLogData & data )
{
    QStringList result;
    for ( const DebugLogData::HeatmapT & heatmap : data.heatmapCont() )
    {
        const QString range = ( heatmap.range_
                                ? QString( "%1 to %2" ).arg( heatmap.range_->min_ ).arg( heatmap.range_->max_ )
                                : QStringLiteral( "none" ) );
        result += QString( "%1:%2:%3:%4:%5" )
            .arg( heatmap.level_ )
            .arg( QString::fromStdString( heatmap.name_ ), range,
                  QString::fromStdString( heatmap.text_.substr( 0, 16 ) ),
                  QString::fromStdString( heatmap.index_text_.substr( 0, 16 ) ) );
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
    void heatmapHeader_data();
    void heatmapHeader();
    void indexNumbers();
    void clear();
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
//! the lines of the heatmaps, short and long, are read into the data of the
//! cycle, as the other lines are (docs/plan/2026-12-25-00_heatmap.md 4.4)
void
TestDebugLog::heatmapLine()
{
    const QByteArray heatmap = "262144 h value 2 1 -52.5 -34 1 1 0 1 b8 AP4=";

    DebugLogData data( rcsc::GameTime( 100, 0 ) );
    QVERIFY( data.parse( heatmap.constData() ) );
    QVERIFY( data.textCont().empty() );
    QVERIFY( data.messageCont().empty() );
    QCOMPARE( heatmaps_of( data ), QStringList( "262144:value:0 to 1:value 2 1 -52.5 :" ) );
    QCOMPARE( data.heatmapCont().front().text_, std::string( "value 2 1 -52.5 -34 1 1 0 1 b8 AP4=" ) );

    const QByteArray long_data( 80000, 'A' );
    QTemporaryDir dir;
    QVERIFY( dir.isValid() );
    QVERIFY( write_log( dir,
                        "99,0 1 h before 1 1 0 0 1 1 1 1 v 1\n"
                        "100,0 1 M before\n"
                        "100,0 " + heatmap + "\n"
                        "100,0 1 M between\n"
                        "100,0 2 h long 300 200 -52.5 -34 0.35 0.34 0 1 b8 " + long_data + "\n"
                        "100,0 1 M after\n"
                        "101,0 1 h next 1 1 0 0 1 1 1 1 v 1\n" ) );

    DebugLogHolder holder;
    QVERIFY( holder.setDir( TEAM, rcsc::RIGHT, UNUM, dir.path().toStdString() ) );
    QVERIFY( holder.seekData( UNUM, rcsc::GameTime( 100, 0 ) ) );
    QCOMPARE( messages_of( holder ), QStringList( { "before", "between", "after" } ) );
    const std::shared_ptr< const DebugLogData > read = holder.getData( UNUM );
    QCOMPARE( heatmaps_of( *read ), QStringList( { "262144:value:0 to 1:value 2 1 -52.5 :",
                                                   "2:long:0 to 1:long 300 200 -52:" } ) );
    QVERIFY( read->heatmapCont().back().text_ == "long 300 200 -52.5 -34 0.35 0.34 0 1 b8 " + long_data.toStdString() );

    QVERIFY( holder.incrementCycle( UNUM ) );
    QCOMPARE( heatmaps_of( *holder.getData( UNUM ) ), QStringList( "1:next:1 to 1:next 1 1 0 0 1 1:" ) );
}

/*-------------------------------------------------------------------*/
void
TestDebugLog::heatmapHeader_data()
{
    QTest::addColumn< QByteArray >( "line" );
    QTest::addColumn< bool >( "ok" );
    QTest::addColumn< QString >( "heatmap" );

    // the range in the header may be wider than that of the values (S37)
    QTest::newRow( "range" ) << QByteArray( "4 h a 2 1 0 0 1 1 0 1 v 0.25 0.5" ) << true << "4:a:0 to 1:a 2 1 0 0 1 1 0 :";
    QTest::newRow( "no value" ) << QByteArray( "4 h a 2 1 0 0 1 1 nan nan v nan nan" ) << true << "4:a:none:a 2 1 0 0 1 1 na:";
    QTest::newRow( "spaces" ) << QByteArray( "4 h   a 1 1 0 0 1 1 1 1 v 1 \t\r" ) << true << "4:a:1 to 1:a 1 1 0 0 1 1 1 :";
    // only the header is read: the data are checked when it is drawn
    QTest::newRow( "data" ) << QByteArray( "4 h a 2 1 0 0 1 1 0 1 b8 !!!!" ) << true << "4:a:0 to 1:a 2 1 0 0 1 1 0 :";
    QTest::newRow( "header" ) << QByteArray( "4 h a 2 1" ) << false << QString();
    QTest::newRow( "grid" ) << QByteArray( "4 h a 0 1 0 0 1 1 0 1 v" ) << false << QString();
    QTest::newRow( "name" ) << QByteArray( "4 h (a) 1 1 0 0 1 1 1 1 v 1" ) << false << QString();
    QTest::newRow( "empty" ) << QByteArray( "4 h " ) << false << QString();
}

/*-------------------------------------------------------------------*/
//! the header of a heatmap is checked, and the broken ones are not added, as
//! the broken shapes are not
void
TestDebugLog::heatmapHeader()
{
    QFETCH( QByteArray, line );
    QFETCH( bool, ok );
    QFETCH( QString, heatmap );

    DebugLogData data( rcsc::GameTime( 100, 0 ) );
    QCOMPARE( data.parse( line.constData() ), ok );
    QCOMPARE( heatmaps_of( data ), heatmap.isEmpty() ? QStringList() : QStringList( heatmap ) );
    if ( ok )
    {
        // the text as rcsc::Heatmap writes it, without the spaces around it
        const std::string & text = data.heatmapCont().front().text_;
        QVERIFY2( text.find_first_of( " \t\r\n" ) != 0
                  && text.find_last_not_of( " \t\r\n" ) == text.size() - 1, text.c_str() );
    }
}

/*-------------------------------------------------------------------*/
//! the index numbers of the cells are put in the last heatmap of the name
//! written before them in the cycle (S26), and the last heatmap of a name is found
void
TestDebugLog::indexNumbers()
{
    DebugLogData data( rcsc::GameTime( 100, 0 ) );
    // before the values: ignored
    QVERIFY( data.parse( "1 h a#index 1 1 0 0 1 1 7 7 v 7" ) );
    QVERIFY( data.heatmapCont().empty() );
    QVERIFY( ! data.findHeatmap( "a" ) );

    QVERIFY( data.parse( "1 h a 1 1 0 0 1 1 5 5 v 5" ) );
    QVERIFY( data.parse( "2 h b 1 1 0 0 1 1 6 6 v 6" ) );
    QVERIFY( data.parse( "1 h a#index 1 1 0 0 1 1 7 7 v 7" ) );
    QVERIFY( data.parse( "1 h c#index 1 1 0 0 1 1 8 8 v 8" ) );
    QCOMPARE( heatmaps_of( data ), QStringList( { "1:a:5 to 5:a 1 1 0 0 1 1 5 :a#index 1 1 0 0 ",
                                                  "2:b:6 to 6:b 1 1 0 0 1 1 6 :" } ) );

    // written again: the last one is drawn, without the index numbers of the one before
    QVERIFY( data.parse( "4 h a 1 1 0 0 1 1 9 9 v 9" ) );
    const DebugLogData::HeatmapT * const found = data.findHeatmap( "a" );
    QVERIFY( found );
    QCOMPARE( found->level_, 4 );
    QCOMPARE( found->text_, std::string( "a 1 1 0 0 1 1 9 9 v 9" ) );
    QCOMPARE( found->index_text_, std::string() );
    QCOMPARE( data.findHeatmap( "b" )->text_, std::string( "b 1 1 0 0 1 1 6 6 v 6" ) );
    QVERIFY( ! data.findHeatmap( "a#index" ) );
    QVERIFY( ! data.findHeatmap( "c" ) );
}

/*-------------------------------------------------------------------*/
//! DebugLogHolder::clear() clears what is drawn, but opening a log again
//! keeps the cycle read (docs/plan/2026-12-25-00_heatmap.md D15)
void
TestDebugLog::clear()
{
    QTemporaryDir dir;
    QVERIFY( dir.isValid() );
    QVERIFY( write_log( dir,
                        "100,0 1 M message\n"
                        "100,0 1 h a 1 1 0 0 1 1 1 1 v 1\n" ) );

    DebugLogHolder holder;
    QVERIFY( holder.setDir( TEAM, rcsc::LEFT, UNUM, dir.path().toStdString() ) );
    QVERIFY( holder.seekData( UNUM, rcsc::GameTime( 100, 0 ) ) );
    const std::shared_ptr< const DebugLogData > read = holder.getData( UNUM );
    QVERIFY( read );

    QVERIFY( holder.setDir( TEAM, rcsc::LEFT, UNUM, dir.path().toStdString() ) );
    QCOMPARE( holder.getData( UNUM ), read );

    holder.clear();
    QCOMPARE( holder.getData( UNUM ), std::shared_ptr< const DebugLogData >() );
    QCOMPARE( heatmaps_of( *read ), QStringList( "1:a:1 to 1:a 1 1 0 0 1 1 1 :" ) );
    QVERIFY( ! holder.seekData( UNUM, rcsc::GameTime( 100, 0 ) ) );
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
