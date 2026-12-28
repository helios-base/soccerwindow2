// -*-c++-*-

/*!
  \file heatmap_settings.h
  \brief the settings of the heatmaps in ~/.soccerwindow2 Header File.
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

#ifndef SOCCERWINDOW2_QT_HEATMAP_SETTINGS_H
#define SOCCERWINDOW2_QT_HEATMAP_SETTINGS_H

#include "options.h"

#include <QVariantMap>

/*!
  \class HeatmapSettings
  \brief the options of the heatmaps of a source (Options::HeatmapOptions),
  kept in its group of ~/.soccerwindow2, HeatmapFile, HeatmapDebugLog or
  HeatmapDebugClient (docs/plan/2026-12-25-00_heatmap.md S25)

  They are read at startup, before the command line is parsed, with and
  without a window. Only those changed after an object of this class is made
  are written, so that the values given on the command line are not.

  The file, the name of the heatmap and whether it is shown are not kept.
*/
class HeatmapSettings {
private:

    const Options::HeatmapSource M_source;
    QVariantMap M_known; //!< the values that are not written: those when the object was made, and those written

public:

    explicit
    HeatmapSettings( const Options::HeatmapSource source );

    //! write the options of the source that have been changed
    void writeChanged();

    //! read the options of all the sources. The wrong ones are ignored.
    static
    void read();
};

#endif
