// -*-c++-*-

/*!
  \file formation_contents.cpp
  \brief the contents of a formation saved in a file, their canonical text
  and the summary of the changes between two contents Source File.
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

#include "formation_contents.h"

#include <rcsc/formation/formation.h>
#include <rcsc/formation/formation_parser.h>

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <exception>
#include <iostream>
#include <map>
#include <sstream>
#include <utility>

using namespace rcsc;

namespace {

/*!
  the coordinate as an integer in the units of FormationData::PRECISION.
  Two coordinates have the same key if and only if their values rounded by
  FormationData::round_xy() are the same (round_xy() is
  rint( xy / PRECISION ) * PRECISION), and the key has no sign of zero.
*/
long long
coordinate_key( const double xy )
{
    return static_cast< long long >( std::rint( xy / FormationData::PRECISION ) );
}

//! the key of a position
std::pair< long long, long long >
position_key( const Vector2D & pos )
{
    return std::make_pair( coordinate_key( pos.x ), coordinate_key( pos.y ) );
}

/*!
  the coordinate in the canonical text: the key written with two decimal
  places (FormationData::PRECISION is 0.01), e.g. -50.12, 0.00
*/
void
write_coordinate( std::ostream & os,
                  const double xy )
{
    const long long key = coordinate_key( xy );
    const long long abs_key = ( key < 0 ? -key : key );

    char buf[64];
    std::snprintf( buf, sizeof( buf ), "%s%lld.%02lld",
                   ( key < 0 ? "-" : "" ),
                   abs_key / 100,
                   abs_key % 100 );
    os << buf;
}

//! a quoted string with the escaped quotes, backslashes and control characters
void
write_quoted( std::ostream & os,
              const std::string & str )
{
    os << '"';
    for ( const char c : str )
    {
        const unsigned char u = static_cast< unsigned char >( c );
        if ( c == '"' || c == '\\' )
        {
            os << '\\' << c;
        }
        else if ( u < 0x20 || u == 0x7f )
        {
            char buf[8];
            std::snprintf( buf, sizeof( buf ), "\\x%02x", static_cast< unsigned int >( u ) );
            os << buf;
        }
        else
        {
            os << c;
        }
    }
    os << '"';
}

//! the players are the same, as same_formation_position()
bool
same_players( const FormationData::Data & a,
              const FormationData::Data & b )
{
    if ( a.players_.size() != b.players_.size() )
    {
        return false;
    }

    for ( std::size_t i = 0; i < a.players_.size(); ++i )
    {
        if ( ! same_formation_position( a.players_[i], b.players_[i] ) )
        {
            return false;
        }
    }

    return true;
}

//! the data of the contents in their order. empty if there is no data
std::vector< const FormationData::Data * >
data_of( const FormationContents & contents )
{
    std::vector< const FormationData::Data * > result;
    if ( contents.state_.data_ )
    {
        for ( const FormationData::Data & d : contents.state_.data_->dataCont() )
        {
            result.push_back( &d );
        }
    }
    return result;
}

//! the length of the longest strictly increasing subsequence
std::size_t
longest_increasing_subsequence( const std::vector< int > & values )
{
    // tails[k]: the least last value of the increasing subsequences of length k + 1
    std::vector< int > tails;
    for ( const int v : values )
    {
        std::vector< int >::iterator it = std::lower_bound( tails.begin(), tails.end(), v );
        if ( it == tails.end() )
        {
            tails.push_back( v );
        }
        else
        {
            *it = v;
        }
    }
    return tails.size();
}

//! "a -> b"
std::string
arrow( const std::string & before,
       const std::string & after )
{
    return before + " -> " + after;
}

//! the strings joined by the separator
std::string
join( const std::vector< std::string > & strs,
      const std::string & separator )
{
    std::string result;
    for ( std::size_t i = 0; i < strs.size(); ++i )
    {
        if ( i > 0 )
        {
            result += separator;
        }
        result += strs[i];
    }
    return result;
}

}

/*-------------------------------------------------------------------*/
bool
FormationContents::hasSameContents( const FormationContents & other ) const
{
    return method_ == other.method_
        && state_.hasSameContents( other.state_ );
}

/*-------------------------------------------------------------------*/
std::string
formation_contents_text( const FormationContents & contents )
{
    const FormationEditState & state = contents.state_;

    std::ostringstream os;

    os << "formation-contents 1\n";
    os << "method " << contents.method_ << '\n';

    for ( std::size_t i = 0; i < state.role_names_.size(); ++i )
    {
        os << "role " << i + 1 << ' ';
        write_quoted( os, state.role_names_[i] );
        os << ' ' << RoleType::to_string( state.role_types_[i].type() )
           << ' ' << RoleType::to_string( state.role_types_[i].side() )
           << ' ' << state.position_pairs_[i] << '\n';
    }

    const std::vector< const FormationData::Data * > data = data_of( contents );
    os << "data-size " << data.size() << '\n';
    for ( const FormationData::Data * d : data )
    {
        os << "data ";
        write_coordinate( os, d->ball_.x );
        os << ' ';
        write_coordinate( os, d->ball_.y );
        for ( const Vector2D & p : d->players_ )
        {
            os << ' ';
            write_coordinate( os, p.x );
            os << ' ';
            write_coordinate( os, p.y );
        }
        os << '\n';
    }

    return os.str();
}

/*-------------------------------------------------------------------*/
std::optional< FormationContents >
read_formation_contents( const std::string & filepath )
{
    try
    {
        Formation::Ptr formation = FormationParser::parse( filepath );
        if ( ! formation )
        {
            return std::nullopt;
        }

        FormationData::Ptr data = formation->toData();
        if ( ! data )
        {
            return std::nullopt;
        }

        FormationContents contents;
        contents.method_ = formation->methodName();
        contents.state_.data_ = data;
        contents.state_.role_names_ = formation->roleNames();
        contents.state_.role_types_ = formation->roleTypes();
        contents.state_.position_pairs_ = formation->positionPairs();
        return contents;
    }
    catch ( std::exception & e )
    {
        std::cerr << "(read_formation_contents) " << e.what()
                  << " [" << filepath << "]" << std::endl;
    }

    return std::nullopt;
}

/*-------------------------------------------------------------------*/
bool
FormationContentsDiff::empty() const
{
    return has_before_
        && ! methodChanged()
        && added_ == 0
        && removed_ == 0
        && changed_ == 0
        && moved_ == 0
        && ball_moved_ == 0
        && roles_.empty();
}

/*-------------------------------------------------------------------*/
FormationContentsDiff
diff_formation_contents( const FormationContents * before,
                         const FormationContents & after )
{
    FormationContentsDiff diff;

    const std::vector< const FormationData::Data * > after_data = data_of( after );
    diff.method_after_ = after.method_;
    diff.data_after_ = static_cast< int >( after_data.size() );

    if ( ! before )
    {
        return diff;
    }

    diff.has_before_ = true;
    diff.method_before_ = before->method_;

    const std::vector< const FormationData::Data * > before_data = data_of( *before );
    diff.data_before_ = static_cast< int >( before_data.size() );

    //
    // match the data by the positions of the ball. librcsc refuses a data
    // within FormationData::NEAR_DIST_THR from another, so the positions are
    // usually unique. If not, the first unmatched one is taken.
    //
    std::map< std::pair< long long, long long >, std::vector< int > > before_by_ball;
    for ( std::size_t i = 0; i < before_data.size(); ++i )
    {
        before_by_ball[ position_key( before_data[i]->ball_ ) ].push_back( static_cast< int >( i ) );
    }

    std::vector< bool > before_matched( before_data.size(), false );
    std::vector< int > added; // the indices after
    std::vector< int > matched_before_indices; // in the order after

    for ( std::size_t j = 0; j < after_data.size(); ++j )
    {
        int matched = -1;
        std::map< std::pair< long long, long long >, std::vector< int > >::const_iterator it
            = before_by_ball.find( position_key( after_data[j]->ball_ ) );
        if ( it != before_by_ball.end() )
        {
            for ( const int i : it->second )
            {
                if ( ! before_matched[i] )
                {
                    matched = i;
                    break;
                }
            }
        }

        if ( matched < 0 )
        {
            added.push_back( static_cast< int >( j ) );
            continue;
        }

        before_matched[matched] = true;
        matched_before_indices.push_back( matched );
        if ( ! same_players( *before_data[matched], *after_data[j] ) )
        {
            ++diff.changed_;
        }
    }

    std::vector< int > removed; // the indices before
    for ( std::size_t i = 0; i < before_data.size(); ++i )
    {
        if ( ! before_matched[i] )
        {
            removed.push_back( static_cast< int >( i ) );
        }
    }

    // the least number of the data moved to make the order after
    diff.moved_ = static_cast< int >( matched_before_indices.size()
                                      - longest_increasing_subsequence( matched_before_indices ) );

    // a removed and an added data with the same players: only the ball moved
    std::vector< bool > added_used( added.size(), false );
    for ( const int i : removed )
    {
        for ( std::size_t k = 0; k < added.size(); ++k )
        {
            if ( ! added_used[k]
                 && same_players( *before_data[i], *after_data[ added[k] ] ) )
            {
                added_used[k] = true;
                ++diff.ball_moved_;
                break;
            }
        }
    }

    diff.added_ = static_cast< int >( added.size() ) - diff.ball_moved_;
    diff.removed_ = static_cast< int >( removed.size() ) - diff.ball_moved_;

    //
    // roles
    //
    const FormationEditState & b = before->state_;
    const FormationEditState & a = after.state_;
    for ( std::size_t i = 0; i < a.role_names_.size(); ++i )
    {
        if ( b.role_names_[i] == a.role_names_[i]
             && b.role_types_[i].type() == a.role_types_[i].type()
             && b.role_types_[i].side() == a.role_types_[i].side()
             && b.position_pairs_[i] == a.position_pairs_[i] )
        {
            continue;
        }

        FormationRoleChange change;
        change.number_ = static_cast< int >( i ) + 1;
        change.name_before_ = b.role_names_[i];
        change.name_after_ = a.role_names_[i];
        change.type_before_ = b.role_types_[i];
        change.type_after_ = a.role_types_[i];
        change.pair_before_ = b.position_pairs_[i];
        change.pair_after_ = a.position_pairs_[i];
        diff.roles_.push_back( change );
    }

    return diff;
}

/*-------------------------------------------------------------------*/
std::string
formation_diff_text( const FormationContentsDiff & diff )
{
    if ( ! diff.has_before_ )
    {
        return "First revision: " + std::to_string( diff.data_after_ ) + " data";
    }

    if ( diff.empty() )
    {
        return "No changes";
    }

    std::vector< std::string > parts;

    if ( diff.methodChanged() )
    {
        parts.push_back( "Method " + arrow( diff.method_before_, diff.method_after_ ) );
    }

    std::vector< std::string > counts;
    if ( diff.added_ > 0 ) counts.push_back( "+" + std::to_string( diff.added_ ) );
    if ( diff.removed_ > 0 ) counts.push_back( "-" + std::to_string( diff.removed_ ) );
    if ( diff.changed_ > 0 ) counts.push_back( std::to_string( diff.changed_ ) + " changed" );
    if ( diff.moved_ > 0 ) counts.push_back( std::to_string( diff.moved_ ) + " moved" );
    if ( diff.ball_moved_ > 0 ) counts.push_back( std::to_string( diff.ball_moved_ ) + " ball moved" );
    if ( ! counts.empty() )
    {
        const std::string sizes = ( diff.data_before_ == diff.data_after_
                                    ? std::to_string( diff.data_after_ )
                                    : arrow( std::to_string( diff.data_before_ ),
                                             std::to_string( diff.data_after_ ) ) );
        parts.push_back( "Data " + sizes + ": " + join( counts, ", " ) );
    }

    if ( ! diff.roles_.empty() )
    {
        std::vector< std::string > roles;
        for ( const FormationRoleChange & r : diff.roles_ )
        {
            std::vector< std::string > items;
            if ( r.name_before_ != r.name_after_ )
            {
                items.push_back( "name " + arrow( r.name_before_, r.name_after_ ) );
            }
            if ( r.type_before_.type() != r.type_after_.type() )
            {
                items.push_back( "type " + arrow( RoleType::to_string( r.type_before_.type() ),
                                                  RoleType::to_string( r.type_after_.type() ) ) );
            }
            if ( r.type_before_.side() != r.type_after_.side() )
            {
                items.push_back( "side " + arrow( RoleType::to_string( r.type_before_.side() ),
                                                  RoleType::to_string( r.type_after_.side() ) ) );
            }
            if ( r.pair_before_ != r.pair_after_ )
            {
                items.push_back( "pair " + arrow( std::to_string( r.pair_before_ ),
                                                  std::to_string( r.pair_after_ ) ) );
            }
            roles.push_back( "#" + std::to_string( r.number_ ) + " " + join( items, ", " ) );
        }
        parts.push_back( "Roles: " + join( roles, "; " ) );
    }

    return join( parts, ". " );
}
