// -*-c++-*-

/*!
  \file test_agent_id.cpp
  \brief unit test of AgentID.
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

#include <QtTest>

#include "agent_id.h"

#include <compare>
#include <map>
#include <tuple>
#include <vector>

/*
  docs/plan/2026-12-18-00_cxx20-migration.md 4.2, S11: the order of AgentID
  is the same before and after the comparison operators are defaulted.
*/

namespace {

//! the agents of all the pairs of the sides and some numbers
std::vector< AgentID >
make_agents()
{
    std::vector< AgentID > agents;
    for ( const rcsc::SideID side : { rcsc::LEFT, rcsc::NEUTRAL, rcsc::RIGHT } )
    {
        for ( const int unum : { rcsc::Unum_Unknown, 1, 2, 11, 12 } )
        {
            agents.emplace_back( side, unum );
        }
    }
    return agents;
}

//! the key of the expected order: the value of the side, then the number
std::tuple< int, int >
order_key( const AgentID & id )
{
    return std::tuple< int, int >( static_cast< int >( id.side() ), id.unum() );
}

QString
name_of( const AgentID & id )
{
    return QStringLiteral( "(%1,%2)" ).arg( static_cast< int >( id.side() ) ).arg( id.unum() );
}

}

/*!
  \brief unit test of AgentID
*/
class TestAgentID
    : public QObject {
    Q_OBJECT

private slots:

    void lessThan();
    void otherOperators();
    void orderInMap();
};

/*-------------------------------------------------------------------*/
//! operator< for all the pairs: the value of the side, then the number
void
TestAgentID::lessThan()
{
    const std::vector< AgentID > agents = make_agents();
    for ( const AgentID & a : agents )
    {
        for ( const AgentID & b : agents )
        {
            QVERIFY2( ( a < b ) == ( order_key( a ) < order_key( b ) ),
                      qPrintable( name_of( a ) + " < " + name_of( b ) ) );
        }
    }
}

/*-------------------------------------------------------------------*/
//! the operators defaulted with operator<=> agree with the order of operator<
void
TestAgentID::otherOperators()
{
    const std::vector< AgentID > agents = make_agents();
    for ( const AgentID & a : agents )
    {
        for ( const AgentID & b : agents )
        {
            const QString pair = name_of( a ) + " " + name_of( b );
            const bool less = order_key( a ) < order_key( b );
            const bool equal = order_key( a ) == order_key( b );
            const std::strong_ordering order = ( a <=> b );
            QVERIFY2( ( a == b ) == equal, qPrintable( pair ) );
            QVERIFY2( ( a != b ) == ! equal, qPrintable( pair ) );
            QVERIFY2( ( a <= b ) == ( less || equal ), qPrintable( pair ) );
            QVERIFY2( ( a > b ) == ( ! less && ! equal ), qPrintable( pair ) );
            QVERIFY2( ( a >= b ) == ! less, qPrintable( pair ) );
            QVERIFY2( std::is_lt( order ) == less, qPrintable( pair ) );
            QVERIFY2( std::is_eq( order ) == equal, qPrintable( pair ) );
        }
    }
}

/*-------------------------------------------------------------------*/
//! the keys of std::map are sorted by the side (RIGHT, NEUTRAL, LEFT), then the number
void
TestAgentID::orderInMap()
{
    std::map< AgentID, int > agents;
    const std::vector< AgentID > ids = make_agents();
    for ( std::size_t i = 0; i < ids.size(); ++i )
    {
        agents[ids[i]] = static_cast< int >( i );
    }
    // the same agent again: not added
    agents[AgentID( rcsc::LEFT, 1 )] = -1;
    QCOMPARE( agents.size(), ids.size() );

    QStringList names;
    for ( const std::pair< const AgentID, int > & v : agents )
    {
        names << name_of( v.first );
    }
    QCOMPARE( names.join( QLatin1Char( ' ' ) ),
              QString( "(-1,-1) (-1,1) (-1,2) (-1,11) (-1,12)"
                       " (0,-1) (0,1) (0,2) (0,11) (0,12)"
                       " (1,-1) (1,1) (1,2) (1,11) (1,12)" ) );
}

QTEST_GUILESS_MAIN( TestAgentID )
#include "test_agent_id.moc"
