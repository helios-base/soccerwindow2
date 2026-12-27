// -*-c++-*-

/*!
  \file main_data.h
  \brief main data supplier class Header File.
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

#ifndef SOCCERWINDOW2_MAIN_DATA_H
#define SOCCERWINDOW2_MAIN_DATA_H

#include "agent_id.h"
#include "debug_log_holder.h"
#include "options.h"
#include "trainer_data.h"
#include "view_holder.h"
#include "action_sequence_description.h"
#include "draw_data_holder.h"
#include "heatmap_holder.h"
#include "formation_edit_data.h"
#include "features_log.h"
#include "mark_assignment_data.h"

#include <rcsc/common/heatmap.h>

#include <array>
#include <iterator>
#include <memory>
#include <optional>
#include <string>
#include <vector>

class MainData {
public:

    //! the heatmap of a source to be drawn in a frame, chosen by its options
    struct CurrentHeatmap {
        Options::HeatmapSource source_;
        std::string name_;
        AgentID agent_; //!< the agent whose debug log or debug client has it, or the default AgentID() if it is of the file
        std::optional< rcsc::GameTime > time_; //!< its time, or nullopt if it is of the whole game
        std::shared_ptr< const rcsc::Heatmap > heatmap_; //!< its values and index numbers, or nullptr if the data are broken
        rcsc::Heatmap::Range range_; //!< the values that decide the colors, by Options::HeatmapOptions::range_
    };

private:

    struct DecodedHeatmap {
        //! the text that heatmap_ was read from. It also keeps its owner (a
        //! HeatmapHolder::Entry or a DebugLogData), so that another text does
        //! not take its address.
        std::shared_ptr< const std::string > text_;
        std::shared_ptr< const rcsc::Heatmap > heatmap_; //!< nullptr if the data are broken
    };

    TrainerData M_trainer_data;

    //! view data holder
    ViewHolder M_view_holder;

    //! current view data index in M_view_holder
    std::size_t M_view_index;

    DebugLogHolder M_debug_log_holder;

    int M_action_sequence_id;
    rcsc::GameTime M_action_sequence_time;
    std::shared_ptr< const ActionSequenceHolder > M_action_sequence_holder;

    DrawDataHolder M_draw_data_holder;

    HeatmapHolder M_heatmap_holder; //!< those of the file. Those of the debug logs are in the data of M_debug_log_holder.
    //! the last heatmap of each Options::HeatmapSource decoded by getCurrentHeatmap(), used again until another one is asked for
    mutable std::array< DecodedHeatmap, std::size( Options::HEATMAP_SOURCES ) > M_decoded_heatmaps;

    // editor data
    std::shared_ptr< FormationEditData > M_formation_edit_data;
    FeaturesLog::Ptr M_features_log;
    rcsc::GameTime M_selected_features_group_time;
    int M_selected_features_index;

    MarkAssignmentData M_mark_assignment_data;

public:

    MainData( const MainData & ) = delete;
    MainData & operator=( const MainData & ) = delete;

    MainData();
    ~MainData();

    void clear();

    bool openRCG( const std::string & file_path );
    bool saveRCG( const std::string & file_path ) const;

    //! open the files of the debug clients (.dcl), and choose the heatmap
    //! to be drawn if none is chosen (chooseDebugClientHeatmap())
    void openDebugView( const std::string & dir_path )
      {
          M_view_holder.openDebugView( dir_path );
          chooseDebugClientHeatmap();
      }
    void saveDebugView( const std::string & dir_path ) const
      {
          M_view_holder.saveDebugView( dir_path );
      }

    bool openFeaturesLog( const std::string & filepath );

    bool openDrawData( const std::string & filepath );

    /*!
      \brief open a file of heatmaps (HeatmapHolder::openFile()), and choose
      the one to be drawn: if the file does not have that of the options
      (Options::HeatmapOptions of Options::HEATMAP_FILE), the first one in the
      file. It is shown even if the heatmaps of the file were hidden.
      The heatmaps are kept when another game log is opened.
      \param filepath the path of the file
      \param error set to the reason of the failure
      \return false if there is no heatmap to use in the file. Nothing is changed.
    */
    bool openHeatmap( const std::string & filepath,
                      std::string * error );

    bool receiveMonitorPacket( const char * message,
                               const int client_version );
    bool receiveMonitorPacket( const rcsc::rcg::dispinfo_t2 & disp2 );
    bool receiveMonitorPacket( const rcsc::rcg::dispinfo_t & disp1 );

    //! read a message of a debug client, and choose the heatmap to be drawn
    //! if none is chosen (chooseDebugClientHeatmap())
    void receiveDebugClientPacket( const char * message );

    /*!
      \brief the time of a frame for the data of the debug clients: the
      stopped cycles are 0 before the kick off, as DebugPainter finds them
      (docs/plan/2026-12-25-00_heatmap.md S42)
    */
    static
    rcsc::GameTime get_debug_client_time( const MonitorViewData & view );

    TrainerData & getTrainerData()
      {
          return M_trainer_data;
      }

    const TrainerData & trainerData() const
      {
          return M_trainer_data;
      }

    const ViewHolder & viewHolder() const
      {
          return M_view_holder;
      }

    std::size_t viewIndex() const
      {
          return M_view_index;
      }

    const DebugLogHolder & debugLogHolder() const
      {
          return M_debug_log_holder;
      }

    MonitorViewData::ConstPtr getViewData( const std::size_t idx ) const
      {
          return viewHolder().getViewData( idx );
      }


    MonitorViewData::ConstPtr getCurrentViewData() const
      {
          return viewHolder().getViewData( viewIndex() );
      }

    const DrawDataHolder & drawDataHolder() const
      {
          return M_draw_data_holder;
      }

    //! the heatmaps of the file opened by openHeatmap(). Those of the debug
    //! logs are in the data of the cycles (DebugLogData).
    const HeatmapHolder & heatmapHolder() const
      {
          return M_heatmap_holder;
      }

    /*!
      \brief the names of the heatmaps of a source that can be chosen
      \return those of the file, or those in the cycle of the debug log of the
      agent selected (Options::selectedAgent()) that the window of the debug
      messages has read, in the order in which they were written, or those
      received from the debug client of the agent selected, in the order in
      which they were first received
    */
    std::vector< std::string > getHeatmapNames( const Options::HeatmapSource source ) const;

    /*!
      \brief choose and decode the heatmap of the source to be drawn in the
      current frame, by its options (Options::HeatmapOptions).
      All of what shows the heatmap (the field, the legend, the status bar
      and the window) uses this function (docs/plan/2026-12-25-00_heatmap.md S24).

      That of the debug log is chosen as the shapes in it are drawn
      (DebugLogPainter, D12, D13): it is in the cycle read of the agent
      selected, the time of the cycle is that of the frame, and its level is
      on.

      That of the debug client is chosen as the other data of the debug
      client are drawn (DebugPainter, S42): it is of the agent selected, and
      of the time of the frame (get_debug_client_time()). The options are
      used as those of the file.
      \return nullopt if the heatmaps of the source are hidden, or if there is
      no heatmap of the name to be drawn in the frame, or no value to decide
      the colors (that of all the frames for the file and the debug client,
      or that in the header for the debug log)
    */
    std::optional< CurrentHeatmap > getCurrentHeatmap( const Options::HeatmapSource source ) const;

    void setFormationEditData( std::shared_ptr< FormationEditData > ptr )
      {
          M_formation_edit_data = ptr;
      }

    void clearFormationEditData()
      {
          M_formation_edit_data.reset();
      }

    std::shared_ptr< FormationEditData > formationEditData()
      {
          return M_formation_edit_data;
      }

    std::shared_ptr< const FormationEditData > formationEditData() const
      {
          return M_formation_edit_data;
      }

    void clearFeaturesLog()
      {
          M_features_log.reset();
          M_selected_features_group_time.assign( -1, 0 );
          M_selected_features_index = -1;
      }

    FeaturesLog::ConstPtr featuresLog() const
      {
          return M_features_log;
      }

    const rcsc::GameTime & selectedFeaturesGroupTime() const
      {
          return M_selected_features_group_time;
      }

    int selectedFeaturesIndex() const
      {
          return M_selected_features_index;
      }

    //
    //
    MarkAssignmentData & markAssignmentData()
    {
        return M_mark_assignment_data;
    }
    const MarkAssignmentData & markAssignmentData() const
    {
        return M_mark_assignment_data;
    }

    //
    //
    //

    //! update player selection, focus point, field size, and so on.
    //! (updateViewState(), and the ball of the formation editor synchronized)
    void update( const int width,
                 const int height );

    /*!
      \brief update the state of the view to draw the current frame: the player
      selected automatically, the focus point and the field size (Options).
      Nothing but Options::viewState() is changed, so it is used to draw
      another frame into an image (docs/plan/2026-11-28-00_frame-export.md
      4.1, S5).
      \param width the logical width of the canvas
      \param height the logical height of the canvas
    */
    void updateViewState( const int width,
                          const int height );

private:

    void selectBallNearestPlayer( MonitorViewData::ConstPtr view );

    //! move the ball of the formation editor to the ball of the current frame, if chosen
    void syncFormationEditBall();

public:

    bool setViewDataIndexFirst();
    bool setViewDataIndexLast();

    bool setViewDataStepBack();
    bool setViewDataStepForward();

    bool setViewDataIndex( const int index );
    bool setViewDataCycle( const int cycle );
    bool setViewDataCycle( const rcsc::GameTime & t );

    //
    //
    //

    void clearDebugLog()
      {
          M_debug_log_holder.clear();
      }

    void setDebugLogLevel( const std::int32_t level,
                           const bool enable )
      {
          M_debug_log_holder.setLevel( level, enable );
      }

    bool setDebugLogDir( const std::string & team_name,
                         const rcsc::SideID & side,
                         const int unum,
                         const std::string & dir_path )
      {
          return M_debug_log_holder.setDir( team_name, side, unum, dir_path );
      }

    // these read a cycle of the debug log, and choose the heatmap to be
    // drawn if none is chosen (chooseDebugLogHeatmap())
    bool seekDebugLogData( const int unum,
                           const rcsc::GameTime & time );
    bool decrementDebugLogCycle( const int unum );
    bool incrementDebugLogCycle( const int unum );

private:

    /*!
      \brief choose the first heatmap in the cycle read of the debug log of
      an agent, if no heatmap of the debug logs is chosen. The one chosen is
      not changed by another cycle, agent or log
      (docs/plan/2026-12-25-00_heatmap.md 4.4).
    */
    void chooseDebugLogHeatmap( const int unum );

    /*!
      \brief choose the first heatmap received from the debug clients, if
      no heatmap of the debug clients is chosen. The one chosen is not
      changed by another agent (docs/plan/2026-12-25-00_heatmap.md S44).
    */
    void chooseDebugClientHeatmap();

public:

    //
    //
    //

    const rcsc::GameTime & actionSequenceTime() const
      {
          return M_action_sequence_time;
      }
    const ActionSequenceHolder::ConstPtr & actionSequenceHolder() const
      {
          return M_action_sequence_holder;
      }
    ActionSequenceDescription::ConstPtr getSelectedActionSequence() const
      {
          return M_action_sequence_holder->getSequence( M_action_sequence_id );
      }
    void setActionSequenceSelection( const int id )
      {
          M_action_sequence_id = id;
      }
    void clearActionSequenceSelection()
      {
          M_action_sequence_id = -1;
      }
    void clearActionSequenceHolder()
      {
          M_action_sequence_id = -1;
          M_action_sequence_holder.reset();
      }
    void setActionSequenceHolder( const rcsc::GameTime & time,
                                  ActionSequenceHolder::ConstPtr seq )
      {
          M_action_sequence_time = time;
          M_action_sequence_holder = seq;
      }

    //
    //
    //
    void setSelectedFeaturesGroupTime( const rcsc::GameTime & time )
      {
          M_selected_features_group_time = time;
      }

    void setSelectedFeaturesIndex( const int index )
      {
          M_selected_features_index = index;
      }

    void updateFeaturesLabelValue( const rcsc::GameTime & time,
                                   const int index,
                                   const int new_value );

    //
    //
    //

};

#endif
