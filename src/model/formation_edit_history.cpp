// -*-c++-*-

/*!
  \file formation_edit_history.cpp
  \brief the history of the formation editor for undo and redo Source File.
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

#include "formation_edit_history.h"

#include <utility>

using namespace rcsc;

namespace {

/*!
  the positions are the same at the precision saved in a file
  (FormationData::PRECISION). The values are not compared by ==, because a
  position snapped to the grid (k * grid size) can differ in the last bits
  from the same position read from a file (rounded by
  FormationData::round_xy()). (S22)
*/
bool
same_position( const Vector2D & a,
               const Vector2D & b )
{
    return FormationData::round_xy( a.x ) == FormationData::round_xy( b.x )
        && FormationData::round_xy( a.y ) == FormationData::round_xy( b.y );
}

//! the ball and the players are the same. index_ is not compared
bool
same_data( const FormationData::Data & a,
           const FormationData::Data & b )
{
    if ( ! same_position( a.ball_, b.ball_ )
         || a.players_.size() != b.players_.size() )
    {
        return false;
    }

    for ( std::size_t i = 0; i < a.players_.size(); ++i )
    {
        if ( ! same_position( a.players_[i], b.players_[i] ) )
        {
            return false;
        }
    }

    return true;
}

bool
same_data_cont( const std::shared_ptr< const FormationData > & a,
                const std::shared_ptr< const FormationData > & b )
{
    if ( ! a || ! b )
    {
        return ! a && ! b;
    }

    if ( a == b )
    {
        return true;
    }

    const FormationData::DataCont & ca = a->dataCont();
    const FormationData::DataCont & cb = b->dataCont();
    if ( ca.size() != cb.size() )
    {
        return false;
    }

    for ( FormationData::DataCont::const_iterator ia = ca.begin(), ib = cb.begin();
          ia != ca.end();
          ++ia, ++ib )
    {
        if ( ! same_data( *ia, *ib ) )
        {
            return false;
        }
    }

    return true;
}

}

/*-------------------------------------------------------------------*/
FormationEditState::FormationEditState()
    : current_index_( -1 )
{
    position_pairs_.fill( 0 );
}

/*-------------------------------------------------------------------*/
bool
FormationEditState::hasSameContents( const FormationEditState & other ) const
{
    if ( role_names_ != other.role_names_
         || position_pairs_ != other.position_pairs_ )
    {
        return false;
    }

    // RoleType has no operator==
    for ( std::size_t i = 0; i < role_types_.size(); ++i )
    {
        if ( role_types_[i].type() != other.role_types_[i].type()
             || role_types_[i].side() != other.role_types_[i].side() )
        {
            return false;
        }
    }

    return same_data_cont( data_, other.data_ );
}

/*-------------------------------------------------------------------*/
bool
FormationEditState::isSameAs( const FormationEditState & other ) const
{
    return current_index_ == other.current_index_
        && same_data( field_data_, other.field_data_ )
        && hasSameContents( other );
}

/*-------------------------------------------------------------------*/

const std::size_t FormationEditHistory::DEFAULT_LIMIT = 100;

/*-------------------------------------------------------------------*/
FormationEditHistory::FormationEditHistory( const std::size_t limit )
    : M_limit( limit > 0 ? limit : 1 ),
      M_merging( false )
{

}

/*-------------------------------------------------------------------*/
void
FormationEditHistory::push( Step step )
{
    M_redo_steps.clear();

    M_undo_steps.push_back( std::move( step ) );
    while ( M_undo_steps.size() > M_limit )
    {
        M_undo_steps.pop_front();
    }
}

/*-------------------------------------------------------------------*/
void
FormationEditHistory::beginRecord( const std::string & name,
                                   FormationEditState before,
                                   const bool merge )
{
    M_recording_steps.push_back( Step{ name, std::move( before ), merge } );
}

/*-------------------------------------------------------------------*/
void
FormationEditHistory::endRecord( const FormationEditState & current )
{
    if ( M_recording_steps.empty() )
    {
        return;
    }

    Step step = std::move( M_recording_steps.back() );
    M_recording_steps.pop_back();

    if ( ! M_recording_steps.empty() )
    {
        // the outermost record makes the step
        return;
    }

    // the same operation as the last step, just after it: continue the step,
    // which keeps the snapshot before the first one (D7)
    if ( step.merge_
         && M_merging
         && ! M_undo_steps.empty()
         && M_undo_steps.back().name_ == step.name_ )
    {
        // back to the state before the first one: no step
        if ( current.isSameAs( M_undo_steps.back().state_ ) )
        {
            M_undo_steps.pop_back();
            M_merging = false;
        }
        return;
    }

    // no step for an operation without any change (S8)
    if ( ! current.isSameAs( step.state_ ) )
    {
        const bool merge = step.merge_;
        push( std::move( step ) );
        M_merging = merge;
    }
}

/*-------------------------------------------------------------------*/
std::optional< FormationEditState >
FormationEditHistory::cancelRecord()
{
    if ( M_recording_steps.empty() )
    {
        return std::nullopt;
    }

    FormationEditState before = std::move( M_recording_steps.back().state_ );
    M_recording_steps.pop_back();
    return before;
}

/*-------------------------------------------------------------------*/
void
FormationEditHistory::clear()
{
    M_recording_steps.clear();
    M_undo_steps.clear();
    M_redo_steps.clear();
    M_merging = false;
}

/*-------------------------------------------------------------------*/
std::string
FormationEditHistory::undoName() const
{
    return M_undo_steps.empty()
        ? std::string()
        : M_undo_steps.back().name_;
}

/*-------------------------------------------------------------------*/
std::string
FormationEditHistory::redoName() const
{
    return M_redo_steps.empty()
        ? std::string()
        : M_redo_steps.back().name_;
}

/*-------------------------------------------------------------------*/
const FormationEditState *
FormationEditHistory::undoState() const
{
    return canUndo()
        ? &M_undo_steps.back().state_
        : nullptr;
}

/*-------------------------------------------------------------------*/
const FormationEditState *
FormationEditHistory::redoState() const
{
    return canRedo()
        ? &M_redo_steps.back().state_
        : nullptr;
}

/*-------------------------------------------------------------------*/
void
FormationEditHistory::undone( const FormationEditState & current )
{
    if ( ! canUndo() )
    {
        return;
    }

    M_redo_steps.push_back( Step{ M_undo_steps.back().name_, current } );
    M_undo_steps.pop_back();
    M_merging = false;
}

/*-------------------------------------------------------------------*/
void
FormationEditHistory::redone( const FormationEditState & current )
{
    if ( ! canRedo() )
    {
        return;
    }

    M_undo_steps.push_back( Step{ M_redo_steps.back().name_, current } );
    M_redo_steps.pop_back();
    M_merging = false;
}
