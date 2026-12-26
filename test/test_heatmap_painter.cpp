// -*-c++-*-

/*!
  \file test_heatmap_painter.cpp
  \brief unit test of drawing the heatmaps
  (docs/plan/2026-12-25-00_heatmap.md 4.2, 4.3, S4, S5, S8, S10, S24, S27 to S30)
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
#include <optional>
#include <string>

#ifndef SOCCERWINDOW2_TEST_DATA_DIR
#error "SOCCERWINDOW2_TEST_DATA_DIR is not defined."
#endif

namespace {

const std::string LOG = SOCCERWINDOW2_TEST_DATA_DIR "/head_v5.rcg"; // the cycles 1, 2 and 4
const std::string HEATMAPS = SOCCERWINDOW2_TEST_DATA_DIR "/heatmap_python.txt";
const QSize SIZE( 1200, 800 );
constexpr double OPACITY = 0.6;

//! the color of the ground under a heatmap color of OPACITY
QColor
blended( const QRgb color )
{
    const QColor ground = DrawConfig::instance().fieldBrush().color();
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

    // the defaults (D4, D5, S8, S27 to S30)
    QVERIFY( opt.showHeatmap() );
    QCOMPARE( opt.heatmapColors(), Options::HEATMAP_INFERNO );
    QCOMPARE( opt.heatmapOpacity(), 0.8 );
    QCOMPARE( opt.heatmapFade(), 0.25 );
    QVERIFY( ! opt.heatmapSmooth() );
    QCOMPARE( opt.heatmapRange(), Options::HEATMAP_RANGE_ALL );
    QVERIFY( ! opt.heatmapKeepLast() );
    QVERIFY( opt.showHeatmapLegend() );
    QVERIFY( opt.showHeatmapBorder() );
    QVERIFY( ! opt.showHeatmapValues() );
    QVERIFY( ! opt.showHeatmapNumbers() );
    QCOMPARE( opt.heatmapDecimals(), 3 );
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
    opt.setHeatmapColors( Options::HEATMAP_THERMO );
    opt.setHeatmapOpacity( OPACITY );
    opt.setHeatmapFade( 0.0 );
    // only the cells
    opt.setHeatmapSmooth( false );
    opt.setHeatmapRange( Options::HEATMAP_RANGE_ALL );
    opt.setHeatmapKeepLast( false );
    opt.setShowHeatmapLegend( false );
    opt.setShowHeatmapBorder( false );
    opt.setShowHeatmapValues( false );
    opt.setShowHeatmapNumbers( false );
    opt.setHeatmapDecimals( 3 );
    opt.setHeatmapName( "whole" );
    std::string error;
    QVERIFY2( M_main_data.openHeatmap( HEATMAPS, &error ), error.c_str() );
    QCOMPARE( opt.heatmapName(), std::string( "whole" ) );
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
    Options::instance().setHeatmapName( "frame" ); // -1 to 3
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
    Options & opt = Options::instance();
    FieldCanvas canvas( M_main_data );
    const QPoint whole = pixel( -5.0, -5.0 ); // 6, the maximum
    const QPoint numbers = pixel( 0.5, 0.5 ); // 2, the maximum
    COMPARE_COLOR( canvas.renderFrame( 0, SIZE, 1.0 ).pixelColor( whole ), blended( qRgb( 255, 0, 0 ) ) );

    opt.setHeatmapColors( Options::HEATMAP_INFERNO );
    COMPARE_COLOR( canvas.renderFrame( 0, SIZE, 1.0 ).pixelColor( whole ),
                   blended( HeatmapColorMap( Options::HEATMAP_INFERNO ).color( 1.0 ) ) );

    opt.setHeatmapOpacity( 1.0 );
    COMPARE_COLOR( canvas.renderFrame( 0, SIZE, 1.0 ).pixelColor( whole ),
                   QColor( HeatmapColorMap( Options::HEATMAP_INFERNO ).color( 1.0 ) ) );
    opt.setHeatmapOpacity( OPACITY );

    opt.setHeatmapName( "numbers" );
    const QImage image = canvas.renderFrame( 0, SIZE, 1.0 );
    COMPARE_COLOR( image.pixelColor( whole ), DrawConfig::instance().fieldBrush().color() );
    COMPARE_COLOR( image.pixelColor( numbers ), blended( HeatmapColorMap( Options::HEATMAP_INFERNO ).color( 1.0 ) ) );

    // no value, and no such name
    const QImage none = [&]() { opt.setHeatmapName( "unknown" ); return canvas.renderFrame( 0, SIZE, 1.0 ); }();
    opt.setHeatmapName( "empty" );
    QVERIFY( canvas.renderFrame( 0, SIZE, 1.0 ) == none );

    // a file without the name chosen: the first one in the file
    std::string error;
    opt.setHeatmapName( "unknown" );
    QVERIFY( M_main_data.openHeatmap( HEATMAPS, &error ) );
    QCOMPARE( opt.heatmapName(), std::string( "whole" ) );
}

/*-------------------------------------------------------------------*/
//! the fade is changed for the image kept by the canvas: the low values are blended with the ground
void
TestHeatmapPainter::faded()
{
    Options & opt = Options::instance();
    FieldCanvas canvas( M_main_data );
    const HeatmapColorMap colors( Options::HEATMAP_THERMO );
    const QColor ground = DrawConfig::instance().fieldBrush().color();
    const QPoint low = pixel( -25.0, -15.0 ); // 1 in the range from 0 to 6
    const QPoint high = pixel( -25.0, -5.0 ); // 4
    COMPARE_COLOR( canvas.renderFrame( 0, SIZE, 1.0 ).pixelColor( low ), blended( colors.color( 1.0 / 6.0 ) ) );

    opt.setHeatmapFade( 1.0 / 3.0 ); // up to 2: the half of the opacity at 1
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

    Options::instance().setHeatmapSmooth( true );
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
    Options & opt = Options::instance();
    opt.setHeatmapName( "frame" );
    const HeatmapColorMap colors( Options::HEATMAP_THERMO );
    const QColor ground = DrawConfig::instance().fieldBrush().color();
    const QPoint first = pixel( 17.5, 12.5 ); // the cycle 1: 1 in -1 to 1
    const QPoint second_low = pixel( -28.0, 7.0 ); // the cycle 2: 0.5 in 0.5 to 3
    const QPoint second_high = pixel( -28.0, 15.0 ); // 3

    // drawn by one canvas, which keeps the image of the heatmap
    FieldCanvas canvas( M_main_data );
    COMPARE_COLOR( canvas.renderFrame( 0, SIZE, 1.0 ).pixelColor( first ), blended( colors.color( 0.5 ) ) );

    opt.setHeatmapRange( Options::HEATMAP_RANGE_FRAME );
    COMPARE_COLOR( canvas.renderFrame( 0, SIZE, 1.0 ).pixelColor( first ), blended( colors.color( 1.0 ) ) );
    COMPARE_COLOR( canvas.renderFrame( 1, SIZE, 1.0 ).pixelColor( second_low ), ground );
    COMPARE_COLOR( canvas.renderFrame( 1, SIZE, 1.0 ).pixelColor( second_high ), blended( colors.color( 1.0 ) ) );

    opt.setHeatmapRange( Options::HEATMAP_RANGE_FIXED );
    opt.setHeatmapFixedRange( 0.0, 2.0 );
    COMPARE_COLOR( canvas.renderFrame( 0, SIZE, 1.0 ).pixelColor( first ), blended( colors.color( 0.5 ) ) );
    COMPARE_COLOR( canvas.renderFrame( 1, SIZE, 1.0 ).pixelColor( second_low ), blended( colors.color( 0.25 ) ) );
    COMPARE_COLOR( canvas.renderFrame( 1, SIZE, 1.0 ).pixelColor( second_high ), blended( colors.color( 1.0 ) ) );

    // 0 is at the center of the colors of the both signs: -2 to 2
    opt.setHeatmapColors( Options::HEATMAP_BLUE_RED );
    COMPARE_COLOR( canvas.renderFrame( 0, SIZE, 1.0 ).pixelColor( first ),
                   blended( HeatmapColorMap( Options::HEATMAP_BLUE_RED ).color( 0.75 ) ) );
}

/*-------------------------------------------------------------------*/
//! nothing is drawn while the heatmap is hidden, and it is shown when a file is opened (S25)
void
TestHeatmapPainter::hidden()
{
    Options & opt = Options::instance();
    opt.setShowHeatmapLegend( true );
    const QImage shown = render( 0 );
    opt.setHeatmapName( "unknown" );
    const QImage none = render( 0 );
    QVERIFY( shown != none );

    opt.setHeatmapName( "whole" );
    opt.setShowHeatmap( false );
    QVERIFY( render( 0 ) == none );
    QVERIFY( ! M_main_data.getCurrentHeatmap() );

    std::string error;
    QVERIFY( M_main_data.openHeatmap( HEATMAPS, &error ) );
    QVERIFY( opt.showHeatmap() );
    QVERIFY( render( 0 ) == shown );

    // decoded once for all of what shows it (S24)
    const std::optional< MainData::CurrentHeatmap > a = M_main_data.getCurrentHeatmap();
    const std::optional< MainData::CurrentHeatmap > b = M_main_data.getCurrentHeatmap();
    QVERIFY( a && a->heatmap_ && b );
    QVERIFY( a->heatmap_ == b->heatmap_ );
}

/*-------------------------------------------------------------------*/
//! the last one is drawn in the frame without a heatmap, if it is chosen (S27)
void
TestHeatmapPainter::keptLast()
{
    Options & opt = Options::instance();
    opt.setHeatmapName( "frame" );
    FieldCanvas canvas( M_main_data );
    const QImage first = canvas.renderFrame( 0, SIZE, 1.0 );
    const QImage second = canvas.renderFrame( 1, SIZE, 1.0 );
    const QImage none = canvas.renderFrame( 2, SIZE, 1.0 );
    QVERIFY( first != second );
    QVERIFY( second != none );

    opt.setHeatmapKeepLast( true );
    QVERIFY( canvas.renderFrame( 0, SIZE, 1.0 ) == first );
    QVERIFY( canvas.renderFrame( 1, SIZE, 1.0 ) == second );
    QVERIFY( canvas.renderFrame( 2, SIZE, 1.0 ) == second );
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

    Options & opt = Options::instance();
    opt.setHeatmapColors( static_cast< Options::HeatmapColors >( colors ) );
    opt.setHeatmapFade( fade );

    const HeatmapColorMap color_map( opt.heatmapColors() );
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
    opt.setShowHeatmapLegend( true );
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
    opt.setShowHeatmapLegend( false );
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
    Options & opt = Options::instance();
    opt.setHeatmapKeepLast( true );

    QImage device( 1, 1, QImage::Format_ARGB32_Premultiplied );
    QPainter painter( &device );
    painter.setFont( DrawConfig::instance().measureFont() );
    const QFontMetrics metrics = painter.fontMetrics();

    // the width on the left of the color bar, and that on the right
    const auto widths = [&]( const std::string & name, const int index, const QSize & size ) {
        FieldCanvas canvas( M_main_data );
        opt.setHeatmapName( name );
        opt.setShowHeatmapLegend( false );
        const QImage without = canvas.renderFrame( index, size, 1.0 );
        opt.setShowHeatmapLegend( true );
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
    QCOMPARE( widths( "whole", 2, SIZE ), expected( "whole", "-1.25", "1e+05" ) );
    QCOMPARE( widths( "time", 1, SIZE ), expected( "time", "0", "1" ) );
    QCOMPARE( widths( "time", 2, SIZE ), expected( "time (2)", "0", "1" ) );

    // a long name is cut, and the legend is in a small canvas
    const std::string long_name = "name_that_is_very_long_name_that_is_very_long_name_that_is_very";
    const QSize small( 320, 240 );
    const QString cut_name = metrics.elidedText( QString::fromStdString( long_name ), Qt::ElideRight, small.width() / 4 );
    QVERIFY( cut_name.size() < int( long_name.size() ) );
    QCOMPARE( widths( long_name, 0, small ), expected( cut_name, "0", "1" ) );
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
    opt.setShowHeatmapBorder( true );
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
    opt.setShowHeatmapNumbers( numbers );
    opt.setShowHeatmapValues( values );
    opt.setHeatmapDecimals( decimals );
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
    Options & opt = Options::instance();
    const auto are_written = [&]() {
        opt.setShowHeatmapValues( false );
        const QImage without = render( 0 );
        opt.setShowHeatmapValues( true );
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
    Options & opt = Options::instance();
    const auto text = [&]( const double x, const double y ) {
        const std::optional< MainData::CurrentHeatmap > current = M_main_data.getCurrentHeatmap();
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

    opt.setHeatmapDecimals( 1 );
    QCOMPARE( text( -5.0, -17.0 ), QString( "a: 2.3" ) );
    opt.setShowHeatmapNumbers( true );
    QCOMPARE( text( -5.0, -17.0 ), QString( "a: 2:2.3" ) );
    QCOMPARE( text( -15.0, -17.0 ), QString( "a: 1:-" ) );

    // the index numbers are shown even if they are not on the field
    opt.setShowHeatmapNumbers( false );
    QVERIFY( openLines( values + "* 0 h a#index 3 2 -30 -20 10 5 -11 120 v 7 8 nan 10 -11 120\n" ) );
    QCOMPARE( text( -15.0, -12.0 ), QString( "a: -11:-0.5" ) );
    QCOMPARE( text( -5.0, -17.0 ), QString( "a: 2.3" ) );

    // the point is that of the canvas: the cell drawn there
    opt.toggleReverseSide();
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
    Options::instance().setHeatmapName( "unknown" );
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
    Options::instance().setHeatmapName( "frame" );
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
        Options::instance().setHeatmapName( name );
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
    opt.setHeatmapName( "" );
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
    QCOMPARE( opt.heatmapName(), std::string( "whole" ) );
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
    opt.setHeatmapName( "numbers" );
    {
        MainWindow another;
        ModalCloser closer;
        another.init();
        QCOMPARE( closer.messages(), QStringList() );
        QCOMPARE( opt.heatmapName(), std::string( "numbers" ) );
    }
    opt.setHeatmapName( "unknown" );
    {
        MainWindow another;
        ModalCloser closer;
        another.init();
        QCOMPARE( closer.messages(), QStringList( "The heatmap [unknown] is not in the file. [whole] is drawn." ) );
        QCOMPARE( opt.heatmapName(), std::string( "whole" ) );
    }
    opt.setHeatmapFile( "" );
}

SOCCERWINDOW2_GUI_TEST_MAIN( TestHeatmapPainter )
#include "test_heatmap_painter.moc"
