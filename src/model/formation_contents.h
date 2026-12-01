// -*-c++-*-

/*!
  \file formation_contents.h
  \brief the contents of a formation saved in a file, their canonical text
  and the summary of the changes between two contents Header File.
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

#ifndef SOCCERWINDOW2_FORMATION_CONTENTS_H
#define SOCCERWINDOW2_FORMATION_CONTENTS_H

#include "formation_edit_history.h"

#include <rcsc/formation/role_type.h>

#include <optional>
#include <string>
#include <vector>

/*!
  \struct FormationContents
  \brief the contents of a formation saved in a file: the method name, the
  roles and the training data. The version (the time of the save) is not a
  part of the contents.
  (docs/plan/2026-11-30-00_formation-revision-history.md S5)
*/
struct FormationContents {
    std::string method_; //!< the method name, e.g. "DelaunayTriangulation"

    /*!
      the training data and the roles. The data on the field (field_data_)
      and the current index are not a part of the contents.
    */
    FormationEditState state_;

    /*!
      \brief read a formation file and create its contents
      \param filepath the path of the formation file
      \return the contents, or nullopt if the file could not be read
    */
    static std::optional< FormationContents > create_from_file( const std::string & filepath );

    /*!
      \brief check if the contents are the same: the method and
      FormationEditState::hasSameContents()
    */
    bool hasSameContents( const FormationContents & other ) const;

    /*!
      \brief make the canonical text of the contents. The texts of two
      contents are the same if and only if hasSameContents() is true: the
      version and the serial numbers of the data (index_) are not written,
      and the coordinates are written at the precision saved in a file
      (FormationData::PRECISION), without the sign of zero. (S5)
      \return the canonical text (ASCII, except the role names)
    */
    std::string makeCanonicalText() const;
};

/*!
  \struct FormationContentsDiff
  \brief the summary of the changes from a contents to another (S13). The
  data are matched by the positions of the ball, at the precision saved in a
  file.
*/
struct FormationContentsDiff {
    /*!
      \struct FormationContentsDiff::RoleChange
      \brief the change of the role of a player
    */
    struct RoleChange {
        int number_ = 0; //!< the player number [1, 11]
        std::string name_before_;
        std::string name_after_;
        rcsc::RoleType type_before_; //!< the role type and the side
        rcsc::RoleType type_after_;
        int pair_before_ = 0; //!< the paired number
        int pair_after_ = 0;
    };

    bool has_before_ = false; //!< false if there is no contents before (the first revision)

    std::string method_before_;
    std::string method_after_;

    int data_before_ = 0; //!< the number of the data before
    int data_after_ = 0; //!< the number of the data after
    int added_ = 0; //!< the data of a new ball position
    int removed_ = 0; //!< the data whose ball position is not found after
    int changed_ = 0; //!< the data of the same ball position whose players moved
    int moved_ = 0; //!< the least number of the data moved to reorder the data of the same ball positions
    int ball_moved_ = 0; //!< the pairs of a removed and an added data with the same players: only the ball moved

    std::vector< RoleChange > roles_; //!< the changed roles, in the order of the numbers

    /*!
      \brief compare two contents and make the summary of the changes
      \param before the contents before, or nullptr for the first revision
      \param after the contents after
      \return the summary of the changes
    */
    static FormationContentsDiff compare( const FormationContents * before,
                                          const FormationContents & after );

    //! true if the method is changed
    bool isMethodChanged() const
      {
          return has_before_ && method_before_ != method_after_;
      }

    //! true if there is a contents before and nothing is changed
    bool isEmpty() const;

    /*!
      \brief make the text of the summary of the changes, in English (the UI
      is in English only), e.g. "Data 32 -> 34: +3, -1, 5 changed, 2 moved.
      Roles: #7 name OffensiveHalf -> SideHalf; #4 pair 5 -> 0"
      \return the text
    */
    std::string makeText() const;
};

#endif
