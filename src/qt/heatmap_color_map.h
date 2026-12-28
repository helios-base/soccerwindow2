// -*-c++-*-

/*!
  \file heatmap_color_map.h
  \brief the colors of the values of the heatmaps Header File.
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

#ifndef SOCCERWINDOW2_QT_HEATMAP_COLOR_MAP_H
#define SOCCERWINDOW2_QT_HEATMAP_COLOR_MAP_H

#include "options.h"

#include <QColor>

#include <algorithm>
#include <array>
#include <cmath>

/*!
  \class HeatmapColorMap
  \brief the table of the colors from the minimum (0) to the maximum (1) of
  the range of the values (docs/plan/2026-12-25-00_heatmap.md 4.2)
*/
class HeatmapColorMap {
private:

    std::array< QRgb, 256 > M_table; //!< opaque colors

public:

    explicit
    HeatmapColorMap( const Options::HeatmapColors colors );

    /*!
      \param rate the position in the range. It is limited to the range from 0 to 1.
      \return the opaque color
    */
    QRgb color( const double rate ) const
      {
          return M_table[ static_cast< std::size_t >( std::lround( std::clamp( rate, 0.0, 1.0 ) * ( M_table.size() - 1 ) ) ) ];
      }
};

#endif
