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

#include "heatmap_color_map.h"

#include "main_data.h"

#include <QPainter>

#include <algorithm>
#include <cmath>
#include <iostream>

/*-------------------------------------------------------------------*/
/*!

*/
HeatmapPainter::HeatmapPainter( const MainData & main_data )
    : M_main_data( main_data ),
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
    const double min_value = style.range_.min_;
    const double width = style.range_.max_ - min_value;

    // the colors of the both signs have no value that means nothing: 0 is
    // drawn in the neutral color
    const bool is_min_hidden = ( style.colors_ != Options::HEATMAP_BLUE_RED );

    const auto get_pixel = [&]( const double value ) -> QRgb {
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
    };

    const int cols = heatmap.cols();
    const int rows = heatmap.rows();
    QImage image( cols, rows, QImage::Format_ARGB32_Premultiplied );
    for ( int row = 0; row < rows; ++row )
    {
        QRgb * line = reinterpret_cast< QRgb * >( image.scanLine( style.rotated_ ? rows - 1 - row : row ) );
        for ( int col = 0; col < cols; ++col )
        {
            line[ style.rotated_ ? cols - 1 - col : col ] = get_pixel( heatmap.value( col, row ) );
        }
    }
    return image;
}

/*-------------------------------------------------------------------*/
/*!

*/
void
HeatmapPainter::draw( QPainter & painter )
{
    const Options & opt = Options::instance();
    const HeatmapHolder & holder = M_main_data.heatmapHolder();
    const HeatmapHolder::Key key{ AgentID(), opt.heatmapName() };

    // without a game log, only the heatmap of the whole game is found
    const MonitorViewData::ConstPtr view = M_main_data.getCurrentViewData();
    const std::shared_ptr< const HeatmapHolder::Entry > entry
        = holder.find( key, view ? view->time() : rcsc::GameTime( -1, 0 ) );
    const std::optional< rcsc::Heatmap::Range > values = holder.range( key );
    if ( ! entry
         || ! values )
    {
        return;
    }

    // the heatmaps of an agent of the right team are written in its
    // coordinates, rotated by 180 degrees from those of the game log (S10)
    const Style style{ get_color_range( *values, opt.heatmapColors() ),
                       opt.heatmapColors(),
                       opt.heatmapFade(),
                       ( key.agent_.side() == rcsc::RIGHT ) != opt.reverseSide() };
    if ( entry != M_entry
         || ! ( style == M_style ) )
    {
        M_entry = entry;
        M_style = style;
        M_image = QImage();

        std::string error;
        const std::optional< rcsc::Heatmap > heatmap = rcsc::Heatmap::parse( entry->text_, &error );
        if ( heatmap )
        {
            M_image = make_image( *heatmap, style );
            const double sign = ( style.rotated_ ? -1.0 : 1.0 );
            const rcsc::Rect2D rect = heatmap->rect();
            M_rect = QRectF( QPointF( sign * rect.left(), sign * rect.top() ),
                             QPointF( sign * rect.right(), sign * rect.bottom() ) ).normalized();
        }
        else
        {
            std::cerr << "heatmap [" << key.name_ << "]";
            if ( entry->line_ > 0 )
            {
                std::cerr << ", line " << entry->line_;
            }
            std::cerr << ": " << error << std::endl;
        }
    }

    if ( M_image.isNull() )
    {
        return;
    }

    painter.save();
    painter.setRenderHint( QPainter::Antialiasing, false );
    painter.setRenderHint( QPainter::SmoothPixmapTransform, false );
    painter.setOpacity( opt.heatmapOpacity() );
    // the reverse of the sides is already in the image
    painter.drawImage( QRectF( QPointF( opt.absScreenX( M_rect.left() ), opt.absScreenY( M_rect.top() ) ),
                               QPointF( opt.absScreenX( M_rect.right() ), opt.absScreenY( M_rect.bottom() ) ) ),
                       M_image );
    painter.restore();
}
