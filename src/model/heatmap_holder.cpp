// -*-c++-*-

/*!
  \file heatmap_holder.cpp
  \brief the holder of the heatmaps Source File.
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

#include "heatmap_holder.h"

#include <rcsc/gz/gzread_file.h>

#include <algorithm>
#include <charconv>
#include <cmath>
#include <iostream>
#include <iterator>
#include <utility>

namespace {

//! the broken lines told one by one: a file can have thousands of them for the same reason
constexpr int MAX_ERROR_LINES = 10;

const std::string_view SPACES = " \t\r";

/*-------------------------------------------------------------------*/
//! take the next item separated by spaces. empty at the end of the text.
std::string_view
next_item( std::string_view * text )
{
    text->remove_prefix( std::min( text->find_first_not_of( SPACES ), text->size() ) );
    const std::string_view item = text->substr( 0, text->find_first_of( SPACES ) );
    text->remove_prefix( item.size() );
    return item;
}

/*-------------------------------------------------------------------*/
//! read "1234" or "1234,5"
std::optional< rcsc::GameTime >
parse_time( const std::string_view text )
{
    const char * const end = text.data() + text.size();
    int cycle = 0;
    int stopped = 0;
    std::from_chars_result r = std::from_chars( text.data(), end, cycle );
    if ( r.ec == std::errc()
         && r.ptr != end
         && *r.ptr == ',' )
    {
        r = std::from_chars( r.ptr + 1, end, stopped );
    }
    if ( r.ec != std::errc()
         || r.ptr != end
         || cycle < 0
         || stopped < 0 )
    {
        return std::nullopt;
    }
    return rcsc::GameTime( cycle, stopped );
}

/*-------------------------------------------------------------------*/
//! the range that contains both
std::optional< rcsc::Heatmap::Range >
unite( const std::optional< rcsc::Heatmap::Range > & a,
       const std::optional< rcsc::Heatmap::Range > & b )
{
    if ( ! a ) return b;
    if ( ! b ) return a;
    return rcsc::Heatmap::Range{ std::min( a->min_, b->min_ ),
                                 std::max( a->max_, b->max_ ) };
}

}

/*-------------------------------------------------------------------*/
/*!

*/
bool
HeatmapHolder::add( const AgentID & agent,
                    const std::optional< rcsc::GameTime > & time,
                    const std::string_view text,
                    const int line,
                    std::string * error )
{
    const std::optional< rcsc::Heatmap::Header > header = rcsc::Heatmap::parse_header( text, error );
    if ( ! header )
    {
        return false;
    }

    const bool is_index = rcsc::Heatmap::is_index_name( header->name_ );
    const Key key{ agent, ( is_index
                            ? header->name_.substr( 0, header->name_.rfind( '#' ) )
                            : header->name_ ) };
    auto series = std::find_if( M_series.begin(), M_series.end(),
                                [&]( const Series & s ) { return s.key_ == key; } );

    if ( is_index )
    {
        if ( series == M_series.end() )
        {
            return true;
        }

        std::shared_ptr< const Entry > * values = &series->whole_game_;
        if ( time )
        {
            const auto it = series->entries_.find( *time );
            values = ( it != series->entries_.end() ? &it->second : nullptr );
        }
        if ( values && *values )
        {
            // another object: its users find that it is changed
            Entry entry = **values;
            entry.index_text_ = text;
            *values = std::make_shared< const Entry >( std::move( entry ) );
        }
        return true;
    }

    if ( series == M_series.end() )
    {
        if ( ! rcsc::Heatmap::parse( text, error ) )
        {
            return false;
        }
        M_series.push_back( Series{ key, {}, nullptr, std::nullopt } );
        series = std::prev( M_series.end() );
    }

    std::optional< rcsc::Heatmap::Range > range;
    if ( ! std::isnan( header->min_value_ ) )
    {
        range = rcsc::Heatmap::Range{ header->min_value_, header->max_value_ };
    }

    std::shared_ptr< const Entry > & entry = ( time
                                               ? series->entries_[*time]
                                               : series->whole_game_ );
    const bool replaced = static_cast< bool >( entry );
    entry = std::make_shared< const Entry >( Entry{ std::string( text ), range, time, line, std::string() } );

    if ( ! replaced )
    {
        series->range_ = unite( series->range_, range );
        return true;
    }

    // the values of the one replaced may have been the ends of the range
    series->range_ = ( series->whole_game_
                       ? series->whole_game_->range_
                       : std::nullopt );
    for ( const auto & [ t, e ] : series->entries_ )
    {
        series->range_ = unite( series->range_, e->range_ );
    }
    return true;
}

/*-------------------------------------------------------------------*/
/*!

*/
bool
HeatmapHolder::addLine( std::string_view line,
                        const int number,
                        std::string * error )
{
    if ( line.starts_with( '#' ) )
    {
        return true;
    }

    const std::string_view time_text = next_item( &line );
    next_item( &line ); // the level of the debug log, which does not choose the heatmaps (S9)
    if ( next_item( &line ) != "h" )
    {
        return true;
    }

    std::optional< rcsc::GameTime > time;
    if ( time_text != "*" )
    {
        time = parse_time( time_text );
        if ( ! time )
        {
            *error = "illegal time";
            return false;
        }
    }

    // the text begins at the name, as rcsc::Heatmap writes it
    line.remove_prefix( std::min( line.find_first_not_of( SPACES ), line.size() ) );
    line = line.substr( 0, line.find_last_not_of( SPACES ) + 1 );

    return add( AgentID(), time, line, number, error );
}

/*-------------------------------------------------------------------*/
/*!

*/
bool
HeatmapHolder::openFile( const std::string & path,
                         std::string * error )
{
    std::string data;
    if ( ! rcsc::gzread_file( path, &data ) )
    {
        *error = "the file could not be read";
        return false;
    }

    HeatmapHolder file;
    std::string first_error;
    int n_errors = 0;
    int number = 0;
    std::string_view rest = data;
    while ( ! rest.empty() )
    {
        const std::string_view line = rest.substr( 0, rest.find( '\n' ) );
        rest.remove_prefix( std::min( line.size() + 1, rest.size() ) );
        ++number;

        std::string reason;
        if ( ! file.addLine( line, number, &reason ) )
        {
            ++n_errors;
            reason = "line " + std::to_string( number ) + ": " + reason;
            if ( n_errors == 1 )
            {
                first_error = reason;
            }
            if ( n_errors <= MAX_ERROR_LINES )
            {
                std::cerr << path << ": " << reason << std::endl;
            }
        }
    }

    if ( n_errors > MAX_ERROR_LINES )
    {
        std::cerr << path << ": " << n_errors << " broken lines in all" << std::endl;
    }

    if ( file.M_series.empty() )
    {
        *error = ( n_errors > 0
                   ? first_error
                   : "there is no line of a heatmap (<time> <level> h <name> ...)" );
        return false;
    }

    std::erase_if( M_series, []( const Series & s ) { return s.key_.agent_ == AgentID(); } );
    std::move( file.M_series.begin(), file.M_series.end(), std::back_inserter( M_series ) );
    return true;
}

/*-------------------------------------------------------------------*/
/*!

*/
std::vector< std::string >
HeatmapHolder::names( const AgentID & agent ) const
{
    std::vector< std::string > result;
    for ( const Series & s : M_series )
    {
        if ( s.key_.agent_ == agent )
        {
            result.push_back( s.key_.name_ );
        }
    }
    return result;
}

/*-------------------------------------------------------------------*/
/*!

*/
const HeatmapHolder::Series *
HeatmapHolder::findSeries( const Key & key ) const
{
    const auto it = std::find_if( M_series.begin(), M_series.end(),
                                  [&]( const Series & s ) { return s.key_ == key; } );
    return ( it != M_series.end()
             ? &( *it )
             : nullptr );
}

/*-------------------------------------------------------------------*/
/*!

*/
std::shared_ptr< const HeatmapHolder::Entry >
HeatmapHolder::find( const Key & key,
                     const rcsc::GameTime & time ) const
{
    const Series * series = findSeries( key );
    if ( ! series )
    {
        return nullptr;
    }

    const auto it = series->entries_.find( time );
    return ( it != series->entries_.end()
             ? it->second
             : series->whole_game_ );
}

/*-------------------------------------------------------------------*/
/*!

*/
std::shared_ptr< const HeatmapHolder::Entry >
HeatmapHolder::findLast( const Key & key,
                         const rcsc::GameTime & time ) const
{
    const Series * series = findSeries( key );
    if ( ! series )
    {
        return nullptr;
    }

    const auto next = series->entries_.upper_bound( time );
    return ( next != series->entries_.begin()
             ? std::prev( next )->second
             : series->whole_game_ );
}

/*-------------------------------------------------------------------*/
/*!

*/
std::optional< rcsc::Heatmap::Range >
HeatmapHolder::range( const Key & key ) const
{
    const Series * series = findSeries( key );
    return ( series
             ? series->range_
             : std::nullopt );
}
