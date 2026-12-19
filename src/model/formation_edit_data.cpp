// -*-c++-*-

/*!
  \file formation_edit_data.cpp
  \brief formation editor data class Source File.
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

#include "formation_edit_data.h"

#include "options.h"

#include <rcsc/formation/formation_parser.h>
#include <rcsc/common/server_param.h>
#include <rcsc/geom/rect_2d.h>
#include <rcsc/math_util.h>

//#include <chronoe>
#include <fstream>
#include <iostream>
#include <memory>
#include <optional>
#include <string>
#include <utility>
#include <ctime>

using namespace rcsc;

const double FormationEditData::MAX_X = ServerParam::DEFAULT_PITCH_LENGTH * 0.5 + 2.0;
const double FormationEditData::MAX_Y = ServerParam::DEFAULT_PITCH_WIDTH * 0.5 + 2.0;

namespace {

inline
double
round_x( const double x )
{
    return rint( bound( -FormationEditData::MAX_X, x, FormationEditData::MAX_X ) / FormationData::PRECISION ) * FormationData::PRECISION;
}

inline
double
round_y( const double y )
{
    return rint( bound( -FormationEditData::MAX_Y, y, FormationEditData::MAX_Y ) / FormationData::PRECISION ) * FormationData::PRECISION;
}

inline
Vector2D
round_coordinates( const double x,
                   const double y )
{
    return Vector2D( round_x( x ), round_y( y ) );
}

std::string
make_current_datetime_string()
{
    // std::chrono::system_clock::time_point n = std::chrono::system_clock::now();
    std::time_t t = std::time( nullptr );
    std::tm * lt = std::localtime( &t );

    char time_str[128];
    std::strftime( time_str, sizeof( time_str ), "%Y%m%d-%H%M%S", lt );

    return time_str;
}

/*-------------------------------------------------------------------*/
/*!
  \brief records an operation of FormationEditData as one step of the
  history (S7, S8): the operation is cancelled (the state before it is
  restored) unless commit() is called, e.g. when it returns an error on the
  way.
*/
class RecordScope {
private:
    FormationEditData & M_data;
    bool M_committed;

    RecordScope( const RecordScope & ) = delete;
    RecordScope & operator=( const RecordScope & ) = delete;

public:
    RecordScope( FormationEditData & data,
                 const std::string & name,
                 const bool merge = false )
        : M_data( data ),
          M_committed( false )
      {
          M_data.beginEdit( name, merge );
      }

    ~RecordScope()
      {
          if ( ! M_committed )
          {
              M_data.cancelEdit();
          }
      }

    void commit()
      {
          M_data.endEdit();
          M_committed = true;
      }
};

/*!
  \brief read a formation file drawn behind the formation edited (the
  background, or the formation compared), and its triangulation. Nothing is
  changed if it could not be read
  (docs/plan/2026-11-30-00_formation-revision-history.md S16, D20).
  \return true if read
*/
bool
read_formation_layer( const std::string & filepath,
                      Formation::Ptr * formation,
                      DelaunayTriangulation * triangulation )
{
    Formation::Ptr layer = FormationParser::parse( filepath );
    if ( ! layer )
    {
        return false;
    }

    *formation = layer;
    triangulation->clear();

    FormationData::Ptr data = layer->toData();
    if ( data )
    {
        std::vector< Vector2D > vertices;
        vertices.reserve( data->dataCont().size() );
        for ( const FormationData::Data & d : data->dataCont() )
        {
            vertices.push_back( d.ball_ );
        }

        triangulation->addVertices( vertices );
        triangulation->compute();
    }

    return true;
}

}

/*-------------------------------------------------------------------*/
FormationEditData::FormationEditData()
    : M_filepath(),
      M_current_index( -1 ),
      M_select_type( NO_SELECT ),
      M_select_index( 0 ),
      M_has_saved_state( false )
{
    init();
}

/*-------------------------------------------------------------------*/
FormationEditData::~FormationEditData()
{
    //std::cerr << "delete EditData" << std::endl;
}

/*-------------------------------------------------------------------*/
void
FormationEditData::init()
{
    M_history.clear();
    M_has_saved_state = false;
    M_saved_state = FormationEditState();

    M_formation_data.reset();

    M_current_state.ball_.assign( 0.0, 0.0 );
    M_current_state.players_.resize( 11 );
    for ( size_t i = 0; i < M_current_state.players_.size(); ++i )
    {
        M_current_state.players_[i].assign( -3.0 * i + 3.0, -37.0 );
    }

    // the drag being recorded is cleared with the history
    M_select_type = NO_SELECT;
    M_select_index = 0;

    M_triangulation.clear();
}

/*-------------------------------------------------------------------*/
bool
FormationEditData::openConf( const std::string & filepath )
{
    M_formation = FormationParser::parse( filepath );
    if ( ! M_formation )
    {
        std::cerr << "(FormationEditData::openConf) Failed to read a formation [" << filepath << "]" << std::endl;
        return false;
    }

    init();

    M_formation_data = M_formation->toData();
    if ( ! M_formation_data )
    {
        std::cerr << "(FormationEditData::openConf) Failed to create a formation data [" << filepath << "]" << std::endl;
        return false;
    }

    M_filepath = filepath;

    updateTriangulation();
    updatePlayerPosition();

    M_saved_state = makeState();
    M_has_saved_state = true;
    return true;
}

/*-------------------------------------------------------------------*/
bool
FormationEditData::saveConf()
{
    if ( M_filepath.empty() )
    {
        return false;
    }

    return saveConfAs( M_filepath );
}


/*-------------------------------------------------------------------*/
bool
FormationEditData::saveConfAs( const std::string & filepath )
{
    if ( ! M_formation )
    {
        return false;
    }

    // the old automatic backup (copies of the file) is replaced by the
    // revision history (docs/plan/2026-11-30-00_formation-revision-history.md D6, S20)
    M_formation->setVersion( make_current_datetime_string() );

    std::ofstream fout( filepath );
    if ( ! fout.is_open() )
    {
        fout.close();
        return false;
    }

    if ( ! M_formation->print( fout ) )
    {
        return false;
    }

    fout.flush();
    fout.close();

    std::cerr << "Saved as  [" << filepath << "]" << std::endl;

    // the restore is recorded by this save (docs/plan/2026-11-30-00_formation-revision-history.md S35)
    M_restored_from.clear();

    M_saved_state = makeState();
    M_has_saved_state = true;
    M_filepath = filepath;
    return true;
}


/*-------------------------------------------------------------------*/
bool
FormationEditData::openData( const std::string & filepath )
{
    if ( ! M_formation )
    {
        std::cerr << "(FormationEditData::openData) No formation! Create a new one or open an exsiting one." << std::endl;
        return false;
    }

    std::ifstream fin( filepath );
    if ( ! fin )
    {
        std::cerr << "(FormationEditData::openData) Could not open the file " << filepath << std::endl;
        return false;
    }

    // read into new data, so that nothing is changed if it fails (S7)
    FormationData::Ptr data = std::make_shared< FormationData >();
    if ( ! data->read( fin ) )
    {
        std::cerr << "(FormationEditData::openData) Could not read the file " << filepath << std::endl;
        return false;
    }

    RecordScope record( *this, "Open Training Data" );

    M_formation_data = data;
    M_current_index = -1;
    fitModel();

    record.commit();
    return true;
}

/*-------------------------------------------------------------------*/
/*!

 */
bool
FormationEditData::saveDataAs( const std::string & filepath )
{
    if ( ! M_formation_data )
    {
        return false;
    }

    std::ofstream fout( filepath );
    if ( ! fout.is_open() )
    {
        fout.close();
        return false;
    }

    M_formation_data->print( fout );

    fout.flush();
    fout.close();
    return true;
}

/*-------------------------------------------------------------------*/
bool
FormationEditData::openBackgroundConf( const std::string & filepath )
{
    // the current background is kept if it fails
    // (docs/plan/2026-11-30-00_formation-revision-history.md S16)
    if ( ! read_formation_layer( filepath, &M_background_formation, &M_background_triangulation ) )
    {
        std::cerr << "(FormationEditData::openBackgroundConf) Failed to create a background formation. [" << filepath << "]" << std::endl;
        return false;
    }

    return true;
}

/*-------------------------------------------------------------------*/
void
FormationEditData::clearBackgroundConf()
{
    M_background_formation.reset();
    M_background_triangulation.clear();
}

/*-------------------------------------------------------------------*/
bool
FormationEditData::openComparedConf( const std::string & filepath )
{
    if ( ! read_formation_layer( filepath, &M_compared_formation, &M_compared_triangulation ) )
    {
        std::cerr << "(FormationEditData::openComparedConf) Failed to read a formation to compare. [" << filepath << "]" << std::endl;
        return false;
    }

    return true;
}

/*-------------------------------------------------------------------*/
void
FormationEditData::clearComparedConf()
{
    M_compared_formation.reset();
    M_compared_triangulation.clear();
}

/*-------------------------------------------------------------------*/
void
FormationEditData::updatePlayerPosition()
{
    if ( ! M_formation )
    {
        return;
    }

    M_formation->getPositions( M_current_state.ball_, M_current_state.players_ );

    for ( Vector2D & pos : M_current_state.players_ )
    {
        pos = round_coordinates( pos.x, pos.y );
    }
}

/*-------------------------------------------------------------------*/
void
FormationEditData::updateTriangulation()
{
    if ( ! M_formation_data )
    {
        return;
    }

    M_triangulation.clear();

    std::vector< Vector2D > vertices;
    vertices.reserve( M_formation_data->dataCont().size() );
    for ( const FormationData::Data & d : M_formation_data->dataCont() )
    {
        vertices.push_back( d.ball_ );
    }

    M_triangulation.addVertices( vertices );
    M_triangulation.compute();

    std::cerr << "updateTriangulation"
              << "\n  edges=" << M_triangulation.edges().size()
              << "\n  triangles=" << M_triangulation.triangles().size()
              << std::endl;
}

/*-------------------------------------------------------------------*/
bool
FormationEditData::newFormation( const std::string & method_name )
{
    init();

    M_formation = Formation::create( method_name );

    if ( ! M_formation )
    {
        std::cerr << "(FormationEditData::createFormation) Failed to create a formation. method=" << method_name << std::endl;
        return false;
    }

    M_formation->setRole( 1, "Goalie", RoleType( RoleType::Goalie, RoleType::Center ), 0 );
    M_formation->setRole( 2, "CenterBack", RoleType( RoleType::Defender, RoleType::Left ), 3 );
    M_formation->setRole( 3, "CenterBack", RoleType( RoleType::Defender, RoleType::Right ), 2 );
    M_formation->setRole( 4, "SideBack", RoleType( RoleType::Defender, RoleType::Left ), 5 );
    M_formation->setRole( 5, "SideBack", RoleType( RoleType::Defender, RoleType::Right ), 4 );
    M_formation->setRole( 6, "DefensiveHalf", RoleType( RoleType::MidFielder, RoleType::Center ), 0 );
    M_formation->setRole( 7, "OffensiveHalf", RoleType( RoleType::MidFielder, RoleType::Left ), 8 );
    M_formation->setRole( 8, "OffensiveHalf", RoleType( RoleType::MidFielder, RoleType::Right ), 7 );
    M_formation->setRole( 9, "SideForward", RoleType( RoleType::Forward, RoleType::Left ), 10 );
    M_formation->setRole( 10, "SideForward", RoleType( RoleType::Forward, RoleType::Right ), 9 );
    M_formation->setRole( 11, "CenterForward", RoleType( RoleType::Forward, RoleType::Center ), 0 );

    M_formation_data = std::make_shared< FormationData >();
    if ( ! M_formation_data )
    {
        std::cerr << "(FormationEditData::createFormation) Failed to create a formation data." << std::endl;
        return false;
    }

    FormationData::Data data;
    data.ball_.assign( 0.0, 0.0 );
    data.players_.emplace_back( -50.0, 0.0 );
    data.players_.emplace_back( -20.0, -8.0 );
    data.players_.emplace_back( -20.0, 8.0 );
    data.players_.emplace_back( -18.0, -18.0 );
    data.players_.emplace_back( -18.0, 18.0 );
    data.players_.emplace_back( -15.0, 0.0 );
    data.players_.emplace_back( 0.0, -12.0 );
    data.players_.emplace_back( 0.0, 12.0 );
    data.players_.emplace_back( 10.0, -22.0 );
    data.players_.emplace_back( 10.0, 22.0 );
    data.players_.emplace_back( 10.0, 0.0 );

    M_formation_data->addData( data );

    fitModel();

    return true;
}

/*-------------------------------------------------------------------*/
bool
FormationEditData::isModified() const
{
    if ( ! M_formation )
    {
        return false;
    }

    if ( ! M_has_saved_state )
    {
        return true;
    }

    return ! makeState().hasSameContents( M_saved_state );
}

/*-------------------------------------------------------------------*/
std::optional< FormationContents >
FormationEditData::contents() const
{
    if ( ! M_formation )
    {
        return std::nullopt;
    }

    FormationContents result;
    result.method_ = M_formation->methodName();
    result.state_ = makeState();
    return result;
}

/*-------------------------------------------------------------------*/
std::optional< FormationContents >
FormationEditData::savedContents() const
{
    if ( ! M_formation
         || ! M_has_saved_state )
    {
        return std::nullopt;
    }

    // the method is not changed by the editor
    FormationContents result;
    result.method_ = M_formation->methodName();
    result.state_ = M_saved_state;
    return result;
}

/*-------------------------------------------------------------------*/
FormationEditState
FormationEditData::makeState() const
{
    FormationEditState state;

    if ( M_formation_data )
    {
        state.data_ = std::make_shared< const FormationData >( *M_formation_data );
    }

    if ( M_formation )
    {
        state.role_names_ = M_formation->roleNames();
        state.role_types_ = M_formation->roleTypes();
        state.position_pairs_ = M_formation->positionPairs();
    }

    state.field_data_ = M_current_state;
    state.current_index_ = M_current_index;
    state.restored_from_ = M_restored_from;

    return state;
}

/*-------------------------------------------------------------------*/
bool
FormationEditData::restoreState( const FormationEditState & state )
{
    if ( ! M_formation )
    {
        return false;
    }

    // All the pairs are set at once. The pairs of a snapshot always satisfy
    // the conditions of setPositionPairs() (S19), and nothing is changed if
    // they do not.
    if ( ! M_formation->setPositionPairs( state.position_pairs_ ) )
    {
        std::cerr << "(FormationEditData::restoreState) ERROR: illegal paired numbers." << std::endl;
        return false;
    }

    for ( int i = 0; i < 11; ++i )
    {
        M_formation->setRoleName( i + 1, state.role_names_[i] );
        M_formation->setRoleType( i + 1, state.role_types_[i] );
    }

    // a copy, so that the snapshot is not changed by the later edits
    if ( state.data_ )
    {
        M_formation_data = std::make_shared< FormationData >( *state.data_ );
        M_formation->train( *M_formation_data );
        updateTriangulation();
    }
    else
    {
        M_formation_data.reset();
        M_triangulation.clear();
    }

    // the data on the field as it was. updatePlayerPosition() is not called.
    M_current_state = state.field_data_;
    M_current_index = state.current_index_;
    M_restored_from = state.restored_from_;

    return true;
}

/*-------------------------------------------------------------------*/
void
FormationEditData::beginEdit( const std::string & name,
                              const bool merge )
{
    M_history.beginRecord( name, makeState(), merge );
}

/*-------------------------------------------------------------------*/
void
FormationEditData::endEdit()
{
    if ( ! M_history.isRecording() )
    {
        std::cerr << "(FormationEditData::endEdit) ERROR: no edit is being recorded." << std::endl;
        return;
    }

    M_history.endRecord( makeState() );
}

/*-------------------------------------------------------------------*/
void
FormationEditData::cancelEdit()
{
    const std::optional< FormationEditState > before = M_history.cancelRecord();
    if ( ! before )
    {
        std::cerr << "(FormationEditData::cancelEdit) ERROR: no edit is being recorded." << std::endl;
        return;
    }

    restoreState( *before );
}

/*-------------------------------------------------------------------*/
bool
FormationEditData::undo()
{
    if ( ! canUndo() )
    {
        return false;
    }

    const FormationEditState current = makeState();
    if ( ! restoreState( *M_history.undoState() ) )
    {
        return false;
    }

    M_history.undone( current );
    return true;
}

/*-------------------------------------------------------------------*/
bool
FormationEditData::redo()
{
    if ( ! canRedo() )
    {
        return false;
    }

    const FormationEditState current = makeState();
    if ( ! restoreState( *M_history.redoState() ) )
    {
        return false;
    }

    M_history.redone( current );
    return true;
}

/*-------------------------------------------------------------------*/
std::string
FormationEditData::applyRolesAndPositions( const std::array< std::string, 11 > & role_names,
                                           const std::array< RoleType, 11 > & role_types,
                                           const std::array< int, 11 > & position_pairs,
                                           const Vector2D & ball,
                                           const std::vector< Vector2D > & players )
{
    if ( ! M_formation )
    {
        return std::string( "No formation" );
    }

    if ( players.size() != 11 )
    {
        return std::string( "Illegal number of players" );
    }

    RecordScope record( *this, "Apply" );

    if ( ! M_formation->setPositionPairs( position_pairs ) )
    {
        return std::string( "Illegal paired numbers" );
    }

    for ( int i = 0; i < 11; ++i )
    {
        if ( ! M_formation->setRoleName( i + 1, role_names[i] ) )
        {
            return std::string( "Illegal role name" );
        }

        M_formation->setRoleType( i + 1, role_types[i] );
    }

    // the positions are rounded, without the snap and the pair mode
    M_current_state.ball_ = round_coordinates( ball.x, ball.y );
    for ( int i = 0; i < 11; ++i )
    {
        M_current_state.players_[i] = round_coordinates( players[i].x, players[i].y );
    }

    record.commit();
    return std::string();
}

/*-------------------------------------------------------------------*/
std::string
FormationEditData::restoreContents( const FormationContents & contents,
                                    const std::string & revision_id )
{
    if ( ! M_formation )
    {
        return std::string( "No formation" );
    }

    // a formation of another method cannot be trained by this one (S15)
    if ( contents.method_ != M_formation->methodName() )
    {
        return std::string( "The method of the revision (" ) + contents.method_
            + ") is not that of the formation (" + M_formation->methodName() + ")";
    }

    // no step if nothing changes (S15)
    if ( contents.state_.hasSameContents( makeState() ) )
    {
        return std::string();
    }

    RecordScope record( *this, "Restore Revision" );

    // the ball on the field stays, and no data is selected
    FormationEditState state = contents.state_;
    state.field_data_ = M_current_state;
    state.current_index_ = -1;
    state.restored_from_ = revision_id;
    if ( ! restoreState( state ) )
    {
        return std::string( "Illegal paired numbers in the revision" );
    }

    // the players for the ball by the formation restored
    updatePlayerPosition();

    record.commit();
    return std::string();
}

/*-------------------------------------------------------------------*/
void
FormationEditData::moveBallTo( const double x,
                               const double y )
{
    Vector2D pos = round_coordinates( x, y );

    if ( Options::instance().feditSnapMode() )
    {
        const double grid_size = Options::instance().feditGridSize();
        if ( grid_size > FormationData::PRECISION )
        {
            pos.x = rint( bound( -FormationEditData::MAX_X, pos.x, FormationEditData::MAX_X ) / grid_size ) * grid_size;
            pos.y = rint( bound( -FormationEditData::MAX_Y, pos.y, FormationEditData::MAX_Y ) / grid_size ) * grid_size;
        }
    }

    M_current_state.ball_ = pos;

    const double snap_dist_thr = ( Options::instance().feditSnapMode()
                                   ? std::clamp( Options::instance().feditGridSize(), 0.00001, 1.0 )
                                   : 0.00001 );

    if ( Options::instance().feditDataAutoSelect() )
    {
        if ( pos.absY() < snap_dist_thr )
        {
            M_current_state.ball_.y = 0.0;
        }

        if ( M_formation_data )
        {
            const int idx = M_formation_data->nearestDataIndex( pos, snap_dist_thr );
            const FormationData::Data * data = M_formation_data->data( idx );
            if ( data )
            {
                M_current_index = idx;
                M_current_state.ball_ = data->ball_;
            }
        }
    }

    if ( Options::instance().feditPlayerAutoMove() )
    {
        updatePlayerPosition();
    }
}

/*-------------------------------------------------------------------*/
void
FormationEditData::placeBallAt( const double x,
                                const double y )
{
    // consecutive moves of the ball are one step (D7)
    RecordScope record( *this, "Move Ball", true );

    moveBallTo( x, y );

    record.commit();
}

/*-------------------------------------------------------------------*/
void
FormationEditData::movePlayerTo( const int num,
                                 const double x,
                                 const double y )
{
    if ( num < 1 || 11 < num )
    {
        std::cerr << "(FormationEditData::movePlayerTo) Illegal number " << num << std::endl;
        return;
    }

    try
    {
        Vector2D pos = round_coordinates( x, y );

        if ( Options::instance().feditSnapMode() )
        {
            const double grid_size = Options::instance().feditGridSize();
            if ( grid_size > FormationData::PRECISION )
            {
                pos.x = rint( bound( -FormationEditData::MAX_X, pos.x, FormationEditData::MAX_X ) / grid_size ) * grid_size;
                pos.y = rint( bound( -FormationEditData::MAX_Y, pos.y, FormationEditData::MAX_Y ) / grid_size ) * grid_size;
            }
        }

        M_current_state.players_.at( num - 1 ) = pos;

        if ( Options::instance().feditPairMode()
             && M_current_state.ball_.absY() < 0.5
             && M_formation )
        {
            const int pair = M_formation->pairedNumber( num );
            if ( 1 <= pair && pair <= 11 )
            {
                M_current_state.players_.at( pair - 1 ).assign( pos.x, -pos.y );
            }
            else
            {
                for ( int n = 1; n <= 11; ++n )
                {
                    if ( n == num ) continue;
                    if ( M_formation->pairedNumber( n ) == num )
                    {
                        M_current_state.players_.at( n - 1 ).assign( pos.x, -pos.y );
                    }
                }
            }
        }
    }
    catch ( std::exception & e )
    {
        std::cerr << "(FormationEditData::movePlayerTo) exception caught! " << e.what() << std::endl;
    }
}


/*-------------------------------------------------------------------*/
/*!

 */
bool
FormationEditData::moveSelectObjectTo( const double x,
                                       const double y )
{
    switch ( selectType() ) {
    case NO_SELECT:
        return false;
    case SELECT_BALL:
        moveBallTo( x, y );
        return true;
    case SELECT_PLAYER:
        movePlayerTo( selectIndex() + 1, x, y );
        return true;
    case SELECT_SAMPLE:
        // setConstraintTerminal( x, y );
        return true;
    default:
        break;
    }

    return false;
}

/*-------------------------------------------------------------------*/
/*!

 */
bool
FormationEditData::selectObject( const double x,
                                 const double y )
{
    // a drag not released (e.g. the release was not received): end it first
    releaseObject();

    const Vector2D pos( x, y );
    const double dist2_thr = 1.5 * 1.5;

    double mindist2 = 200.0 * 200.0;

    //
    // ball
    //
    {
        double d2 = M_current_state.ball_.dist2( pos );
        if ( d2 < dist2_thr )
        {
            //std::cerr << "selection update ball" << std::endl;
            M_select_type = SELECT_BALL;
            mindist2 = d2;
        }
    }

    //
    // players
    //
    size_t index = 0;
    for ( std::vector< Vector2D >::iterator it = M_current_state.players_.begin();
          it != M_current_state.players_.end();
          ++it, ++index )
    {
        double d2 = it->dist2( pos );
        if ( d2 < dist2_thr
             && d2 < mindist2 )
        {
            M_select_type = SELECT_PLAYER;
            M_select_index = index; //std::distance( M_current_state.players_.begin(), it );
            mindist2 = d2;
        }
    }

    if ( M_select_type == NO_SELECT )
    {
        return false;
    }

    // The position is not written here: the first move places it, with the
    // snap and the pair mode, and a click without a move changes nothing.
    // The drag is one step (docs/plan/2026-11-28-01_formation-editor-undo.md
    // S14). Consecutive moves of the ball are one step (D7).
    if ( M_select_type == SELECT_BALL )
    {
        beginEdit( "Move Ball", true );
    }
    else
    {
        beginEdit( "Move Player " + std::to_string( M_select_index + 1 ) );
    }
    return true;
}

/*-------------------------------------------------------------------*/
/*!

 */
bool
FormationEditData::releaseObject()
{
    if ( M_select_type == NO_SELECT )
    {
        return false;
    }

    M_select_type = NO_SELECT;

    // a step only if the drag changed something (S8, S14)
    endEdit();
    return true;
}

/*-------------------------------------------------------------------*/
/*!

 */
std::string
FormationEditData::addData()
{
    if ( ! M_formation
         || ! M_formation_data )
    {
        return std::string( "No formation" );
    }

    RecordScope record( *this, "Add Data" );

    // add data
    std::string err = M_formation_data->addData( M_current_state );
    if ( ! err.empty() )
    {
        return err;
    }

    // add paired data
    if ( Options::instance().feditPairMode()
         && M_current_state.ball_.absY() >= 0.5 )
    {
        FormationData::Data reversed = M_current_state;
        reversed.ball_.y *= -1.0;
        reverseYImpl( &reversed.players_ );
        err = M_formation_data->addData( reversed );
        if ( ! err.empty() )
        {
            // the first data is removed by the record (S7)
            return err;
        }
    }

    M_current_state = M_formation_data->dataCont().back();
    M_current_index = M_formation_data->dataCont().size() - 1;

    fitModel();

    record.commit();
    return std::string();
}

/*-------------------------------------------------------------------*/
/*!

 */
std::string
FormationEditData::insertData( const int idx )
{
    if ( ! M_formation
         || ! M_formation_data )
    {
        return std::string( "No formation" );
    }

    if ( idx < 0 )
    {
        return std::string( "Invalid index" );
    }

    RecordScope record( *this, "Insert Data" );

    std::string err = M_formation_data->insertData( static_cast< size_t >( idx ), M_current_state );
    if ( ! err.empty() )
    {
        return err;
    }

    // no paired data if the ball is on the center line, as addData() (S7)
    if ( Options::instance().feditPairMode()
         && M_current_state.ball_.absY() >= 0.5 )
    {
        FormationData::Data reversed_data = M_current_state;
        reversed_data.ball_.y *= -1.0;
        reverseYImpl( &reversed_data.players_ );

        err = M_formation_data->insertData( static_cast< size_t >( idx + 1 ), reversed_data );
        if ( ! err.empty() )
        {
            return err;
        }
    }

    M_current_index = idx;

    fitModel();

    record.commit();
    return std::string();
}

/*-------------------------------------------------------------------*/
/*!

 */
std::string
FormationEditData::replaceData( const int idx )
{
    RecordScope record( *this, "Replace Data" );

    const std::string err = replaceDataImpl( idx, M_current_state );
    if ( err.empty() )
    {
        record.commit();
    }
    return err;
}

/*-------------------------------------------------------------------*/
/*!

 */
std::string
FormationEditData::replaceDataImpl( const int idx,
                                    const FormationData::Data & data )
{
    if ( ! M_formation
         || ! M_formation_data )
    {
        return std::string( "No formation" );
    }


    const FormationData::Data * original_data = M_formation_data->data( static_cast< size_t >( idx ) );
    if ( ! original_data )
    {
        return std::string( "Invalid index" );
    }
    const Vector2D original_ball = original_data->ball_;

    // replace data
    {
        std::string err = M_formation_data->replaceData( static_cast< size_t >( idx ), data );

        if ( ! err.empty() )
        {
            return err;
        }
    }

    // replace the paired data
    if ( Options::instance().feditPairMode()
         && data.ball_.absY() >= 0.5 )
    {
        size_t reversed_idx = size_t( -1 );

        for ( size_t i = 0; i < M_formation_data->dataCont().size(); ++i )
        {
            const FormationData::Data * r = M_formation_data->data( i );
            if ( r
                 && std::fabs( r->ball_.x - original_ball.x ) < 1.0e-5
                 && std::fabs( r->ball_.y + original_ball.y ) < 1.0e-5 )
            {
                reversed_idx = i;
                break;
            }
        }

        FormationData::Data reversed_data = data;
        reversed_data.ball_.y *= -1.0;
        reverseYImpl( &reversed_data.players_ );

        if ( reversed_idx != size_t( -1 ) )
        {
            std::string err = M_formation_data->replaceData( reversed_idx, reversed_data );
            if ( ! err.empty() )
            {
                return err;
            }
        }
        else
        {
            // the whole replacement is cancelled by the record of the caller (S7)
            std::string err = M_formation_data->addData( reversed_data );
            if ( ! err.empty() )
            {
                return err;
            }
        }
    }

    fitModel();

    return std::string();
}

/*-------------------------------------------------------------------*/
/*!

 */
std::string
FormationEditData::replaceBall( const int idx,
                                const double x,
                                const double y )
{
    if ( ! M_formation
         || ! M_formation_data )
    {
        return std::string( "No formation" );
    }

    const FormationData::Data * d = M_formation_data->data( static_cast< size_t >( idx ) );

    if ( ! d )
    {
        return std::string( "Invalid index" );
    }

    FormationData::Data tmp = *d;
    tmp.ball_.assign( x, y );

    RecordScope record( *this, "Edit Ball" );

    const std::string err = replaceDataImpl( idx, tmp );
    if ( err.empty() )
    {
        record.commit();
    }
    return err;
}

/*-------------------------------------------------------------------*/
/*!

 */
std::string
FormationEditData::replacePlayer( const int idx,
                                  const int num,
                                  const double x,
                                  const double y )
{
    if ( ! M_formation
         || ! M_formation_data )
    {
        return std::string( "No formation" );
    }

    const FormationData::Data * d = M_formation_data->data( static_cast< size_t >( idx ) );

    if ( ! d )
    {
        return std::string( "Invalid index" );
    }

    FormationData::Data tmp = *d;
    try
    {
        tmp.players_.at( num - 1 ).assign( x, y );
    }
    catch ( std::exception & e )
    {
        std::cerr << e.what()
                  << ": EditData::replacePlayer() illegal player number. "
                  << num << std::endl;
        return std::string( "Illegal player number" );
    }

    RecordScope record( *this, "Edit Player " + std::to_string( num ) );

    const std::string err = replaceDataImpl( idx, tmp );
    if ( err.empty() )
    {
        record.commit();
    }
    return err;
}

/*-------------------------------------------------------------------*/
/*!

 */
std::string
FormationEditData::deleteData( const int idx )
{
    if ( ! M_formation
         || ! M_formation_data )
    {
        return std::string( "No formation" );
    }

    RecordScope record( *this, "Delete Data" );

    std::string err = M_formation_data->removeData( static_cast< size_t >( idx ) );

    if ( ! err.empty() )
    {
        return err;
    }

    M_current_index = -1;

    fitModel();

    record.commit();
    return std::string();
}

/*-------------------------------------------------------------------*/
/*!

 */
std::string
FormationEditData::changeDataIndex( const int old_idx,
                           const int new_idx )
{
    if ( ! M_formation
         || ! M_formation_data )
    {
        return std::string( "No formation" );
    }

    size_t old_index = static_cast< size_t >( old_idx );
    size_t new_index = static_cast< size_t >( new_idx );

    if ( new_idx > old_idx )
    {
        new_index += 1;
    }

    RecordScope record( *this, "Change Data Index" );

    std::string err = M_formation_data->changeDataIndex( old_index, new_index );

    if ( ! err.empty() )
    {
        return err;
    }

    std::cerr << "move data from " << old_idx << " to " << new_idx << std::endl;

    M_current_index = new_idx;

    fitModel();

    record.commit();
    return std::string();
}

/*-------------------------------------------------------------------*/
bool
FormationEditData::setCurrentIndex( const int idx )
{
    if ( ! M_formation
         || ! M_formation_data )
    {
        return false;
    }

    if ( idx == -1 )
    {
        M_current_index = idx;
        return true;
    }

    const FormationData::Data * d = M_formation_data->data( idx );
    if ( ! d )
    {
        std::cerr << "(FormationEditData::setCurrentIndex) "
                  << "Index range over: " << idx
                  << std::endl;
        return false;
    }

    M_current_index = idx;

    if ( Options::instance().feditPlayerAutoMove() )
    {
        M_current_state = *d;
    }
    else
    {
        M_current_state.ball_ = d->ball_;
    }

    return true;
}

/*-------------------------------------------------------------------*/
void
FormationEditData::reverseY()
{
    if ( ! M_formation )
    {
        std::cerr << "***ERROR*** (FormationEditData) No formation!" << std::endl;
        return;
    }

    RecordScope record( *this, "ReverseY" );

    M_current_state.ball_.y *= -1.0;

    reverseYImpl( &M_current_state.players_ );

    record.commit();
}

/*-------------------------------------------------------------------*/
void
FormationEditData::reverseYImpl( std::vector< Vector2D > * players )
{
    if ( ! M_formation )
    {
        std::cerr << "***ERROR*** (FormationEditData::reverseY) No formation." << std::endl;
        return;
    }

    std::vector< Vector2D > old_players = *players;

    int num = 0;
    for ( Vector2D & p : *players )
    {
        ++num;

        const int pair = M_formation->pairedNumber( num );
        if ( pair == 0 )
        {
            p.y *= -1.0;
        }
        else if ( 1 <= pair && pair <= 11 )
        {
            p.x = old_players[pair - 1].x;
            p.y = old_players[pair - 1].y * -1.0;
        }
        else
        {
            for ( int n = 1; n <= 11; ++n )
            {
                if ( M_formation->pairedNumber( n ) == num )
                {
                    p.x = old_players[n - 1].x;
                    p.y = old_players[n - 1].y * -1.0;
                }
            }
        }
    }
}

/*-------------------------------------------------------------------*/
void
FormationEditData::fitModel()
{
    if ( ! M_formation
         || ! M_formation_data )
    {
        return;
    }

    M_formation->train( *M_formation_data );
    updatePlayerPosition();
    updateTriangulation();
}
