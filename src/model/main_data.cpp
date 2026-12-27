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
#include "debug_log_data.h"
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
/*!
  \brief read the values and the index numbers of a heatmap. The broken data
  are told on the standard error.
  \param name the name of the heatmap
  \param text the text of the heatmap
  \param index_text the text of the index numbers of its cells, or empty
  \param place where it was written, for the messages, or empty
*/
std::shared_ptr< const rcsc::Heatmap >
decode_heatmap( const std::string & name,
                const std::string & text,
                const std::string & index_text,
                const std::string & place )
{
    const auto print_error = [&]( const std::string & reason ) {
        std::cerr << "heatmap [" << name << "]";
        if ( ! place.empty() )
        {
            std::cerr << ", " << place;
        }
        std::cerr << ": " << reason << std::endl;
    };

    std::string error;
    std::optional< rcsc::Heatmap > heatmap = rcsc::Heatmap::parse( text, &error );
    if ( ! heatmap )
    {
        print_error( error );
        return nullptr;
    }

    if ( ! index_text.empty() )
    {
        const std::optional< rcsc::Heatmap > index_map = rcsc::Heatmap::parse( index_text, &error );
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

/*-------------------------------------------------------------------*/
//! where a heatmap was written, for the messages: e.g. "line 12", "the debug log of left 7, time 100,0",
//! "the debug client of right 11, time 100,0"
std::string
get_heatmap_place( const MainData::CurrentHeatmap & current,
                   const int line )
{
    if ( current.source_ == Options::HEATMAP_FILE )
    {
        return ( line > 0
                 ? "line " + std::to_string( line )
                 : std::string() );
    }

    std::string place = ( current.source_ == Options::HEATMAP_DEBUG_LOG
                          ? "the debug log of "
                          : "the debug client of " );
    place += ( current.agent_.side() == rcsc::LEFT ? "left " : "right " );
    place += ( current.agent_.unum() == 12 ? std::string( "coach" ) : std::to_string( current.agent_.unum() ) );
    if ( current.time_ )
    {
        place += ", time " + std::to_string( current.time_->cycle() ) + ',' + std::to_string( current.time_->stopped() );
    }
    return place;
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

    Options::HeatmapOptions & opt = Options::instance().getHeatmapOptions( Options::HEATMAP_FILE );
    const std::vector< std::string > names = M_heatmap_holder.names();
    if ( std::find( names.begin(), names.end(), opt.name_ ) == names.end() )
    {
        opt.name_ = names.front();
    }
    opt.is_shown_ = true;
    return true;
}

/*-------------------------------------------------------------------*/
/*!

*/
bool
MainData::seekDebugLogData( const int unum,
                            const rcsc::GameTime & time )
{
    const bool result = M_debug_log_holder.seekData( unum, time );
    chooseDebugLogHeatmap( unum );
    return result;
}

/*-------------------------------------------------------------------*/
/*!

*/
bool
MainData::decrementDebugLogCycle( const int unum )
{
    const bool result = M_debug_log_holder.decrementCycle( unum );
    chooseDebugLogHeatmap( unum );
    return result;
}

/*-------------------------------------------------------------------*/
/*!

*/
bool
MainData::incrementDebugLogCycle( const int unum )
{
    const bool result = M_debug_log_holder.incrementCycle( unum );
    chooseDebugLogHeatmap( unum );
    return result;
}

/*-------------------------------------------------------------------*/
/*!

*/
void
MainData::chooseDebugLogHeatmap( const int unum )
{
    Options::HeatmapOptions & opt = Options::instance().getHeatmapOptions( Options::HEATMAP_DEBUG_LOG );
    const std::shared_ptr< const DebugLogData > data = M_debug_log_holder.getData( unum );
    if ( opt.name_.empty()
         && data
         && ! data->heatmapCont().empty() )
    {
        opt.name_ = data->heatmapCont().front().name_;
    }
}

/*-------------------------------------------------------------------*/
/*!

*/
void
MainData::chooseDebugClientHeatmap()
{
    Options::HeatmapOptions & opt = Options::instance().getHeatmapOptions( Options::HEATMAP_DEBUG_CLIENT );
    if ( opt.name_.empty() )
    {
        opt.name_ = M_view_holder.debugClientHeatmapHolder().firstName();
    }
}

/*-------------------------------------------------------------------*/
/*!

*/
rcsc::GameTime
MainData::get_debug_client_time( const MonitorViewData & view )
{
    rcsc::GameTime time = view.time();
    if ( view.playmode() == rcsc::PM_BeforeKickOff )
    {
        time.setStopped( 0 );
    }
    return time;
}

/*-------------------------------------------------------------------*/
/*!

*/
std::vector< std::string >
MainData::getHeatmapNames( const Options::HeatmapSource source ) const
{
    if ( source == Options::HEATMAP_FILE )
    {
        return M_heatmap_holder.names();
    }

    const AgentID agent = Options::instance().selectedAgent();
    if ( source == Options::HEATMAP_DEBUG_CLIENT )
    {
        const HeatmapHolder * const holder = ( agent.isNull()
                                               ? nullptr
                                               : M_view_holder.debugClientHeatmapHolder().find( agent ) );
        return ( holder
                 ? holder->names()
                 : std::vector< std::string >() );
    }

    std::vector< std::string > names;
    const std::shared_ptr< const DebugLogData > data = ( agent.isNull()
                                                         ? nullptr
                                                         : M_debug_log_holder.getData( agent.unum() ) );
    if ( data )
    {
        for ( const DebugLogData::HeatmapT & heatmap : data->heatmapCont() )
        {
            if ( std::find( names.begin(), names.end(), heatmap.name_ ) == names.end() )
            {
                names.push_back( heatmap.name_ );
            }
        }
    }
    return names;
}

/*-------------------------------------------------------------------*/
/*!

*/
std::optional< MainData::CurrentHeatmap >
MainData::getCurrentHeatmap( const Options::HeatmapSource source ) const
{
    const Options::HeatmapOptions & opt = Options::instance().getHeatmapOptions( source );
    if ( ! opt.is_shown_ )
    {
        return std::nullopt;
    }

    const MonitorViewData::ConstPtr view = getCurrentViewData();

    CurrentHeatmap current;
    current.source_ = source;
    current.name_ = opt.name_;

    // the text to be decoded, which keeps its owner (DecodedHeatmap)
    std::shared_ptr< const std::string > text;
    const std::string * index_text = nullptr;
    std::optional< rcsc::Heatmap::Range > range; // by the options, but the fixed one
    int line = 0;

    if ( source == Options::HEATMAP_FILE
         || source == Options::HEATMAP_DEBUG_CLIENT )
    {
        // without a game log, only the heatmap of the whole game of the file is found
        rcsc::GameTime time = ( view ? view->time() : rcsc::GameTime( -1, 0 ) );
        const HeatmapHolder * holder = &M_heatmap_holder;
        if ( source == Options::HEATMAP_DEBUG_CLIENT )
        {
            // as the other data of the debug client are drawn (DebugPainter, S42)
            const AgentID agent = Options::instance().selectedAgent();
            holder = ( agent.isNull() || ! view
                       ? nullptr
                       : M_view_holder.debugClientHeatmapHolder().find( agent ) );
            if ( ! holder )
            {
                return std::nullopt;
            }
            time = get_debug_client_time( *view );
            current.agent_ = agent;
        }

        const std::shared_ptr< const HeatmapHolder::Entry > entry = ( opt.keeps_last_
                                                                      ? holder->findLast( opt.name_, time )
                                                                      : holder->find( opt.name_, time ) );
        if ( ! entry )
        {
            return std::nullopt;
        }

        range = holder->range( opt.name_ );
        if ( ! range )
        {
            // no value in any frame
            return std::nullopt;
        }
        if ( opt.range_ == Options::HEATMAP_RANGE_FRAME
             && entry->range_ )
        {
            range = entry->range_;
        }

        current.time_ = entry->time_;
        text = std::shared_ptr< const std::string >( entry, &entry->text_ );
        index_text = &entry->index_text_;
        line = entry->line_;
    }
    else
    {
        // as the shapes of the debug log are drawn (DebugLogPainter, D12, D13)
        const AgentID agent = Options::instance().selectedAgent();
        const std::shared_ptr< const DebugLogData > data = ( agent.isNull()
                                                             ? nullptr
                                                             : M_debug_log_holder.getData( agent.unum() ) );
        if ( ! data
             || ! view
             || data->time() != view->time() )
        {
            return std::nullopt;
        }

        const DebugLogData::HeatmapT * const heatmap = data->findHeatmap( opt.name_ );
        if ( ! heatmap
             || ( heatmap->level_ & M_debug_log_holder.level() ) == 0
             || ! heatmap->range_ )
        {
            return std::nullopt;
        }

        // the range in the header, which the writer may have made wider (S37).
        // the range of all the frames is not found (D14).
        range = heatmap->range_;

        current.agent_ = agent;
        current.time_ = data->time();
        text = std::shared_ptr< const std::string >( data, &heatmap->text_ );
        index_text = &heatmap->index_text_;
    }

    current.range_ = ( opt.range_ == Options::HEATMAP_RANGE_FIXED
                       ? rcsc::Heatmap::Range{ opt.fixed_min_, opt.fixed_max_ }
                       : *range );

    DecodedHeatmap & decoded = M_decoded_heatmaps[ source ];
    if ( text != decoded.text_ )
    {
        decoded = DecodedHeatmap{ text, decode_heatmap( current.name_, *text, *index_text,
                                                        get_heatmap_place( current, line ) ) };
    }
    current.heatmap_ = decoded.heatmap_;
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
    chooseDebugClientHeatmap();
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

