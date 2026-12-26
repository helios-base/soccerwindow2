// -*-c++-*-

/*!
  \file heatmap_window.h
  \brief the window to choose the heatmap and how it is drawn Header File.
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

#include "heatmap_settings.h"

#include <QDialog>

class QButtonGroup;
class QCheckBox;
class QComboBox;
class QEvent;
class QGroupBox;
class QHideEvent;
class QLabel;
class QLineEdit;
class QPushButton;
class QSlider;
class QSpinBox;

class MainData;

/*!
  \class HeatmapWindow
  \brief View > Heatmap: choose the heatmap to be drawn and how it is drawn
  (docs/plan/2026-12-25-00_heatmap.md 4.3). Modeless: the game log can be
  replayed while it is open.

  The options (Options) are changed at once, and the field is drawn again
  (configured()). Those changed are written in ~/.soccerwindow2 when the
  window is closed (HeatmapSettings).
*/
class HeatmapWindow
    : public QDialog {

    Q_OBJECT

private:

    //! a slider and a spin box of the same percentage
    struct Percentage {
        QSlider * slider_;
        QSpinBox * spin_;
    };

    const MainData & M_main_data;
    HeatmapSettings M_settings;

    QCheckBox * M_show_check;
    QComboBox * M_name_combo;
    QLabel * M_state_label; //!< which heatmap is drawn in the frame shown

    QComboBox * M_colors_combo;
    Percentage M_opacity;
    Percentage M_fade;
    QCheckBox * M_smooth_check;

    QButtonGroup * M_range_buttons; //!< the IDs are Options::HeatmapRange
    QLineEdit * M_min_edit;
    QLineEdit * M_max_edit;
    QPushButton * M_now_button;
    QLabel * M_range_label; //!< the range used now, or why the fixed one is wrong

    QCheckBox * M_legend_check;
    QCheckBox * M_border_check;
    QCheckBox * M_keep_last_check;
    QCheckBox * M_values_check;
    QCheckBox * M_numbers_check;
    QSpinBox * M_decimals_spin;

public:

    explicit
    HeatmapWindow( const MainData & main_data,
                   QWidget * parent = nullptr );
    ~HeatmapWindow() override;

public slots:

    //! show the heatmaps that can be chosen: another file is opened
    void updateNames();

    //! show which heatmap is drawn: the frame is changed
    void updateState();

signals:

    //! the button to open another file is pushed
    void openRequested();

    //! the options are changed: the field should be drawn again
    void configured();

protected:

    //! the color of the wrong range again when the palette (the color scheme) changes
    void changeEvent( QEvent * event ) override;

    //! write the settings
    void hideEvent( QHideEvent * event ) override;

private:

    QWidget * createHeatmapBox();
    QWidget * createColorsBox();
    QWidget * createRangeBox();
    QWidget * createFieldBox();
    Percentage createPercentage( const QString & name );

    //! show the values of the options
    void readOptions();

    //! the fields that are not used with the other options are disabled
    void updateEnabled();

    //! show the state and draw the field again after an option is changed
    void handleChange();

    //! set the option of the fixed range if the fields are right
    void readFixedRange();
    //! take the range used now as the fixed one
    void fixCurrentRange();
    //! why the fields of the fixed range are wrong, or an empty text
    QString fixedRangeError() const;
};

#endif
