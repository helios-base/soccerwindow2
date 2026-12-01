// -*-c++-*-

/*!
  \file formation_editor_painter.h
  \brief formation edit data painter class Header File.
*/

/*
 *Copyright:

 Copyright (C) 2004 Hidehisa AKIYAMA

 This code is free software; you can redistribute it and/or modify
 it under the terms of the GNU General Public License as published by
 the Free Software Foundation; either version 2, or (at your option)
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

#ifndef FORMATION_EDITOR_PAINTER_H
#define FORMATION_EDITOR_PAINTER_H

#include "painter_interface.h"

#include <QColor>
#include <QBrush>
#include <QPen>

#include <rcsc/formation/formation.h>
#include <rcsc/geom/delaunay_triangulation.h>

#include <memory>

class FormationEditData;
class MainData;

class FormationEditorPainter
    : public PainterInterface {
private:

    /*!
      \struct FormationEditorPainter::LayerStyle
      \brief the colors of a formation drawn behind the formation edited: the
      background formation, or the formation compared
      (docs/plan/2026-11-30-00_formation-revision-history.md D20)
    */
    struct LayerStyle {
        QPen player_pen_; //!< the edge of the players
        QBrush player_brush_; //!< the players, or the color of their edges if hollow
        QBrush paired_brush_; //!< the players paired on the right side, or the color of their edges if hollow
        bool draws_hollow_players_ = false; //!< true if the players are drawn by thick edges only (D21)
        QPen number_pen_; //!< the uniform numbers
        QPen triangle_pen_; //!< the triangulation
        QBrush contained_area_brush_; //!< the triangle containing the ball
        bool draws_index_ = false; //!< true if the indices of the vertices are drawn
    };

    const MainData & M_main_data;

    QTransform M_transform;

    // graphic context
    QFont M_fedit_font;

    QPen M_ball_pen;
    QBrush M_ball_brush;

    QPen M_player_pen;
    QPen M_selected_pen;
    QBrush M_player_brush;
    QBrush M_paired_brush;

    QPen M_triangle_pen;
    QBrush M_contained_area_brush;

    LayerStyle M_background_style; //!< the background formation
    LayerStyle M_compared_style; //!< the formation compared (Compare of the revision history)


    // not used
    FormationEditorPainter( const FormationEditorPainter & ) = delete;
    const FormationEditorPainter & operator=( const FormationEditorPainter & ) = delete;
public:

    explicit
    FormationEditorPainter( const MainData & main_data );

    /*!
      \brief draw soccer field and stationary objects
      \param painter reference to the painter object
    */
    void draw( QPainter & painter );

private:

    void setAntialiasFlag( QPainter & painter,
                           bool on );

    void drawTriangulation( QPainter & painter );
    void drawContainedTriangle( QPainter & painter );
    void drawBall( QPainter & painter );
    void drawPlayers( QPainter & painter );

    //! draw the triangulation of a formation behind the formation edited
    void drawLayerTriangulation( QPainter & painter,
                                 const rcsc::DelaunayTriangulation & triangulation,
                                 const LayerStyle & style );

    //! draw the triangle containing the ball, of a formation behind the formation edited
    void drawLayerContainedTriangle( QPainter & painter,
                                     const rcsc::DelaunayTriangulation & triangulation,
                                     const LayerStyle & style );

    //! draw the players of a formation behind the formation edited, for the ball on the field
    void drawLayerPlayers( QPainter & painter,
                           const rcsc::Formation::ConstPtr & formation,
                           const LayerStyle & style );

    void drawGoalieMovableArea( QPainter & painter );
    void drawShootLines( QPainter & painter );
    void drawFreeKickCircle( QPainter & painter );

};

#endif
