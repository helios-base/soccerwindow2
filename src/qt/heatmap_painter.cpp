// -*-c++-*-

/*!
  \file heatmap_painter.cpp
  \brief heatmap painter class Source File.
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

#include "heatmap_painter.h"

#include "draw_config.h"
#include "heatmap_color_map.h"

#include <rcsc/common/server_param.h>

#include <QPainter>

#include <algorithm>
#include <cmath>

namespace {

/*-------------------------------------------------------------------*/
//! the color of a value, premultiplied by its opacity
QRgb
get_pixel( const double value,
           const HeatmapPainter::Style & style,
           const HeatmapColorMap & color_map )
{
    const double min_value = style.range_.min_;
    const double width = style.range_.max_ - min_value;

    // the colors of the both signs have no value that means nothing: 0 is
    // drawn in the neutral color
    const bool is_min_hidden = ( style.colors_ != Options::HEATMAP_BLUE_RED );

    if ( std::isnan( value ) )
    {
        return 0;
    }
    if ( width <= 0.0 )
    {
        // all the values are the same: whether they are 0 is shown
        return ( value == 0.0 ? 0 : color_map.color( 1.0 ) );
    }
    const double rate = ( value - min_value ) / width;
    if ( is_min_hidden
         && rate <= 0.0 )
    {
        return 0;
    }
    const QRgb color = color_map.color( rate );
    if ( is_min_hidden
         && rate < style.fade_ )
    {
        // the low values are blended with the ground: a cloud of
        // probabilities has no dark edge (D5)
        const int alpha = static_cast< int >( std::lround( 255.0 * rate / style.fade_ ) );
        return qPremultiply( qRgba( qRed( color ), qGreen( color ), qBlue( color ), alpha ) );
    }
    return color;
}

/*-------------------------------------------------------------------*/
//! the area on the canvas of a rectangle in the coordinates of the heatmap
QRectF
get_canvas_rect( const double left,
                 const double top,
                 const double right,
                 const double bottom,
                 const bool rotated )
{
    const Options & opt = Options::instance();
    const double sign = ( rotated ? -1.0 : 1.0 );
    // the reverse of the sides is already in the sign
    return QRectF( QPointF( opt.absScreenX( sign * left ), opt.absScreenY( sign * top ) ),
                   QPointF( opt.absScreenX( sign * right ), opt.absScreenY( sign * bottom ) ) ).normalized();
}

/*-------------------------------------------------------------------*/
QRectF
get_canvas_rect( const rcsc::Heatmap & heatmap,
                 const bool rotated )
{
    const rcsc::Rect2D rect = heatmap.rect();
    return get_canvas_rect( rect.left(), rect.top(), rect.right(), rect.bottom(), rotated );
}

/*-------------------------------------------------------------------*/
//! the text of a cell: "12:0.345", "12" or "0.345", or empty if there is nothing to be shown
QString
get_cell_text( const int number,
               const double value,
               const Options::HeatmapOptions & opt )
{
    QString text;
    if ( opt.has_numbers_
         && number != rcsc::Heatmap::NO_INDEX )
    {
        text = QString::number( number );
    }
    if ( opt.has_values_
         && ! std::isnan( value ) )
    {
        if ( ! text.isEmpty() ) text += QLatin1Char( ':' );
        text += HeatmapPainter::get_value_text( value, opt.decimals_ );
    }
    return text;
}

/*-------------------------------------------------------------------*/
//! black or white, whichever is easier to read on a color of the image drawn on the ground by the opacity
QColor
get_text_color( const QRgb pixel,
                const double opacity )
{
    const QRgb ground = DrawConfig::instance().fieldBrush().color().rgb();
    const double ground_rate = 1.0 - opacity * qAlpha( pixel ) / 255.0;
    // the pixel is premultiplied by its alpha
    const auto linear = [&]( const int color, const int ground_color ) {
        return std::pow( ( opacity * color + ground_rate * ground_color ) / 255.0, 2.2 );
    };
    const double luminance = 0.2126 * linear( qRed( pixel ), qRed( ground ) )
        + 0.7152 * linear( qGreen( pixel ), qGreen( ground ) )
        + 0.0722 * linear( qBlue( pixel ), qBlue( ground ) );
    // the contrast ratios to black, (L + 0.05) / 0.05, and to white, 1.05 / (L + 0.05), are the same at 0.179
    return ( luminance > 0.179
             ? Qt::black
             : Qt::white );
}

}

/*-------------------------------------------------------------------*/
/*!

*/
HeatmapPainter::HeatmapPainter( const MainData & main_data,
                                const Options::HeatmapSource source )
    : M_main_data( main_data ),
      M_source( source ),
      M_options( Options::instance().getHeatmapOptions( source ) ),
      M_style{ { 0.0, 0.0 }, Options::HEATMAP_THERMO, 0.0, false }
{

}

/*-------------------------------------------------------------------*/
/*!

*/
rcsc::Heatmap::Range
HeatmapPainter::get_color_range( const rcsc::Heatmap::Range & values,
                                 const Options::HeatmapColors colors )
{
    if ( colors != Options::HEATMAP_BLUE_RED )
    {
        return values;
    }

    const double max_abs = std::max( std::fabs( values.min_ ), std::fabs( values.max_ ) );
    return { -max_abs, max_abs };
}

/*-------------------------------------------------------------------*/
/*!

*/
QImage
HeatmapPainter::make_image( const rcsc::Heatmap & heatmap,
                            const Style & style )
{
    const HeatmapColorMap color_map( style.colors_ );
    const int cols = heatmap.cols();
    const int rows = heatmap.rows();
    QImage image( cols, rows, QImage::Format_ARGB32_Premultiplied );
    for ( int row = 0; row < rows; ++row )
    {
        QRgb * line = reinterpret_cast< QRgb * >( image.scanLine( style.rotated_ ? rows - 1 - row : row ) );
        for ( int col = 0; col < cols; ++col )
        {
            line[ style.rotated_ ? cols - 1 - col : col ] = get_pixel( heatmap.value( col, row ), style, color_map );
        }
    }
    return image;
}

/*-------------------------------------------------------------------*/
/*!

*/
QImage
HeatmapPainter::make_color_bar( const Style & style,
                                const int width )
{
    const HeatmapColorMap color_map( style.colors_ );
    QImage image( width, 1, QImage::Format_ARGB32_Premultiplied );
    QRgb * line = reinterpret_cast< QRgb * >( image.scanLine( 0 ) );
    for ( int x = 0; x < width; ++x )
    {
        const double rate = static_cast< double >( x ) / ( width - 1 );
        line[x] = get_pixel( style.range_.min_ + ( style.range_.max_ - style.range_.min_ ) * rate, style, color_map );
    }
    return image;
}

/*-------------------------------------------------------------------*/
/*!

*/
QString
HeatmapPainter::get_value_text( const double value,
                                const int decimals )
{
    const QString text = QString::number( value, 'f', decimals );
    return ( text.startsWith( QLatin1Char( '-' ) ) && text.toDouble() == 0.0
             ? text.mid( 1 )
             : text );
}

/*-------------------------------------------------------------------*/
/*!

*/
QString
HeatmapPainter::get_time_text( const rcsc::GameTime & time )
{
    const QString cycle = QString::number( time.cycle() );
    return ( time.stopped() == 0
             ? cycle
             : cycle + QLatin1Char( ',' ) + QString::number( time.stopped() ) );
}

/*-------------------------------------------------------------------*/
/*!

*/
QString
HeatmapPainter::get_agent_text( const AgentID & agent )
{
    const bool is_left = ( ( agent.side() == rcsc::LEFT ) != Options::instance().reverseSide() );
    return ( is_left ? QStringLiteral( "left " ) : QStringLiteral( "right " ) )
        + ( agent.unum() == 12 ? QStringLiteral( "coach" ) : QString::number( agent.unum() ) );
}

/*-------------------------------------------------------------------*/
/*!

*/
QString
HeatmapPainter::get_status_text( const MainData::CurrentHeatmap & current,
                                 const rcsc::Vector2D & pos )
{
    if ( ! current.heatmap_ )
    {
        return QString();
    }

    const Options::HeatmapOptions & opt = Options::instance().getHeatmapOptions( current.source_ );
    const rcsc::Heatmap & heatmap = *current.heatmap_;
    const std::optional< rcsc::Heatmap::Cell > cell = heatmap.cellAt( get_style( current ).rotated_ ? pos * -1.0 : pos );
    if ( ! cell )
    {
        return QString();
    }

    int number = heatmap.index( cell->col_, cell->row_ );
    if ( opt.has_numbers_
         && ! heatmap.hasIndex() )
    {
        number = heatmap.cellNumber( cell->col_, cell->row_ );
    }

    const double value = heatmap.value( cell->col_, cell->row_ );
    QString value_text = QStringLiteral( "-" ); // no value
    if ( ! std::isnan( value ) )
    {
        value_text = get_value_text( value, opt.decimals_ );
        if ( value != 0.0
             && value_text.toDouble() == 0.0 )
        {
            // too small for the decimal places, such as a probability
            value_text = QString::number( value, 'g', 3 );
        }
    }

    return QString::fromStdString( current.name_ )
        + ( current.agent_.isNull() ? QString() : QStringLiteral( " (%1)" ).arg( get_agent_text( current.agent_ ) ) )
        + QStringLiteral( ": " )
        + ( number == rcsc::Heatmap::NO_INDEX ? QString() : QString::number( number ) + QLatin1Char( ':' ) )
        + value_text;
}

/*-------------------------------------------------------------------*/
/*!

*/
HeatmapPainter::Style
HeatmapPainter::get_style( const MainData::CurrentHeatmap & current )
{
    const Options::HeatmapOptions & opt = Options::instance().getHeatmapOptions( current.source_ );
    // the heatmaps of an agent of the right team are written in its
    // coordinates, rotated by 180 degrees from those of the game log (S10)
    return Style{ get_color_range( current.range_, opt.colors_ ),
                  opt.colors_,
                  opt.fade_,
                  ( current.agent_.side() == rcsc::RIGHT ) != Options::instance().reverseSide() };
}

/*-------------------------------------------------------------------*/
/*!

*/
void
HeatmapPainter::draw( QPainter & painter )
{
    const std::optional< MainData::CurrentHeatmap > current = M_main_data.getCurrentHeatmap( M_source );
    if ( ! current
         || ! current->heatmap_ )
    {
        return;
    }

    const Style style = get_style( *current );
    if ( current->heatmap_ != M_heatmap
         || ! ( style == M_style ) )
    {
        M_heatmap = current->heatmap_;
        M_style = style;
        M_image = make_image( *M_heatmap, style );
    }

    painter.save();
    painter.setRenderHint( QPainter::Antialiasing, false );
    painter.setRenderHint( QPainter::SmoothPixmapTransform, M_options.is_smooth_ );
    painter.setOpacity( M_options.opacity_ );
    painter.drawImage( get_canvas_rect( *M_heatmap, style.rotated_ ), M_image );
    painter.restore();

    if ( M_options.has_border_ )
    {
        drawBorder( painter );
    }
    if ( M_options.has_values_
         || M_options.has_numbers_ )
    {
        drawCellTexts( painter );
    }
}

/*-------------------------------------------------------------------*/
/*!

*/
void
HeatmapPainter::drawBorder( QPainter & painter ) const
{
    const rcsc::Rect2D rect = M_heatmap->rect();
    // a grid of the whole pitch can end a little inside of it, such as 26 cells of 4 m
    const double pitch_x = rcsc::ServerParam::i().pitchHalfLength() - M_heatmap->cellWidth() * 0.5;
    const double pitch_y = rcsc::ServerParam::i().pitchHalfWidth() - M_heatmap->cellHeight() * 0.5;
    if ( rect.left() <= -pitch_x && pitch_x <= rect.right()
         && rect.top() <= -pitch_y && pitch_y <= rect.bottom() )
    {
        return;
    }

    // only the part around the canvas: the whole border can be very long when it is zoomed
    const Options & opt = Options::instance();
    const QRectF visible = get_canvas_rect( *M_heatmap, M_style.rotated_ )
        .intersected( QRectF( 0.0, 0.0, opt.canvasWidth(), opt.canvasHeight() ).adjusted( -8.0, -8.0, 8.0, 8.0 ) );
    if ( visible.isEmpty() )
    {
        return;
    }

    painter.save();
    painter.setRenderHint( QPainter::Antialiasing, false );
    painter.setPen( QPen( Qt::white, 0, Qt::DashLine ) );
    painter.setBrush( Qt::NoBrush );
    painter.drawRect( visible );
    painter.restore();
}

/*-------------------------------------------------------------------*/
/*!

*/
void
HeatmapPainter::drawCellTexts( QPainter & painter ) const
{
    const Options & opt = Options::instance();
    const rcsc::Heatmap & heatmap = *M_heatmap;

    painter.save();
    painter.setFont( DrawConfig::instance().debugLogMessageFont() );
    const QFontMetrics metrics = painter.fontMetrics();

    // the texts are written if the longest one of all the cells fits, not
    // only of those on the canvas: they do not go in and out as the field is moved
    const bool has_index = heatmap.hasIndex();
    int text_width = 0;
    if ( M_options.has_numbers_ )
    {
        int min_number = 0;
        int max_number = heatmap.cols() * heatmap.rows() - 1;
        if ( has_index )
        {
            max_number = 0;
            for ( int row = 0; row < heatmap.rows(); ++row )
            {
                for ( int col = 0; col < heatmap.cols(); ++col )
                {
                    const int index = heatmap.index( col, row );
                    if ( index == rcsc::Heatmap::NO_INDEX ) continue;
                    min_number = std::min( min_number, index );
                    max_number = std::max( max_number, index );
                }
            }
        }
        text_width += std::max( metrics.horizontalAdvance( QString::number( min_number ) ),
                                metrics.horizontalAdvance( QString::number( max_number ) ) );
    }
    if ( M_options.has_values_ )
    {
        const std::optional< rcsc::Heatmap::Range > range = heatmap.valueRange();
        if ( range )
        {
            text_width += std::max( metrics.horizontalAdvance( get_value_text( range->min_, M_options.decimals_ ) ),
                                    metrics.horizontalAdvance( get_value_text( range->max_, M_options.decimals_ ) ) );
        }
    }
    if ( M_options.has_numbers_ && M_options.has_values_ )
    {
        text_width += metrics.horizontalAdvance( QLatin1Char( ':' ) );
    }

    const int margin = 4;
    if ( opt.scale( heatmap.cellWidth() ) < text_width + margin
         || opt.scale( heatmap.cellHeight() ) < metrics.height() )
    {
        painter.restore();
        return;
    }

    // the cells on the canvas
    const double sign = ( M_style.rotated_ ? -1.0 : 1.0 );
    const auto get_cells = []( const double a, const double b, const double origin, const double size, const int count ) {
        const auto cell = [&]( const double pos ) {
            return static_cast< int >( std::clamp( std::floor( ( pos - origin ) / size ), 0.0, count - 1.0 ) );
        };
        return std::make_pair( cell( std::min( a, b ) ), cell( std::max( a, b ) ) );
    };
    const auto [ first_col, last_col ] = get_cells( sign * opt.fieldX( 0.0 ), sign * opt.fieldX( opt.canvasWidth() ),
                                                    heatmap.left(), heatmap.cellWidth(), heatmap.cols() );
    const auto [ first_row, last_row ] = get_cells( sign * opt.fieldY( 0.0 ), sign * opt.fieldY( opt.canvasHeight() ),
                                                    heatmap.top(), heatmap.cellHeight(), heatmap.rows() );
    for ( int row = first_row; row <= last_row; ++row )
    {
        for ( int col = first_col; col <= last_col; ++col )
        {
            const QString text = get_cell_text( has_index ? heatmap.index( col, row ) : heatmap.cellNumber( col, row ),
                                                heatmap.value( col, row ),
                                                M_options );
            if ( text.isEmpty() ) continue;

            const double left = heatmap.left() + col * heatmap.cellWidth();
            const double top = heatmap.top() + row * heatmap.cellHeight();
            painter.setPen( get_text_color( M_image.pixel( M_style.rotated_ ? heatmap.cols() - 1 - col : col,
                                                           M_style.rotated_ ? heatmap.rows() - 1 - row : row ),
                                            M_options.opacity_ ) );
            painter.drawText( get_canvas_rect( left, top, left + heatmap.cellWidth(), top + heatmap.cellHeight(), M_style.rotated_ ),
                              Qt::AlignCenter | Qt::TextSingleLine,
                              text );
        }
    }
    painter.restore();
}

/*-------------------------------------------------------------------*/
/*!

*/
int
HeatmapPainter::drawLegend( QPainter & painter,
                            const int bottom ) const
{
    if ( ! M_options.has_legend_ )
    {
        return bottom;
    }
    const std::optional< MainData::CurrentHeatmap > current = M_main_data.getCurrentHeatmap( M_source );
    if ( ! current
         || ! current->heatmap_ )
    {
        return bottom;
    }
    const Options & opt = Options::instance();

    painter.save();
    painter.setRenderHint( QPainter::Antialiasing, false );
    painter.setFont( DrawConfig::instance().measureFont() );
    const QFontMetrics metrics = painter.fontMetrics();

    // one line: the name, the minimum, the colors and the maximum
    const Style style = get_style( *current );
    QString title = metrics.elidedText( QString::fromStdString( current->name_ ), Qt::ElideRight, opt.canvasWidth() / 4 );
    QStringList notes;
    if ( ! current->agent_.isNull() )
    {
        notes << get_agent_text( current->agent_ );
    }
    const MonitorViewData::ConstPtr view = M_main_data.getCurrentViewData();
    if ( const std::optional< rcsc::GameTime > & time = current->time_;
         time && view )
    {
        // the time at which the heatmaps of the debug clients are drawn
        // (docs/plan/2026-12-25-00_heatmap.md 4.5, S42)
        const rcsc::GameTime frame_time = ( M_source == Options::HEATMAP_DEBUG_CLIENT
                                            ? MainData::get_debug_client_time( *view )
                                            : view->time() );
        if ( *time != frame_time )
        {
            // the last one is kept
            notes << get_time_text( *time );
        }
    }
    if ( ! notes.isEmpty() )
    {
        title += QStringLiteral( " (%1)" ).arg( notes.join( QStringLiteral( ", " ) ) );
    }
    const QString min_text = QString::number( style.range_.min_, 'g', 4 );
    const QString max_text = QString::number( style.range_.max_, 'g', 4 );

    const int space = metrics.horizontalAdvance( QLatin1Char( ' ' ) ) * 2;
    const int height = metrics.height() + 4;
    const int bar_width = std::clamp( opt.canvasWidth() / 6, 60, 240 );
    const int title_width = metrics.horizontalAdvance( title );
    const int min_width = metrics.horizontalAdvance( min_text );
    const int max_width = metrics.horizontalAdvance( max_text );
    const int width = title_width + min_width + bar_width + max_width + space * 5;

    const int margin = 4;
    const int top = bottom - margin - height;
    int x = opt.canvasWidth() - width - margin;
    painter.fillRect( x, top, width, height, QColor( 0, 0, 0, 160 ) );
    painter.setPen( Qt::white );

    const auto draw_text = [&]( const QString & text, const int text_width ) {
        x += space;
        painter.drawText( QRect( x, top, text_width, height ), Qt::AlignCenter | Qt::TextSingleLine | Qt::TextDontClip, text );
        x += text_width;
    };
    draw_text( title, title_width );
    draw_text( min_text, min_width );
    x += space;
    // the colors as they are seen on the ground
    const QRect bar( x, top + height / 4, bar_width, height - height / 4 * 2 );
    painter.fillRect( bar, DrawConfig::instance().fieldBrush() );
    painter.setOpacity( M_options.opacity_ );
    painter.drawImage( bar, make_color_bar( style, bar_width ) );
    painter.setOpacity( 1.0 );
    x += bar_width;
    draw_text( max_text, max_width );

    painter.restore();
    return top;
}
