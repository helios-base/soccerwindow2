// -*-c++-*-

/*!
  \file edit_data.h
  \brief formation editor data class Header File.
*/

/*
 *Copyright:

 Copyright (C) Hidehisa AKIYAMA

 This code is free software; you can redistribute it and/or modify
 it under the terms of the GNU General Public License as published by
 the Free Software Foundation; either version 2, or (at your option)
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

#ifndef FORMATION_EDIT_DATA_H
#define FORMATION_EDIT_DATA_H

#include "formation_contents.h"
#include "formation_edit_history.h"

#include <array>
#include <optional>
#include <string>
#include <vector>

#include <rcsc/formation/formation_data.h>
#include <rcsc/formation/formation.h>
#include <rcsc/geom/delaunay_triangulation.h>
#include <rcsc/geom/vector_2d.h>

class FormationEditData {
public:

    static const double MAX_X;
    static const double MAX_Y;

    enum SelectType {
        SELECT_BALL,
        SELECT_PLAYER,
        SELECT_SAMPLE,
        NO_SELECT,
    };

private:

    std::string M_filepath;

    rcsc::FormationData::Data M_current_state; //!< current state on the edit canvas.

    rcsc::Formation::Ptr M_formation; //!< current trained formation
    rcsc::FormationData::Ptr M_formation_data; //!< training data
    rcsc::DelaunayTriangulation M_triangulation; //!< (constrained) delaunay triangulation constructed by the recoreded training data

    rcsc::Formation::Ptr M_background_formation;
    rcsc::DelaunayTriangulation M_background_triangulation;

    //! the formation of a revision compared, drawn between the background
    //! and this formation (docs/plan/2026-11-30-00_formation-revision-history.md S16, D20)
    rcsc::Formation::Ptr M_compared_formation;
    rcsc::DelaunayTriangulation M_compared_triangulation;

    int M_current_index;
    SelectType M_select_type;
    int M_select_index;

    //! the revision restored, until the next save
    //! (docs/plan/2026-11-30-00_formation-revision-history.md S15, S35)
    std::string M_restored_from;

    //
    // undo and redo (docs/plan/2026-11-28-01_formation-editor-undo.md 4.1)
    //

    FormationEditHistory M_history; //!< the steps and the edits being recorded

    bool M_has_saved_state; //!< true if the contents were opened or saved
    FormationEditState M_saved_state; //!< the contents last opened or saved (S9)

    // not used
    FormationEditData( const FormationEditData & ) = delete;
    FormationEditData & operator=( const FormationEditData & ) = delete;

public:
    FormationEditData();
    ~FormationEditData();

private:
    void init();

public:

    const std::string & filePath() const
      {
          return M_filepath;
      }

    /*!
      \brief check if the contents (the training data and the roles) differ
      from those last opened or saved. A new formation is modified until it
      is saved. (S9)
    */
    bool isModified() const;

    /*!
      \brief get the current contents: the method, the roles and the
      training data (docs/plan/2026-11-30-00_formation-revision-history.md
      4.1)
      \return the contents, or nullopt if there is no formation
    */
    std::optional< FormationContents > contents() const;

    /*!
      \brief get the contents last opened or saved
      \return the contents, or nullopt if there is no formation, or a new
      formation has not been saved
    */
    std::optional< FormationContents > savedContents() const;

    const rcsc::FormationData::Data & currentState() const
      {
          return M_current_state;
      }

    rcsc::Formation::ConstPtr formation() const
      {
          return M_formation;
      }

    rcsc::FormationData::ConstPtr formationData() const
      {
          return M_formation_data;
      }

    const rcsc::DelaunayTriangulation & triangulation() const
      {
          return M_triangulation;
      }

    rcsc::Formation::ConstPtr backgroundFormation() const
      {
          return M_background_formation;
      }

    const rcsc::DelaunayTriangulation & backgroundTriangulation() const
      {
          return M_background_triangulation;
      }

    rcsc::Formation::ConstPtr comparedFormation() const
      {
          return M_compared_formation;
      }

    const rcsc::DelaunayTriangulation & comparedTriangulation() const
      {
          return M_compared_triangulation;
      }

    int currentIndex() const
      {
          return M_current_index;
      }

    SelectType selectType() const
      {
          return M_select_type;
      }

    int selectIndex() const
      {
          return M_select_index;
      }

    bool newFormation( const std::string & type_name );
    bool openConf( const std::string & filepath );
    bool saveConf();
    bool saveConfAs( const std::string & filepath );

    bool openData( const std::string & filepath );
    bool saveDataAs( const std::string & filepath );

    /*!
      \brief open a formation file as the background formation. If it could
      not be read, the background formation is not changed
      (docs/plan/2026-11-30-00_formation-revision-history.md S16).
      \return true if opened
    */
    bool openBackgroundConf( const std::string & filepath );

    //! remove the background formation (S16)
    void clearBackgroundConf();

    /*!
      \brief open a formation file to compare, e.g. that of a revision
      (docs/plan/2026-11-30-00_formation-revision-history.md S16, D20). It is
      another layer than the background formation. If it could not be read,
      the formation compared is not changed.
      \return true if opened
    */
    bool openComparedConf( const std::string & filepath );

    //! remove the formation compared (S16, D20)
    void clearComparedConf();

private:
    void updateTriangulation();
    void updatePlayerPosition();

    //! a snapshot of the current state (S1)
    FormationEditState makeState() const;

    /*!
      \brief restore a snapshot (S4, S5). The model is trained again, but the
      players on the field are not moved by the model.
      \return false (and nothing is changed) if the paired numbers are illegal
    */
    bool restoreState( const FormationEditState & state );

public:

    //
    // undo and redo
    //

    /*!
      \brief start recording an edit. Recordings can be nested: only the
      outermost one makes a step of the history, when it ends with a change
      (S8).
      \param name the name of the operation, e.g. "Add Data"
      \param merge true if consecutive edits of the operation make one step,
      e.g. moving the ball (D7)
    */
    void beginEdit( const std::string & name,
                    const bool merge = false );

    /*!
      \brief end recording the last edit started
    */
    void endEdit();

    /*!
      \brief cancel the last edit started: its state before is restored (S7)
    */
    void cancelEdit();

    bool isRecording() const
      {
          return M_history.isRecording();
      }

    const FormationEditHistory & history() const
      {
          return M_history;
      }

    //! false while an edit is being recorded (S8)
    bool canUndo() const
      {
          return M_history.canUndo();
      }

    //! false while an edit is being recorded (S8)
    bool canRedo() const
      {
          return M_history.canRedo();
      }

    std::string undoName() const
      {
          return M_history.undoName();
      }

    std::string redoName() const
      {
          return M_history.redoName();
      }

    /*!
      \brief go back to the state before the last operation
      \return false if nothing is undone (no step, or an edit is being recorded)
    */
    bool undo();

    /*!
      \brief do the operation undone last again
      \return false if nothing is redone (no step, or an edit is being recorded)
    */
    bool redo();

    //
    // edit
    //

    /*!
      \brief set the roles and the positions on the field at once, as one
      step "Apply" (Apply of the panel. S5, S8). The paired numbers are set
      by Formation::setPositionPairs(), so pairs can be exchanged.
      \return an error message (nothing is changed), or an empty string
    */
    std::string applyRolesAndPositions( const std::array< std::string, 11 > & role_names,
                                        const std::array< rcsc::RoleType, 11 > & role_types,
                                        const std::array< int, 11 > & position_pairs,
                                        const rcsc::Vector2D & ball,
                                        const std::vector< rcsc::Vector2D > & players );

    /*!
      \brief restore the contents of a revision (the training data and the
      roles), as one step "Restore Revision"
      (docs/plan/2026-11-30-00_formation-revision-history.md S15). The ball on
      the field stays, the players are moved by the model, and no data is
      selected. The file is not changed until it is saved; the next save
      writes the revision as "restored_from" (S35).
      \param contents the contents of the revision
      \param revision_id the ID of the revision
      \return an error message (nothing is changed), or an empty string. Also
      empty if the contents are the same as the current ones: then nothing
      is recorded.
    */
    std::string restoreContents( const FormationContents & contents,
                                 const std::string & revision_id );

    /*!
      \brief move the ball on the field, with the snap, Data Auto Select and
      Player Auto Move. Not recorded: Ball Sync Move and Apply also call it
      (docs/plan/2026-11-28-01_formation-editor-undo.md S14, D1).
    */
    void moveBallTo( const double x,
                     const double y );
    void movePlayerTo( const int num,
                       const double x,
                       const double y );

    /*!
      \brief move the ball on the field by hand (the right button), as a
      step "Move Ball" (S14). Consecutive moves of the ball are one step (D7).
    */
    void placeBallAt( const double x,
                      const double y );

    bool moveSelectObjectTo( const double x,
                             const double y );

    /*!
      \brief select the ball or the player near the point, to drag it, and
      start recording the drag ("Move Ball", "Move Player N"). The position
      is not written: the first move places it (S14). A drag not released is
      released first.
      \return true if an object is selected
    */
    bool selectObject( const double x,
                       const double y );

    /*!
      \brief release the selected object, and end recording the drag. It is
      a step only if something was changed (S8, S14).
      \return true if an object was selected
    */
    bool releaseObject();

    std::string addData();
    std::string insertData( const int idx );
    std::string replaceData( const int idx );
private:
    std::string replaceDataImpl( const int idx,
                                 const rcsc::FormationData::Data & data );
public:
    std::string replaceBall( const int idx,
                             const double x,
                             const double y );
    std::string replacePlayer( const int idx,
                               const int unum,
                               const double x,
                               const double y );
    std::string deleteData( const int idx );
    std::string changeDataIndex( const int old_idx,
                                 const int new_idx );

    bool setCurrentIndex( const int idx );

    //! reverse the ball and the players on the field, as one step "ReverseY" (S14)
    void reverseY();
private:
    void reverseYImpl( std::vector< rcsc::Vector2D > * players );
public:
    void fitModel();
};

#endif
