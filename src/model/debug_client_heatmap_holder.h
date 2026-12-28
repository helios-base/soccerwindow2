// -*-c++-*-

/*!
  \file debug_client_heatmap_holder.h
  \brief the holder of the heatmaps sent by the debug clients Header File.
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

#ifndef SOCCERWINDOW2_DEBUG_CLIENT_HEATMAP_HOLDER_H
#define SOCCERWINDOW2_DEBUG_CLIENT_HEATMAP_HOLDER_H

#include "agent_id.h"
#include "heatmap_holder.h"

#include <rcsc/game_time.h>

#include <array>
#include <cstddef>
#include <optional>
#include <string>
#include <string_view>

/*!
  \class DebugClientHeatmapHolder
  \brief the heatmaps sent by the debug clients of the agents, or read from
  their files (.dcl), kept in a HeatmapHolder of each agent. ViewHolder has
  it, as it has the other data of the debug clients (DebugViewData).
  (docs/plan/2026-12-25-00_heatmap.md 4.5, S41, S43)

  The texts kept have a limit: when their length is more than it, the
  oldest ones of all the agents are discarded, until it is 90 % of the
  limit.
*/
class DebugClientHeatmapHolder {
public:

    //! the limit of the length of the texts kept (D17)
    static constexpr std::size_t MAX_SIZE = std::size_t( 1024 ) * 1024 * 1024;

private:

    //! the number of the agents of a team: the players and the coach (12)
    static constexpr int MAX_UNUM = 12;

    std::array< HeatmapHolder, 2 * MAX_UNUM > M_holders; //!< left 1 to 12, then right 1 to 12
    std::size_t M_max_size; //!< the limit of M_size
    std::size_t M_size; //!< the length of all the texts kept
    std::string M_first_name; //!< the name of the first heatmap added (S44)
    std::optional< rcsc::GameTime > M_discarded_time; //!< the heatmaps before it were discarded
    int M_error_count; //!< the number of the errors told by printError()

public:

    /*!
      \brief make an empty holder
      \param max_size the limit of the length of the texts kept
    */
    explicit DebugClientHeatmapHolder( const std::size_t max_size = MAX_SIZE );

    //! remove all the heatmaps, and forget the discarded time and the errors told
    void clear();

    /*!
      \brief add a heatmap of an agent (HeatmapHolder::add()). The oldest
      heatmaps are discarded if the texts are more than the limit. A heatmap
      before the discarded time is not kept, because it would be discarded
      first. Only its header is checked.
      \param time the time of the heatmap
      \param agent the agent that sent it: left or right, and 1 to 12 (12 is the coach)
      \param text the text from the name to the data
      \param error set to the reason of the failure
      \return false if the agent or the text is illegal. Nothing is added.
    */
    bool add( const rcsc::GameTime & time,
              const AgentID & agent,
              const std::string_view text,
              std::string * error );

    /*!
      \brief the heatmaps of an agent
      \return nullptr if no heatmap of the agent is kept
    */
    const HeatmapHolder * find( const AgentID & agent ) const;

    //! the name of the first heatmap added of all the agents, or empty (S44)
    const std::string & firstName() const
      {
          return M_first_name;
      }

    //! the length of all the texts kept: the values and the index numbers
    std::size_t size() const
      {
          return M_size;
      }

    //! the limit of size()
    std::size_t maxSize() const
      {
          return M_max_size;
      }

    //! the heatmaps before it were discarded, or nullopt if none was discarded
    const std::optional< rcsc::GameTime > & discardedTime() const
      {
          return M_discarded_time;
      }

    /*!
      \brief tell an error of a message of a heatmap on the standard error.
      Only the first ones after clear() are told, because an agent may send
      the same broken message in every cycle.
      \param message the reason and the beginning of the message
    */
    void printError( const std::string & message );

private:

    //! the index of the agent in M_holders, or -1 if it is illegal
    static
    int get_index( const AgentID & agent );

    //! discard the oldest heatmaps, until the texts are 90 % of the limit
    void discardOld();
};

#endif
