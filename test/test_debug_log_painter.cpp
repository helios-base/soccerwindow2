// -*-c++-*-

/*!
  \file test_debug_log_painter.cpp
  \brief unit test of the places of the circles and the rectangles of the
  debug logs (docs/plan/2026-12-25-00_heatmap.md 4.8, S39)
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

#include <QtWidgets>
#include <QtTest>

#include "agent_id.h"
#include "draw_config.h"
#include "field_canvas.h"
#include "main_data.h"
#include "options.h"

#include "test_environment.h"

#include <rcsc/game_time.h>

#include <cmath>
#include <cstdlib>
#include <string>

#ifndef SOCCERWINDOW2_TEST_DATA_DIR
#error "SOCCERWINDOW2_TEST_DATA_DIR is not defined."
#endif

namespace {

const std::string LOG = SOCCERWINDOW2_TEST_DATA_DIR "/head_v5.rcg"; // the cycles 1, 2 and 4
const QSize SIZE( 1200, 800 );

const QColor FILLED( 255, 0, 255 ); //!< the color of the filled shapes
const QColor OUTLINE( 0, 255, 255 ); //!< the color of the shapes not filled

//! whether the color is around the pixel, within 1 pixel: the pixels of a line
//! of 1 pixel may be next to the point, by rounding
bool
has_color_around( const QImage & image,
                  const QPoint & point,
                  const QColor & color )
{
    for ( int dy = -1; dy <= 1; ++dy )
    {
        for ( int dx = -1; dx <= 1; ++dx )
        {
            if ( image.pixelColor( point + QPoint( dx, dy ) ) == color )
            {
                return true;
            }
        }
    }
    return false;
}

}

/*!
  \brief unit test of DebugLogPainter with the circles and the rectangles
*/
class TestDebugLogPainter
    : public QObject {

    Q_OBJECT

private:

    MainData M_main_data;
    QTemporaryDir M_log_dir; //!< the debug logs

    //! draw the frame of cycle 1 by a field canvas
    QImage render();

    //! the pixel of a point on the field, for the options now
    QPoint pixel( const double x,
                  const double y );

    //! write the debug log of an agent, open it and read cycle 1, as the
    //! window of the debug messages does
    bool openAgentLog( const AgentID & agent,
                       const QByteArray & lines );

private slots:

    void initTestCase();
    void init();

    void shapes_data();
    void shapes();
};

/*-------------------------------------------------------------------*/
QImage
TestDebugLogPainter::render()
{
    FieldCanvas canvas( M_main_data );
    return canvas.renderFrame( 0, SIZE, 1.0 );
}

/*-------------------------------------------------------------------*/
QPoint
TestDebugLogPainter::pixel( const double x,
                            const double y )
{
    M_main_data.updateViewState( SIZE.width(), SIZE.height() );
    return QPoint( static_cast< int >( std::floor( Options::instance().screenX( x ) ) ),
                   static_cast< int >( std::floor( Options::instance().screenY( y ) ) ) );
}

/*-------------------------------------------------------------------*/
bool
TestDebugLogPainter::openAgentLog( const AgentID & agent,
                                   const QByteArray & lines )
{
    QFile file( M_log_dir.path() + QStringLiteral( "/Test-%1.log" ).arg( agent.unum() ) );
    if ( ! file.open( QIODevice::WriteOnly )
         || file.write( lines ) != lines.size() )
    {
        return false;
    }
    file.close();
    if ( ! M_main_data.setDebugLogDir( "Test", agent.side(), agent.unum(), M_log_dir.path().toStdString() )
         || ! M_main_data.seekDebugLogData( agent.unum(), rcsc::GameTime( 1, 0 ) ) )
    {
        return false;
    }

    Options::instance().setSelectedNumber( agent.side(), agent.unum() );
    return true;
}

/*-------------------------------------------------------------------*/
void
TestDebugLogPainter::initTestCase()
{
    QVERIFY( M_log_dir.isValid() );
    QVERIFY( M_main_data.openRCG( LOG ) );

    // only the field and the debug log
    Options & opt = Options::instance();
    if ( opt.showScoreBoard() ) opt.toggleShowScoreBoard();
    if ( opt.showPlayers() ) opt.toggleShowPlayers();
    if ( opt.showBall() ) opt.toggleShowBall();
    if ( opt.showOffsideLine() ) opt.toggleShowOffsideLine();
    QVERIFY( opt.showDebugLogObjects() );
}

/*-------------------------------------------------------------------*/
void
TestDebugLogPainter::init()
{
    Options & opt = Options::instance();
    opt.fitToScreen();
    opt.setFocusType( Options::FOCUS_POINT );
    opt.updateFocusPoint( 0.0, 0.0 );
    if ( opt.reverseSide() ) opt.toggleReverseSide();
    opt.setSelectedNumber( rcsc::LEFT, 0 );
    M_main_data.clearDebugLog();
    M_main_data.setDebugLogLevel( 0xffffffff, true );
}

/*-------------------------------------------------------------------*/
void
TestDebugLogPainter::shapes_data()
{
    QTest::addColumn< int >( "number" ); // that of the right team is negative
    QTest::addColumn< bool >( "reverse" );

    // the field is rotated for the agent in "right" and "left, reversed"
    QTest::newRow( "left" ) << 7 << false;
    QTest::newRow( "left, reversed" ) << 7 << true;
    QTest::newRow( "right" ) << -7 << false;
    QTest::newRow( "right, reversed" ) << -7 << true;
}

/*-------------------------------------------------------------------*/
//! the circles and the rectangles in the debug log of an agent, whose team
//! always attacks to +x in its coordinates, at their places when the field is
//! rotated (S10, S39): they were moved by their diameters, or by their widths
//! and heights, to the lower right on the screen
void
TestDebugLogPainter::shapes()
{
    QFETCH( int, number );
    QFETCH( bool, reverse );

    Options & opt = Options::instance();
    if ( reverse ) opt.toggleReverseSide();
    const AgentID agent( number > 0 ? rcsc::LEFT : rcsc::RIGHT, std::abs( number ) );
    // away from the lines of the field, also when rotated
    QVERIFY( openAgentLog( agent,
                           "1,0 1 C 25 5 3 #ff00ff\n" // the center (25, 5), the radius 3
                           "1,0 1 R -30 -15 12 6 #ff00ff\n" // x from -30 to -18, y from -15 to -9
                           "1,0 1 c 20 -15 4 #00ffff\n" // the center (20, -15), the radius 4
                           "1,0 1 r -25 12 10 8 #00ffff\n" ) ); // x from -25 to -15, y from 12 to 20

    const QColor ground = DrawConfig::instance().fieldBrush().color();
    const QImage image = render();
    // pixel() turns the field by Options::reverseSide()
    const double sign = ( number > 0 ? 1.0 : -1.0 );
    const auto at = [&]( const double x, const double y ) { return pixel( x * sign, y * sign ); };

    // the filled circle: inside and outside of it in the four directions
    QCOMPARE( image.pixelColor( at( 25.0, 5.0 ) ), FILLED );
    for ( const QPointF & d : { QPointF( 1.0, 0.0 ), QPointF( -1.0, 0.0 ), QPointF( 0.0, 1.0 ), QPointF( 0.0, -1.0 ) } )
    {
        QCOMPARE( image.pixelColor( at( 25.0 + 2.5 * d.x(), 5.0 + 2.5 * d.y() ) ), FILLED );
        QCOMPARE( image.pixelColor( at( 25.0 + 3.5 * d.x(), 5.0 + 3.5 * d.y() ) ), ground );
    }

    // the filled rectangle: inside its corners, and outside its edges
    for ( const QPointF & p : { QPointF( -29.5, -14.5 ), QPointF( -18.5, -14.5 ), QPointF( -29.5, -9.5 ), QPointF( -18.5, -9.5 ) } )
    {
        QCOMPARE( image.pixelColor( at( p.x(), p.y() ) ), FILLED );
    }
    for ( const QPointF & p : { QPointF( -30.5, -12.0 ), QPointF( -17.5, -12.0 ), QPointF( -24.0, -15.5 ), QPointF( -24.0, -8.5 ) } )
    {
        QCOMPARE( image.pixelColor( at( p.x(), p.y() ) ), ground );
    }

    // the circle not filled: on its line in the four directions, and not in it
    for ( const QPointF & p : { QPointF( 24.0, -15.0 ), QPointF( 16.0, -15.0 ), QPointF( 20.0, -11.0 ), QPointF( 20.0, -19.0 ) } )
    {
        QVERIFY2( has_color_around( image, at( p.x(), p.y() ), OUTLINE ),
                  qPrintable( QStringLiteral( "(%1, %2)" ).arg( p.x() ).arg( p.y() ) ) );
    }
    QCOMPARE( image.pixelColor( at( 20.0, -15.0 ) ), ground );

    // the rectangle not filled: on its edges, and not in it
    for ( const QPointF & p : { QPointF( -25.0, 16.0 ), QPointF( -15.0, 16.0 ), QPointF( -20.0, 12.0 ), QPointF( -20.0, 20.0 ) } )
    {
        QVERIFY2( has_color_around( image, at( p.x(), p.y() ), OUTLINE ),
                  qPrintable( QStringLiteral( "(%1, %2)" ).arg( p.x() ).arg( p.y() ) ) );
    }
    QCOMPARE( image.pixelColor( at( -20.0, 16.0 ) ), ground );
}

SOCCERWINDOW2_GUI_TEST_MAIN( TestDebugLogPainter )
#include "test_debug_log_painter.moc"
