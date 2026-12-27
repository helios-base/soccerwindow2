// -*-c++-*-

/*!
  \file heatmap_window.cpp
  \brief the window to choose the heatmaps and how they are drawn Source File.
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

#include <QtWidgets>

#include "heatmap_window.h"

#include "heatmap_panel.h"
#include "main_data.h"
#include "options.h"

#include <algorithm>
#include <iterator>

/*-------------------------------------------------------------------*/
/*!

*/
HeatmapWindow::HeatmapWindow( const MainData & main_data,
                              QWidget * parent )
    : QDialog( parent )
{
    this->setWindowTitle( tr( "Heatmap" ) );

    QTabWidget * tabs = new QTabWidget();
    tabs->setObjectName( "sources" );
    for ( const Options::HeatmapSource source : Options::HEATMAP_SOURCES )
    {
        HeatmapPanel * panel = new HeatmapPanel( main_data, source );
        connect( panel, &HeatmapPanel::openRequested,
                 this, &HeatmapWindow::openRequested );
        connect( panel, &HeatmapPanel::configured,
                 this, &HeatmapWindow::configured );
        switch ( source ) {
        case Options::HEATMAP_FILE:
            panel->setObjectName( "file" );
            tabs->addTab( panel, tr( "File" ) );
            break;
        case Options::HEATMAP_DEBUG_LOG:
            panel->setObjectName( "debug_log" );
            tabs->addTab( panel, tr( "Debug Log" ) );
            break;
        case Options::HEATMAP_DEBUG_CLIENT:
            panel->setObjectName( "debug_client" );
            tabs->addTab( panel, tr( "Debug Client" ) );
            break;
        }
        M_panels.push_back( panel );
    }
    // the first tab that has a heatmap
    const auto it = std::find_if( std::begin( Options::HEATMAP_SOURCES ), std::end( Options::HEATMAP_SOURCES ),
                                  [&]( const Options::HeatmapSource source )
                                    {
                                        return ! main_data.getHeatmapNames( source ).empty();
                                    } );
    if ( it != std::end( Options::HEATMAP_SOURCES ) )
    {
        tabs->setCurrentIndex( static_cast< int >( std::distance( std::begin( Options::HEATMAP_SOURCES ), it ) ) );
    }

    QVBoxLayout * layout = new QVBoxLayout( this );
    layout->addWidget( tabs );

    QDialogButtonBox * buttons = new QDialogButtonBox( QDialogButtonBox::Close );
    connect( buttons, &QDialogButtonBox::rejected,
             this, &QDialog::close );
    layout->addWidget( buttons );

    // the Enter key in a field does not push a button
    for ( QPushButton * button : this->findChildren< QPushButton * >() )
    {
        button->setAutoDefault( false );
    }
}

/*-------------------------------------------------------------------*/
/*!

*/
void
HeatmapWindow::updateState()
{
    for ( HeatmapPanel * panel : M_panels )
    {
        panel->updateState();
    }
}
