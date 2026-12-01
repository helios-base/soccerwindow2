// -*-c++-*-

/*!
  \file formation_editor_painter.cpp
  \brief formation edit data painter class Source File.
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

#include <QtGlobal>

#include <QtWidgets>

#include "formation_editor_painter.h"

#include "draw_config.h"
#include "options.h"
#include "main_data.h"
#include "formation_edit_data.h"

#include <rcsc/geom/triangle_2d.h>
#include <rcsc/common/server_param.h>

using namespace rcsc;

/*-------------------------------------------------------------------*/
FormationEditorPainter::FormationEditorPainter( const MainData & main_data )
    : M_main_data( main_data ),
      M_fedit_font( "Sans Serif", 10 ),
      M_ball_pen( QColor( 255, 255, 255 ), 0, Qt::SolidLine ),
      M_ball_brush( QColor( 155, 155, 155 ), Qt::SolidPattern ),
      M_player_pen( QColor( 0, 0, 0 ), 0, Qt::SolidLine ),
      M_selected_pen( Qt::white, 0, Qt::SolidLine ),
      M_player_brush( QColor( 255, 215, 0 ), Qt::SolidPattern ),
      M_paired_brush( QColor( 0, 255, 95 ), Qt::SolidPattern ),
      M_triangle_pen( QColor( 255, 0, 0 ), 0, Qt::SolidLine ),
      M_contained_area_brush( QColor( 15, 143, 15 ), Qt::SolidPattern )
{
    // the background formation: blue lines, and light green players
    M_background_style.player_pen_ = QPen( QColor( 127, 127, 127 ), 0, Qt::SolidLine );
    M_background_style.player_brush_ = QBrush( QColor( 192, 251, 0 ), Qt::SolidPattern );
    M_background_style.paired_brush_ = QBrush( QColor( 0, 192, 31 ), Qt::SolidPattern );
    M_background_style.number_pen_ = QPen( Qt::gray );
    M_background_style.triangle_pen_ = QPen( QColor( 0, 127, 255 ), 0, Qt::SolidLine );
    M_background_style.contained_area_brush_ = QBrush( QColor( 31, 143, 31 ), Qt::SolidPattern );
    M_background_style.draws_index_ = true;

    // the formation compared (docs/plan/2026-11-30-00_formation-revision-history.md
    // D20, D21): orange lines, and players of orange edges without filling,
    // told apart from the background (blue lines, filled players) and the
    // formation edited (red). The same orange marks the revision in the
    // revision history (FormationRevisionView)
    M_compared_style.player_pen_ = QPen( QColor( 127, 127, 127 ), 0, Qt::SolidLine );
    M_compared_style.player_brush_ = QBrush( QColor( 255, 170, 60 ), Qt::SolidPattern );
    M_compared_style.paired_brush_ = QBrush( QColor( 255, 110, 0 ), Qt::SolidPattern );
    M_compared_style.draws_hollow_players_ = true;
    M_compared_style.number_pen_ = QPen( QColor( 255, 220, 170 ) );
    M_compared_style.triangle_pen_ = QPen( QColor( 255, 140, 0 ), 0, Qt::SolidLine );
    M_compared_style.contained_area_brush_ = QBrush( QColor( 111, 143, 31 ), Qt::SolidPattern );
    M_compared_style.draws_index_ = false;
}

/*-------------------------------------------------------------------*/
void
FormationEditorPainter::draw( QPainter & painter )
{
    if ( ! M_main_data.formationEditData() )
    {
        return;
    }

    const Options & opt = Options::instance();

    painter.setOpacity( opt.feditOpacity() );

    const QTransform old_transform = painter.worldTransform();
    {
        // the window (the logical size), as the other painters: the same as
        // the viewport on the screen, but not in an image smaller than the
        // layout (FieldCanvas::renderFrame())
        const double offset_x = painter.window().width() * 0.5 - opt.focusPoint().x * opt.fieldScale();
        const double offset_y = ( painter.window().height() - opt.scoreBoardHeight() ) * 0.5
            - opt.focusPoint().y * opt.fieldScale()
            + opt.scoreBoardHeight();
        M_transform.reset();
        M_transform.translate( offset_x, offset_y );
        M_transform.scale( opt.fieldScale(), opt.fieldScale() );
        painter.setWorldTransform( M_transform );
    }


    std::shared_ptr< const FormationEditData > ptr = M_main_data.formationEditData();

    // the layers from the bottom: the background formation, the formation
    // compared, and the formation edited (D20)
    if ( opt.feditShowTriangulation() )
    {
        if ( opt.feditShowBackgroundData() )
        {
            drawLayerContainedTriangle( painter, ptr->backgroundTriangulation(), M_background_style );
        }
        drawLayerContainedTriangle( painter, ptr->comparedTriangulation(), M_compared_style );
        drawContainedTriangle( painter );
    }

    if ( opt.feditShowGoalieMovableArea() ) drawGoalieMovableArea( painter );
    if ( opt.feditShowShootLines() ) drawShootLines( painter );
    if ( opt.feditShowFreeKickCircle() ) drawFreeKickCircle( painter );

    if ( opt.feditShowBackgroundData() )
    {
        drawLayerTriangulation( painter, ptr->backgroundTriangulation(), M_background_style );
        drawLayerPlayers( painter, ptr->backgroundFormation(), M_background_style );
    }

    // shown while it is compared: Compare removes it
    drawLayerTriangulation( painter, ptr->comparedTriangulation(), M_compared_style );
    drawLayerPlayers( painter, ptr->comparedFormation(), M_compared_style );

    drawTriangulation( painter );
    drawPlayers( painter );
    drawBall( painter );

    painter.setWorldTransform( old_transform );
    painter.setOpacity( 1.0 );
}

/*-------------------------------------------------------------------*/
void
FormationEditorPainter::setAntialiasFlag( QPainter & painter,
                                          bool on )
{
    painter.setRenderHint( QPainter::Antialiasing, on );
}

/*-------------------------------------------------------------------*/
void
FormationEditorPainter::drawTriangulation( QPainter & painter )
{
    std::shared_ptr< const FormationEditData > ptr = M_main_data.formationEditData();
    if ( ! ptr )
    {
        return;
    }

    if ( Options::instance().antiAliasing() )
    {
        setAntialiasFlag( painter, false );
    }

    if ( Options::instance().feditShowTriangulation() )
    {
        // triangulation

        painter.setPen( M_triangle_pen );
        painter.setBrush( Qt::NoBrush );

        // EdgeCont = std::unordered_map< int, DelaunayTriangulationCore::EdgePtr > 
        for ( const DelaunayTriangulationCore::EdgeCont::value_type & e : ptr->triangulation().edges() )
        {
            if ( ! e.second )
            {
                std::cerr << "(FormationEditorPainter::drawTriangulation) invalid edge: " << e.first
                          << " no edge pointer" << std::endl;
                continue;
            }
            const DelaunayTriangulationCore::Vertex * v0 = e.second->vertex( 0 );
            const DelaunayTriangulationCore::Vertex * v1 = e.second->vertex( 1 );
            if ( ! v0 || ! v1 )
            {
                std::cerr << "(FormationEditorPainter::drawTriangulation) invalid edge: " << e.first
                          << " null vertex: v0=" << ( v0 ? 1 : 0 ) << " v1=" << ( v1 ? 1 : 0 )
                          << std::endl;
                continue;
            }

            painter.drawLine( QLineF( v0->pos().x, v0->pos().y,
                                      v1->pos().x, v1->pos().y ) );
        }
    }
    else
    {
        // only vertices

        const double r = M_transform.inverted().map( QLineF( 0.0, 0.0, 1.0, 0.0 ) ).length();
        const double d = r * 2.0;

        painter.setPen( M_triangle_pen );
        painter.setBrush( Qt::NoBrush );

        for ( const FormationData::Data & data : ptr->formationData()->dataCont() )
        {
            painter.drawRect( QRectF( data.ball_.x - r, data.ball_.y - r, d, d ) );
        }
    }

    //
    // draw index of vertices
    //

    if ( Options::instance().feditShowIndex() )
    {
        painter.setPen( Qt::red );
        painter.setFont( M_fedit_font );

        const QTransform transform = painter.worldTransform();
        painter.setWorldMatrixEnabled( false );

        int count = 0;
        for ( const FormationData::Data & data : ptr->formationData()->dataCont() )
        {
            painter.drawText( transform.map( QPointF( data.ball_.x + 0.7, data.ball_.y - 0.7 ) ),
                              QString::number( count ) );
            ++count;
        }
        painter.setWorldMatrixEnabled( true );
    }

    //
    // draw selected sample
    //

    if ( 0 <= ptr->currentIndex() )
    {
        FormationData::DataCont::const_iterator it = ptr->formationData()->dataCont().begin();
        std::advance( it, ptr->currentIndex() );

        painter.setPen( QPen( Qt::yellow, 0, Qt::SolidLine) );
        painter.setBrush( Qt::NoBrush );
        painter.drawRect( QRectF( it->ball_.x - 1.0, it->ball_.y - 1.0, 2.0, 2.0 ) );
    }

    if ( Options::instance().antiAliasing() )
    {
        setAntialiasFlag( painter, true );
    }
}

/*-------------------------------------------------------------------*/
void
FormationEditorPainter::drawContainedTriangle( QPainter & painter )
{
    std::shared_ptr< const FormationEditData > ptr = M_main_data.formationEditData();
    if ( ! ptr )
    {
        return;
    }

    // std::shared_ptr< const Formation > f = ptr->formation();
    // if ( ! f )
    // {
    //     return;
    // }

    if ( ptr->triangulation().triangles().empty() )
    {
        return;
    }

    const DelaunayTriangulationCore::Triangle * tri = ptr->triangulation().findTriangleContains( ptr->currentState().ball_ );
    if ( ! tri )
    {
        return;
    }

    if ( tri->vertex( 0 ) == nullptr
         || tri->vertex( 1 ) == nullptr
         || tri->vertex( 2 ) == nullptr )
    {
        return;
    }

    const Vector2D vertex_0 = tri->vertex( 0 )->pos();
    const Vector2D vertex_1 = tri->vertex( 1 )->pos();
    const Vector2D vertex_2 = tri->vertex( 2 )->pos();

    const QPointF vertices[3] = {
        QPointF( vertex_0.x, vertex_0.y ),
        QPointF( vertex_1.x, vertex_1.y ),
        QPointF( vertex_2.x, vertex_2.y )
    };

    painter.setPen( Qt::NoPen );
    painter.setBrush( M_contained_area_brush );
    painter.drawConvexPolygon( vertices, 3 );

    // draw center point
    Vector2D center = Triangle2D::centroid( vertex_0, vertex_1, vertex_2 );
    const double pix = M_transform.inverted().map( QLineF( 0.0, 0.0, 1.0, 0.0 ) ).length();

    painter.setPen( QPen( Qt::red, 0, Qt::SolidLine ) );
    painter.setBrush( QBrush( Qt::red, Qt::SolidPattern ) );
    painter.drawRect( QRectF( center.x - pix, center.y - pix,
                              pix*2.0, pix*2.0 ) );

    // draw the triangule's circumcircle
    if ( Options::instance().feditShowCircumcircle() )
    {
        const Vector2D circumcenter = Triangle2D::circumcenter( vertex_0, vertex_1, vertex_2 );
        double x = circumcenter.x;
        double y = circumcenter.y;
        double r = circumcenter.dist( vertex_0 );

        painter.setPen( QPen( Qt::cyan, 0, Qt::SolidLine ) );
        painter.setBrush( QBrush( Qt::cyan, Qt::SolidPattern ) );
        painter.drawRect( QRectF( x - pix, y - pix, pix * 2.0, pix * 2.0 ) );
        //painter.drawPoint( QPointF( x, y ) );

        painter.setBrush( Qt::NoBrush );
        painter.drawEllipse( x - r, y - r,
                             r * 2.0, r * 2.0 );
    }
}

/*-------------------------------------------------------------------*/
void
FormationEditorPainter::drawBall( QPainter & painter )
{
    std::shared_ptr< const FormationEditData > ptr = M_main_data.formationEditData();
    if ( ! ptr )
    {
        return;
    }

    painter.setPen( M_ball_pen );
    painter.setBrush( M_ball_brush );

    const Vector2D bpos = ptr->currentState().ball_;
    const bool enlarge = Options::instance().enlargeMode();
    const double r = ( enlarge
                       ? ( ptr->selectType() == FormationEditData::SELECT_BALL
                           ? Options::instance().ballSize() * 2.0
                           : Options::instance().ballSize() * 0.9 )
                       : ( ptr->selectType() == FormationEditData::SELECT_BALL
                           ? ServerParam::i().ballSize() * 2.0
                           : ServerParam::i().ballSize() * 0.9 )
                       );

    painter.drawEllipse( QRectF( bpos.x - r, bpos.y - r,
                                 r * 2.0, r * 2.0 ) );

    if ( ! enlarge )
    {
        painter.setBrush( Qt::NoBrush );

        double kr = ServerParam::i().defaultKickableArea();
        painter.drawEllipse( QRectF( bpos.x - kr, bpos.y - kr,
                                     kr * 2.0, kr * 2.0 ) );
    }
}

/*-------------------------------------------------------------------*/
void
FormationEditorPainter::drawPlayers( QPainter & painter )
{
    std::shared_ptr< const FormationEditData > ptr = M_main_data.formationEditData();
    if ( ! ptr )
    {
        return;
    }

    Formation::ConstPtr f = ptr->formation();
    if ( ! f )
    {
        return;
    }

    painter.setFont( M_fedit_font );

    const bool enlarge = Options::instance().enlargeMode();
    const double r = ( enlarge
                       ? ServerParam::instance().defaultKickableArea() * 0.9
                       : ServerParam::instance().defaultPlayerSize() * 0.9 ); // body radius
    const double d = r * 2.0;   // body diameter
    const double kr = ServerParam::i().defaultKickableArea(); // kickable radius
    const double kd = kr * 2.0;    // kickable diameter
    const double cr = ServerParam::i().catchableArea();  // catchable radius
    const double cd = cr * 2.0;    // catchable diameter

    const QTransform & transform = painter.worldTransform();

    const Vector2D selected_pos
        = ( ptr->selectType() == FormationEditData::SELECT_PLAYER
            ? ptr->currentState().players_[ptr->selectIndex()]
            : Vector2D::INVALIDATED );

    int unum = 0;
    for ( const Vector2D & p : ptr->currentState().players_ )
    {
        ++unum;

        const bool paired = ( f->pairedNumber( unum ) > 0
                              && f->roleType( unum ).side() == RoleType::Right );

        if ( p == selected_pos )
        {
            painter.setPen( M_selected_pen );
            painter.setBrush( paired
                              ? M_paired_brush
                              : M_player_brush );
            painter.drawEllipse( QRectF( p.x - r - 0.5, p.y - r - 0.5,
                                         d + 1.0, d + 1.0 ) );
        }
        else
        {
            painter.setPen( M_player_pen );
            painter.setBrush( paired
                              ? M_paired_brush
                              : M_player_brush );
            painter.drawEllipse( QRectF( p.x - r, p.y - r, d, d ) );
        }

        painter.setBrush( Qt::NoBrush );

        if ( unum == 1 )
        {
            // catchable area circle
            painter.drawEllipse( QRectF( p.x - cr, p.y - cr, cd, cd ) );
        }
        else if ( ! enlarge )
        {
            // kickable area circle
            painter.drawEllipse( QRectF( p.x - kr, p.y - kr, kd, kd ) );
        }

        painter.setPen( Qt::white );
        painter.setWorldMatrixEnabled( false );
        painter.drawText( transform.map( QPointF( p.x + r, p.y ) ),
                          QString::number( unum ) );
        painter.setWorldMatrixEnabled( true );
    }
}

/*-------------------------------------------------------------------*/
void
FormationEditorPainter::drawLayerTriangulation( QPainter & painter,
                                                const DelaunayTriangulation & triangulation,
                                                const LayerStyle & style )
{
    if ( triangulation.triangles().empty() )
    {
        // too few kernel points
        // no valid triangulation
        return;
    }

    if ( Options::instance().antiAliasing() )
    {
        setAntialiasFlag( painter, false );
    }

    if ( Options::instance().feditShowTriangulation() )
    {
        painter.setPen( style.triangle_pen_ );
        painter.setBrush( Qt::NoBrush );

        // EdgeCont = std::unordered_map< int, DelaunayTriangulationCore::EdgePtr > 
        for ( const DelaunayTriangulationCore::EdgeCont::value_type & e : triangulation.edges() )
        {
            if ( ! e.second )
            {
                std::cerr << "(FormationEditorPainter::drawLayerTriangulation) invalid edge: " << e.first
                          << " no edge pointer" << std::endl;
                continue;
            }
            const DelaunayTriangulationCore::Vertex * v0 = e.second->vertex( 0 );
            const DelaunayTriangulationCore::Vertex * v1 = e.second->vertex( 1 );
            if ( ! v0 || ! v1 )
            {
                std::cerr << "(FormationEditorPainter::drawLayerTriangulation) invalid edge: " << e.first
                          << " null vertex: v0=" << ( v0 ? 1 : 0 ) << " v1=" << ( v1 ? 1 : 0 )
                          << std::endl;
                continue;
            }

            painter.drawLine( QLineF( v0->pos().x, v0->pos().y,
                                      v1->pos().x, v1->pos().y ) );
        }
    }
    else
    {
        // only vertices

        const double r = M_transform.inverted().map( QLineF( 0.0, 0.0, 1.0, 0.0 ) ).length();
        const double d = r * 2.0;

        painter.setPen( style.triangle_pen_ );
        painter.setBrush( Qt::NoBrush );

        for ( const DelaunayTriangulationCore::Vertex & v : triangulation.vertices() )
        {
            painter.drawRect( QRectF( v.pos().x - r, v.pos().y - r, d, d ) );
        }
    }

    //
    // draw index of vertices

    //
    if ( style.draws_index_
         && Options::instance().feditShowIndex() )
    {
        //painter.setPen( Qt::darkRed );
        painter.setPen( Qt::darkMagenta );
        painter.setFont( M_fedit_font );

        const QTransform transform = painter.worldTransform();
        painter.setWorldMatrixEnabled( false );

        int count = 0;
        for ( const DelaunayTriangulationCore::Vertex & v : triangulation.vertices() )
        {
            painter.drawText( transform.map( QPointF( v.pos().x + 0.7, v.pos().y - 0.7 ) ),
                              QString::number( count ) );
            ++count;
        }

        painter.setWorldMatrixEnabled( true );
    }

    if ( Options::instance().antiAliasing() )
    {
        setAntialiasFlag( painter, true );
    }
}

/*-------------------------------------------------------------------*/
void
FormationEditorPainter::drawLayerContainedTriangle( QPainter & painter,
                                                    const DelaunayTriangulation & triangulation,
                                                    const LayerStyle & style )
{
    std::shared_ptr< const FormationEditData > ptr = M_main_data.formationEditData();
    if ( ! ptr )
    {
        return ;
    }

    if ( triangulation.triangles().empty() )
    {
        return;
    }

    const DelaunayTriangulationCore::Triangle * tri = triangulation.findTriangleContains( ptr->currentState().ball_ );

    if ( ! tri )
    {
        return;
    }

    if ( tri->vertex( 0 ) == nullptr
         || tri->vertex( 1 ) == nullptr
         || tri->vertex( 2 ) == nullptr )
    {
        return;
    }

    const QPointF vertices[3] = {
        QPointF( tri->vertex( 0 )->pos().x, tri->vertex( 0 )->pos().y ),
        QPointF( tri->vertex( 1 )->pos().x, tri->vertex( 1 )->pos().y ),
        QPointF( tri->vertex( 2 )->pos().x, tri->vertex( 2 )->pos().y )
    };

    painter.setPen( Qt::NoPen );
    painter.setBrush( style.contained_area_brush_ );
    painter.drawConvexPolygon( vertices, 3 );
}

/*-------------------------------------------------------------------*/
void
FormationEditorPainter::drawLayerPlayers( QPainter & painter,
                                          const Formation::ConstPtr & formation,
                                          const LayerStyle & style )
{
    std::shared_ptr< const FormationEditData > ptr = M_main_data.formationEditData();
    if ( ! ptr )
    {
        return;
    }

    if ( ! formation )
    {
        return;
    }

    const bool enlarge = Options::instance().enlargeMode();
    const double r = ( enlarge
                       ? ServerParam::i().defaultKickableArea() * 0.5
                       : ServerParam::instance().defaultPlayerSize() * 0.5 );
    const double d = r * 2.0;

    std::vector< Vector2D > players;
    players.reserve( 11 );
    formation->getPositions( ptr->currentState().ball_, players );

    int unum = 1;
    for ( std::vector< Vector2D >::const_iterator p = players.begin();
          p != players.end();
          ++p, ++unum )
    {
        const bool paired = ( formation->pairedNumber( unum ) > 0
                              && formation->roleType( unum ).side() == RoleType::Right );
        const QBrush & brush = ( paired ? style.paired_brush_ : style.player_brush_ );

        if ( style.draws_hollow_players_ )
        {
            // a thick edge of 2 pixels at any scale, so that a player of the
            // background under it can be seen (D21)
            QPen pen( brush.color() );
            pen.setWidthF( 2.0 );
            pen.setCosmetic( true );
            painter.setPen( pen );
            painter.setBrush( Qt::NoBrush );
        }
        else
        {
            painter.setPen( style.player_pen_ );
            painter.setBrush( brush );
        }
        painter.drawEllipse( QRectF( p->x - r, p->y - r, d, d ) );
    }

    const QTransform & transform = painter.worldTransform();
    painter.setWorldMatrixEnabled( false );
    painter.setFont( M_fedit_font );
    painter.setPen( style.number_pen_ );

    unum = 1;
    for ( std::vector< Vector2D >::const_iterator p = players.begin();
          p != players.end();
          ++p, ++unum )
    {
        painter.drawText( transform.map( QPointF( p->x + r, p->y ) ),
                          QString::number( unum ) );
    }
    painter.setWorldMatrixEnabled( true );
}

/*-------------------------------------------------------------------*/
void
FormationEditorPainter::drawGoalieMovableArea( QPainter & painter )
{
    std::shared_ptr< const FormationEditData > ptr = M_main_data.formationEditData();
    if ( ! ptr )
    {
        return;
    }

    if ( ptr->currentState().players_.empty() )
    {
        return;
    }

    const Vector2D goalie_pos = ptr->currentState().players_.front();
    const double catch_area = ServerParam::i().catchableArea();
    const double max_accel = ServerParam::i().maxDashPower() * ServerParam::i().defaultDashPowerRate() * ServerParam::i().defaultEffortMax();
    const double decay = ServerParam::i().defaultPlayerDecay();

    QColor base_color = DrawConfig::instance().fieldBrush().color();
    base_color.setAlphaF( 0.1 );

    double radius[10];

    double dist = 0.0;
    double speed = 0.0;
    for ( int i = 0; i < 10; ++i )
    {
        speed += max_accel;
        dist += speed;
        speed *= decay;

        radius[i] = dist + catch_area;
    }

    painter.setPen( QPen( Qt::black, 0, Qt::SolidLine ) );
    for ( int i = 9; i >= 0; --i )
    {
        painter.setBrush( QBrush( base_color.darker( 200 - 10*i ), Qt::SolidPattern ) );
        painter.drawEllipse( QRectF( goalie_pos.x - radius[i],
                                     goalie_pos.y - radius[i],
                                     radius[i]*2.0,
                                     radius[i]*2.0 ) );
    }

    const QTransform & transform = painter.worldTransform();
    painter.setWorldMatrixEnabled( false );
    painter.setPen( Qt::white );
    for ( int i = 0; i < 10; ++i )
    {
        QString str = QString::number( i + 1 );
        painter.drawText( transform.map( QPointF( goalie_pos.x - radius[i], goalie_pos.y ) ), str );
        painter.drawText( transform.map( QPointF( goalie_pos.x + radius[i], goalie_pos.y ) ), str );
        painter.drawText( transform.map( QPointF( goalie_pos.x, goalie_pos.y - radius[i] ) ), str );
        painter.drawText( transform.map( QPointF( goalie_pos.x, goalie_pos.y + radius[i] ) ), str );
    }
    painter.setWorldMatrixEnabled( true );
}

/*-------------------------------------------------------------------*/
void
FormationEditorPainter::drawShootLines( QPainter & painter )
{
    std::shared_ptr< const FormationEditData > ptr = M_main_data.formationEditData();
    if ( ! ptr )
    {
        return;
    }

    painter.setPen( QPen( QColor( 255, 140, 0 ), 0, Qt::SolidLine ) );
    painter.setBrush( Qt::NoBrush );

    const Vector2D ball = ptr->currentState().ball_;
    const double goal_line_x = -ServerParam::i().pitchHalfLength() - 0.001;
    const double goal_half_width = ServerParam::i().goalHalfWidth() - 0.1;
    const double bdecay = ServerParam::i().ballDecay();

    const QTransform & transform = painter.worldTransform();

    painter.drawLine( QLineF( ball.x, ball.y, goal_line_x, -goal_half_width ) );
    painter.drawLine( QLineF( ball.x, ball.y, goal_line_x, +goal_half_width ) );

    Vector2D ball_pos = ball;
    Vector2D ball_vel = Vector2D( goal_line_x, -goal_half_width ) - ball_pos;
    ball_vel.setLength( ServerParam::i().ballSpeedMax() );

    const int left_angle = qRound( ball_vel.th().degree() * -16 );
    int max_count = 0;
    int count = 1;
    while ( ball_pos.x > goal_line_x )
    {
        ball_pos += ball_vel;
        ball_vel *= bdecay;

        painter.drawRect( QRectF( ball_pos.x - 0.05, ball_pos.y - 0.05, 0.1, 0.1 ) );
        painter.setWorldMatrixEnabled( false );
        painter.drawText( transform.map( QPointF( ball_pos.x + 0.1, ball_pos.y ) ),
                          QString::number( count ) );
        painter.setWorldMatrixEnabled( true );

        if ( ++count > 15 )
        {
            break;
        }
    }
    max_count = std::max( max_count, count - 1 );

    ball_pos = ball;
    ball_vel = Vector2D( goal_line_x, +goal_half_width ) - ball_pos;
    ball_vel.setLength( ServerParam::i().ballSpeedMax() );

    const int right_angle = qRound( ball_vel.th().degree() * -16 );
    count = 1;
    while ( ball_pos.x > goal_line_x )
    {
        ball_pos += ball_vel;
        ball_vel *= bdecay;

        painter.drawRect( QRectF( ball_pos.x - 0.05, ball_pos.y - 0.05, 0.1, 0.1 ) );
        painter.setWorldMatrixEnabled( false );
        painter.drawText( transform.map( QPointF( ball_pos.x + 0.1, ball_pos.y ) ),
                          QString::number( count ) );
        painter.setWorldMatrixEnabled( true );

        if ( ++count > 15 )
        {
            break;
        }
    }
    max_count = std::max( max_count, count - 1 );

    int span_angle = 360*16 + ( right_angle - left_angle );
    if ( span_angle > 360*16 ) span_angle -= 360*16;

    double ball_move = 0.0;
    double ball_speed = ServerParam::i().ballSpeedMax();
    for ( int i = 0; i < max_count; ++i )
    {
        ball_move += ball_speed;
        painter.drawArc( QRectF( ball.x - ball_move, ball.y - ball_move, ball_move*2, ball_move*2 ),
                         left_angle, span_angle );
        ball_speed *= bdecay;
    }
}

/*-------------------------------------------------------------------*/
void
FormationEditorPainter::drawFreeKickCircle( QPainter & painter )
{
    std::shared_ptr< const FormationEditData > ptr = M_main_data.formationEditData();
    if ( ! ptr )
    {
        return;
    }

    painter.setPen( QPen( Qt::magenta, 0, Qt::SolidLine ) );
    painter.setBrush( Qt::NoBrush );

    const Vector2D ball = ptr->currentState().ball_;
    const double r = ServerParam::DEFAULT_CENTER_CIRCLE_R;

    painter.drawEllipse( QRectF( ball.x - r, ball.y - r, r*2, r*2 ) );
}
