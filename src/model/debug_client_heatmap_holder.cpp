// -*-c++-*-

/*!
  \file debug_client_heatmap_holder.cpp
  \brief the holder of the heatmaps sent by the debug clients Source File.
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

#include "debug_client_heatmap_holder.h"

#include <rcsc/common/heatmap.h>

#include <iostream>
#include <map>
#include <memory>
#include <vector>

namespace {

//! the errors told one by one: an agent may send the same broken message in every cycle
constexpr int MAX_ERRORS = 10;

}

/*-------------------------------------------------------------------*/
/*!

*/
DebugClientHeatmapHolder::DebugClientHeatmapHolder( const std::size_t max_size )
    : M_max_size( max_size ),
      M_size( 0 ),
      M_error_count( 0 )
{

}

/*-------------------------------------------------------------------*/
/*!

*/
void
DebugClientHeatmapHolder::clear()
{
    M_holders = {};
    M_size = 0;
    M_first_name.clear();
    M_discarded_time.reset();
    M_error_count = 0;
}

/*-------------------------------------------------------------------*/
/*!

*/
int
DebugClientHeatmapHolder::get_index( const AgentID & agent )
{
    if ( agent.unum() < 1 || MAX_UNUM < agent.unum() )
    {
        return -1;
    }

    switch ( agent.side() ) {
    case rcsc::LEFT:
        return agent.unum() - 1;
    case rcsc::RIGHT:
        return MAX_UNUM + agent.unum() - 1;
    default:
        return -1;
    }
}

/*-------------------------------------------------------------------*/
/*!

*/
bool
DebugClientHeatmapHolder::add( const rcsc::GameTime & time,
                               const AgentID & agent,
                               const std::string_view text,
                               std::string * error )
{
    const int index = get_index( agent );
    if ( index < 0 )
    {
        *error = "illegal agent";
        return false;
    }

    if ( M_discarded_time
         && time < *M_discarded_time )
    {
        // only told if it is broken
        return static_cast< bool >( rcsc::Heatmap::parse_header( text, error ) );
    }

    HeatmapHolder & holder = M_holders[index];
    const std::size_t old_size = holder.textSize();
    if ( ! holder.add( time, text, 0, error ) )
    {
        return false;
    }
    M_size = M_size - old_size + holder.textSize();

    if ( M_first_name.empty()
         && ! holder.isEmpty() )
    {
        M_first_name = holder.names().front();
    }

    if ( M_size > M_max_size )
    {
        discardOld();
    }
    return true;
}

/*-------------------------------------------------------------------*/
/*!

*/
void
DebugClientHeatmapHolder::discardOld()
{
    // the length of the texts of each time, of all the agents
    std::map< rcsc::GameTime, std::size_t > sizes;
    for ( const HeatmapHolder & holder : M_holders )
    {
        for ( const rcsc::GameTime & time : holder.times() )
        {
            for ( const std::shared_ptr< const HeatmapHolder::Entry > & entry : holder.findAll( time ) )
            {
                sizes[time] += entry->text_.size() + entry->index_text_.size();
            }
        }
    }

    if ( sizes.empty() )
    {
        return;
    }

    // the first time kept. the time after the last one if all are discarded.
    const rcsc::GameTime & last = sizes.rbegin()->first;
    rcsc::GameTime first_kept( last.cycle(), last.stopped() + 1 );
    const std::size_t target = M_max_size / 10 * 9;
    std::size_t rest = M_size;
    for ( const auto & [ time, size ] : sizes )
    {
        if ( rest <= target )
        {
            first_kept = time;
            break;
        }
        rest -= size;
    }

    M_size = 0;
    for ( HeatmapHolder & holder : M_holders )
    {
        holder.removeBefore( first_kept );
        M_size += holder.textSize();
    }

    if ( ! M_discarded_time )
    {
        std::cerr << "debug-heatmap: the heatmaps before the time "
                  << first_kept.cycle() << ',' << first_kept.stopped()
                  << " are discarded, because they are more than "
                  << M_max_size / ( 1024 * 1024 ) << " MB."
                  << " The older ones will be discarded too, without this message."
                  << std::endl;
    }
    M_discarded_time = first_kept;
}

/*-------------------------------------------------------------------*/
/*!

*/
const HeatmapHolder *
DebugClientHeatmapHolder::find( const AgentID & agent ) const
{
    const int index = get_index( agent );
    if ( index < 0
         || M_holders[index].isEmpty() )
    {
        return nullptr;
    }
    return &M_holders[index];
}

/*-------------------------------------------------------------------*/
/*!

*/
void
DebugClientHeatmapHolder::printError( const std::string & message )
{
    ++M_error_count;
    if ( M_error_count <= MAX_ERRORS )
    {
        std::cerr << "debug-heatmap: " << message << std::endl;
    }
    else if ( M_error_count == MAX_ERRORS + 1 )
    {
        std::cerr << "debug-heatmap: more broken messages are not told." << std::endl;
    }
}
