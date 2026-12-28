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
  \brief the heatmaps of a file of an analysis, or those of an agent sent by
  its debug client, found by their name and the time. Those of a debug log
  are kept in DebugLogData (D10).
  (docs/plan/2026-12-25-00_heatmap.md 4.2, 4.4, 4.5; the format: docs/heatmap.md)

  The heatmaps are kept as the text they were written in (compressed), and
  only the one to be drawn is decoded by its user, with
  rcsc::Heatmap::parse() (S7).
*/
class HeatmapHolder {
public:

    //! a heatmap as it was written
    struct Entry {
        std::string text_; //!< the text from the name to the data
        std::optional< rcsc::Heatmap::Range > range_; //!< the minimum and the maximum of its values, or nullopt if no cell has a value
        std::optional< rcsc::GameTime > time_; //!< its time, or nullopt if it is of the whole game
        int line_; //!< the number of its line in the file, for the messages. 0 if it was not read from a file.
        std::string index_text_; //!< the text of the index numbers of its cells (rcsc::Heatmap::encodeIndex()). empty if they were not written.
    };

private:

    //! the heatmaps of a name
    struct Series {
        std::string name_;
        std::map< rcsc::GameTime, std::shared_ptr< const Entry > > entries_; //!< of each time
        std::shared_ptr< const Entry > whole_game_; //!< for the times not in entries_, or nullptr
        std::optional< rcsc::Heatmap::Range > range_; //!< the range of all of them
    };

    std::vector< Series > M_series; //!< in the order in which their first ones were added
    std::size_t M_text_size = 0; //!< the length of all the texts kept: the values and the index numbers

public:

    /*!
      \brief add a heatmap. It replaces the one of the same name and the same
      time: the last one written is used.

      The index numbers of the cells (rcsc::Heatmap::is_index_name()) are
      put in the heatmap of the same name and time added before. They are
      ignored if there is none, and are lost when the heatmap is replaced
      (docs/plan/2026-12-25-00_heatmap.md S26).

      Only the header is read, but the data of the first one of the name are
      checked too, so that a writer that always makes wrong data is told of
      here, not when a heatmap is drawn.
      \param time the time of the heatmap, or nullopt for the whole game
      \param text the text from the name to the data
      \param line the number of its line in the file, or 0
      \param error set to the reason of the failure
      \return false if the text is broken. Nothing is added.
    */
    bool add( const std::optional< rcsc::GameTime > & time,
              const std::string_view text,
              const int line,
              std::string * error );

    /*!
      \brief read a file of an analysis, or a debug log (docs/heatmap.md). Its
      heatmaps replace all those kept. Broken lines are skipped, and told on
      the standard error.
      \param path the path of the file, which may be compressed by gzip
      \param error set to the reason of the failure
      \return false if there is no heatmap to use in the file. Nothing is changed.
    */
    bool openFile( const std::string & path,
                   std::string * error );

    /*!
      \brief the names of the heatmaps, in the order in which their first ones were added
      \return the names, without those of the index numbers
    */
    std::vector< std::string > names() const;

    //! true if there is no heatmap
    bool isEmpty() const
      {
          return M_series.empty();
      }

    /*!
      \brief find the heatmap of a time
      \param name the name of the heatmap
      \param time the time
      \return the heatmap of the time, or that of the whole game, or nullptr.
      The heatmap can be used after it is replaced in this holder.
    */
    std::shared_ptr< const Entry > find( const std::string & name,
                                         const rcsc::GameTime & time ) const;

    /*!
      \brief find the heatmap of a time, or the last one before it
      \param name the name of the heatmap
      \param time the time
      \return the heatmap of the time, or the last one before the time, or
      that of the whole game, or nullptr
    */
    std::shared_ptr< const Entry > findLast( const std::string & name,
                                             const rcsc::GameTime & time ) const;

    /*!
      \brief the range of the values of all the heatmaps of a name, of any time (S8)
      \param name the name of the heatmaps
      \return the range, or nullopt if there is no value
    */
    std::optional< rcsc::Heatmap::Range > range( const std::string & name ) const;

    /*!
      \brief the length of all the texts kept, the values and the index
      numbers, for the limit of the memory (S43)
    */
    std::size_t textSize() const
      {
          return M_text_size;
      }

    /*!
      \brief the times of the heatmaps, without the whole game
      \return the times in order, each of which appears once
    */
    std::vector< rcsc::GameTime > times() const;

    /*!
      \brief find the heatmaps of all the names of a time, for writing them
      (not that of the whole game)
      \param time the time
      \return the heatmaps, in the order of names()
    */
    std::vector< std::shared_ptr< const Entry > > findAll( const rcsc::GameTime & time ) const;

    /*!
      \brief remove the heatmaps before a time (not that of the whole game).
      The names that have no heatmap left are removed from names(), and the
      range of each name is found again (S43).
      \param time the time of the first heatmaps kept
    */
    void removeBefore( const rcsc::GameTime & time );

private:

    const Series * findSeries( const std::string & name ) const;

    //! find the range of all the heatmaps of a name again
    static
    void update_range( Series * series );

    //! read a line of a file: "<time> <level> h <the text of a heatmap>". The other lines are ignored.
    bool addLine( std::string_view line,
                  const int number,
                  std::string * error );
};

#endif
