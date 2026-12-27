// -*-c++-*-

/*!
  \file test_heatmap_painter.cpp
  \brief unit test of drawing the heatmaps
  (docs/plan/2026-12-25-00_heatmap.md 4.2 to 4.5, D11 to D15, S4, S5, S8,
  S10, S24, S27 to S30, S37, S42, S45)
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

#include "debug_client_heatmap_holder.h"
#include "draw_config.h"
#include "field_canvas.h"
#include "heatmap_color_map.h"
#include "heatmap_painter.h"
#include "main_data.h"
#include "main_window.h"
#include "options.h"
#include "view_holder.h"

#include "modal_closer.h"
#include "test_environment.h"

#include <rcsc/common/heatmap.h>
#include <rcsc/geom/vector_2d.h>

#include <cmath>
#include <cstdlib>
#include <iostream>
#include <optional>
#include <sstream>
#include <string>
#include <utility>
#include <vector>

#ifndef SOCCERWINDOW2_TEST_DATA_DIR
#error "SOCCERWINDOW2_TEST_DATA_DIR is not defined."
#endif

namespace {

const std::string LOG = SOCCERWINDOW2_TEST_DATA_DIR "/head_v5.rcg"; // the cycles 1, 2 and 4
const std::string HEATMAPS = SOCCERWINDOW2_TEST_DATA_DIR "/heatmap_python.txt";
const QSize SIZE( 1200, 800 );
constexpr double OPACITY = 0.6;

//! the options of the heatmaps of the file
Options::HeatmapOptions &
file_options()
{
    return Options::instance().getHeatmapOptions( Options::HEATMAP_FILE );
}

//! the options of the heatmaps of the debug logs
Options::HeatmapOptions &
log_options()
{
    return Options::instance().getHeatmapOptions( Options::HEATMAP_DEBUG_LOG );
}

//! the options of the heatmaps of the debug clients
Options::HeatmapOptions &
client_options()
{
    return Options::instance().getHeatmapOptions( Options::HEATMAP_DEBUG_CLIENT );
}

//! the color of the ground, or of another one, under a heatmap color of OPACITY
QColor
blended( const QRgb color,
         const QColor & ground = DrawConfig::instance().fieldBrush().color() )
{
    const auto blend = []( const int over, const int under ) {
        return static_cast< int >( std::lround( over * OPACITY + under * ( 1.0 - OPACITY ) ) );
    };
    return QColor( blend( qRed( color ), ground.red() ),
                   blend( qGreen( color ), ground.green() ),
                   blend( qBlue( color ), ground.blue() ) );
}

//! whether the colors are the same but the errors of rounding: the value of 8
//! bits may take the next one of the 256 colors, which differs by up to 5 * OPACITY
bool
is_same( const QColor & a,
         const QColor & b )
{
    return std::abs( a.red() - b.red() ) <= 4
        && std::abs( a.green() - b.green() ) <= 4
        && std::abs( a.blue() - b.blue() ) <= 4;
}

//! the area of the pixels that differ
QRect
changed_area( const QImage & a,
              const QImage & b )
{
    QRect result;
    for ( int y = 0; y < a.height(); ++y )
    {
        for ( int x = 0; x < a.width(); ++x )
        {
            if ( a.pixel( x, y ) != b.pixel( x, y ) )
            {
                result |= QRect( x, y, 1, 1 );
            }
        }
    }
    return result;
}

}

//! compare the colors, with their names in the message
#define COMPARE_COLOR( actual, expected ) \
    do { \
        const QColor a = ( actual ); \
        const QColor e = ( expected ); \
        QVERIFY2( is_same( a, e ), qPrintable( QString( "%1, not %2" ).arg( a.name(), e.name() ) ) ); \
    } while ( false )

/*!
  \brief unit test of HeatmapColorMap, HeatmapPainter and FieldCanvas with a heatmap
*/
class TestHeatmapPainter
    : public QObject {

    Q_OBJECT

private:

    MainData M_main_data;

    //! draw the frame of the index by a field canvas
    QImage render( const int index );

    //! the pixel of a point on the field, for the options now
    QPoint pixel( const double x,
                  const double y );

    //! zoom in: the scale in pixels / m, and the point at the center
    void zoom( const double scale,
               const double focus_x,
               const double focus_y );

    //! open a file of the lines
    bool openLines( const QByteArray & lines );

    QTemporaryDir M_log_dir; //!< the debug logs

    /*!
      \brief write the debug log of an agent, open it, read a cycle as the
      window of the debug messages does, and draw only its heatmap
    */
    bool openAgentLog( const AgentID & agent,
                       const std::string & name,
                       const QByteArray & lines,
                       const rcsc::GameTime & time = rcsc::GameTime( 1, 0 ) );

    /*!
      \brief write the file of the debug client of an agent (.dcl), open it
      by "Open Debug View", and draw only its heatmap
      \param heatmaps the times and the texts of the heatmaps
    */
    bool openClientFile( const AgentID & agent,
                         const std::string & name,
                         const std::vector< std::pair< std::string, std::string > > & heatmaps );

private slots:

    void initTestCase();
    void init();

    void colorMap();
    void colorRange();
    void image();
    void imageOfSameValues();
    void imageOfBothSigns();
    void fadedImage();
    void valueText_data();
    void valueText();

    void cells_data();
    void cells();
    void fineCells_data();
    void fineCells();
    void frames();
    void otherHeatmap();
    void faded();
    void smooth();
    void ranges();
    void hidden();
    void keptLast();
    void agents_data();
    void agents();
    void bothSources();
    void legendsOfBothSources();
    void cycleRead();
    void levels();
    void headerRange();
    void removedLog();
    void brokenDataOfLog();
    void clientAgents_data();
    void clientAgents();
    void clientFrames();
    void clientBeforeKickOff();
    void allSources();
    void legendsOfAllSources();
    void legend_data();
    void legend();
    void legendTexts();
    void border_data();
    void border();
    void cellTexts_data();
    void cellTexts();
    void textsThatDoNotFit();
    void statusText();
    void underLines();
    void withoutLog();
    void brokenData();
    void mainWindow();
};

/*-------------------------------------------------------------------*/
QImage
TestHeatmapPainter::render( const int index )
{
    FieldCanvas canvas( M_main_data );
    return canvas.renderFrame( index, SIZE, 1.0 );
}

/*-------------------------------------------------------------------*/
QPoint
TestHeatmapPainter::pixel( const double x,
                           const double y )
{
    M_main_data.updateViewState( SIZE.width(), SIZE.height() );
    return QPoint( static_cast< int >( std::floor( Options::instance().screenX( x ) ) ),
                   static_cast< int >( std::floor( Options::instance().screenY( y ) ) ) );
}

/*-------------------------------------------------------------------*/
void
TestHeatmapPainter::zoom( const double scale,
                          const double focus_x,
                          const double focus_y )
{
    Options & opt = Options::instance();
    opt.zoomIn();
    Options::ViewState state = opt.viewState();
    state.field_scale = scale;
    opt.setViewState( state );
    opt.updateFocusPoint( focus_x, focus_y ); // reversed there
}

/*-------------------------------------------------------------------*/
bool
TestHeatmapPainter::openLines( const QByteArray & lines )
{
    QTemporaryDir dir;
    QFile file( dir.path() + "/lines.txt" );
    if ( ! file.open( QIODevice::WriteOnly )
         || file.write( lines ) != lines.size() )
    {
        return false;
    }
    file.close();
    std::string error;
    const bool result = M_main_data.openHeatmap( QFile::encodeName( file.fileName() ).toStdString(), &error );
    if ( ! result ) qWarning( "%s", error.c_str() );
    return result;
}

/*-------------------------------------------------------------------*/
bool
TestHeatmapPainter::openAgentLog( const AgentID & agent,
                                  const std::string & name,
                                  const QByteArray & lines,
                                  const rcsc::GameTime & time )
{
    QFile file( M_log_dir.path() + ( agent.unum() == 12
                                     ? QStringLiteral( "/Test-coach.log" )
                                     : QStringLiteral( "/Test-%1.log" ).arg( agent.unum() ) ) );
    if ( ! file.open( QIODevice::WriteOnly )
         || file.write( lines ) != lines.size() )
    {
        return false;
    }
    file.close();
    if ( ! M_main_data.setDebugLogDir( "Test", agent.side(), agent.unum(), M_log_dir.path().toStdString() )
         || ! M_main_data.seekDebugLogData( agent.unum(), time ) )
    {
        return false;
    }

    file_options().is_shown_ = false;
    log_options().name_ = name;
    Options::instance().setSelectedNumber( agent.side(), agent.unum() );
    return true;
}

/*-------------------------------------------------------------------*/
bool
TestHeatmapPainter::openClientFile( const AgentID & agent,
                                    const std::string & name,
                                    const std::vector< std::pair< std::string, std::string > > & heatmaps )
{
    // the names of the teams in the game log
    QTemporaryDir dir;
    const QString team = ( agent.side() == rcsc::LEFT ? QStringLiteral( "HELIOS2022" ) : QStringLiteral( "CYRUS" ) );
    QFile file( dir.path() + "/" + team + "-"
                + ( agent.unum() == 12 ? QStringLiteral( "coach" ) : QString::number( agent.unum() ) ) + ".dcl" );
    if ( ! file.open( QIODevice::WriteOnly ) )
    {
        return false;
    }
    const std::string agent_text = std::string( agent.side() == rcsc::LEFT ? "l " : "r " ) + std::to_string( agent.unum() );
    for ( const auto & [ time, text ] : heatmaps )
    {
        // as rcsc::DebugClient writes them
        const std::string lines = "%% step " + time + "\n"
            + "%% debug [(debug-heatmap " + time + " (" + agent_text + ") " + text + ")]\n";
        file.write( lines.c_str() );
    }
    file.close();

    M_main_data.openDebugView( dir.path().toStdString() );
    const DebugClientHeatmapHolder & holder = M_main_data.viewHolder().debugClientHeatmapHolder();
    if ( ! holder.find( agent ) )
    {
        return false;
    }

    file_options().is_shown_ = false;
    client_options().name_ = name;
    Options::instance().setSelectedNumber( agent.side(), agent.unum() );
    return true;
}

/*-------------------------------------------------------------------*/
void
TestHeatmapPainter::initTestCase()
{
    QVERIFY( M_main_data.openRCG( LOG ) );
    QCOMPARE( M_main_data.viewHolder().monitorViewCont().size(), std::size_t( 3 ) );

    // only the field and the heatmap
    Options & opt = Options::instance();
    if ( opt.showScoreBoard() ) opt.toggleShowScoreBoard();
    if ( opt.showPlayers() ) opt.toggleShowPlayers();
    if ( opt.showBall() ) opt.toggleShowBall();
    if ( opt.showOffsideLine() ) opt.toggleShowOffsideLine();

    // the defaults (D4, D5, D11, D14, S8, S27 to S30)
    for ( const Options::HeatmapSource source : Options::HEATMAP_SOURCES )
    {
        const Options::HeatmapOptions & heatmap_opt = opt.getHeatmapOptions( source );
        QVERIFY( heatmap_opt.is_shown_ );
        QVERIFY( heatmap_opt.name_.empty() );
        QCOMPARE( heatmap_opt.colors_, Options::HEATMAP_INFERNO );
        QCOMPARE( heatmap_opt.opacity_, 0.8 );
        QCOMPARE( heatmap_opt.fade_, 0.25 );
        QVERIFY( ! heatmap_opt.is_smooth_ );
        QCOMPARE( heatmap_opt.range_, ( source == Options::HEATMAP_FILE
                                        ? Options::HEATMAP_RANGE_ALL
                                        : Options::HEATMAP_RANGE_FRAME ) );
        QVERIFY( ! heatmap_opt.keeps_last_ );
        QVERIFY( heatmap_opt.has_legend_ );
        QVERIFY( heatmap_opt.has_border_ );
        QVERIFY( ! heatmap_opt.has_values_ );
        QVERIFY( ! heatmap_opt.has_numbers_ );
        QCOMPARE( heatmap_opt.decimals_, 3 );
    }
}

/*-------------------------------------------------------------------*/
void
TestHeatmapPainter::init()
{
    Options & opt = Options::instance();
    opt.fitToScreen();
    opt.setFocusType( Options::FOCUS_POINT );
    opt.updateFocusPoint( 0.0, 0.0 );
    if ( opt.reverseSide() ) opt.toggleReverseSide();
    for ( const Options::HeatmapSource source : Options::HEATMAP_SOURCES )
    {
        Options::HeatmapOptions & heatmap_opt = opt.getHeatmapOptions( source );
        heatmap_opt = Options::HeatmapOptions();
        if ( source != Options::HEATMAP_FILE ) heatmap_opt.range_ = Options::HEATMAP_RANGE_FRAME;
        heatmap_opt.colors_ = Options::HEATMAP_THERMO;
        heatmap_opt.opacity_ = OPACITY;
        heatmap_opt.fade_ = 0.0;
        // only the cells
        heatmap_opt.has_legend_ = false;
        heatmap_opt.has_border_ = false;
    }
    opt.setSelectedNumber( rcsc::LEFT, 0 );
    M_main_data.clearDebugLog();
    M_main_data.setDebugLogLevel( 0xffffffff, true );
    // the heatmaps of the debug clients are removed by a directory without their files
    {
        QTemporaryDir empty;
        M_main_data.openDebugView( empty.path().toStdString() );
        QCOMPARE( M_main_data.viewHolder().debugClientHeatmapHolder().size(), std::size_t( 0 ) );
    }
    std::string error;
    QVERIFY2( M_main_data.openHeatmap( HEATMAPS, &error ), error.c_str() );
    QCOMPARE( file_options().name_, std::string( "whole" ) );
}

/*-------------------------------------------------------------------*/
void
TestHeatmapPainter::colorMap()
{
    const HeatmapColorMap thermo( Options::HEATMAP_THERMO );
    QCOMPARE( thermo.color( 0.0 ), qRgb( 0, 0, 0 ) );
    QCOMPARE( thermo.color( 0.2 ), qRgb( 0, 0, 255 ) );
    QCOMPARE( thermo.color( 0.8 ), qRgb( 255, 255, 0 ) );
    QCOMPARE( thermo.color( 1.0 ), qRgb( 255, 0, 0 ) );
    // out of the range
    QCOMPARE( thermo.color( -1.0 ), thermo.color( 0.0 ) );
    QCOMPARE( thermo.color( 2.0 ), thermo.color( 1.0 ) );

    // the lightness changes in one direction
    const HeatmapColorMap inferno( Options::HEATMAP_INFERNO );
    const HeatmapColorMap red( Options::HEATMAP_RED );
    for ( int i = 1; i <= 20; ++i )
    {
        QVERIFY( qGray( inferno.color( i / 20.0 ) ) > qGray( inferno.color( ( i - 1 ) / 20.0 ) ) );
        QVERIFY( qGray( red.color( i / 20.0 ) ) < qGray( red.color( ( i - 1 ) / 20.0 ) ) );
    }

    // neutral at the center
    const QRgb center = HeatmapColorMap( Options::HEATMAP_BLUE_RED ).color( 0.5 );
    QVERIFY( QColor( center ).saturation() < 10 );
}

/*-------------------------------------------------------------------*/
void
TestHeatmapPainter::colorRange()
{
    const rcsc::Heatmap::Range thermo = HeatmapPainter::get_color_range( { -1.0, 3.0 }, Options::HEATMAP_THERMO );
    QCOMPARE( thermo.min_, -1.0 );
    QCOMPARE( thermo.max_, 3.0 );
    const rcsc::Heatmap::Range both = HeatmapPainter::get_color_range( { -1.0, 3.0 }, Options::HEATMAP_BLUE_RED );
    QCOMPARE( both.min_, -3.0 );
    QCOMPARE( both.max_, 3.0 );
}

/*-------------------------------------------------------------------*/
//! a pixel for each cell, and the rotation (S10)
void
TestHeatmapPainter::image()
{
    const std::optional< rcsc::Heatmap > heatmap = rcsc::Heatmap::parse( "a 3 2 0 0 1 1 0 5 v 0 1 nan 3 4 5" );
    QVERIFY( heatmap );
    HeatmapPainter::Style style{ { 0.0, 5.0 }, Options::HEATMAP_THERMO, 0.0, false };

    const QImage image = HeatmapPainter::make_image( *heatmap, style );
    QCOMPARE( image.size(), QSize( 3, 2 ) );
    QCOMPARE( qAlpha( image.pixel( 0, 0 ) ), 0 ); // the minimum
    QCOMPARE( image.pixel( 1, 0 ), qRgb( 0, 0, 255 ) );
    QCOMPARE( qAlpha( image.pixel( 2, 0 ) ), 0 ); // no value
    QCOMPARE( image.pixel( 0, 1 ), qRgb( 0, 255, 0 ) );
    QCOMPARE( image.pixel( 1, 1 ), qRgb( 255, 255, 0 ) );
    QCOMPARE( image.pixel( 2, 1 ), qRgb( 255, 0, 0 ) );

    style.rotated_ = true;
    const QImage rotated = HeatmapPainter::make_image( *heatmap, style );
    QCOMPARE( rotated.size(), QSize( 3, 2 ) );
    for ( int row = 0; row < 2; ++row )
    {
        for ( int col = 0; col < 3; ++col )
        {
            QCOMPARE( rotated.pixel( 2 - col, 1 - row ), image.pixel( col, row ) );
        }
    }

    // the values out of the range of the colors
    style = HeatmapPainter::Style{ { 3.0, 4.0 }, Options::HEATMAP_THERMO, 0.0, false };
    const QImage narrow = HeatmapPainter::make_image( *heatmap, style );
    QCOMPARE( qAlpha( narrow.pixel( 1, 0 ) ), 0 );
    QCOMPARE( narrow.pixel( 2, 1 ), qRgb( 255, 0, 0 ) );
}

/*-------------------------------------------------------------------*/
//! the range has no width: the cells are drawn, except for those of 0
void
TestHeatmapPainter::imageOfSameValues()
{
    const std::optional< rcsc::Heatmap > one = rcsc::Heatmap::parse( "a 2 1 0 0 1 1 1 1 v 1 nan" );
    const std::optional< rcsc::Heatmap > zero = rcsc::Heatmap::parse( "a 2 1 0 0 1 1 0 0 v 0 nan" );
    QVERIFY( one && zero );
    const QImage image_one = HeatmapPainter::make_image( *one, { { 1.0, 1.0 }, Options::HEATMAP_THERMO, 0.0, false } );
    QCOMPARE( image_one.pixel( 0, 0 ), qRgb( 255, 0, 0 ) );
    QCOMPARE( qAlpha( image_one.pixel( 1, 0 ) ), 0 );
    const QImage image_zero = HeatmapPainter::make_image( *zero, { { 0.0, 0.0 }, Options::HEATMAP_THERMO, 0.0, false } );
    QCOMPARE( qAlpha( image_zero.pixel( 0, 0 ) ), 0 );
}

/*-------------------------------------------------------------------*/
//! the minimum is drawn in the colors of the both signs, and no value is faded
void
TestHeatmapPainter::imageOfBothSigns()
{
    const std::optional< rcsc::Heatmap > heatmap = rcsc::Heatmap::parse( "a 4 1 0 0 1 1 -3 1 v -3 0 1 nan" );
    QVERIFY( heatmap );
    const HeatmapPainter::Style style{ HeatmapPainter::get_color_range( { -3.0, 1.0 }, Options::HEATMAP_BLUE_RED ),
                                       Options::HEATMAP_BLUE_RED, 0.5, false };
    const QImage image = HeatmapPainter::make_image( *heatmap, style );
    const HeatmapColorMap colors( Options::HEATMAP_BLUE_RED );
    QCOMPARE( image.pixel( 0, 0 ), colors.color( 0.0 ) );
    QCOMPARE( image.pixel( 1, 0 ), colors.color( 0.5 ) );
    QCOMPARE( image.pixel( 2, 0 ), colors.color( 4.0 / 6.0 ) );
    QCOMPARE( qAlpha( image.pixel( 3, 0 ) ), 0 );
}

/*-------------------------------------------------------------------*/
//! the opacity grows from 0 at the minimum to 1 at the end of the fade (D5)
void
TestHeatmapPainter::fadedImage()
{
    const std::optional< rcsc::Heatmap > heatmap = rcsc::Heatmap::parse( "a 7 1 0 0 1 1 10 20 v 10 11 12 14 15 20 nan" );
    QVERIFY( heatmap );
    const HeatmapColorMap colors( Options::HEATMAP_INFERNO );
    const auto image = [&]( const double fade ) {
        return HeatmapPainter::make_image( *heatmap, { { 10.0, 20.0 }, Options::HEATMAP_INFERNO, fade, false } );
    };

    const QImage half = image( 0.4 );
    const int alphas[] = { 0, 64, 128, 255, 255, 255, 0 };
    for ( int col = 0; col < 7; ++col )
    {
        QCOMPARE( qAlpha( half.pixel( col, 0 ) ), alphas[col] );
    }
    // the color is that of the value, not darkened by the opacity
    COMPARE_COLOR( half.pixelColor( 2, 0 ), QColor( colors.color( 0.2 ) ) );
    QCOMPARE( half.pixel( 3, 0 ), colors.color( 0.4 ) );
    QCOMPARE( half.pixel( 5, 0 ), colors.color( 1.0 ) );

    QCOMPARE( qAlpha( image( 1.0 ).pixel( 4, 0 ) ), 128 );
    QCOMPARE( qAlpha( image( 1.0 ).pixel( 5, 0 ) ), 255 );
    QCOMPARE( qAlpha( image( 0.0 ).pixel( 0, 0 ) ), 0 ); // the minimum
    QCOMPARE( qAlpha( image( 0.0 ).pixel( 1, 0 ) ), 255 );
}

/*-------------------------------------------------------------------*/
void
TestHeatmapPainter::valueText_data()
{
    QTest::addColumn< double >( "value" );
    QTest::addColumn< int >( "decimals" );
    QTest::addColumn< QString >( "text" );

    QTest::newRow( "3 decimal places" ) << 0.12345 << 3 << "0.123";
    QTest::newRow( "none" ) << 1.6 << 0 << "2";
    QTest::newRow( "negative" ) << -1.25 << 2 << "-1.25";
    QTest::newRow( "rounded to 0" ) << -0.0004 << 3 << "0.000";
    QTest::newRow( "rounded to 0, no decimal place" ) << -0.4 << 0 << "0";
    QTest::newRow( "the digits after the sign are only 0 and 1" ) << -10.0 << 2 << "-10.00";
}

/*-------------------------------------------------------------------*/
//! no "-0.000"
void
TestHeatmapPainter::valueText()
{
    QFETCH( double, value );
    QFETCH( int, decimals );
    QFETCH( QString, text );
    QCOMPARE( HeatmapPainter::get_value_text( value, decimals ), text );
}

/*-------------------------------------------------------------------*/
void
TestHeatmapPainter::cells_data()
{
    QTest::addColumn< bool >( "reverse" );
    QTest::addColumn< double >( "focus_x" );
    QTest::addColumn< double >( "focus_y" );
    QTest::addColumn< double >( "scale" ); // pixels / m. 0: the whole field

    QTest::newRow( "whole field" ) << false << 0.0 << 0.0 << 0.0;
    QTest::newRow( "reversed" ) << true << 0.0 << 0.0 << 0.0;
    // the borders of the cells in the view: the corner of 4 cells at (-30, -10)
    QTest::newRow( "zoomed" ) << false << -30.0 << -10.0 << 50.0;
    QTest::newRow( "zoomed, reversed" ) << true << -30.0 << -10.0 << 50.0;
    QTest::newRow( "zoomed more" ) << false << -30.0 << -10.0 << 1000.0;
    QTest::newRow( "zoomed to the limit" ) << false << -30.0 << -10.0 << 5000.0;
}

/*-------------------------------------------------------------------*/
//! the cells of the heatmap at their places, on both sides of their borders
void
TestHeatmapPainter::cells()
{
    QFETCH( bool, reverse );
    QFETCH( double, focus_x );
    QFETCH( double, focus_y );
    QFETCH( double, scale );

    Options & opt = Options::instance();
    if ( reverse ) opt.toggleReverseSide();
    if ( scale > 0.0 )
    {
        zoom( scale, focus_x, focus_y );
    }

    const HeatmapColorMap colors( Options::HEATMAP_THERMO );
    const QImage image = render( 0 );
    int checked = 0;
    for ( int row = 0; row < 2; ++row )
    {
        for ( int col = 0; col < 4; ++col )
        {
            const int value = row * 4 + col; // 0 1 2 (none), 3 4 5 6 in the file
            const bool transparent = ( value == 0 || value == 3 );
            const QColor expected = ( transparent
                                      ? DrawConfig::instance().fieldBrush().color()
                                      : blended( colors.color( ( value < 3 ? value : value - 1 ) / 6.0 ) ) );
            // the points at 1.5 pixels from the corners of the cell
            const double left = -40.0 + col * 10.0;
            const double top = -20.0 + row * 10.0;
            const double margin = 1.5 / opt.fieldScale();
            for ( const double x : { left + margin, left + 10.0 - margin } )
            {
                for ( const double y : { top + margin, top + 10.0 - margin } )
                {
                    const QPoint p = pixel( x, y );
                    if ( ! image.rect().contains( p ) )
                    {
                        continue;
                    }
                    ++checked;
                    const QColor actual = image.pixelColor( p );
                    QVERIFY2( is_same( actual, expected ),
                              qPrintable( QString( "(%1, %2) of the cell %3 %4: %5, not %6" )
                                          .arg( x ).arg( y ).arg( col ).arg( row )
                                          .arg( actual.name(), expected.name() ) ) );
                }
            }
        }
    }
    QVERIFY2( checked >= 4, qPrintable( QString::number( checked ) ) );

    // out of the grid
    if ( scale == 0.0 )
    {
        COMPARE_COLOR( image.pixelColor( pixel( -42.0, -15.0 ) ), DrawConfig::instance().fieldBrush().color() );
        COMPARE_COLOR( image.pixelColor( pixel( -5.0, 2.0 ) ), DrawConfig::instance().fieldBrush().color() );
    }
}

/*-------------------------------------------------------------------*/
void
TestHeatmapPainter::fineCells_data()
{
    QTest::addColumn< double >( "scale" ); // pixels / m

    QTest::newRow( "20" ) << 20.0;
    QTest::newRow( "200" ) << 200.0;
    QTest::newRow( "1000" ) << 1000.0;
    QTest::newRow( "5000" ) << 5000.0;
}

/*-------------------------------------------------------------------*/
//! the cells far from the corner of a fine grid, zoomed: the errors of the scaling are not accumulated
void
TestHeatmapPainter::fineCells()
{
    QFETCH( double, scale );

    // a checkerboard of 1 and 2 (transparent and red)
    const double size = 0.25;
    rcsc::Heatmap heatmap( "a", rcsc::Rect2D( rcsc::Vector2D( -55.0, -36.5 ), rcsc::Size2D( 110.0, 73.0 ) ), size, size );
    for ( int col = 0; col < heatmap.cols(); ++col )
    {
        for ( int row = 0; row < heatmap.rows(); ++row )
        {
            heatmap.setValue( col, row, 1 + ( col + row ) % 2 );
        }
    }
    QVERIFY( openLines( QByteArray::fromStdString( "* 0 h " + heatmap.encode() + "\n" ) ) );
    zoom( scale, 47.0, 27.0 ); // a corner of 4 cells, out of the lines

    const QImage image = render( 0 );
    const QColor ground = DrawConfig::instance().fieldBrush().color();
    // the 4 cells around the corner, 1.5 pixels from it
    const double margin = 1.5 / scale;
    for ( const double x : { 47.0 - margin, 47.0 + margin } )
    {
        for ( const double y : { 27.0 - margin, 27.0 + margin } )
        {
            const bool is_red = ( heatmap.value( rcsc::Vector2D( x, y ) ) > 1.5 );
            COMPARE_COLOR( image.pixelColor( pixel( x, y ) ),
                           is_red ? blended( qRgb( 255, 0, 0 ) ) : ground );
        }
    }
}

/*-------------------------------------------------------------------*/
//! the heatmap of the time of each frame, with the colors of the range of all of them
void
TestHeatmapPainter::frames()
{
    file_options().name_ = "frame"; // -1 to 3
    const HeatmapColorMap colors( Options::HEATMAP_THERMO );
    const QColor ground = DrawConfig::instance().fieldBrush().color();

    // drawn by one canvas, which keeps the image of the heatmap
    FieldCanvas canvas( M_main_data );
    const QImage first = canvas.renderFrame( 0, SIZE, 1.0 ); // the cycle 1: -1 1 from (10, 10), 5 m x 5 m
    const QImage second = canvas.renderFrame( 1, SIZE, 1.0 ); // the cycle 2: 0.5 (none) 3 from (-30, 5), 4 m x 4 m
    const QImage third = canvas.renderFrame( 2, SIZE, 1.0 ); // the cycle 4: no heatmap

    COMPARE_COLOR( first.pixelColor( pixel( 12.5, 12.5 ) ), ground );
    COMPARE_COLOR( first.pixelColor( pixel( 17.5, 12.5 ) ), blended( colors.color( 0.5 ) ) );
    COMPARE_COLOR( first.pixelColor( pixel( -28.0, 7.0 ) ), ground );

    COMPARE_COLOR( second.pixelColor( pixel( 17.5, 12.5 ) ), ground );
    COMPARE_COLOR( second.pixelColor( pixel( -28.0, 7.0 ) ), blended( colors.color( 1.5 / 4.0 ) ) );
    COMPARE_COLOR( second.pixelColor( pixel( -28.0, 11.0 ) ), ground );
    COMPARE_COLOR( second.pixelColor( pixel( -28.0, 15.0 ) ), blended( colors.color( 1.0 ) ) );

    COMPARE_COLOR( third.pixelColor( pixel( 17.5, 12.5 ) ), ground );
    COMPARE_COLOR( third.pixelColor( pixel( -28.0, 7.0 ) ), ground );

    // back to the first one
    QVERIFY( canvas.renderFrame( 0, SIZE, 1.0 ) == first );
}

/*-------------------------------------------------------------------*/
//! another name, colors and opacity, drawn by the same canvas
void
TestHeatmapPainter::otherHeatmap()
{
    Options::HeatmapOptions & opt = file_options();
    FieldCanvas canvas( M_main_data );
    const QPoint whole = pixel( -5.0, -5.0 ); // 6, the maximum
    const QPoint numbers = pixel( 0.5, 0.5 ); // 2, the maximum
    COMPARE_COLOR( canvas.renderFrame( 0, SIZE, 1.0 ).pixelColor( whole ), blended( qRgb( 255, 0, 0 ) ) );

    opt.colors_ = Options::HEATMAP_INFERNO;
    COMPARE_COLOR( canvas.renderFrame( 0, SIZE, 1.0 ).pixelColor( whole ),
                   blended( HeatmapColorMap( Options::HEATMAP_INFERNO ).color( 1.0 ) ) );

    opt.opacity_ = 1.0;
    COMPARE_COLOR( canvas.renderFrame( 0, SIZE, 1.0 ).pixelColor( whole ),
                   QColor( HeatmapColorMap( Options::HEATMAP_INFERNO ).color( 1.0 ) ) );
    opt.opacity_ = OPACITY;

    opt.name_ = "numbers";
    const QImage image = canvas.renderFrame( 0, SIZE, 1.0 );
    COMPARE_COLOR( image.pixelColor( whole ), DrawConfig::instance().fieldBrush().color() );
    COMPARE_COLOR( image.pixelColor( numbers ), blended( HeatmapColorMap( Options::HEATMAP_INFERNO ).color( 1.0 ) ) );

    // no value, and no such name
    opt.name_ = "unknown";
    const QImage none = canvas.renderFrame( 0, SIZE, 1.0 );
    opt.name_ = "empty";
    QVERIFY( canvas.renderFrame( 0, SIZE, 1.0 ) == none );

    // a file without the name chosen: the first one in the file
    std::string error;
    opt.name_ = "unknown";
    QVERIFY( M_main_data.openHeatmap( HEATMAPS, &error ) );
    QCOMPARE( opt.name_, std::string( "whole" ) );
}

/*-------------------------------------------------------------------*/
//! the fade is changed for the image kept by the canvas: the low values are blended with the ground
void
TestHeatmapPainter::faded()
{
    FieldCanvas canvas( M_main_data );
    const HeatmapColorMap colors( Options::HEATMAP_THERMO );
    const QColor ground = DrawConfig::instance().fieldBrush().color();
    const QPoint low = pixel( -25.0, -15.0 ); // 1 in the range from 0 to 6
    const QPoint high = pixel( -25.0, -5.0 ); // 4
    COMPARE_COLOR( canvas.renderFrame( 0, SIZE, 1.0 ).pixelColor( low ), blended( colors.color( 1.0 / 6.0 ) ) );

    file_options().fade_ = 1.0 / 3.0; // up to 2: the half of the opacity at 1
    const QImage image = canvas.renderFrame( 0, SIZE, 1.0 );
    const QColor full = blended( colors.color( 1.0 / 6.0 ) );
    COMPARE_COLOR( image.pixelColor( low ), QColor( ( full.red() + ground.red() ) / 2,
                                                    ( full.green() + ground.green() ) / 2,
                                                    ( full.blue() + ground.blue() ) / 2 ) );
    COMPARE_COLOR( image.pixelColor( high ), blended( colors.color( 4.0 / 6.0 ) ) );
}

/*-------------------------------------------------------------------*/
//! the colors between the centers of the cells
void
TestHeatmapPainter::smooth()
{
    QVERIFY( openLines( "* 0 h a 2 1 -20 -10 10 10 0 10 v 5 10\n" ) );
    const HeatmapColorMap colors( Options::HEATMAP_THERMO );
    const QColor left = blended( colors.color( 0.5 ) );
    const QColor right = blended( colors.color( 1.0 ) );
    const QColor middle( ( left.red() + right.red() ) / 2, ( left.green() + right.green() ) / 2, ( left.blue() + right.blue() ) / 2 );

    FieldCanvas canvas( M_main_data );
    const QImage cells = canvas.renderFrame( 0, SIZE, 1.0 );
    COMPARE_COLOR( cells.pixelColor( pixel( -15.0, -5.0 ) ), left );
    COMPARE_COLOR( cells.pixelColor( pixel( -10.2, -5.0 ) ), left );
    COMPARE_COLOR( cells.pixelColor( pixel( -9.8, -5.0 ) ), right );

    file_options().is_smooth_ = true;
    const QImage smooth = canvas.renderFrame( 0, SIZE, 1.0 );
    COMPARE_COLOR( smooth.pixelColor( pixel( -15.0, -5.0 ) ), left );
    COMPARE_COLOR( smooth.pixelColor( pixel( -10.0, -5.0 ) ), middle );
    COMPARE_COLOR( smooth.pixelColor( pixel( -5.0, -5.0 ) ), right );
    // the edge of the grid is not blurred
    COMPARE_COLOR( smooth.pixelColor( pixel( -19.8, -5.0 ) ), left );
    COMPARE_COLOR( smooth.pixelColor( pixel( -20.2, -5.0 ) ), DrawConfig::instance().fieldBrush().color() );
}

/*-------------------------------------------------------------------*/
//! the range of the colors: of all the frames, of each frame, or fixed (S8)
void
TestHeatmapPainter::ranges()
{
    Options::HeatmapOptions & opt = file_options();
    opt.name_ = "frame";
    const HeatmapColorMap colors( Options::HEATMAP_THERMO );
    const QColor ground = DrawConfig::instance().fieldBrush().color();
    const QPoint first = pixel( 17.5, 12.5 ); // the cycle 1: 1 in -1 to 1
    const QPoint second_low = pixel( -28.0, 7.0 ); // the cycle 2: 0.5 in 0.5 to 3
    const QPoint second_high = pixel( -28.0, 15.0 ); // 3

    // drawn by one canvas, which keeps the image of the heatmap
    FieldCanvas canvas( M_main_data );
    COMPARE_COLOR( canvas.renderFrame( 0, SIZE, 1.0 ).pixelColor( first ), blended( colors.color( 0.5 ) ) );

    opt.range_ = Options::HEATMAP_RANGE_FRAME;
    COMPARE_COLOR( canvas.renderFrame( 0, SIZE, 1.0 ).pixelColor( first ), blended( colors.color( 1.0 ) ) );
    COMPARE_COLOR( canvas.renderFrame( 1, SIZE, 1.0 ).pixelColor( second_low ), ground );
    COMPARE_COLOR( canvas.renderFrame( 1, SIZE, 1.0 ).pixelColor( second_high ), blended( colors.color( 1.0 ) ) );

    opt.range_ = Options::HEATMAP_RANGE_FIXED;
    opt.fixed_max_ = 2.0; // from 0
    COMPARE_COLOR( canvas.renderFrame( 0, SIZE, 1.0 ).pixelColor( first ), blended( colors.color( 0.5 ) ) );
    COMPARE_COLOR( canvas.renderFrame( 1, SIZE, 1.0 ).pixelColor( second_low ), blended( colors.color( 0.25 ) ) );
    COMPARE_COLOR( canvas.renderFrame( 1, SIZE, 1.0 ).pixelColor( second_high ), blended( colors.color( 1.0 ) ) );

    // 0 is at the center of the colors of the both signs: -2 to 2
    opt.colors_ = Options::HEATMAP_BLUE_RED;
    COMPARE_COLOR( canvas.renderFrame( 0, SIZE, 1.0 ).pixelColor( first ),
                   blended( HeatmapColorMap( Options::HEATMAP_BLUE_RED ).color( 0.75 ) ) );
}

/*-------------------------------------------------------------------*/
//! nothing is drawn while the heatmap is hidden, and it is shown when a file is opened (S25)
void
TestHeatmapPainter::hidden()
{
    Options::HeatmapOptions & opt = file_options();
    opt.has_legend_ = true;
    const QImage shown = render( 0 );
    opt.name_ = "unknown";
    const QImage none = render( 0 );
    QVERIFY( shown != none );

    opt.name_ = "whole";
    opt.is_shown_ = false;
    QVERIFY( render( 0 ) == none );
    QVERIFY( ! M_main_data.getCurrentHeatmap( Options::HEATMAP_FILE ) );

    std::string error;
    QVERIFY( M_main_data.openHeatmap( HEATMAPS, &error ) );
    QVERIFY( opt.is_shown_ );
    QVERIFY( render( 0 ) == shown );

    // decoded once for all of what shows it (S24)
    const std::optional< MainData::CurrentHeatmap > a = M_main_data.getCurrentHeatmap( Options::HEATMAP_FILE );
    const std::optional< MainData::CurrentHeatmap > b = M_main_data.getCurrentHeatmap( Options::HEATMAP_FILE );
    QVERIFY( a && a->heatmap_ && b );
    QVERIFY( a->heatmap_ == b->heatmap_ );
}

/*-------------------------------------------------------------------*/
//! the last one is drawn in the frame without a heatmap, if it is chosen (S27)
void
TestHeatmapPainter::keptLast()
{
    file_options().name_ = "frame";
    FieldCanvas canvas( M_main_data );
    const QImage first = canvas.renderFrame( 0, SIZE, 1.0 );
    const QImage second = canvas.renderFrame( 1, SIZE, 1.0 );
    const QImage none = canvas.renderFrame( 2, SIZE, 1.0 );
    QVERIFY( first != second );
    QVERIFY( second != none );

    file_options().keeps_last_ = true;
    QVERIFY( canvas.renderFrame( 0, SIZE, 1.0 ) == first );
    QVERIFY( canvas.renderFrame( 1, SIZE, 1.0 ) == second );
    QVERIFY( canvas.renderFrame( 2, SIZE, 1.0 ) == second );
}

/*-------------------------------------------------------------------*/
void
TestHeatmapPainter::agents_data()
{
    QTest::addColumn< int >( "number" ); // that of the right team is negative
    QTest::addColumn< bool >( "reverse" );
    QTest::addColumn< QString >( "text" );

    QTest::newRow( "left" ) << 7 << false << "left 7";
    QTest::newRow( "left, reversed" ) << 7 << true << "right 7";
    QTest::newRow( "right" ) << -7 << false << "right 7";
    QTest::newRow( "right, reversed" ) << -7 << true << "left 7";
    QTest::newRow( "left coach" ) << 12 << false << "left coach";
    QTest::newRow( "right coach" ) << -12 << false << "right coach";
}

/*-------------------------------------------------------------------*/
//! the heatmap in the debug log of an agent, whose team always attacks to +x in its coordinates (S10)
void
TestHeatmapPainter::agents()
{
    QFETCH( int, number );
    QFETCH( bool, reverse );
    QFETCH( QString, text );

    Options & opt = Options::instance();
    if ( reverse ) opt.toggleReverseSide();
    const AgentID agent( number > 0 ? rcsc::LEFT : rcsc::RIGHT, std::abs( number ) );
    // the cells differ from each other: 4 x 2 from (-40, -20), 10 m x 10 m
    QVERIFY( openAgentLog( agent, "value", "1,0 262144 h value 4 2 -40 -20 10 10 0 8 v 1 2 3 4 5 6 7 8\n" ) );

    const HeatmapColorMap colors( Options::HEATMAP_THERMO );
    const QColor ground = DrawConfig::instance().fieldBrush().color();
    const QImage image = render( 0 );
    // pixel() turns the field by Options::reverseSide()
    const double sign = ( number > 0 ? 1.0 : -1.0 );
    for ( int i = 0; i < 8; ++i )
    {
        const double x = -38.0 + 10.0 * ( i % 4 );
        const double y = -13.0 + 10.0 * ( i / 4 );
        COMPARE_COLOR( image.pixelColor( pixel( x * sign, y * sign ) ), blended( colors.color( ( i + 1 ) / 8.0 ) ) );
        COMPARE_COLOR( image.pixelColor( pixel( -x * sign, -y * sign ) ), ground );
    }

    QCOMPARE( HeatmapPainter::get_agent_text( agent ), text );
    // the point is that of the canvas
    const double canvas_sign = ( reverse ? -sign : sign );
    const std::optional< MainData::CurrentHeatmap > current = M_main_data.getCurrentHeatmap( Options::HEATMAP_DEBUG_LOG );
    QVERIFY( current );
    QCOMPARE( HeatmapPainter::get_status_text( *current, rcsc::Vector2D( -38.0 * canvas_sign, -13.0 * canvas_sign ) ),
              QString( "value (%1): 1.000" ).arg( text ) );

    // the other agents selected, and no one. The side of the log is not
    // checked, as that of the shapes is not: the agent of the same number on
    // the other side has it, turned by 180 degrees (docs/plan/2026-12-25-00_heatmap.md 4.4)
    opt.setSelectedNumber( number > 0 ? rcsc::RIGHT : rcsc::LEFT, std::abs( number ) );
    COMPARE_COLOR( render( 0 ).pixelColor( pixel( 38.0 * sign, 13.0 * sign ) ), blended( colors.color( 1.0 / 8.0 ) ) );
    opt.setSelectedNumber( agent.side(), 1 );
    COMPARE_COLOR( render( 0 ).pixelColor( pixel( -38.0 * sign, -13.0 * sign ) ), ground );
    opt.setSelectedNumber( rcsc::LEFT, 0 );
    COMPARE_COLOR( render( 0 ).pixelColor( pixel( -38.0 * sign, -13.0 * sign ) ), ground );

    // the same heatmap in a file is in the coordinates of the game log, whoever is selected
    QVERIFY( openLines( "1,0 262144 h value 4 2 -40 -20 10 10 0 8 v 1 2 3 4 5 6 7 8\n" ) );
    opt.setSelectedNumber( agent.side(), agent.unum() );
    log_options().is_shown_ = false;
    const QImage of_file = render( 0 );
    COMPARE_COLOR( of_file.pixelColor( pixel( -38.0, -13.0 ) ), blended( colors.color( 1.0 / 8.0 ) ) );
    COMPARE_COLOR( of_file.pixelColor( pixel( 38.0, 13.0 ) ), ground );
    const std::optional< MainData::CurrentHeatmap > current_of_file = M_main_data.getCurrentHeatmap( Options::HEATMAP_FILE );
    QVERIFY( current_of_file );
    QVERIFY( current_of_file->agent_.isNull() );
}

/*-------------------------------------------------------------------*/
//! the heatmaps of the file and of the debug log, each with its own options:
//! that of the log is drawn on that of the file (D11)
void
TestHeatmapPainter::bothSources()
{
    QVERIFY( openAgentLog( AgentID( rcsc::LEFT, 7 ), "value", "1,0 262144 h value 2 1 -20 -10 10 10 0 2 v 1 2\n" ) );
    QVERIFY( openLines( "* 0 h a 2 1 -10 -10 10 10 0 4 v 4 2\n" ) );
    QCOMPARE( file_options().name_, std::string( "a" ) );
    QCOMPARE( log_options().name_, std::string( "value" ) );
    log_options().colors_ = Options::HEATMAP_INFERNO;

    const HeatmapColorMap thermo( Options::HEATMAP_THERMO );
    const HeatmapColorMap inferno( Options::HEATMAP_INFERNO );
    const QColor ground = DrawConfig::instance().fieldBrush().color();
    const QPoint log_only = pixel( -15.0, -5.0 ); // 1 in 0 to 2
    const QPoint both = pixel( -5.0, -5.0 ); // 2 in 0 to 2, on 4 in 0 to 4
    const QPoint file_only = pixel( 5.0, -5.0 ); // 2 in 0 to 4

    // drawn by one canvas, which keeps the images of the heatmaps
    FieldCanvas canvas( M_main_data );
    QImage image = canvas.renderFrame( 0, SIZE, 1.0 );
    COMPARE_COLOR( image.pixelColor( log_only ), blended( inferno.color( 0.5 ) ) );
    COMPARE_COLOR( image.pixelColor( both ), blended( inferno.color( 1.0 ), blended( thermo.color( 1.0 ) ) ) );
    COMPARE_COLOR( image.pixelColor( file_only ), blended( thermo.color( 0.5 ) ) );

    log_options().opacity_ = 1.0;
    image = canvas.renderFrame( 0, SIZE, 1.0 );
    COMPARE_COLOR( image.pixelColor( log_only ), QColor( inferno.color( 0.5 ) ) );
    COMPARE_COLOR( image.pixelColor( both ), QColor( inferno.color( 1.0 ) ) );
    COMPARE_COLOR( image.pixelColor( file_only ), blended( thermo.color( 0.5 ) ) );
    log_options().opacity_ = OPACITY;

    // the cycle 2: only that of the whole game in the file
    image = canvas.renderFrame( 1, SIZE, 1.0 );
    COMPARE_COLOR( image.pixelColor( log_only ), ground );
    COMPARE_COLOR( image.pixelColor( both ), blended( thermo.color( 1.0 ) ) );

    log_options().is_shown_ = false;
    image = canvas.renderFrame( 0, SIZE, 1.0 );
    COMPARE_COLOR( image.pixelColor( log_only ), ground );
    COMPARE_COLOR( image.pixelColor( both ), blended( thermo.color( 1.0 ) ) );
    log_options().is_shown_ = true;
    file_options().is_shown_ = false;
    image = canvas.renderFrame( 0, SIZE, 1.0 );
    COMPARE_COLOR( image.pixelColor( both ), blended( inferno.color( 1.0 ) ) );
    COMPARE_COLOR( image.pixelColor( file_only ), ground );

    // each of them is decoded once, though the other is asked for between them (S24)
    file_options().is_shown_ = true;
    const std::optional< MainData::CurrentHeatmap > first = M_main_data.getCurrentHeatmap( Options::HEATMAP_FILE );
    const std::optional< MainData::CurrentHeatmap > log = M_main_data.getCurrentHeatmap( Options::HEATMAP_DEBUG_LOG );
    const std::optional< MainData::CurrentHeatmap > second = M_main_data.getCurrentHeatmap( Options::HEATMAP_FILE );
    QVERIFY( first && first->heatmap_ && log && log->heatmap_ && second );
    QVERIFY( first->heatmap_ == second->heatmap_ );
    QVERIFY( first->heatmap_ != log->heatmap_ );
}

/*-------------------------------------------------------------------*/
//! the legends of the file and of the debug log are piled up from the bottom (S28)
void
TestHeatmapPainter::legendsOfBothSources()
{
    QVERIFY( openAgentLog( AgentID( rcsc::LEFT, 7 ), "value", "1,0 262144 h value 1 1 -20 -10 10 10 0 1 v 1\n" ) );
    QVERIFY( openLines( "* 0 h a 1 1 -10 -10 10 10 0 1 v 1\n" ) );
    log_options().colors_ = Options::HEATMAP_INFERNO;
    const QImage without = render( 0 );
    const auto draw = [&]( const bool of_file, const bool of_log ) {
        file_options().has_legend_ = of_file;
        log_options().has_legend_ = of_log;
        return render( 0 );
    };
    // whether the color of the maximum is in the color bar on the row
    const auto is_drawn = [&]( const QImage & image, const int y, const Options::HeatmapColors colors ) {
        const QColor color = blended( HeatmapColorMap( colors ).color( 1.0 ) );
        for ( int x = SIZE.width() / 2; x < SIZE.width(); ++x )
        {
            if ( is_same( image.pixelColor( x, y ), color ) ) return true;
        }
        return false;
    };

    const QImage of_file = draw( true, false );
    const QRect area = changed_area( without, of_file );
    const int y = area.center().y();
    QVERIFY( is_drawn( of_file, y, Options::HEATMAP_THERMO ) );
    // that of the log comes to the bottom without that of the file
    const QImage of_log = draw( false, true );
    QCOMPARE( changed_area( without, of_log ).bottom(), area.bottom() );
    QCOMPARE( changed_area( without, of_log ).height(), area.height() );
    QVERIFY( is_drawn( of_log, y, Options::HEATMAP_INFERNO ) );

    const QImage both = draw( true, true );
    const QRect area_of_both = changed_area( without, both );
    const int step = area.height() + 4;
    QCOMPARE( area_of_both.bottom(), area.bottom() );
    QCOMPARE( area_of_both.top(), area.top() - step );
    QVERIFY( is_drawn( both, y, Options::HEATMAP_THERMO ) );
    QVERIFY( ! is_drawn( both, y, Options::HEATMAP_INFERNO ) );
    QVERIFY( is_drawn( both, y - step, Options::HEATMAP_INFERNO ) );
    QVERIFY( ! is_drawn( both, y - step, Options::HEATMAP_THERMO ) );
    // that of the file is not moved
    QCOMPARE( both.copy( area ), of_file.copy( area ) );
}

/*-------------------------------------------------------------------*/
//! the heatmap of the debug log is that in the cycle that the window of the
//! debug messages has read, drawn only in the frame of its time, as the
//! shapes in the log are (D12)
void
TestHeatmapPainter::cycleRead()
{
    const AgentID agent( rcsc::LEFT, 7 );
    QVERIFY( openAgentLog( agent, "value",
                           "1,0 1 M message\n"
                           "1,0 262144 h value 1 1 0 0 5 5 0 4 v 1\n"
                           "2,0 262144 h value 1 1 0 0 5 5 0 4 v 4\n"
                           "3,0 262144 h value 1 1 0 0 5 5 0 4 v 2\n" ) );

    const HeatmapColorMap colors( Options::HEATMAP_THERMO );
    const QColor ground = DrawConfig::instance().fieldBrush().color();
    const QPoint p = pixel( 2.5, 2.5 );
    FieldCanvas canvas( M_main_data );
    const auto color = [&]( const int index ) { return canvas.renderFrame( index, SIZE, 1.0 ).pixelColor( p ); };
    // the frames are the cycles 1, 2 and 4
    COMPARE_COLOR( color( 0 ), blended( colors.color( 0.25 ) ) );
    COMPARE_COLOR( color( 1 ), ground );
    COMPARE_COLOR( color( 2 ), ground );

    QVERIFY( M_main_data.incrementDebugLogCycle( agent.unum() ) );
    COMPARE_COLOR( color( 0 ), ground );
    COMPARE_COLOR( color( 1 ), blended( colors.color( 1.0 ) ) );
    // the cycle 3, which is not in the game log
    QVERIFY( M_main_data.incrementDebugLogCycle( agent.unum() ) );
    for ( int index = 0; index < 3; ++index )
    {
        COMPARE_COLOR( color( index ), ground );
    }
    QVERIFY( M_main_data.decrementDebugLogCycle( agent.unum() ) );
    COMPARE_COLOR( color( 1 ), blended( colors.color( 1.0 ) ) );
    QVERIFY( M_main_data.seekDebugLogData( agent.unum(), rcsc::GameTime( 1, 0 ) ) );
    COMPARE_COLOR( color( 0 ), blended( colors.color( 0.25 ) ) );

    // the option of the file does nothing
    log_options().keeps_last_ = true;
    COMPARE_COLOR( color( 1 ), ground );

    // the logs are closed: Clear data, or another game log (D15)
    M_main_data.clearDebugLog();
    COMPARE_COLOR( color( 0 ), ground );
    QVERIFY( ! M_main_data.getCurrentHeatmap( Options::HEATMAP_DEBUG_LOG ) );
}

/*-------------------------------------------------------------------*/
//! the heatmap of a level turned off in the window of the debug messages is not drawn (D13)
void
TestHeatmapPainter::levels()
{
    QVERIFY( openAgentLog( AgentID( rcsc::LEFT, 7 ), "a",
                           "1,0 262144 h a 1 1 0 0 5 5 0 1 v 1\n"
                           "1,0 3 h b 1 1 0 0 5 5 0 1 v 1\n" ) );
    const QColor red = blended( qRgb( 255, 0, 0 ) );
    const QColor ground = DrawConfig::instance().fieldBrush().color();
    const QPoint p = pixel( 2.5, 2.5 );
    COMPARE_COLOR( render( 0 ).pixelColor( p ), red );

    M_main_data.setDebugLogLevel( 262144, false );
    COMPARE_COLOR( render( 0 ).pixelColor( p ), ground );
    QVERIFY( ! M_main_data.getCurrentHeatmap( Options::HEATMAP_DEBUG_LOG ) );
    M_main_data.setDebugLogLevel( 262144, true );
    COMPARE_COLOR( render( 0 ).pixelColor( p ), red );

    // a heatmap of two levels: drawn if one of them is on
    log_options().name_ = "b";
    M_main_data.setDebugLogLevel( 1, false );
    COMPARE_COLOR( render( 0 ).pixelColor( p ), red );
    M_main_data.setDebugLogLevel( 2, false );
    COMPARE_COLOR( render( 0 ).pixelColor( p ), ground );
}

/*-------------------------------------------------------------------*/
//! the range of the frame is that in the header, which the writer may make
//! wider than that of the values (S37)
void
TestHeatmapPainter::headerRange()
{
    QVERIFY( openAgentLog( AgentID( rcsc::LEFT, 7 ), "a",
                           "1,0 1 h a 2 1 0 0 5 5 0 1 v 0.25 0.5\n"
                           "1,0 1 h none 2 1 0 0 5 5 nan nan v nan nan\n" ) );
    const HeatmapColorMap colors( Options::HEATMAP_THERMO );
    const QPoint p = pixel( 7.5, 2.5 ); // 0.5

    std::optional< MainData::CurrentHeatmap > current = M_main_data.getCurrentHeatmap( Options::HEATMAP_DEBUG_LOG );
    QVERIFY( current );
    QCOMPARE( current->range_.min_, 0.0 );
    QCOMPARE( current->range_.max_, 1.0 );
    COMPARE_COLOR( render( 0 ).pixelColor( p ), blended( colors.color( 0.5 ) ) );

    // that of all the frames is not found for the debug logs (D14)
    log_options().range_ = Options::HEATMAP_RANGE_ALL;
    current = M_main_data.getCurrentHeatmap( Options::HEATMAP_DEBUG_LOG );
    QVERIFY( current );
    QCOMPARE( current->range_.max_, 1.0 );

    log_options().range_ = Options::HEATMAP_RANGE_FIXED;
    log_options().fixed_min_ = 0.0;
    log_options().fixed_max_ = 0.5;
    COMPARE_COLOR( render( 0 ).pixelColor( p ), blended( colors.color( 1.0 ) ) );

    // no value: not drawn, with any range
    log_options().name_ = "none";
    QVERIFY( ! M_main_data.getCurrentHeatmap( Options::HEATMAP_DEBUG_LOG ) );
    log_options().range_ = Options::HEATMAP_RANGE_FRAME;
    QVERIFY( ! M_main_data.getCurrentHeatmap( Options::HEATMAP_DEBUG_LOG ) );
}

/*-------------------------------------------------------------------*/
//! the heatmap read is drawn after the file of the log is removed: the file is not read to draw it
void
TestHeatmapPainter::removedLog()
{
    QVERIFY( openAgentLog( AgentID( rcsc::LEFT, 7 ), "a", "1,0 1 h a 1 1 0 0 5 5 0 1 v 1\n" ) );
    QVERIFY( QFile::remove( M_log_dir.path() + "/Test-7.log" ) );
    COMPARE_COLOR( render( 0 ).pixelColor( pixel( 2.5, 2.5 ) ), blended( qRgb( 255, 0, 0 ) ) );
}

/*-------------------------------------------------------------------*/
//! the data of the debug log found to be broken when it is drawn: told with
//! the agent and the time, and nothing is drawn. The index numbers are used.
void
TestHeatmapPainter::brokenDataOfLog()
{
    QVERIFY( openAgentLog( AgentID( rcsc::RIGHT, 7 ), "a",
                           "1,0 1 h a 1 1 0 0 5 5 1 2 v 2 2\n"
                           "1,0 1 h b 2 1 0 0 5 5 1 2 v 1 2\n"
                           "1,0 1 h b#index 2 1 0 0 5 5 3 4 v 3 4\n"
                           "1,0 1 h c 1 1 0 0 5 5 1 2 v 2\n"
                           "1,0 1 h c#index 2 1 0 0 5 5 3 4 v 3 4\n" ) );
    std::ostringstream err;
    const auto current = [&]() {
        err.str( std::string() );
        std::streambuf * const cerr_buf = std::cerr.rdbuf( err.rdbuf() );
        const std::optional< MainData::CurrentHeatmap > result = M_main_data.getCurrentHeatmap( Options::HEATMAP_DEBUG_LOG );
        std::cerr.rdbuf( cerr_buf );
        return result;
    };

    std::optional< MainData::CurrentHeatmap > a = current();
    QVERIFY( a );
    QVERIFY( ! a->heatmap_ );
    QVERIFY2( QString::fromStdString( err.str() ).startsWith( "heatmap [a], the debug log of right 7, time 1,0: " ),
              err.str().c_str() );
    COMPARE_COLOR( render( 0 ).pixelColor( pixel( -2.5, -2.5 ) ), DrawConfig::instance().fieldBrush().color() );

    log_options().name_ = "b";
    const std::optional< MainData::CurrentHeatmap > b = current();
    QVERIFY( b && b->heatmap_ );
    QCOMPARE( QString::fromStdString( err.str() ), QString() );
    QCOMPARE( b->heatmap_->index( 1, 0 ), 4 );

    log_options().name_ = "c";
    const std::optional< MainData::CurrentHeatmap > c = current();
    QVERIFY( c && c->heatmap_ );
    QCOMPARE( QString::fromStdString( err.str() ),
              QString( "heatmap [c], the debug log of right 7, time 1,0: the index numbers are of another grid\n" ) );
    COMPARE_COLOR( render( 0 ).pixelColor( pixel( -2.5, -2.5 ) ), blended( qRgb( 255, 0, 0 ) ) );
}

/*-------------------------------------------------------------------*/
void
TestHeatmapPainter::clientAgents_data()
{
    agents_data();
}

/*-------------------------------------------------------------------*/
//! the heatmap of the debug client of an agent, whose team always attacks to
//! +x in its coordinates, as that of the debug log (S10)
void
TestHeatmapPainter::clientAgents()
{
    QFETCH( int, number );
    QFETCH( bool, reverse );
    QFETCH( QString, text );

    Options & opt = Options::instance();
    if ( reverse ) opt.toggleReverseSide();
    const AgentID agent( number > 0 ? rcsc::LEFT : rcsc::RIGHT, std::abs( number ) );
    // the cells differ from each other: 4 x 2 from (-40, -20), 10 m x 10 m
    QVERIFY( openClientFile( agent, "value", { { "1,0", "value 4 2 -40 -20 10 10 0 8 v 1 2 3 4 5 6 7 8" } } ) );

    const HeatmapColorMap colors( Options::HEATMAP_THERMO );
    const QColor ground = DrawConfig::instance().fieldBrush().color();
    const QImage image = render( 0 );
    // pixel() turns the field by Options::reverseSide()
    const double sign = ( number > 0 ? 1.0 : -1.0 );
    for ( int i = 0; i < 8; ++i )
    {
        const double x = -38.0 + 10.0 * ( i % 4 );
        const double y = -13.0 + 10.0 * ( i / 4 );
        COMPARE_COLOR( image.pixelColor( pixel( x * sign, y * sign ) ), blended( colors.color( ( i + 1 ) / 8.0 ) ) );
        COMPARE_COLOR( image.pixelColor( pixel( -x * sign, -y * sign ) ), ground );
    }

    // the point is that of the canvas
    const double canvas_sign = ( reverse ? -sign : sign );
    const std::optional< MainData::CurrentHeatmap > current = M_main_data.getCurrentHeatmap( Options::HEATMAP_DEBUG_CLIENT );
    QVERIFY( current );
    QVERIFY( current->agent_ == agent );
    QCOMPARE( HeatmapPainter::get_status_text( *current, rcsc::Vector2D( -38.0 * canvas_sign, -13.0 * canvas_sign ) ),
              QString( "value (%1): 1.000" ).arg( text ) );

    // the other agents selected, and no one. Unlike the debug logs, the
    // agent of the same number on the other side does not have it, as the
    // other data of the debug clients (S41).
    for ( const AgentID & other : { AgentID( number > 0 ? rcsc::RIGHT : rcsc::LEFT, agent.unum() ),
                                    AgentID( agent.side(), 1 ),
                                    AgentID() } )
    {
        opt.setSelectedNumber( other.side(), other.unum() );
        COMPARE_COLOR( render( 0 ).pixelColor( pixel( -38.0 * sign, -13.0 * sign ) ), ground );
        COMPARE_COLOR( render( 0 ).pixelColor( pixel( 38.0 * sign, 13.0 * sign ) ), ground );
        QVERIFY( ! M_main_data.getCurrentHeatmap( Options::HEATMAP_DEBUG_CLIENT ) );
    }
}

/*-------------------------------------------------------------------*/
//! the heatmap of the debug client in the frame drawn, without the
//! synchronization, and the last one kept (S42, S45). The data found to be
//! broken are told with the agent and the time.
void
TestHeatmapPainter::clientFrames()
{
    const AgentID agent( rcsc::LEFT, 7 );
    QVERIFY( openClientFile( agent, "value",
                             { { "1,0", "value 1 1 0 0 5 5 0 1 v 1" },
                               { "1,0", "b 1 1 0 0 5 5 0 1 v 1" },
                               { "2,0", "value 1 1 0 0 5 5 0 4 v 4" },
                               { "2,0", "b 1 1 0 0 5 5 0 1 v 1 2" } } ) );
    const HeatmapColorMap colors( Options::HEATMAP_THERMO );
    const QColor ground = DrawConfig::instance().fieldBrush().color();
    const QPoint point = pixel( 2.5, 2.5 );

    FieldCanvas canvas( M_main_data );
    // the range of all the frames
    client_options().range_ = Options::HEATMAP_RANGE_ALL;
    COMPARE_COLOR( canvas.renderFrame( 0, SIZE, 1.0 ).pixelColor( point ), blended( colors.color( 0.25 ) ) );
    COMPARE_COLOR( canvas.renderFrame( 1, SIZE, 1.0 ).pixelColor( point ), blended( colors.color( 1.0 ) ) );
    COMPARE_COLOR( canvas.renderFrame( 2, SIZE, 1.0 ).pixelColor( point ), ground );
    client_options().keeps_last_ = true;
    COMPARE_COLOR( canvas.renderFrame( 2, SIZE, 1.0 ).pixelColor( point ), blended( colors.color( 1.0 ) ) );
    client_options().keeps_last_ = false;

    // the range of the frame: the color of the maximum
    client_options().range_ = Options::HEATMAP_RANGE_FRAME;
    COMPARE_COLOR( canvas.renderFrame( 0, SIZE, 1.0 ).pixelColor( point ), blended( colors.color( 1.0 ) ) );

    // broken in the cycle 2
    client_options().name_ = "b";
    COMPARE_COLOR( canvas.renderFrame( 0, SIZE, 1.0 ).pixelColor( point ), blended( colors.color( 1.0 ) ) );
    M_main_data.setViewDataIndex( 1 );
    std::ostringstream err;
    std::streambuf * const cerr_buf = std::cerr.rdbuf( err.rdbuf() );
    const std::optional< MainData::CurrentHeatmap > b = M_main_data.getCurrentHeatmap( Options::HEATMAP_DEBUG_CLIENT );
    std::cerr.rdbuf( cerr_buf );
    M_main_data.setViewDataIndex( 0 );
    QVERIFY( b );
    QVERIFY( ! b->heatmap_ );
    QVERIFY2( QString::fromStdString( err.str() ).startsWith( "heatmap [b], the debug client of left 7, time 2,0: " ),
              err.str().c_str() );
    COMPARE_COLOR( canvas.renderFrame( 1, SIZE, 1.0 ).pixelColor( point ), ground );
}

/*-------------------------------------------------------------------*/
//! before the kick-off, the heatmap of the time with no stopped cycle is
//! drawn in the frame of the stopped cycles, as the other data of the debug
//! clients are (S42). It is not told to be the last one kept.
void
TestHeatmapPainter::clientBeforeKickOff()
{
    // the game log: the frames of the cycle 0 before the kick-off, and the cycle 1
    QStringList lines;
    {
        QFile file( QString::fromStdString( LOG ) );
        QVERIFY( file.open( QIODevice::ReadOnly ) );
        lines = QString::fromUtf8( file.readAll() ).split( '\n', Qt::SkipEmptyParts );
    }
    QStringList header;
    QStringList shows;
    for ( const QString & line : lines )
    {
        if ( line.startsWith( "(show " ) ) shows << line;
        else if ( ! line.startsWith( "(playmode " ) && ! line.startsWith( "(team " ) ) header << line;
    }
    QVERIFY( shows.size() >= 2 );
    const auto at_cycle_0 = []( QString show ) {
        return show.replace( QRegularExpression( "^\\(show [0-9]+ " ), "(show 0 " );
    };
    QTemporaryDir dir;
    const QString path = dir.path() + "/before_kick_off.rcg";
    {
        QFile file( path );
        QVERIFY( file.open( QIODevice::WriteOnly ) );
        const QStringList all = header
            + QStringList( { "(playmode 0 before_kick_off)", "(team 0 HELIOS2022 CYRUS 0 0)",
                             at_cycle_0( shows.at( 0 ) ), at_cycle_0( shows.at( 1 ) ),
                             "(playmode 1 kick_off_l)", "(team 1 HELIOS2022 CYRUS 0 0)", shows.at( 0 ) } );
        file.write( all.join( '\n' ).toUtf8() + '\n' );
    }

    // the frames: 0,0 and 0,1 before the kick-off, and 1,0
    MainData main_data;
    QVERIFY( main_data.openRCG( QFile::encodeName( path ).toStdString() ) );
    QCOMPARE( main_data.viewHolder().monitorViewCont().size(), std::size_t( 3 ) );
    main_data.setViewDataIndex( 1 );
    QCOMPARE( main_data.getCurrentViewData()->time(), rcsc::GameTime( 0, 1 ) );
    QCOMPARE( main_data.getCurrentViewData()->playmode(), rcsc::PM_BeforeKickOff );

    // as rcsc::DebugClient sends it before the kick-off
    main_data.receiveDebugClientPacket( "(debug-heatmap 0,0 (l 7) c 1 1 0 0 5 5 0 1 v 1)" );
    QCOMPARE( client_options().name_, std::string( "c" ) );
    Options::instance().setSelectedNumber( rcsc::LEFT, 7 );
    file_options().is_shown_ = false;
    const std::optional< MainData::CurrentHeatmap > current = main_data.getCurrentHeatmap( Options::HEATMAP_DEBUG_CLIENT );
    QVERIFY( current );
    QCOMPARE( *current->time_, rcsc::GameTime( 0, 0 ) );

    FieldCanvas canvas( main_data );
    const QColor color = blended( HeatmapColorMap( Options::HEATMAP_THERMO ).color( 1.0 ) );
    const QImage without = canvas.renderFrame( 1, SIZE, 1.0 );
    COMPARE_COLOR( without.pixelColor( pixel( 2.5, 2.5 ) ), color );
    COMPARE_COLOR( canvas.renderFrame( 0, SIZE, 1.0 ).pixelColor( pixel( 2.5, 2.5 ) ), color );
    // not in the cycle 1
    COMPARE_COLOR( canvas.renderFrame( 2, SIZE, 1.0 ).pixelColor( pixel( 2.5, 2.5 ) ), DrawConfig::instance().fieldBrush().color() );

    // the legend: without the time of the one kept
    client_options().has_legend_ = true;
    const QRect area = changed_area( without, canvas.renderFrame( 1, SIZE, 1.0 ) );
    QImage device( 1, 1, QImage::Format_ARGB32_Premultiplied );
    QPainter painter( &device );
    painter.setFont( DrawConfig::instance().measureFont() );
    const QFontMetrics metrics = painter.fontMetrics();
    const int space = metrics.horizontalAdvance( QStringLiteral( " " ) ) * 2;
    const int bar_width = std::clamp( SIZE.width() / 6, 60, 240 );
    QCOMPARE( area.width(), metrics.horizontalAdvance( QStringLiteral( "c (left 7)" ) ) + metrics.horizontalAdvance( QStringLiteral( "0" ) )
              + bar_width + metrics.horizontalAdvance( QStringLiteral( "1" ) ) + space * 5 );
}

/*-------------------------------------------------------------------*/
//! the heatmaps of the three sources, each with its own options: that of the
//! debug client is drawn on that of the debug log, which is drawn on that of
//! the file (D11)
void
TestHeatmapPainter::allSources()
{
    const AgentID agent( rcsc::LEFT, 7 );
    QVERIFY( openClientFile( agent, "c", { { "1,0", "c 3 1 -30 -10 10 10 0 2 v 1 2 2" } } ) );
    QVERIFY( openAgentLog( agent, "value", "1,0 262144 h value 2 1 -20 -10 10 10 0 2 v 1 2\n" ) );
    QVERIFY( openLines( "* 0 h a 2 1 -10 -10 10 10 0 4 v 4 2\n" ) );
    file_options().is_shown_ = true;
    log_options().colors_ = Options::HEATMAP_INFERNO;
    client_options().colors_ = Options::HEATMAP_RED;

    const HeatmapColorMap thermo( Options::HEATMAP_THERMO );
    const HeatmapColorMap inferno( Options::HEATMAP_INFERNO );
    const HeatmapColorMap red( Options::HEATMAP_RED );
    const QPoint client_only = pixel( -25.0, -5.0 ); // 1 in 0 to 2
    const QPoint on_log = pixel( -15.0, -5.0 ); // 2 in 0 to 2, on 1 in 0 to 2
    const QPoint on_both = pixel( -5.0, -5.0 ); // 2 in 0 to 2, on 2 in 0 to 2, on 4 in 0 to 4

    FieldCanvas canvas( M_main_data );
    QImage image = canvas.renderFrame( 0, SIZE, 1.0 );
    COMPARE_COLOR( image.pixelColor( client_only ), blended( red.color( 0.5 ) ) );
    COMPARE_COLOR( image.pixelColor( on_log ), blended( red.color( 1.0 ), blended( inferno.color( 0.5 ) ) ) );
    COMPARE_COLOR( image.pixelColor( on_both ),
                   blended( red.color( 1.0 ), blended( inferno.color( 1.0 ), blended( thermo.color( 1.0 ) ) ) ) );

    client_options().is_shown_ = false;
    image = canvas.renderFrame( 0, SIZE, 1.0 );
    COMPARE_COLOR( image.pixelColor( client_only ), DrawConfig::instance().fieldBrush().color() );
    COMPARE_COLOR( image.pixelColor( on_both ), blended( inferno.color( 1.0 ), blended( thermo.color( 1.0 ) ) ) );
    client_options().is_shown_ = true;

    // each of them is decoded once, though the others are asked for between them (S24)
    const std::optional< MainData::CurrentHeatmap > first = M_main_data.getCurrentHeatmap( Options::HEATMAP_DEBUG_CLIENT );
    const std::optional< MainData::CurrentHeatmap > of_file = M_main_data.getCurrentHeatmap( Options::HEATMAP_FILE );
    const std::optional< MainData::CurrentHeatmap > of_log = M_main_data.getCurrentHeatmap( Options::HEATMAP_DEBUG_LOG );
    const std::optional< MainData::CurrentHeatmap > second = M_main_data.getCurrentHeatmap( Options::HEATMAP_DEBUG_CLIENT );
    QVERIFY( first && first->heatmap_ && of_file && of_file->heatmap_ && of_log && of_log->heatmap_ && second );
    QVERIFY( first->heatmap_ == second->heatmap_ );
    QVERIFY( first->heatmap_ != of_file->heatmap_ );
    QVERIFY( first->heatmap_ != of_log->heatmap_ );
}

/*-------------------------------------------------------------------*/
//! the legends of the three sources are piled up from the bottom, in the
//! order of the sources (S28)
void
TestHeatmapPainter::legendsOfAllSources()
{
    const AgentID agent( rcsc::LEFT, 7 );
    QVERIFY( openClientFile( agent, "c", { { "1,0", "c 1 1 -30 -10 10 10 0 1 v 1" } } ) );
    QVERIFY( openAgentLog( agent, "value", "1,0 262144 h value 1 1 -20 -10 10 10 0 1 v 1\n" ) );
    QVERIFY( openLines( "* 0 h a 1 1 -10 -10 10 10 0 1 v 1\n" ) );
    file_options().is_shown_ = true;
    log_options().colors_ = Options::HEATMAP_INFERNO;
    client_options().colors_ = Options::HEATMAP_RED;
    const QImage without = render( 0 );
    const auto draw = [&]( const bool of_file, const bool of_log, const bool of_client ) {
        file_options().has_legend_ = of_file;
        log_options().has_legend_ = of_log;
        client_options().has_legend_ = of_client;
        return render( 0 );
    };
    // whether the color of the maximum is in the color bar on the row
    const auto is_drawn = [&]( const QImage & image, const int y, const Options::HeatmapColors colors ) {
        const QColor color = blended( HeatmapColorMap( colors ).color( 1.0 ) );
        for ( int x = SIZE.width() / 2; x < SIZE.width(); ++x )
        {
            if ( is_same( image.pixelColor( x, y ), color ) ) return true;
        }
        return false;
    };

    const QImage of_file = draw( true, false, false );
    const QRect area = changed_area( without, of_file );
    const int y = area.center().y();
    const int step = area.height() + 4;
    // that of the client comes to the bottom without the others
    const QImage of_client = draw( false, false, true );
    QCOMPARE( changed_area( without, of_client ).bottom(), area.bottom() );
    QVERIFY( is_drawn( of_client, y, Options::HEATMAP_RED ) );
    // on that of the log
    const QImage on_log = draw( false, true, true );
    QCOMPARE( changed_area( without, on_log ).top(), area.top() - step );
    QVERIFY( is_drawn( on_log, y, Options::HEATMAP_INFERNO ) );
    QVERIFY( is_drawn( on_log, y - step, Options::HEATMAP_RED ) );

    const QImage all = draw( true, true, true );
    const QRect area_of_all = changed_area( without, all );
    QCOMPARE( area_of_all.bottom(), area.bottom() );
    QCOMPARE( area_of_all.top(), area.top() - step * 2 );
    QVERIFY( is_drawn( all, y, Options::HEATMAP_THERMO ) );
    QVERIFY( is_drawn( all, y - step, Options::HEATMAP_INFERNO ) );
    QVERIFY( is_drawn( all, y - step * 2, Options::HEATMAP_RED ) );
    QVERIFY( ! is_drawn( all, y - step * 2, Options::HEATMAP_INFERNO ) );
    // those of the others are not moved
    QCOMPARE( all.copy( area ), of_file.copy( area ) );
}

/*-------------------------------------------------------------------*/
void
TestHeatmapPainter::legend_data()
{
    QTest::addColumn< int >( "colors" );
    QTest::addColumn< double >( "fade" );

    QTest::newRow( "thermo" ) << int( Options::HEATMAP_THERMO ) << 0.0;
    QTest::newRow( "red, faded" ) << int( Options::HEATMAP_RED ) << 0.5;
    QTest::newRow( "blue and red" ) << int( Options::HEATMAP_BLUE_RED ) << 0.0;
}

/*-------------------------------------------------------------------*/
//! at the right bottom, with the colors as they are seen on the ground, above the lines (S28)
void
TestHeatmapPainter::legend()
{
    QFETCH( int, colors );
    QFETCH( double, fade );

    Options::HeatmapOptions & opt = file_options();
    opt.colors_ = static_cast< Options::HeatmapColors >( colors );
    opt.fade_ = fade;

    const HeatmapColorMap color_map( opt.colors_ );
    const QColor ground = DrawConfig::instance().fieldBrush().color();
    const int bar_width = 200; // 1/6 of the width of the canvas
    const auto expected = [&]( const int x ) {
        const double rate = x / ( bar_width - 1.0 );
        if ( colors == Options::HEATMAP_BLUE_RED ) return blended( color_map.color( rate ) );
        const QColor full = blended( color_map.color( rate ) );
        const double opacity = ( x == 0 ? 0.0 : rate < fade ? rate / fade : 1.0 );
        const auto blend = [&]( const int over, const int under ) {
            return static_cast< int >( std::lround( over * opacity + under * ( 1.0 - opacity ) ) );
        };
        return QColor( blend( full.red(), ground.red() ), blend( full.green(), ground.green() ), blend( full.blue(), ground.blue() ) );
    };
    const auto check_bar = [&]( const QImage & image, const QRect & area ) {
        const int y = area.center().y();
        int right = area.right();
        while ( right > area.left() && ! is_same( image.pixelColor( right, y ), expected( bar_width - 1 ) ) ) --right;
        const int left = right - bar_width + 1;
        QVERIFY( left > area.left() );
        for ( int x = 0; x < bar_width; x += 7 )
        {
            COMPARE_COLOR( image.pixelColor( left + x, y ), expected( x ) );
        }
    };

    const QImage without = render( 0 );
    opt.has_legend_ = true;
    const QImage with = render( 0 );
    const QRect area = changed_area( without, with );
    QCOMPARE( area.right(), SIZE.width() - 5 );
    QCOMPARE( area.bottom(), SIZE.height() - 5 );
    QVERIFY2( area.height() >= 12 && area.height() <= 40, qPrintable( QString::number( area.height() ) ) );
    check_bar( with, area );
    if ( QTest::currentTestFailed() ) return;

    // the touch line passes under the color bar
    const double scale = 20.0;
    zoom( scale, 0.0, 34.0 - ( area.center().y() + 0.5 - SIZE.height() / 2 ) / scale );
    const QImage zoomed = render( 0 );
    opt.has_legend_ = false;
    COMPARE_COLOR( render( 0 ).pixelColor( area.center() ), QColor( Qt::white ) );
    check_bar( zoomed, area );
}

/*-------------------------------------------------------------------*/
//! the name, its time if it is not that of the frame, the minimum and the maximum, by their widths
void
TestHeatmapPainter::legendTexts()
{
    QVERIFY( openLines( "* 0 h whole 2 1 -20 -10 10 10 -1.25 100000 v -1.25 100000\n"
                        "2,0 0 h time 2 1 -20 -10 10 10 0 1 v 0 1\n"
                        "* 0 h name_that_is_very_long_name_that_is_very_long_name_that_is_very 2 1 -20 -10 10 10 0 1 v 0 1\n" ) );
    file_options().keeps_last_ = true;

    QImage device( 1, 1, QImage::Format_ARGB32_Premultiplied );
    QPainter painter( &device );
    painter.setFont( DrawConfig::instance().measureFont() );
    const QFontMetrics metrics = painter.fontMetrics();

    // the width on the left of the color bar, and that on the right
    const auto widths = [&]( Options::HeatmapOptions & opt, const std::string & name, const int index, const QSize & size ) {
        FieldCanvas canvas( M_main_data );
        opt.name_ = name;
        opt.has_legend_ = false;
        const QImage without = canvas.renderFrame( index, size, 1.0 );
        opt.has_legend_ = true;
        const QImage with = canvas.renderFrame( index, size, 1.0 );
        const QRect area = changed_area( without, with );
        int right = area.right();
        while ( right > area.left() && ! is_same( with.pixelColor( right, area.center().y() ), blended( qRgb( 255, 0, 0 ) ) ) ) --right;
        const int bar_width = std::clamp( size.width() / 6, 60, 240 );
        return QPoint( right - bar_width + 1 - area.left(), area.right() - right );
    };
    const auto expected = [&]( const QString & title, const QString & min, const QString & max ) {
        const int space = metrics.horizontalAdvance( QStringLiteral( " " ) ) * 2;
        return QPoint( space * 3 + metrics.horizontalAdvance( title ) + metrics.horizontalAdvance( min ),
                       space * 2 + metrics.horizontalAdvance( max ) );
    };
    QCOMPARE( widths( file_options(), "whole", 2, SIZE ), expected( "whole", "-1.25", "1e+05" ) );
    QCOMPARE( widths( file_options(), "time", 1, SIZE ), expected( "time", "0", "1" ) );
    QCOMPARE( widths( file_options(), "time", 2, SIZE ), expected( "time (2)", "0", "1" ) );

    // a long name is cut, and the legend is in a small canvas
    const std::string long_name = "name_that_is_very_long_name_that_is_very_long_name_that_is_very";
    const QSize small( 320, 240 );
    const QString cut_name = metrics.elidedText( QString::fromStdString( long_name ), Qt::ElideRight, small.width() / 4 );
    QVERIFY( cut_name.size() < int( long_name.size() ) );
    QCOMPARE( widths( file_options(), long_name, 0, small ), expected( cut_name, "0", "1" ) );

    // the agent that wrote it
    QVERIFY( openAgentLog( AgentID( rcsc::RIGHT, 7 ), "agent", "1,0 1 h agent 2 1 -20 -10 10 10 0 1 v 0 1\n" ) );
    QCOMPARE( widths( log_options(), "agent", 0, SIZE ), expected( "agent (right 7)", "0", "1" ) );
}

/*-------------------------------------------------------------------*/
void
TestHeatmapPainter::border_data()
{
    QTest::addColumn< QByteArray >( "grid" ); // COLS ROWS LEFT TOP WIDTH HEIGHT
    QTest::addColumn< bool >( "reverse" );
    QTest::addColumn< QRectF >( "border" ); // on the canvas, or empty: no border

    const QRectF none;
    QTest::newRow( "a part" ) << QByteArray( "2 1 -30 -20 10 5" ) << false << QRectF( QPointF( -30, -20 ), QPointF( -10, -15 ) );
    QTest::newRow( "a part, reversed" ) << QByteArray( "2 1 -30 -20 10 5" ) << true << QRectF( QPointF( 10, 15 ), QPointF( 30, 20 ) );
    QTest::newRow( "the right half" ) << QByteArray( "2 1 3 -33 24 66" ) << false << QRectF( QPointF( 3, -33 ), QPointF( 51, 33 ) );
    QTest::newRow( "the center" ) << QByteArray( "2 4 -52 -18 52 9" ) << false << QRectF( QPointF( -52, -18 ), QPointF( 52, 18 ) );
    QTest::newRow( "the pitch" ) << QByteArray( "2 1 -52.5 -34 52.5 68" ) << false << none;
    QTest::newRow( "larger than the pitch" ) << QByteArray( "2 1 -60 -40 60 80" ) << false << none;
    // the ends of the cells do not have to be on the lines of the pitch
    QTest::newRow( "26 x 17 cells of 4 m" ) << QByteArray( "26 17 -52 -34 4 4" ) << false << none;
    QTest::newRow( "24 x 17 cells of 4 m" ) << QByteArray( "24 17 -48 -34 4 4" ) << false << QRectF( QPointF( -48, -34 ), QPointF( 48, 34 ) );
    QTest::newRow( "24 x 16 cells of 4 m" ) << QByteArray( "24 16 -48 -32 4 4" ) << false << QRectF( QPointF( -48, -32 ), QPointF( 48, 32 ) );
}

/*-------------------------------------------------------------------*/
//! the border of the grid that covers a part of the pitch (S30)
void
TestHeatmapPainter::border()
{
    QFETCH( QByteArray, grid );
    QFETCH( bool, reverse );
    QFETCH( QRectF, border );

    const QList< QByteArray > size = grid.split( ' ' );
    const int count = size[0].toInt() * size[1].toInt();
    QVERIFY( openLines( "* 0 h a " + grid + " 0 1 v" + QByteArray( " 1" ).repeated( count ) + "\n" ) );
    Options & opt = Options::instance();
    if ( reverse ) opt.toggleReverseSide();

    const QImage without = render( 0 );
    file_options().has_border_ = true;
    const QImage with = render( 0 );
    if ( border.isEmpty() )
    {
        QVERIFY( with == without );
        return;
    }

    const QRect area = changed_area( without, with );
    if ( reverse ) opt.toggleReverseSide(); // the area is given on the canvas
    const QPoint left_top = pixel( border.left(), border.top() );
    const QPoint right_bottom = pixel( border.right(), border.bottom() );
    // the dashes do not start at all of the corners
    QVERIFY2( ( area.topLeft() - left_top ).manhattanLength() <= 6,
              qPrintable( QString( "%1 %2, not %3 %4" ).arg( area.left() ).arg( area.top() ).arg( left_top.x() ).arg( left_top.y() ) ) );
    QVERIFY2( ( area.bottomRight() - right_bottom ).manhattanLength() <= 6,
              qPrintable( QString( "%1 %2, not %3 %4" ).arg( area.right() ).arg( area.bottom() ).arg( right_bottom.x() ).arg( right_bottom.y() ) ) );
    // white, and only a line
    int changed = 0;
    for ( int y = area.top(); y <= area.bottom(); ++y )
    {
        for ( int x = area.left(); x <= area.right(); ++x )
        {
            if ( with.pixel( x, y ) == without.pixel( x, y ) ) continue;
            ++changed;
            QCOMPARE( with.pixelColor( x, y ), QColor( Qt::white ) );
        }
    }
    const int around = ( area.width() + area.height() ) * 2;
    QVERIFY2( around / 4 < changed && changed < around, qPrintable( QString( "%1 of %2" ).arg( changed ).arg( around ) ) );
}

/*-------------------------------------------------------------------*/
void
TestHeatmapPainter::cellTexts_data()
{
    QTest::addColumn< bool >( "numbers" );
    QTest::addColumn< bool >( "values" );
    QTest::addColumn< bool >( "index" ); // whether the index numbers were written
    QTest::addColumn< int >( "decimals" );
    QTest::addColumn< bool >( "reverse" );
    QTest::addColumn< QStringList >( "texts" );

    // 16 nan 2.345 / -0.0001 -0.5 20: black on 16, and white on 20
    QTest::newRow( "values" ) << false << true << false << 3 << false
                              << QStringList( { "16.000", "", "2.345", "0.000", "-0.500", "20.000" } );
    QTest::newRow( "values, 1 decimal place" ) << false << true << false << 1 << false
                                               << QStringList( { "16.0", "", "2.3", "0.0", "-0.5", "20.0" } );
    QTest::newRow( "values with the index numbers" ) << false << true << true << 1 << false
                                                     << QStringList( { "16.0", "", "2.3", "0.0", "-0.5", "20.0" } );
    QTest::newRow( "numbers" ) << true << false << false << 3 << false
                               << QStringList( { "0", "1", "2", "3", "4", "5" } );
    QTest::newRow( "both" ) << true << true << false << 2 << false
                            << QStringList( { "0:16.00", "1", "2:2.35", "3:0.00", "4:-0.50", "5:20.00" } );
    QTest::newRow( "index numbers" ) << true << false << true << 3 << false
                                     << QStringList( { "7", "8", "", "10", "-11", "120" } );
    QTest::newRow( "index numbers and values" ) << true << true << true << 1 << false
                                                << QStringList( { "7:16.0", "8", "2.3", "10:0.0", "-11:-0.5", "120:20.0" } );
    QTest::newRow( "both, reversed" ) << true << true << false << 1 << true
                                      << QStringList( { "0:16.0", "1", "2:2.3", "3:0.0", "4:-0.5", "5:20.0" } );
}

/*-------------------------------------------------------------------*/
//! the texts at the centers of the cells, black or white (S29)
void
TestHeatmapPainter::cellTexts()
{
    QFETCH( bool, numbers );
    QFETCH( bool, values );
    QFETCH( bool, index );
    QFETCH( int, decimals );
    QFETCH( bool, reverse );
    QFETCH( QStringList, texts );

    QByteArray lines = "* 0 h a 3 2 -30 -20 10 5 -0.5 20 v 16 nan 2.345 -0.0001 -0.5 20\n";
    if ( index ) lines += "* 0 h a#index 3 2 -30 -20 10 5 -11 120 v 7 8 nan 10 -11 120\n";
    QVERIFY( openLines( lines ) );

    Options & opt = Options::instance();
    if ( reverse ) opt.toggleReverseSide();
    zoom( 38.0, -15.0, -15.0 ); // all the cells, 380 x 190 pixels
    const QImage without = render( 0 );
    file_options().has_numbers_ = numbers;
    file_options().has_values_ = values;
    file_options().decimals_ = decimals;
    const QImage with = render( 0 );

    // the luminance of WCAG 2
    const auto luminance = []( const QColor & c ) {
        const auto linear = []( const double v ) { return ( v <= 0.04045 ? v / 12.92 : std::pow( ( v + 0.055 ) / 1.055, 2.4 ) ); };
        return 0.2126 * linear( c.redF() ) + 0.7152 * linear( c.greenF() ) + 0.0722 * linear( c.blueF() );
    };

    QImage expected = without;
    M_main_data.updateViewState( SIZE.width(), SIZE.height() );
    {
        QPainter painter( &expected );
        painter.setFont( DrawConfig::instance().debugLogMessageFont() );
        for ( int i = 0; i < 6; ++i )
        {
            const double left = -30.0 + ( i % 3 ) * 10.0;
            const double top = -20.0 + ( i / 3 ) * 5.0;
            const QRectF cell = QRectF( QPointF( opt.screenX( left ), opt.screenY( top ) ),
                                        QPointF( opt.screenX( left + 10.0 ), opt.screenY( top + 5.0 ) ) ).normalized();
            const double base = luminance( without.pixelColor( cell.center().toPoint() ) );
            painter.setPen( ( base + 0.05 ) / 0.05 > 1.05 / ( base + 0.05 ) ? Qt::black : Qt::white );
            painter.drawText( cell, Qt::AlignCenter, texts[i] );
        }
    }
    const QRect differs = changed_area( with, expected );
    QVERIFY2( differs.isEmpty(),
              qPrintable( QString( "from (%1, %2) to (%3, %4)" )
                          .arg( differs.left() ).arg( differs.top() ).arg( differs.right() ).arg( differs.bottom() ) ) );
    QVERIFY( with != without );
}

/*-------------------------------------------------------------------*/
//! all of the texts, or none: they are not written if the longest one is larger than a cell
void
TestHeatmapPainter::textsThatDoNotFit()
{
    const auto are_written = [&]() {
        file_options().has_values_ = false;
        const QImage without = render( 0 );
        file_options().has_values_ = true;
        return render( 0 ) != without;
    };

    QVERIFY( openLines( "* 0 h a 3 1 -30 -20 2 2 1 3 v 1 2 3\n" ) );
    QVERIFY( ! are_written() ); // about 11 pixels / m
    zoom( 30.0, -27.0, -19.0 );
    QVERIFY( are_written() );
    // "1.000" would fit
    QVERIFY( openLines( "* 0 h a 3 1 -30 -20 2 2 -1000000 3 v 1 2 -1000000\n" ) );
    QVERIFY( ! are_written() );
    // the height
    QVERIFY( openLines( "* 0 h a 3 1 -30 -20 2 0.2 1 3 v 1 2 3\n" ) );
    QVERIFY( ! are_written() );

    // a cell larger than the canvas, far from the corner of a fine grid
    rcsc::Heatmap heatmap( "a", rcsc::Rect2D( rcsc::Vector2D( -55.0, -36.5 ), rcsc::Size2D( 110.0, 73.0 ) ), 0.25, 0.25 );
    heatmap.setValue( rcsc::Vector2D( 47.1, 27.1 ), 1.0 );
    QVERIFY( openLines( QByteArray::fromStdString( "* 0 h " + heatmap.encode() + "\n" ) ) );
    zoom( 5000.0, 47.125, 27.125 );
    QVERIFY( are_written() );
    zoom( 5000.0, 47.375, 27.125 ); // no value
    QVERIFY( ! are_written() );
}

/*-------------------------------------------------------------------*/
//! the cell at a point, for the status bar
void
TestHeatmapPainter::statusText()
{
    Options::HeatmapOptions & opt = file_options();
    const auto text = [&]( const double x, const double y ) {
        const std::optional< MainData::CurrentHeatmap > current = M_main_data.getCurrentHeatmap( Options::HEATMAP_FILE );
        return ( current
                 ? HeatmapPainter::get_status_text( *current, rcsc::Vector2D( x, y ) )
                 : QStringLiteral( "no heatmap" ) );
    };
    const QByteArray values = "* 0 h a 3 2 -30 -20 10 5 -0.5 20 v 1 nan 2.345 -0.0001 -0.5 20\n";
    QVERIFY( openLines( values ) );
    QCOMPARE( text( -25.0, -17.0 ), QString( "a: 1.000" ) );
    QCOMPARE( text( -15.0, -17.0 ), QString( "a: -" ) );
    QCOMPARE( text( -5.0, -12.0 ), QString( "a: 20.000" ) );
    QCOMPARE( text( -31.0, -17.0 ), QString() );
    QCOMPARE( text( -5.0, -9.0 ), QString() );
    // too small for the decimal places
    QCOMPARE( text( -25.0, -12.0 ), QString( "a: -0.0001" ) );

    opt.decimals_ = 1;
    QCOMPARE( text( -5.0, -17.0 ), QString( "a: 2.3" ) );
    opt.has_numbers_ = true;
    QCOMPARE( text( -5.0, -17.0 ), QString( "a: 2:2.3" ) );
    QCOMPARE( text( -15.0, -17.0 ), QString( "a: 1:-" ) );

    // the index numbers are shown even if they are not on the field
    opt.has_numbers_ = false;
    QVERIFY( openLines( values + "* 0 h a#index 3 2 -30 -20 10 5 -11 120 v 7 8 nan 10 -11 120\n" ) );
    QCOMPARE( text( -15.0, -12.0 ), QString( "a: -11:-0.5" ) );
    QCOMPARE( text( -5.0, -17.0 ), QString( "a: 2.3" ) );

    // the point is that of the canvas: the cell drawn there
    Options::instance().toggleReverseSide();
    QCOMPARE( text( 25.0, 17.0 ), QString( "a: 7:1.0" ) );
    QCOMPARE( text( -25.0, -17.0 ), QString() );
}

/*-------------------------------------------------------------------*/
//! the lines of the field are not changed by the heatmap (S5)
void
TestHeatmapPainter::underLines()
{
    QVERIFY( openLines( "* 0 h a 2 1 -60 -40 60 80 1 2 v 1.5 2\n" ) );

    const QImage image = render( 0 );
    file_options().name_ = "unknown";
    const QImage without = render( 0 );

    const QColor ground = DrawConfig::instance().fieldBrush().color();
    int lines = 0;
    for ( int y = 0; y < image.height(); ++y )
    {
        for ( int x = 0; x < image.width(); ++x )
        {
            if ( without.pixelColor( x, y ) == ground )
            {
                QVERIFY( image.pixelColor( x, y ) != ground );
            }
            else
            {
                ++lines;
                QCOMPARE( image.pixelColor( x, y ), without.pixelColor( x, y ) );
            }
        }
    }
    QVERIFY2( lines > 1000, qPrintable( QString::number( lines ) ) );
}

/*-------------------------------------------------------------------*/
//! without a game log: only the heatmap of the whole game
void
TestHeatmapPainter::withoutLog()
{
    MainData main_data;
    std::string error;
    QVERIFY( main_data.openHeatmap( HEATMAPS, &error ) );
    FieldCanvas canvas( main_data );
    COMPARE_COLOR( canvas.renderFrame( 0, SIZE, 1.0 ).pixelColor( pixel( -5.0, -5.0 ) ),
                   blended( qRgb( 255, 0, 0 ) ) );
    file_options().name_ = "frame";
    COMPARE_COLOR( canvas.renderFrame( 0, SIZE, 1.0 ).pixelColor( pixel( 17.5, 12.5 ) ),
                   DrawConfig::instance().fieldBrush().color() );
}

/*-------------------------------------------------------------------*/
//! the data found to be broken when it is drawn: nothing is drawn, and the others are
void
TestHeatmapPainter::brokenData()
{
    QVERIFY( openLines( "1 0 h a 1 1 0 0 5 5 1 2 v 2\n"
                        "2 0 h a 1 1 0 0 5 5 1 2 v 2 2\n"
                        "4 0 h a 1 1 0 0 5 5 1 2 v 2\n"
                        // the index numbers of another grid, and broken ones: the values are drawn
                        "* 0 h b 1 1 0 0 5 5 1 2 v 2\n"
                        "* 0 h b#index 2 1 0 0 5 5 1 2 v 1 2\n"
                        "* 0 h c 1 1 0 0 5 5 1 2 v 2\n"
                        "* 0 h c#index 1 1 0 0 5 5 1 2 v 1 2\n" ) );

    FieldCanvas canvas( M_main_data );
    const QPoint p = pixel( 2.5, 2.5 );
    COMPARE_COLOR( canvas.renderFrame( 0, SIZE, 1.0 ).pixelColor( p ), blended( qRgb( 255, 0, 0 ) ) );
    COMPARE_COLOR( canvas.renderFrame( 1, SIZE, 1.0 ).pixelColor( p ), DrawConfig::instance().fieldBrush().color() );
    COMPARE_COLOR( canvas.renderFrame( 2, SIZE, 1.0 ).pixelColor( p ), blended( qRgb( 255, 0, 0 ) ) );
    for ( const char * name : { "b", "c" } )
    {
        file_options().name_ = name;
        COMPARE_COLOR( canvas.renderFrame( 0, SIZE, 1.0 ).pixelColor( p ), blended( qRgb( 255, 0, 0 ) ) );
    }
}

/*-------------------------------------------------------------------*/
/*!
  File > Open Heatmap..., and --heatmap-file and --heatmap (read by
  MainWindow::init()): the field is drawn again with the heatmap
*/
void
TestHeatmapPainter::mainWindow()
{
    Options & opt = Options::instance();
    file_options().name_.clear();
    opt.setHeatmapFile( "" );

    MainWindow window;
    window.init();
    window.show();
    QVERIFY( QTest::qWaitForWindowExposed( &window ) );
    FieldCanvas * canvas = window.findChild< FieldCanvas * >();
    QAction * action = window.findChild< QAction * >( "open_heatmap" );
    QVERIFY( canvas && action );
    QCOMPARE( action->text(), QString( "Open Heatmap..." ) );
    const QImage none = canvas->grab().toImage();

    // choose the file by its name in the dialog
    const auto open = [&]( const std::string & path ) {
        ModalCloser closer;
        closer.setHandler( QStringLiteral( "QFileDialog" ),
                           [&]( QWidget * w )
                             {
                                 QLineEdit * name = w->findChild< QLineEdit * >( QStringLiteral( "fileNameEdit" ) );
                                 if ( ! name )
                                 {
                                     w->close();
                                     return;
                                 }
                                 name->setText( QString::fromStdString( path ) );
                                 QMetaObject::invokeMethod( w, "accept", Qt::DirectConnection );
                             } );
        action->trigger();
        return closer.messages();
    };
    QCOMPARE( open( HEATMAPS ), QStringList() );
    QCOMPARE( file_options().name_, std::string( "whole" ) );
    QCOMPARE( opt.heatmapFile(), HEATMAPS );
    const QImage whole = canvas->grab().toImage();
    QVERIFY( whole != none );

    // a file that is not of heatmaps: told, and the heatmap is kept
    const QStringList messages = open( LOG );
    QCOMPARE( messages.size(), 1 );
    QVERIFY2( messages.front().contains( "Failed to read [" ), qPrintable( messages.front() ) );
    QCOMPARE( opt.heatmapFile(), HEATMAPS );
    QVERIFY( canvas->grab().toImage() == whole );

    // the options of the command line
    file_options().name_ = "numbers";
    {
        MainWindow another;
        ModalCloser closer;
        another.init();
        QCOMPARE( closer.messages(), QStringList() );
        QCOMPARE( file_options().name_, std::string( "numbers" ) );
    }
    file_options().name_ = "unknown";
    {
        MainWindow another;
        ModalCloser closer;
        another.init();
        QCOMPARE( closer.messages(), QStringList( "The heatmap [unknown] is not in the file. [whole] is drawn." ) );
        QCOMPARE( file_options().name_, std::string( "whole" ) );
    }
    opt.setHeatmapFile( "" );
}

SOCCERWINDOW2_GUI_TEST_MAIN( TestHeatmapPainter )
#include "test_heatmap_painter.moc"
