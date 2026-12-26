// -*-c++-*-

/*!
  \file main_data.cpp
  \brief main data supplier class Source File.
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

 You should have receiveEd a copy of the GNU General Public License
 along with this code; see the file COPYING.  If not, write to
 the Free Software Foundation, 675 Mass Ave, Cambridge, MA 02139, USA.

 *EndCopyright:
 */

/////////////////////////////////////////////////////////////////////

#ifdef HAVE_CONFIG_H
#include <config.h>
#endif

#include "main_data.h"

#include "action_sequence_description.h"
#include "debug_client_parser.h"
#include "monitor_view_data.h"
#include "options.h"
#include "view_holder.h"
#include "features_log_parser.h"

#include <rcsc/rcg/parser_v4.h>
#include <rcsc/rcg/parser_simdjson.h>
#include <rcsc/gz/gzread_file.h>

#ifndef NO_TIMER
#include <rcsc/timer.h>
#endif

#ifdef HAVE_LIBZ
#include <rcsc/gz/gzfstream.h>
#endif

#include <algorithm>
#include <fstream>
#include <iostream>
#include <string>
#include <cassert>
#include <cmath>

namespace {

/*-------------------------------------------------------------------*/
//! read the values and the index numbers of a heatmap. The broken data are told on the standard error.
std::shared_ptr< const rcsc::Heatmap >
decode_heatmap( const std::string & name,
                const HeatmapHolder::Entry & entry )
{
    const auto print_error = [&]( const std::string & reason ) {
        std::cerr << "heatmap [" << name << "]";
        if ( entry.line_ > 0 )
        {
            std::cerr << ", line " << entry.line_;
        }
        std::cerr << ": " << reason << std::endl;
    };

    std::string error;
    std::optional< rcsc::Heatmap > heatmap = rcsc::Heatmap::parse( entry.text_, &error );
    if ( ! heatmap )
    {
        print_error( error );
        return nullptr;
    }

    if ( ! entry.index_text_.empty() )
    {
        const std::optional< rcsc::Heatmap > index_map = rcsc::Heatmap::parse( entry.index_text_, &error );
        if ( ! index_map )
        {
            print_error( "the index numbers: " + error );
        }
        else if ( ! heatmap->takeIndex( *index_map ) )
        {
            print_error( "the index numbers are of another grid" );
        }
    }
    return std::make_shared< const rcsc::Heatmap >( std::move( *heatmap ) );
}

}

/*-------------------------------------------------------------------*/
/*!

*/
MainData::MainData()
    : M_view_holder(),
      M_view_index( 0 ),
      M_action_sequence_id( -1 ),
      M_action_sequence_time( -1, 0 ),
      M_selected_features_group_time( -1, 0 ),
      M_selected_features_index( -1 )
{

}

/*-------------------------------------------------------------------*/
/*!

*/
MainData::~MainData()
{

}

/*-------------------------------------------------------------------*/
/*!

*/
void
MainData::clear()
{
    M_view_index = 0;
    M_view_holder.clear();
    M_debug_log_holder.clear();

    clearFeaturesLog();
}

/*-------------------------------------------------------------------*/
/*!

*/
bool
MainData::openRCG( const std::string & file_path )
{
    // the elapsed time includes reading (and decompressing) the file
#ifndef NO_TIMER
    rcsc::Timer timer;
#endif

    // read the whole file into memory. a gzip file is decompressed by librcsc
    // (with libdeflate or zlib, whichever librcsc is built with).
    // rcsc::gzread_file() returns false, without an exception, for a path
    // that is not a regular file (e.g. a directory) and for an error while
    // reading (e.g. std::bad_alloc for a huge file) since LIB-02 of librcsc.
    // it is a failure, and the data already loaded are kept.
    // (docs/plan/2026-11-25-00_rcg-load-in-memory.md D14,
    // docs/plan/2026-12-23-00_export-range-param-map.md S5)
    std::string data;
    if ( ! rcsc::gzread_file( file_path, &data ) )
    {
        std::cerr << "Failed to read rcg file [" << file_path << "]" << std::endl;
        return false;
    }

    // clear all data
    clear();

    // create rcg parser
    rcsc::rcg::Parser::Ptr parser = rcsc::rcg::Parser::create( data.data(), data.size() );

    // do parse & handle data
    if ( ! parser
         || ! parser->parse( data.data(), data.size(), M_view_holder ) )
    {
        std::cerr << __FILE__ << ": Failed to parse [" << file_path << "]." << std::endl;
        return false;
    }
#ifndef NO_TIMER
    std::cerr << "RCG parser elapsed time = " << timer.elapsedReal() << "[ms]" << std::endl;
#endif

    std::cerr << "opened [" << file_path << ']'
              << " data size = " << M_view_holder.monitorViewCont().size()
              << std::endl;
    return true;
}


/*-------------------------------------------------------------------*/
/*!

*/
bool
MainData::saveRCG( const std::string & file_path ) const
{
    std::cerr << __FILE__ ": (saveRCG) save data to the file ["
              << file_path << "]" << std::endl;

    if ( file_path.empty() )
    {
        std::cerr << __FILE__ << ": (saveRCG) Empty file path!" << std::endl;
        return false;
    }

    std::unique_ptr< std::ostream > fout;

#ifdef HAVE_LIBZ
    if ( file_path.ends_with( ".gz" ) )
    {
        fout = std::make_unique< rcsc::gzofstream >( file_path.c_str() );
    }
    else
#endif
    {
        fout = std::make_unique< std::ofstream >( file_path.c_str(),
                                                  std::ios_base::out | std::ios_base::binary );
    }

    if ( ! fout
         || fout->fail() )
    {
        std::cerr << __FILE__ << ": ***ERROR*** (saveRCG)"
                  << " failed to create the new rcg file ["
                  << file_path << ']' << std::endl;
        return false;
    }

    M_view_holder.saveRCG( *fout );

    fout->flush();

    return true;
}

/*-------------------------------------------------------------------*/
bool
MainData::openFeaturesLog( const std::string & filepath )
{
    std::ifstream fin( filepath );

    if ( ! fin.is_open() )
    {
        return false;
    }

    clearFeaturesLog();

    FeaturesLogParser parser;
    M_features_log = parser.parse( fin );

    if ( ! M_features_log )
    {
        std::cerr << "(MainData::openFeaturesLog) Null Features Log" << std::endl;
        return false;
    }

    // std::cerr << "(MainData::openFeaturesLog) opened " << filepath << std::endl;

    return true;
}

/*-------------------------------------------------------------------*/
/*!

*/
bool
MainData::openDrawData( const std::string & filepath )
{
    return M_draw_data_holder.open( filepath );
}

/*-------------------------------------------------------------------*/
/*!

*/
bool
MainData::openHeatmap( const std::string & filepath,
                       std::string * error )
{
    if ( ! M_heatmap_holder.openFile( filepath, error ) )
    {
        return false;
    }

    const std::vector< std::string > names = M_heatmap_holder.names( AgentID() );
    if ( std::find( names.begin(), names.end(), Options::instance().heatmapName() ) == names.end() )
    {
        Options::instance().setHeatmapName( names.front() );
    }
    Options::instance().setShowHeatmap( true );
    return true;
}

/*-------------------------------------------------------------------*/
/*!

*/
std::optional< MainData::CurrentHeatmap >
MainData::getCurrentHeatmap() const
{
    const Options & opt = Options::instance();
    if ( ! opt.showHeatmap() )
    {
        return std::nullopt;
    }

    // without a game log, only the heatmap of the whole game is found
    const MonitorViewData::ConstPtr view = getCurrentViewData();
    const rcsc::GameTime time = ( view ? view->time() : rcsc::GameTime( -1, 0 ) );

    CurrentHeatmap current;
    current.key_ = HeatmapHolder::Key{ AgentID(), opt.heatmapName() };
    current.entry_ = ( opt.heatmapKeepLast()
                       ? M_heatmap_holder.findLast( current.key_, time )
                       : M_heatmap_holder.find( current.key_, time ) );
    const std::optional< rcsc::Heatmap::Range > all = M_heatmap_holder.range( current.key_ );
    if ( ! current.entry_
         || ! all )
    {
        return std::nullopt;
    }

    current.range_ = *all;
    if ( opt.heatmapRange() == Options::HEATMAP_RANGE_FRAME
         && current.entry_->range_ )
    {
        current.range_ = *current.entry_->range_;
    }
    else if ( opt.heatmapRange() == Options::HEATMAP_RANGE_FIXED )
    {
        current.range_ = rcsc::Heatmap::Range{ opt.heatmapFixedMin(), opt.heatmapFixedMax() };
    }

    if ( current.entry_ != M_decoded_entry )
    {
        M_decoded_entry = current.entry_;
        M_decoded_heatmap = decode_heatmap( current.key_.name_, *current.entry_ );
    }
    current.heatmap_ = M_decoded_heatmap;
    return current;
}

/*-------------------------------------------------------------------*/
/*!

*/
bool
MainData::receiveMonitorPacket( const char * message,
                                const int client_version )
{
    // if ( client_version == 4 )
    // {
    //     rcsc::rcg::ParserV5 p;
    //     return p.parseLine( 0, message, M_view_holder );
    // }
    if ( client_version == -1 )
    {
        static rcsc::rcg::ParserSimdJSON p;
        return p.parseData( message, M_view_holder );
    }
    else if ( client_version >= 3 )
    {
        static rcsc::rcg::ParserV4 p;
        return p.parseLine( 0, message, M_view_holder );
    }

    return false;
}

/*-------------------------------------------------------------------*/
/*!

*/
bool
MainData::receiveMonitorPacket( const rcsc::rcg::dispinfo_t2 & disp2 )
{
    return M_view_holder.handleDispInfo2( disp2 );
}

/*-------------------------------------------------------------------*/
/*!

*/
bool
MainData::receiveMonitorPacket( const rcsc::rcg::dispinfo_t & disp1 )
{
    return M_view_holder.handleDispInfo( disp1 );
}

/*-------------------------------------------------------------------*/
/*!

*/
void
MainData::receiveDebugClientPacket( const char * message )
{
    DebugClientParser parser;
    parser.parse( message, M_view_holder );
}

/*-------------------------------------------------------------------*/
/*!

*/
void
MainData::update( const int width,
                  const int height )
{
    updateViewState( width, height );
    syncFormationEditBall();
}

/*-------------------------------------------------------------------*/
/*!

*/
void
MainData::syncFormationEditBall()
{
    if ( ! Options::instance().feditBallSyncMove()
         || ! M_formation_edit_data )
    {
        return;
    }

    MonitorViewData::ConstPtr view = getViewData( viewIndex() );
    if ( view )
    {
        M_formation_edit_data->moveBallTo( view->ball().x(), view->ball().y() );
    }
}

/*-------------------------------------------------------------------*/
/*!

*/
void
MainData::updateViewState( const int width,
                           const int height )
{
    const Options & opt = Options::instance();

    MonitorViewData::ConstPtr view = getViewData( viewIndex() );

    // update selected number
    if ( opt.isPlayerAutoSelect() )
    {
        selectBallNearestPlayer( view );
    }

    if ( view )
    {
        //
        // update focus point
        //
        if ( opt.focusType() == Options::FOCUS_BALL )
        {
            Options::instance().updateFocusPoint( view->ball().x_, view->ball().y_ );
        }
        else if ( opt.focusType() == Options::FOCUS_PLAYER
                  && opt.selectedNumber() != 0 )
        {
            int id = opt.selectedNumber();
            if ( id < 0 )
            {
                id = -id + 11;
            }
            id -= 1;

            const rcsc::rcg::PlayerT & p = view->players()[id];
            if ( p.isAlive() )
            {
                Options::instance().updateFocusPoint( p.x(), p.y() );
            }
        }
        else
        {
            // already set
        }
    }

    // update field scale and related things
    Options::instance().updateFieldSize( width, height );
}

/*-------------------------------------------------------------------*/
/*!

*/
void
MainData::selectBallNearestPlayer( MonitorViewData::ConstPtr view )
{
    if ( ! view )
    {
        return;
    }

    Options::AgentSelectType old_type = Options::instance().agentSelectType();

    rcsc::Vector2D ball_pos( view->ball().x(), view->ball().y() );
    double min_dist2 = 40000.0;

    rcsc::SideID side = rcsc::NEUTRAL;
    int unum = 0;

    const std::size_t first = ( old_type == Options::SELECT_AUTO_RIGHT
                                ? 11
                                : 0 );
    const std::size_t last = ( old_type == Options::SELECT_AUTO_LEFT
                               ? 11
                               : 22 );
    const std::vector< rcsc::rcg::PlayerT > & players = view->players();
    for ( std::size_t i = first; i < last; ++i )
    {
        if ( players[i].isAlive() )
        {
            double d2 = ball_pos.dist2( rcsc::Vector2D( players[i].x(),
                                                        players[i].y() ) );
            if ( d2 < min_dist2 )
            {
                min_dist2 = d2;
                side = players[i].side();
                unum = players[i].unum();
            }
        }
    }

    if ( unum != 0 )
    {
        Options::instance().setSelectedNumber( side, unum );
    }
}

/*-------------------------------------------------------------------*/
/*!

*/
bool
MainData::setViewDataIndex( const int index )
{
    if ( index < 0 )
    {
        M_view_index = 0;
        return false;
    }

    std::size_t idx = static_cast< std::size_t >( index );

    if ( M_view_index == idx
         || idx >= viewHolder().monitorViewCont().size() )
    {
        return false;
    }

    M_view_index = idx;

    return true;
}

/*-------------------------------------------------------------------*/
/*!

*/
bool
MainData::setViewDataIndexFirst()
{
    M_view_index = 0;

    return ( ! M_view_holder.monitorViewCont().empty() );
}

/*-------------------------------------------------------------------*/
/*!

*/
bool
MainData::setViewDataIndexLast()
{
    if ( M_view_holder.monitorViewCont().empty() )
    {
        M_view_index = 0;
        return false;
    }

    M_view_index = M_view_holder.monitorViewCont().size() - 1;
    return true;
}

/*-------------------------------------------------------------------*/
/*!

*/
bool
MainData::setViewDataCycle( const int cycle )
{
    std::size_t view_index = M_view_holder.getIndexOf( cycle );

    if ( view_index == M_view_index )
    {
        return false;
    }

    M_view_index = view_index;
    return true;
}

/*-------------------------------------------------------------------*/
/*!

*/
bool
MainData::setViewDataCycle( const rcsc::GameTime & t )
{

    std::size_t view_index = M_view_holder.getIndexOf( t );

    if ( view_index == M_view_index )
    {
        return false;
    }

    M_view_index = view_index;
    return true;
}

/*-------------------------------------------------------------------*/
/*!

*/
bool
MainData::setViewDataStepBack()
{
    if ( 0 < M_view_index )
    {
        --M_view_index;
        return true;
    }
    else
    {
        if ( Options::instance().autoLoopMode() )
        {
            M_view_index = viewHolder().monitorViewCont().size() - 1;
            return true;
        }
    }

    return false;
}

/*-------------------------------------------------------------------*/
/*!

*/
bool
MainData::setViewDataStepForward()
{
    if ( M_view_index < viewHolder().monitorViewCont().size() - 1 )
    {
        ++M_view_index;
        return true;
    }
    else
    {
        if ( Options::instance().autoLoopMode() )
        {
            M_view_index = 0;
            return true;
        }
    }

    return false;
}

/*-------------------------------------------------------------------*/
void
MainData::updateFeaturesLabelValue( const rcsc::GameTime & time,
                                    const int index,
                                    const int new_value )
{
    M_features_log->updateLabelValue( time, index, new_value );
}

