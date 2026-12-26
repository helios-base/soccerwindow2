// -*-c++-*-

/*!
  \file heatmap_painter.h
  \brief heatmap painter class Header File.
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

#ifndef SOCCERWINDOW2_QT_HEATMAP_PAINTER_H
#define SOCCERWINDOW2_QT_HEATMAP_PAINTER_H

#include "painter_interface.h"

#include "heatmap_holder.h"
#include "options.h"

#include <QImage>
#include <QRectF>

#include <memory>

class MainData;

/*!
  \class HeatmapPainter
  \brief draw the heatmap chosen by its name (Options::heatmapName()) of the
  current frame. FieldCanvas draws it on the ground, under the lines.
  (docs/plan/2026-12-25-00_heatmap.md 4.2, S4, S5)
*/
class HeatmapPainter
    : public PainterInterface {
public:

    //! what decides the colors of the cells and their order in the image
    struct Style {
        rcsc::Heatmap::Range range_; //!< the values of the first and the last colors
        Options::HeatmapColors colors_; //!< the colors
        double fade_; //!< the part of the range, from its minimum, that is faded (Options::heatmapFade())
        bool rotated_; //!< the image is rotated by 180 degrees

        bool operator==( const Style & other ) const
          {
              return range_.min_ == other.range_.min_
                  && range_.max_ == other.range_.max_
                  && colors_ == other.colors_
                  && fade_ == other.fade_
                  && rotated_ == other.rotated_;
          }
    };

private:

    const MainData & M_main_data;

    // the image is used again until the heatmap or the style is changed
    std::shared_ptr< const HeatmapHolder::Entry > M_entry; //!< what M_image was made from
    Style M_style; //!< how M_image was made
    QImage M_image; //!< a pixel for each cell, or a null image if the data of M_entry are broken
    QRectF M_rect; //!< the area of M_image on the field, rotated as M_image

public:

    explicit
    HeatmapPainter( const MainData & main_data );

    void draw( QPainter & painter ) override;

    /*!
      \brief the range of the colors for the range of the values: that of
      Options::HEATMAP_BLUE_RED has 0 at its center
      \param values the minimum and the maximum of the values
      \param colors the colors
      \return the range of the colors
    */
    static
    rcsc::Heatmap::Range get_color_range( const rcsc::Heatmap::Range & values,
                                          const Options::HeatmapColors colors );

    /*!
      \brief make the image that has a pixel for each cell. The cells
      without a value and those of the minimum of the range or less are
      transparent, and the opacity grows linearly to 1 over the part of the
      range given by Style::fade_ (D5). Options::HEATMAP_BLUE_RED does not
      have these transparent values, except for the cells without a value.
      \param heatmap the values
      \param style the colors, the fade and the order
      \return the image (Format_ARGB32_Premultiplied)
    */
    static
    QImage make_image( const rcsc::Heatmap & heatmap,
                       const Style & style );
};

#endif
