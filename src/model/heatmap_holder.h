// -*-c++-*-

/*!
  \file heatmap_holder.h
  \brief the holder of the heatmaps Header File.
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

#ifndef SOCCERWINDOW2_HEATMAP_HOLDER_H
#define SOCCERWINDOW2_HEATMAP_HOLDER_H

#include "agent_id.h"

#include <rcsc/common/heatmap.h>
#include <rcsc/game_time.h>

#include <map>
#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

/*!
  \class HeatmapHolder
  \brief the heatmaps that can be drawn on the field, found by the agent that
  wrote them, their name and the time.
  (docs/plan/2026-12-25-00_heatmap.md 4.2; the format: docs/heatmap.md)

  The heatmaps are kept as the text they were written in (compressed), and
  only the one to be drawn is decoded by its user, with
  rcsc::Heatmap::parse() (S7).
*/
class HeatmapHolder {
public:

    //! what finds the heatmaps of the frames: who wrote them and their name
    struct Key {
        AgentID agent_; //!< the agent, or the default AgentID() for a file of an analysis
        std::string name_; //!< the name of the heatmaps

        bool operator==( const Key & ) const = default;
    };

    //! a heatmap as it was written
    struct Entry {
        std::string text_; //!< the text from the name to the data
        std::optional< rcsc::Heatmap::Range > range_; //!< the minimum and the maximum of its values, or nullopt if no cell has a value
        std::optional< rcsc::GameTime > time_; //!< its time, or nullopt if it is of the whole game
        int line_; //!< the number of its line in the file, for the messages. 0 if it was not read from a file.
        std::string index_text_; //!< the text of the index numbers of its cells (rcsc::Heatmap::encodeIndex()). empty if they were not written.
    };

private:

    //! the heatmaps of a key
    struct Series {
        Key key_;
        std::map< rcsc::GameTime, std::shared_ptr< const Entry > > entries_; //!< of each time
        std::shared_ptr< const Entry > whole_game_; //!< for the times not in entries_, or nullptr
        std::optional< rcsc::Heatmap::Range > range_; //!< the range of all of them
    };

    std::vector< Series > M_series; //!< in the order in which their first ones were added

public:

    /*!
      \brief add a heatmap. It replaces the one of the same key and the same
      time: the last one written is used.

      The index numbers of the cells (rcsc::Heatmap::is_index_name()) are
      put in the heatmap of the same agent and time added before. They are
      ignored if there is none, and are lost when the heatmap is replaced
      (docs/plan/2026-12-25-00_heatmap.md S26).

      Only the header is read, but the data of the first one of the key are
      checked too, so that a writer that always makes wrong data is told of
      here, not when a heatmap is drawn.
      \param agent the agent that wrote it, or the default AgentID() for a file of an analysis
      \param time the time of the heatmap, or nullopt for the whole game
      \param text the text from the name to the data
      \param line the number of its line in the file, or 0
      \param error set to the reason of the failure
      \return false if the text is broken. Nothing is added.
    */
    bool add( const AgentID & agent,
              const std::optional< rcsc::GameTime > & time,
              const std::string_view text,
              const int line,
              std::string * error );

    /*!
      \brief read a file of an analysis, or a debug log (docs/heatmap.md). Its
      heatmaps replace those of the file read before. Broken lines are
      skipped, and told on the standard error.
      \param path the path of the file, which may be compressed by gzip
      \param error set to the reason of the failure
      \return false if there is no heatmap to use in the file. Nothing is changed.
    */
    bool openFile( const std::string & path,
                   std::string * error );

    /*!
      \brief the names of the heatmaps, in the order in which their first ones were added
      \param agent the agent that wrote them, or the default AgentID() for the file
      \return the names, without those of the index numbers
    */
    std::vector< std::string > names( const AgentID & agent ) const;

    /*!
      \brief find the heatmap of a time
      \param key who wrote it and its name
      \param time the time
      \return the heatmap of the time, or that of the whole game, or nullptr.
      The heatmap can be used after it is replaced in this holder.
    */
    std::shared_ptr< const Entry > find( const Key & key,
                                         const rcsc::GameTime & time ) const;

    /*!
      \brief find the heatmap of a time, or the last one before it
      \param key who wrote it and its name
      \param time the time
      \return the heatmap of the time, or the last one before the time, or
      that of the whole game, or nullptr
    */
    std::shared_ptr< const Entry > findLast( const Key & key,
                                             const rcsc::GameTime & time ) const;

    /*!
      \brief the range of the values of all the heatmaps of a key, of any time (S8)
      \param key who wrote them and their name
      \return the range, or nullopt if there is no value
    */
    std::optional< rcsc::Heatmap::Range > range( const Key & key ) const;

private:

    const Series * findSeries( const Key & key ) const;

    //! read a line of a file: "<time> <level> h <the text of a heatmap>". The other lines are ignored.
    bool addLine( std::string_view line,
                  const int number,
                  std::string * error );
};

#endif
