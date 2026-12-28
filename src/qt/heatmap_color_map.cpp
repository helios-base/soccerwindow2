// -*-c++-*-

/*!
  \file heatmap_color_map.cpp
  \brief the colors of the values of the heatmaps Source File.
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

#include "heatmap_color_map.h"

#include <vector>

namespace {

/*-------------------------------------------------------------------*/
//! the colors at equal intervals from the minimum to the maximum
std::vector< QRgb >
get_key_colors( const Options::HeatmapColors colors )
{
    switch ( colors ) {
    case Options::HEATMAP_THERMO:
        // the same as rcsc::ThermoColorProvider
        return { 0xff000000, 0xff0000ff, 0xff00ffff, 0xff00ff00, 0xffffff00, 0xffff0000 };
    case Options::HEATMAP_INFERNO:
        // "inferno" of matplotlib (CC0): black, purple, orange and light yellow,
        // always getting lighter
        return { 0xff000004, 0xff160b39, 0xff420a68, 0xff6a176e, 0xff932667, 0xffbc3754,
                 0xffdd513a, 0xfff37819, 0xfffca50a, 0xfff6d746, 0xfffcffa4 };
    case Options::HEATMAP_RED:
        // light yellow, orange and dark red, always getting darker
        return { 0xfffff7c8, 0xffffdc78, 0xffffb347, 0xfffb7e36, 0xffeb4427, 0xffc21a24, 0xff7d0a22 };
    case Options::HEATMAP_BLUE_RED:
        // blue for the negative values, white at 0, red for the positive values
        return { 0xff0b3c8c, 0xff2f74d0, 0xff8fbcf0, 0xfff4f4f4, 0xfff4a08c, 0xffdc4632, 0xff8c0b18 };
    }
    return { 0xff000000, 0xffffffff };
}

}

/*-------------------------------------------------------------------*/
HeatmapColorMap::HeatmapColorMap( const Options::HeatmapColors colors )
{
    const std::vector< QRgb > keys = get_key_colors( colors );
    const double last = static_cast< double >( keys.size() - 1 );
    for ( std::size_t i = 0; i < M_table.size(); ++i )
    {
        const double pos = last * i / ( M_table.size() - 1 );
        const std::size_t k = std::min( static_cast< std::size_t >( pos ), keys.size() - 2 );
        const double rate = pos - k;
        const auto blend = [&]( const int from, const int to ) {
            return static_cast< int >( std::lround( from + ( to - from ) * rate ) );
        };
        M_table[i] = qRgb( blend( qRed( keys[k] ), qRed( keys[k + 1] ) ),
                           blend( qGreen( keys[k] ), qGreen( keys[k + 1] ) ),
                           blend( qBlue( keys[k] ), qBlue( keys[k + 1] ) ) );
    }
}
