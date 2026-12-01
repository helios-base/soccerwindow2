// -*-c++-*-

/*!
  \file formation_edit_history.h
  \brief the history of the formation editor for undo and redo Header File.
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

#ifndef SOCCERWINDOW2_FORMATION_EDIT_HISTORY_H
#define SOCCERWINDOW2_FORMATION_EDIT_HISTORY_H

#include <rcsc/formation/formation_data.h>
#include <rcsc/formation/role_type.h>

#include <array>
#include <cstddef>
#include <deque>
#include <memory>
#include <optional>
#include <string>
#include <vector>

/*!
  \struct FormationEditState
  \brief a snapshot of the formation editor: the training data, the roles,
  the data on the field (the ball and the players) and the current index
  (docs/plan/2026-11-28-01_formation-editor-undo.md S1)
*/
struct FormationEditState {
    //! a copy of the training data. null if there is no data
    std::shared_ptr< const rcsc::FormationData > data_;

    std::array< std::string, 11 > role_names_; //!< the role names
    std::array< rcsc::RoleType, 11 > role_types_; //!< the role types and sides
    std::array< int, 11 > position_pairs_; //!< the paired numbers

    rcsc::FormationData::Data field_data_; //!< the ball and the players on the field
    int current_index_; //!< the index of the current data. -1 if no data is selected

    /*!
      the ID of the revision restored by "Restore Revision", written as
      "restored_from" in the revision of the next save. Empty if none. It is
      in the snapshot, so that Undo of the restore forgets it
      (docs/plan/2026-11-30-00_formation-revision-history.md S15, S35)
    */
    std::string restored_from_;

    FormationEditState();

    /*!
      \brief check if the positions are the same at the precision saved in a
      file (FormationData::PRECISION). The values are not compared by ==,
      because a position snapped to the grid (k * grid size) can differ in
      the last bits from the same position read from a file (rounded by
      FormationData::round_xy()). (S22. It is also used to compare the
      revisions: docs/plan/2026-11-30-00_formation-revision-history.md S5,
      S13)
    */
    static bool is_same_position( const rcsc::Vector2D & a,
                                  const rcsc::Vector2D & b );

    /*!
      \brief check if the ball and the players are the same, as
      is_same_position(). The serial numbers (index_) are not compared.
    */
    static bool is_same_data( const rcsc::FormationData::Data & a,
                              const rcsc::FormationData::Data & b );

    /*!
      \brief check if the contents saved in a file (the training data and the
      roles) are the same. The serial numbers of the data (index_) are not
      compared. The positions are compared at the precision saved in a file
      (FormationData::PRECISION). (S9, S22) restored_from_ is not compared.
    */
    bool hasSameContents( const FormationEditState & other ) const;

    /*!
      \brief check if all the values are the same: the contents, the data on
      the field, the current index, and the revision restored. The positions
      are compared as in hasSameContents().
    */
    bool isSameAs( const FormationEditState & other ) const;
};

/*!
  \class FormationEditHistory
  \brief the undo and redo history of the formation editor (S1, S3, S6, S8).
  An operation is recorded between beginRecord() and endRecord(). Records
  can be nested: only the outermost one makes a step, and only when the
  state was changed. Each step has the name of the operation and the
  snapshot to go back to. Consecutive records of an operation that merges
  (moving the ball) make one step (D7).
*/
class FormationEditHistory {
public:

    //! the maximum number of the steps (S6)
    static const std::size_t DEFAULT_LIMIT;

private:

    //! the name of the operation and the snapshot to go back to
    struct Step {
        std::string name_; //!< the name of the operation
        FormationEditState state_; //!< the snapshot to go back to
        bool merge_ = false; //!< true if the operation merges into the last step of the same name (D7)
    };

    std::size_t M_limit; //!< the maximum number of the steps

    /*!
      true if the last step to undo was made by a record that merges, and
      nothing has been undone, redone or recorded after it: the next record
      of the same name that merges continues it (D7)
    */
    bool M_merging;

    /*!
      the operations being recorded, each with the snapshot before it. the
      first one is the outermost (S8)
    */
    std::vector< Step > M_recording_steps;

    /*!
      the steps to undo. the last one is undone first. A deque, because
      push() removes the oldest step from the front over the limit.
    */
    std::deque< Step > M_undo_steps;

    /*!
      the steps to redo. the last one is redone first. A vector is enough:
      the steps are added and removed only at the back, and are never
      removed by the limit, because push() clears them and undone() and
      redone() only move a step between the two, so that the steps to undo
      and to redo are never more than the limit in total.
    */
    std::vector< Step > M_redo_steps;

    /*!
      \brief add a new step and clear the steps to redo. The oldest step is
      removed if the number of the steps exceeds the limit.
    */
    void push( Step step );

public:

    explicit
    FormationEditHistory( const std::size_t limit = DEFAULT_LIMIT );

    std::size_t limit() const
      {
          return M_limit;
      }

    /*!
      \brief start recording an operation
      \param name the name of the operation, e.g. "Add Data"
      \param before the snapshot before the operation
      \param merge true if consecutive records of the operation make one step,
      e.g. moving the ball (D7)
    */
    void beginRecord( const std::string & name,
                      FormationEditState before,
                      const bool merge = false );

    /*!
      \brief end recording the last operation started. The outermost record
      adds a step if the current snapshot differs from the one before it (S8).
      A record that merges continues the last step instead, if that step was
      made by the same operation just before; the step is removed if the
      state is back to its snapshot (D7). Nothing is done if no operation is
      being recorded.
      \param current the snapshot after the operation
    */
    void endRecord( const FormationEditState & current );

    /*!
      \brief cancel recording the last operation started, without a step (S7)
      \return the snapshot before the operation, to restore. empty if no
      operation is being recorded
    */
    std::optional< FormationEditState > cancelRecord();

    bool isRecording() const
      {
          return ! M_recording_steps.empty();
      }

    //! clear the steps and the records
    void clear();

    //! true if there is a step to undo and no operation is being recorded (S8)
    bool canUndo() const
      {
          return ! isRecording() && ! M_undo_steps.empty();
      }

    //! true if there is a step to redo and no operation is being recorded (S8)
    bool canRedo() const
      {
          return ! isRecording() && ! M_redo_steps.empty();
      }

    std::size_t undoCount() const
      {
          return M_undo_steps.size();
      }

    std::size_t redoCount() const
      {
          return M_redo_steps.size();
      }

    //! the name of the operation undone next. empty if there is none
    std::string undoName() const;

    //! the name of the operation redone next. empty if there is none
    std::string redoName() const;

    /*!
      \brief the snapshot that the next undo goes back to
      \return null if canUndo() is false
    */
    const FormationEditState * undoState() const;

    /*!
      \brief the snapshot that the next redo goes forward to
      \return null if canRedo() is false
    */
    const FormationEditState * redoState() const;

    /*!
      \brief move the next step to undo to the steps to redo, after its
      snapshot was restored. Nothing is done if canUndo() is false.
      \param current the snapshot before the undo, to redo later
    */
    void undone( const FormationEditState & current );

    /*!
      \brief move the next step to redo to the steps to undo, after its
      snapshot was restored. Nothing is done if canRedo() is false.
      \param current the snapshot before the redo, to undo later
    */
    void redone( const FormationEditState & current );
};

#endif
