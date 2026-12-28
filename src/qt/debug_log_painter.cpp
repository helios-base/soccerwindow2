// -*-c++-*-

/*!
  \file debug_log_painter.cpp
  \brief debug log_info painter class Source File.
*/

/*
 *Copyright:

 Copyright (C) Hidehisa Akicyama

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

#include "debug_log_painter.h"

#include "draw_config.h"

#include "options.h"
#include "main_data.h"
#include "debug_log_data.h"
#include "debug_log_holder.h"

#include <iostream>
#include <numbers>

namespace {

/*-------------------------------------------------------------------*/
/*!
  \brief make the rectangle on the screen of a rectangle in a debug log
  \param rect the rectangle in the coordinates of the agent
  \param reverse -1.0 to rotate the coordinates of an agent of the right team
  \return the normalized rectangle on the screen

  The two opposite corners are converted, because a corner alone becomes the
  opposite one when the field is rotated on the screen
  (docs/plan/2026-12-25-00_heatmap.md 4.8, S39).
*/
QRectF
make_screen_rect( const DebugLogData::RectT & rect,
                  const double reverse )
{
    const Options & opt = Options::instance();

    return QRectF( QPointF( opt.screenX( rect.left_ * reverse ),
                            opt.screenY( rect.top_ * reverse ) ),
                   QPointF( opt.screenX( ( rect.left_ + rect.width_ ) * reverse ),
                            opt.screenY( ( rect.top_ + rect.height_ ) * reverse ) ) ).normalized();
}

}

/*-------------------------------------------------------------------*/
/*!

*/
void
DebugLogPainter::draw( QPainter & painter )
{
    const Options & opt = Options::instance();

    if ( ! opt.showDebugLogObjects() )
    {
        return;
    }

    const int level = M_main_data.debugLogHolder().level();
    if ( level == 0 )
    {
        return;
    }

    const int number = opt.selectedNumber();
    if ( number == 0 )
    {
        return;
    }

    const int unum = std::abs( number );

    std::shared_ptr< const DebugLogData > data = M_main_data.debugLogHolder().getData( unum );

    if ( ! data )
    {
        return;
    }

    MonitorViewData::ConstPtr monitor_view = M_main_data.getCurrentViewData();
    if ( ! monitor_view )
    {
        return;
    }

    if ( monitor_view->time() != data->time() )
    {
        return;
    }

    const rcsc::SideID player_side = ( number < 0 ? rcsc::RIGHT : rcsc::LEFT );

    if ( opt.antiAliasing() )
    {
        painter.setRenderHint( QPainter::Antialiasing, false );
    }


    drawPoints( painter, player_side, *data );
    drawLines( painter, player_side, *data );
    drawArcs( painter, player_side, *data );
    drawCircles( painter, player_side, *data );
    drawTriangles( painter, player_side, *data );
    drawRectangles( painter, player_side, *data );
    drawSectors( painter, player_side, *data );
    drawMessages( painter, player_side, *data );

    drawActionSequence( painter, player_side );

    if ( opt.antiAliasing() )
    {
        painter.setRenderHint( QPainter::Antialiasing, true );
    }
}

/*-------------------------------------------------------------------*/
/*!

*/
void
DebugLogPainter::drawPoints( QPainter & painter,
                             const rcsc::SideID player_side,
                             const DebugLogData & log_data ) const
{
    const int level = M_main_data.debugLogHolder().level();

    const Options & opt = Options::instance();
    const DrawConfig & dconf = DrawConfig::instance();

    const double reverse = ( player_side == rcsc::LEFT
                             ? 1.0
                             : -1.0 );

    painter.setBrush( dconf.transparentBrush() );

    for ( DebugLogData::PointCont::const_reference v : log_data.pointCont() )
    {
        if ( level & v.level_ )
        {
            QColor col( v.color_.c_str() );
            if ( col.isValid() )
            {
                painter.setPen( col );
            }
            else
            {
                painter.setPen( dconf.debugShapePen() );
            }

            painter.drawPoint( QPointF( opt.screenX( v.x_ * reverse ),
                                        opt.screenY( v.y_ * reverse ) ) );
        }
    }

}

/*-------------------------------------------------------------------*/
/*!

*/
void
DebugLogPainter::drawLines( QPainter & painter,
                            const rcsc::SideID player_side,
                            const DebugLogData & log_data ) const
{
    const int level = M_main_data.debugLogHolder().level();

    const Options & opt = Options::instance();
    const DrawConfig & dconf = DrawConfig::instance();

    const double reverse = ( player_side == rcsc::LEFT
                             ? 1.0
                             : -1.0 );

    painter.setBrush( dconf.transparentBrush() );

    for ( DebugLogData::LineCont::const_reference v : log_data.lineCont() )
    {
        if ( level & v.level_ )
        {
            QColor col( v.color_.c_str() );
            if ( col.isValid() )
            {
                painter.setPen( col );
            }
            else
            {
                painter.setPen( dconf.debugShapePen() );
            }

            painter.drawLine( QLineF( opt.screenX( v.x1_ * reverse ),
                                      opt.screenY( v.y1_ * reverse ),
                                      opt.screenX( v.x2_ * reverse ),
                                      opt.screenY( v.y2_ * reverse ) ) );
        }
    }
}

/*-------------------------------------------------------------------*/
/*!

*/
void
DebugLogPainter::drawArcs( QPainter & painter,
                           const rcsc::SideID player_side,
                           const DebugLogData & log_data ) const
{
    const int level = M_main_data.debugLogHolder().level();

    const Options & opt = Options::instance();
    const DrawConfig & dconf = DrawConfig::instance();

    const double reverse = ( player_side == rcsc::LEFT
                             ? 1.0
                             : -1.0 );

    painter.setBrush( dconf.transparentBrush() );

    for ( DebugLogData::ArcCont::const_reference v : log_data.arcCont() )
    {
        if ( level & v.level_ )
        {
            QColor col( v.color_.c_str() );
            if ( col.isValid() )
            {
                painter.setPen( col );
            }
            else
            {
                painter.setPen( dconf.debugShapePen() );
            }

            const double circumference_factor = ( 2.0 * std::numbers::pi ) * std::fabs( v.span_angle_ / 360.0 );
            const double len = ( v.r_ * opt.fieldScale() ) * circumference_factor;

            const int min_min_loop = ( v.span_angle_ < 45.0
                                       ? 1
                                       : v.span_angle_ < 90.0
                                       ? 2
                                       : v.span_angle_ < 180.0
                                       ? 3
                                       : 4 );

            const int loop = std::min( std::max( min_min_loop,
                                                 static_cast< int >( rint( len / 32.0 ) ) ),
                                       18 );

            const double angle_step = ( loop == 1
                                        ? 0.0
                                        : v.span_angle_ / ( loop - 1 ) );

            rcsc::AngleDeg angle = v.start_angle_;
            rcsc::Vector2D rpos = rcsc::Vector2D::polar2vector( v.r_, angle );

            if ( loop == 1 )
            {
                painter.drawPoint( QPointF( opt.screenX( ( v.x_ + rpos.x ) * reverse ),
                                            opt.screenY( ( v.y_ + rpos.y ) * reverse ) ) );
                continue;
            }


            QPainterPath path;

            path.moveTo( opt.screenX( ( v.x_ + rpos.x ) * reverse ),
                         opt.screenY( ( v.y_ + rpos.y ) * reverse ) );

            angle += angle_step;
            for ( int i = 1; i < loop; ++i, angle += angle_step )
            {
                rpos = rcsc::Vector2D::polar2vector( v.r_, angle );
                path.lineTo( opt.screenX( ( v.x_ + rpos.x ) * reverse ),
                             opt.screenY( ( v.y_ + rpos.y ) * reverse ) );
            }

            painter.drawPath( path );
        }
    }
}

/*-------------------------------------------------------------------*/
/*!

*/
void
DebugLogPainter::drawCircles( QPainter & painter,
                              const rcsc::SideID player_side,
                              const DebugLogData & log_data ) const
{
    const int level = M_main_data.debugLogHolder().level();

    const Options & opt = Options::instance();
    const DrawConfig & dconf = DrawConfig::instance();

    const double reverse = ( player_side == rcsc::LEFT
                             ? 1.0
                             : -1.0 );

    for ( DebugLogData::CircleCont::const_reference v : log_data.filledCircleCont() )
    {
        if ( level & v.level_ )
        {
            QColor col( v.color_.c_str() );
            if ( col.isValid() )
            {
                painter.setPen( col );
                painter.setBrush( col );
            }
            else
            {
                painter.setPen( dconf.debugShapePen() );
                painter.setBrush( dconf.debugShapePen().color() );
            }

            // the center is converted, not a corner, as the field may be
            // rotated (docs/plan/2026-12-25-00_heatmap.md 4.8, S39)
            const double r = opt.scale( v.r_ );
            painter.drawEllipse( QPointF( opt.screenX( v.x_ * reverse ),
                                          opt.screenY( v.y_ * reverse ) ),
                                 r, r );
        }
    }

    painter.setBrush( dconf.transparentBrush() );

    for ( DebugLogData::CircleCont::const_reference v : log_data.circleCont() )
    {
        if ( level & v.level_ )
        {
            QColor col( v.color_.c_str() );
            if ( col.isValid() )
            {
                painter.setPen( col );
            }
            else
            {
                painter.setPen( dconf.debugShapePen() );
            }

            const double r = opt.scale( v.r_ );
            painter.drawEllipse( QPointF( opt.screenX( v.x_ * reverse ),
                                          opt.screenY( v.y_ * reverse ) ),
                                 r, r );
        }
    }
}

/*-------------------------------------------------------------------*/
/*!

*/
void
DebugLogPainter::drawTriangles( QPainter & painter,
                                const rcsc::SideID player_side,
                                const DebugLogData & log_data ) const
{
    const int level = M_main_data.debugLogHolder().level();

    const Options & opt = Options::instance();
    const DrawConfig & dconf = DrawConfig::instance();

    const double reverse = ( player_side == rcsc::LEFT
                             ? 1.0
                             : -1.0 );

    for ( DebugLogData::TriangleCont::const_reference v : log_data.filledTriangleCont() )
    {
        if ( level & v.level_ )
        {
            QColor col( v.color_.c_str() );
            if ( col.isValid() )
            {
                painter.setPen( col );
                painter.setBrush( col );
            }
            else
            {
                painter.setPen( dconf.debugShapePen() );
                painter.setBrush( dconf.debugShapePen().color() );
            }

            QPointF points[4];
            points[0].setX( opt.screenX( v.x1_ * reverse ) );
            points[0].setY( opt.screenY( v.y1_ * reverse ) );
            points[1].setX( opt.screenX( v.x2_ * reverse ) );
            points[1].setY( opt.screenY( v.y2_ * reverse ) );
            points[2].setX( opt.screenX( v.x3_ * reverse ) );
            points[2].setY( opt.screenY( v.y3_ * reverse ) );
            points[3] = points[0];

            painter.drawPolyline( points, 4 );
        }
    }

    painter.setBrush( dconf.transparentBrush() );

    for ( DebugLogData::TriangleCont::const_reference v : log_data.triangleCont() )
    {
        if ( level & v.level_ )
        {
            QColor col( v.color_.c_str() );
            if ( col.isValid() )
            {
                painter.setPen( col );
            }
            else
            {
                painter.setPen( dconf.debugShapePen() );
            }

            QPointF points[4];
            points[0].setX( opt.screenX( v.x1_ * reverse ) );
            points[0].setY( opt.screenY( v.y1_ * reverse ) );
            points[1].setX( opt.screenX( v.x2_ * reverse ) );
            points[1].setY( opt.screenY( v.y2_ * reverse ) );
            points[2].setX( opt.screenX( v.x3_ * reverse ) );
            points[2].setY( opt.screenY( v.y3_ * reverse ) );
            points[3] = points[0];

            painter.drawPolyline( points, 4 );
        }
    }
}

/*-------------------------------------------------------------------*/
/*!

*/
void
DebugLogPainter::drawRectangles( QPainter & painter,
                                 const rcsc::SideID player_side,
                                 const DebugLogData & log_data ) const
{
    const int level = M_main_data.debugLogHolder().level();

    const DrawConfig & dconf = DrawConfig::instance();

    const double reverse = ( player_side == rcsc::LEFT
                             ? 1.0
                             : -1.0 );

    for ( DebugLogData::RectCont::const_reference v : log_data.filledRectCont() )
    {
        if ( level & v.level_ )
        {
            QColor col( v.color_.c_str() );
            if ( col.isValid() )
            {
                painter.setPen( col );
                painter.setBrush( col );
            }
            else
            {
                painter.setPen( dconf.debugShapePen() );
                painter.setBrush( dconf.debugShapePen().color() );
            }

            painter.drawRect( make_screen_rect( v, reverse ) );
        }
    }

    painter.setBrush( dconf.transparentBrush() );

    for ( DebugLogData::RectCont::const_reference v : log_data.rectCont() )
    {
        if ( level & v.level_ )
        {
            QColor col( v.color_.c_str() );
            if ( col.isValid() )
            {
                painter.setPen( col );
            }
            else
            {
                painter.setPen( dconf.debugShapePen() );
            }

            painter.drawRect( make_screen_rect( v, reverse ) );
        }
    }
}

namespace {
/*-------------------------------------------------------------------*/
/*!

*/
void
draw_sector( QPainter & painter,
             const rcsc::SideID player_side,
             const DebugLogData::SectorT & sector )
{
    const Options & opt = Options::instance();
    const double reverse = ( player_side == rcsc::LEFT
                             ? 1.0
                             : -1.0 );

    const double circumference_factor = ( 2.0 * std::numbers::pi ) * std::fabs( sector.span_angle_ / 360.0 );
    const double min_len = ( sector.min_r_ * opt.fieldScale() ) * circumference_factor;
    const double max_len = ( sector.max_r_ * opt.fieldScale() ) * circumference_factor;

    const int min_min_loop = ( sector.span_angle_ < 1.0
                               ? 1
                               : sector.span_angle_ < 45.0
                               ? 4
                               : sector.span_angle_ < 90.0
                               ? 6
                               : sector.span_angle_ < 180.0
                               ? 8
                               : sector.span_angle_ < 270.0
                               ? 12
                               : 16 );

    const int min_loop = std::min( std::max( min_min_loop,
                                             static_cast< int >( rint( min_len / 32.0 ) ) ),
                                   18 );
    const int max_loop = std::min( std::max( min_min_loop,
                                             static_cast< int >( rint( max_len / 32.0 ) ) ),
                                   18 );

    const double min_angle_step = ( min_loop == 1
                                    ? 0.0
                                    : sector.span_angle_ / ( min_loop - 1 ) );
    const double max_angle_step = ( min_loop == 1
                                    ? 0.0
                                    : sector.span_angle_ / ( max_loop - 1 ) );

    QPainterPath path;

    rcsc::AngleDeg angle = sector.start_angle_;

    rcsc::Vector2D rpos = rcsc::Vector2D::polar2vector( sector.max_r_, angle );
    path.moveTo( opt.screenX( ( sector.x_ + rpos.x ) * reverse ),
                 opt.screenY( ( sector.y_ + rpos.y ) * reverse ) );

    angle += max_angle_step;
    for ( int i = 1; i < max_loop; ++i, angle += max_angle_step )
    {
        rpos = rcsc::Vector2D::polar2vector( sector.max_r_, angle );
        path.lineTo( opt.screenX( ( sector.x_ + rpos.x  ) * reverse ),
                     opt.screenY( ( sector.y_ + rpos.y ) * reverse ) );
    }

    if ( sector.max_r_ <= 1.0e-5 )
    {
        rpos = rcsc::Vector2D::polar2vector( sector.min_r_, angle );
    }
    else
    {
        rpos *= sector.min_r_ / sector.max_r_;
    }

    path.lineTo( opt.screenX( ( sector.x_ + rpos.x  ) * reverse ),
                 opt.screenY( ( sector.y_ + rpos.y ) * reverse ) );

    angle -= min_angle_step;
    for ( int i = 0; i < min_loop; ++i, angle -= min_angle_step )
    {
        rpos = rcsc::Vector2D::polar2vector( sector.min_r_, angle );
        path.lineTo( opt.screenX( ( sector.x_ + rpos.x  ) * reverse ),
                     opt.screenY( ( sector.y_ + rpos.y ) * reverse ) );
    }

    path.closeSubpath();

    painter.drawPath( path );
}

}


/*-------------------------------------------------------------------*/
/*!

*/
void
DebugLogPainter::drawSectors( QPainter & painter,
                              const rcsc::SideID player_side,
                              const DebugLogData & log_data ) const
{
    const int level = M_main_data.debugLogHolder().level();

    const DrawConfig & dconf = DrawConfig::instance();

    for ( DebugLogData::SectorCont::const_reference v : log_data.filledSectorCont() )
    {
        if ( level & v.level_ )
        {
            QColor col( v.color_.c_str() );
            if ( col.isValid() )
            {
                painter.setPen( col );
                painter.setBrush( col );
            }
            else
            {
                painter.setPen( dconf.debugShapePen() );
                painter.setBrush( dconf.debugShapePen().color() );
            }

            draw_sector( painter, player_side, v );
        }
    }

    painter.setBrush( dconf.transparentBrush() );

    for ( DebugLogData::SectorCont::const_reference v : log_data.sectorCont() )
    {
        if ( level & v.level_ )
        {
            QColor col( v.color_.c_str() );
            if ( col.isValid() )
            {
                painter.setPen( col );
            }
            else
            {
                painter.setPen( dconf.debugShapePen() );
            }

            draw_sector( painter, player_side, v );
        }
    }
}

/*-------------------------------------------------------------------*/
/*!

*/
void
DebugLogPainter::drawMessages( QPainter & painter,
                               const rcsc::SideID player_side,
                               const DebugLogData & log_data ) const
{
    const int level = M_main_data.debugLogHolder().level();

    const Options & opt = Options::instance();
    const DrawConfig & dconf = DrawConfig::instance();

    const double reverse = ( player_side == rcsc::LEFT
                             ? 1.0
                             : -1.0 );

    painter.setFont( dconf.debugLogMessageFont() );
    painter.setBrush( dconf.transparentBrush() );

    for ( DebugLogData::MessageCont::const_reference v : log_data.messageCont() )
    {
        if ( level & v.level_ )
        {
            QColor col( v.color_.c_str() );
            if ( col.isValid() )
            {
                painter.setPen( col );
            }
            else
            {
                painter.setPen( dconf.debugLogMessageFontPen() );
            }

            painter.drawText( QPointF( opt.screenX( v.x_ * reverse ),
                                       opt.screenY( v.y_ * reverse ) ),
                              QString::fromStdString( v.message_ ) );
        }
    }

}

/*-------------------------------------------------------------------*/
/*!

*/
void
DebugLogPainter::drawActionSequence( QPainter & painter,
                                     const rcsc::SideID player_side ) const
{
    if ( M_main_data.actionSequenceTime() != M_main_data.debugLogHolder().currentTime() )
    {
        return;
    }

    ActionSequenceDescription::ConstPtr ptr = M_main_data.getSelectedActionSequence();
    if ( ! ptr
         || ptr->actions().empty() )
    {
        return;
    }

    const Options & opt = Options::instance();
    const DrawConfig & dconf = DrawConfig::instance();

    const double reverse = ( player_side == rcsc::LEFT
                             ? 1.0
                             : -1.0 );

    painter.setBrush( dconf.transparentBrush() );

    double r = opt.scale( 0.5 );
    for ( const ActionDescription & v : ptr->actions() )
    {
        QPointF to( opt.screenX( v.toPos().x * reverse ),
                    opt.screenY( v.toPos().y * reverse ) );

        if ( v.category() == ActionDescription::PASS )
        {
            painter.setPen( dconf.debugActionPassPen() );
        }
        else
        {
            painter.setPen( dconf.debugActionSequencePen() );
        }

        painter.drawLine( QPointF( opt.screenX( v.fromPos().x * reverse ),
                                   opt.screenY( v.fromPos().y * reverse ) ),
                          to );
        painter.drawEllipse( to, r, r );
    }

    painter.setPen( dconf.debugLogMessageFontPen() );
    for ( const ActionDescription & v : ptr->actions() )
    {
        QPointF to( opt.screenX( v.toPos().x * reverse ) + r,
                    opt.screenY( v.toPos().y * reverse ) + r );
        painter.drawText( to, QString( "%1,%2" ).arg( v.safeLevel() ).arg( v.value() ) );
    }

    QPointF text_pos( opt.screenX( ptr->actions().back().toPos().x * reverse ) + r,
                      opt.screenY( ptr->actions().back().toPos().y * reverse ) - r );

    painter.setPen( dconf.debugActionSequencePen() );
    painter.drawText( text_pos, QString::number( ptr->value() ) );
}
