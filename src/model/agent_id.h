// -*-c++-*-

/*!
  \file agent_id.h
  \brief unique key class of agent in a game Header File.
*/

/*
 *Copyright:

 Copyright (C) Hiroki SHIMORA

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

#ifndef SOCCERWINDOW2_AGENT_ID_H
#define SOCCERWINDOW2_AGENT_ID_H

#include <rcsc/types.h>

#include <compare>

/*!
  \class AgentID
  \brief unique key class of agent in a game
*/
class AgentID {
private:
    rcsc::SideID M_side;
    int M_unum;

public:

    AgentID()
        : M_side( rcsc::NEUTRAL ),
          M_unum( rcsc::Unum_Unknown )
      { }

    AgentID( const rcsc::SideID side,
             const int unum )
        : M_side( side ),
          M_unum( unum )
      { }

    rcsc::SideID side() const
      {
          return M_side;
      }

    int unum() const
      {
          return M_unum;
      }


    bool isNull() const
      {
          return M_side == rcsc::NEUTRAL
              || M_unum == rcsc::Unum_Unknown;
      }

    /*!
      \brief compare the side by its value (RIGHT, NEUTRAL, LEFT), then the
      number. The defaulted operators compare the members in the order of
      their declaration (docs/plan/2026-12-18-00_cxx20-migration.md S11).
    */
    bool operator==( const AgentID & ) const = default;
    std::strong_ordering operator<=>( const AgentID & ) const = default;
};

#endif
