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

#include "main_data.h"
#include "options.h"

#include <QImage>
#include <QString>

#include <rcsc/geom/vector_2d.h>

#include <memory>

/*!
  \class HeatmapPainter
  \brief draw the heatmap of a source in the current frame
  (MainData::getCurrentHeatmap()).
  FieldCanvas has one for each source. It draws the heatmaps on the ground,
  under the lines, and their legends on all the others.
  (docs/plan/2026-12-25-00_heatmap.md 4.2, 4.3, 4.4, D11, S4, S5, S28 to S30, S34)
*/
class HeatmapPainter
    : public PainterInterface {
public:

    //! what decides the colors of the cells and their order in the image
    struct Style {
        rcsc::Heatmap::Range range_; //!< the values of the first and the last colors
        Options::HeatmapColors colors_; //!< the colors
        double fade_; //!< the part of the range, from its minimum, that is faded (Options::HeatmapOptions::fade_)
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
    const Options::HeatmapSource M_source;
    const Options::HeatmapOptions & M_options; //!< those of the source

    // the image is used again until the heatmap or the style is changed
    std::shared_ptr< const rcsc::Heatmap > M_heatmap; //!< what M_image was made from
    Style M_style; //!< how M_image was made
    QImage M_image; //!< a pixel for each cell

public:

    HeatmapPainter( const MainData & main_data,
                    const Options::HeatmapSource source );

    //! draw the heatmap, with its border and the texts of its cells if they are chosen
    void draw( QPainter & painter ) override;

    /*!
      \brief draw the legend at the right end of the canvas, if it is chosen
      \param painter the painter of the canvas
      \param bottom the y coordinate of the bottom of the legend with its margin
      \return that of the next legend, above this one
    */
    int drawLegend( QPainter & painter,
                    const int bottom ) const;

private:

    void drawBorder( QPainter & painter ) const;

    //! write the values and the numbers in the cells, if the longest one fits in a cell
    void drawCellTexts( QPainter & painter ) const;

public:

    /*!
      \brief how the heatmap is drawn with the options of its source now
    */
    static
    Style get_style( const MainData::CurrentHeatmap & current );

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

    /*!
      \brief make the image of the colors from the minimum to the maximum of
      the range, as the cells of make_image()
      \param style the range, the colors and the fade
      \param width the width in pixels, at least 2
      \return the image of the height 1 (Format_ARGB32_Premultiplied)
    */
    static
    QImage make_color_bar( const Style & style,
                           const int width );

    /*!
      \brief the text of a value, without the sign of a value rounded to 0
      \param value the value
      \param decimals the number of the decimal places
    */
    static
    QString get_value_text( const double value,
                            const int decimals );

    /*!
      \brief the text of a time: the cycle, and the stopped time if it is not 0 (e.g. "1234", "3000,5")
    */
    static
    QString get_time_text( const rcsc::GameTime & time );

    /*!
      \brief the text of an agent, of the side where it is drawn (Options::reverseSide()):
      e.g. "left 7", "right coach"
    */
    static
    QString get_agent_text( const AgentID & agent );

    /*!
      \brief the text of the cell at a point for the status bar
      \param current the heatmap
      \param pos the point, as the canvas shows it (not changed by Options::reverseSide())
      \return the name, the agent if it is of a debug log, the number (if it
      was written, or is chosen to be shown) and the value
      (e.g. "evaluation: 12:0.345", "evaluation (left 7): 0.345"), or an empty text out of the grid
    */
    static
    QString get_status_text( const MainData::CurrentHeatmap & current,
                             const rcsc::Vector2D & pos );
};

#endif
