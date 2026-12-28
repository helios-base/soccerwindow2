// -*-c++-*-

/*!
  \file heatmap_window.h
  \brief the window to choose the heatmaps and how they are drawn Header File.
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

#ifndef SOCCERWINDOW2_QT_HEATMAP_WINDOW_H
#define SOCCERWINDOW2_QT_HEATMAP_WINDOW_H

#include <QDialog>

#include <vector>

class HeatmapPanel;
class MainData;

/*!
  \class HeatmapWindow
  \brief View > Heatmap: a tab for each source of the heatmaps
  (Options::HeatmapSource), to choose the one to be drawn and how it is drawn
  (docs/plan/2026-12-25-00_heatmap.md 4.3, D11). Modeless: the game log can be
  replayed while it is open.
*/
class HeatmapWindow
    : public QDialog {

    Q_OBJECT

private:

    std::vector< HeatmapPanel * > M_panels; //!< the tabs

public:

    explicit
    HeatmapWindow( const MainData & main_data,
                   QWidget * parent = nullptr );

public slots:

    //! show the state of the heatmaps (HeatmapPanel::updateState())
    void updateState();

signals:

    //! the button to open another file is pushed
    void openRequested();

    //! the options are changed: the field should be drawn again
    void configured();
};

#endif
