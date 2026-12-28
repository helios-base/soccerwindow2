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

#include <QDir>
#include <QSettings>
#include <QStringList>

#include <algorithm>
#include <cmath>
#include <optional>

namespace {

//! the names of Options::HeatmapRange, in its order
const QStringList RANGE_NAMES = { "all", "frame", "fixed" };

//! a setting: its key, and how it is taken from the options and put in them
struct Item {
    const char * key_;
    QVariant ( *get_ )( const Options::HeatmapOptions & opt );
    void ( *set_ )( Options::HeatmapOptions & opt, const QVariant & value );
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
      []( const Options::HeatmapOptions & opt ) { return QVariant( QString::fromStdString( opt.colorsName() ) ); },
      []( Options::HeatmapOptions & opt, const QVariant & v ) { opt.setColors( v.toString().toStdString() ); } },
    { "opacity",
      []( const Options::HeatmapOptions & opt ) { return QVariant( opt.opacity_ ); },
      []( Options::HeatmapOptions & opt, const QVariant & v ) { if ( const auto n = read_number( v ) ) opt.opacity_ = std::clamp( *n, 0.0, 1.0 ); } },
    { "fade",
      []( const Options::HeatmapOptions & opt ) { return QVariant( opt.fade_ ); },
      []( Options::HeatmapOptions & opt, const QVariant & v ) { if ( const auto n = read_number( v ) ) opt.fade_ = std::clamp( *n, 0.0, 1.0 ); } },
    { "smooth",
      []( const Options::HeatmapOptions & opt ) { return QVariant( opt.is_smooth_ ); },
      []( Options::HeatmapOptions & opt, const QVariant & v ) { opt.is_smooth_ = v.toBool(); } },
    { "range",
      []( const Options::HeatmapOptions & opt ) { return QVariant( RANGE_NAMES[ opt.range_ ] ); },
      []( Options::HeatmapOptions & opt, const QVariant & v )
        {
            const int range = RANGE_NAMES.indexOf( v.toString() );
            if ( range >= 0 ) opt.range_ = static_cast< Options::HeatmapRange >( range );
        } },
    { "fixed_range",
      []( const Options::HeatmapOptions & opt )
        {
            return QVariant( QStringList{ number_text( opt.fixed_min_ ), number_text( opt.fixed_max_ ) } );
        },
      []( Options::HeatmapOptions & opt, const QVariant & v )
        {
            const QStringList texts = v.toStringList();
            if ( texts.size() != 2 ) return;
            const std::optional< double > min = read_number( texts[0] );
            const std::optional< double > max = read_number( texts[1] );
            if ( min && max && *min < *max )
            {
                opt.fixed_min_ = *min;
                opt.fixed_max_ = *max;
            }
        } },
    { "keep_last",
      []( const Options::HeatmapOptions & opt ) { return QVariant( opt.keeps_last_ ); },
      []( Options::HeatmapOptions & opt, const QVariant & v ) { opt.keeps_last_ = v.toBool(); } },
    { "legend",
      []( const Options::HeatmapOptions & opt ) { return QVariant( opt.has_legend_ ); },
      []( Options::HeatmapOptions & opt, const QVariant & v ) { opt.has_legend_ = v.toBool(); } },
    { "border",
      []( const Options::HeatmapOptions & opt ) { return QVariant( opt.has_border_ ); },
      []( Options::HeatmapOptions & opt, const QVariant & v ) { opt.has_border_ = v.toBool(); } },
    { "values",
      []( const Options::HeatmapOptions & opt ) { return QVariant( opt.has_values_ ); },
      []( Options::HeatmapOptions & opt, const QVariant & v ) { opt.has_values_ = v.toBool(); } },
    { "numbers",
      []( const Options::HeatmapOptions & opt ) { return QVariant( opt.has_numbers_ ); },
      []( Options::HeatmapOptions & opt, const QVariant & v ) { opt.has_numbers_ = v.toBool(); } },
    { "decimals",
      []( const Options::HeatmapOptions & opt ) { return QVariant( opt.decimals_ ); },
      []( Options::HeatmapOptions & opt, const QVariant & v ) { if ( const auto n = read_number( v ) ) opt.decimals_ = static_cast< int >( std::clamp( *n, 0.0, 9.0 ) ); } },
};

/*-------------------------------------------------------------------*/
//! the group of the settings of a source
QString
group_name( const Options::HeatmapSource source )
{
    switch ( source ) {
    case Options::HEATMAP_FILE:
        return QStringLiteral( "HeatmapFile" );
    case Options::HEATMAP_DEBUG_LOG:
        return QStringLiteral( "HeatmapDebugLog" );
    case Options::HEATMAP_DEBUG_CLIENT:
        break;
    }
    return QStringLiteral( "HeatmapDebugClient" );
}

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
HeatmapSettings::HeatmapSettings( const Options::HeatmapSource source )
    : M_source( source )
{
    for ( const Item & item : ITEMS )
    {
        M_known[ item.key_ ] = item.get_( Options::instance().getHeatmapOptions( M_source ) );
    }
}

/*-------------------------------------------------------------------*/
/*!

*/
void
HeatmapSettings::writeChanged()
{
    QSettings settings( settings_file(), QSettings::IniFormat );
    settings.beginGroup( group_name( M_source ) );
    for ( const Item & item : ITEMS )
    {
        const QVariant value = item.get_( Options::instance().getHeatmapOptions( M_source ) );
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
    for ( const Options::HeatmapSource source : Options::HEATMAP_SOURCES )
    {
        settings.beginGroup( group_name( source ) );
        for ( const Item & item : ITEMS )
        {
            const QVariant value = settings.value( item.key_ );
            if ( value.isValid() )
            {
                item.set_( Options::instance().getHeatmapOptions( source ), value );
            }
        }
        settings.endGroup();

        // the debug logs do not keep the last heatmap, and do not find the
        // range of all the frames (docs/plan/2026-12-25-00_heatmap.md 4.4, D12, D14)
        if ( source == Options::HEATMAP_DEBUG_LOG )
        {
            Options::HeatmapOptions & opt = Options::instance().getHeatmapOptions( source );
            opt.keeps_last_ = false;
            if ( opt.range_ == Options::HEATMAP_RANGE_ALL )
            {
                opt.range_ = Options::HEATMAP_RANGE_FRAME;
            }
        }
    }
}
