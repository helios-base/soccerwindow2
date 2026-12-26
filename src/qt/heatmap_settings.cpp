// -*-c++-*-

/*!
  \file heatmap_settings.cpp
  \brief the settings of the heatmaps in ~/.soccerwindow2 Source File.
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

#include "heatmap_settings.h"

#include "options.h"

#include <QDir>
#include <QSettings>
#include <QStringList>

#include <algorithm>
#include <cmath>
#include <optional>

namespace {

//! the names of Options::HeatmapRange, in its order
const QStringList RANGE_NAMES = { "all", "frame", "fixed" };

//! a setting: its key, and how it is taken from Options and put in it
struct Item {
    const char * key_;
    QVariant ( *get_ )( const Options & opt );
    void ( *set_ )( Options & opt, const QVariant & value );
};

/*-------------------------------------------------------------------*/
//! a finite number, or nullopt
std::optional< double >
read_number( const QVariant & value )
{
    bool ok = false;
    const double number = value.toDouble( &ok );
    return ( ok && std::isfinite( number )
             ? std::optional< double >( number )
             : std::nullopt );
}

/*-------------------------------------------------------------------*/
QString
number_text( const double value )
{
    return QString::number( value, 'g', 15 );
}

/*-------------------------------------------------------------------*/
const Item ITEMS[] = {
    { "colors",
      []( const Options & opt ) { return QVariant( QString::fromStdString( opt.heatmapColorsName() ) ); },
      []( Options & opt, const QVariant & v ) { opt.setHeatmapColors( v.toString().toStdString() ); } },
    { "opacity",
      []( const Options & opt ) { return QVariant( opt.heatmapOpacity() ); },
      []( Options & opt, const QVariant & v ) { if ( const auto n = read_number( v ) ) opt.setHeatmapOpacity( *n ); } },
    { "fade",
      []( const Options & opt ) { return QVariant( opt.heatmapFade() ); },
      []( Options & opt, const QVariant & v ) { if ( const auto n = read_number( v ) ) opt.setHeatmapFade( *n ); } },
    { "smooth",
      []( const Options & opt ) { return QVariant( opt.heatmapSmooth() ); },
      []( Options & opt, const QVariant & v ) { opt.setHeatmapSmooth( v.toBool() ); } },
    { "range",
      []( const Options & opt ) { return QVariant( RANGE_NAMES[ opt.heatmapRange() ] ); },
      []( Options & opt, const QVariant & v )
        {
            const int range = RANGE_NAMES.indexOf( v.toString() );
            if ( range >= 0 ) opt.setHeatmapRange( static_cast< Options::HeatmapRange >( range ) );
        } },
    { "fixed_range",
      []( const Options & opt )
        {
            return QVariant( QStringList{ number_text( opt.heatmapFixedMin() ), number_text( opt.heatmapFixedMax() ) } );
        },
      []( Options & opt, const QVariant & v )
        {
            const QStringList texts = v.toStringList();
            if ( texts.size() != 2 ) return;
            const std::optional< double > min = read_number( texts[0] );
            const std::optional< double > max = read_number( texts[1] );
            if ( min && max && *min < *max ) opt.setHeatmapFixedRange( *min, *max );
        } },
    { "keep_last",
      []( const Options & opt ) { return QVariant( opt.heatmapKeepLast() ); },
      []( Options & opt, const QVariant & v ) { opt.setHeatmapKeepLast( v.toBool() ); } },
    { "legend",
      []( const Options & opt ) { return QVariant( opt.showHeatmapLegend() ); },
      []( Options & opt, const QVariant & v ) { opt.setShowHeatmapLegend( v.toBool() ); } },
    { "border",
      []( const Options & opt ) { return QVariant( opt.showHeatmapBorder() ); },
      []( Options & opt, const QVariant & v ) { opt.setShowHeatmapBorder( v.toBool() ); } },
    { "values",
      []( const Options & opt ) { return QVariant( opt.showHeatmapValues() ); },
      []( Options & opt, const QVariant & v ) { opt.setShowHeatmapValues( v.toBool() ); } },
    { "numbers",
      []( const Options & opt ) { return QVariant( opt.showHeatmapNumbers() ); },
      []( Options & opt, const QVariant & v ) { opt.setShowHeatmapNumbers( v.toBool() ); } },
    { "decimals",
      []( const Options & opt ) { return QVariant( opt.heatmapDecimals() ); },
      []( Options & opt, const QVariant & v ) { if ( const auto n = read_number( v ) ) opt.setHeatmapDecimals( static_cast< int >( std::clamp( *n, 0.0, 9.0 ) ) ); } },
};

/*-------------------------------------------------------------------*/
//! the file of the settings of soccerwindow2
QString
settings_file()
{
    return QDir::homePath() + QStringLiteral( "/.soccerwindow2" );
}

}

/*-------------------------------------------------------------------*/
/*!

*/
HeatmapSettings::HeatmapSettings()
{
    for ( const Item & item : ITEMS )
    {
        M_known[ item.key_ ] = item.get_( Options::instance() );
    }
}

/*-------------------------------------------------------------------*/
/*!

*/
void
HeatmapSettings::writeChanged()
{
    QSettings settings( settings_file(), QSettings::IniFormat );
    settings.beginGroup( "Heatmap" );
    for ( const Item & item : ITEMS )
    {
        const QVariant value = item.get_( Options::instance() );
        if ( value != M_known[ item.key_ ] )
        {
            settings.setValue( item.key_, value );
            M_known[ item.key_ ] = value;
        }
    }
    settings.endGroup();
}

/*-------------------------------------------------------------------*/
/*!

*/
void
HeatmapSettings::read()
{
    QSettings settings( settings_file(), QSettings::IniFormat );
    settings.beginGroup( "Heatmap" );
    for ( const Item & item : ITEMS )
    {
        const QVariant value = settings.value( item.key_ );
        if ( value.isValid() )
        {
            item.set_( Options::instance(), value );
        }
    }
    settings.endGroup();
}
