// -*-c++-*-

/*!
  \file heatmap_panel.h
  \brief the widgets to choose the heatmap of a source and how it is drawn Header File.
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

#ifndef SOCCERWINDOW2_QT_HEATMAP_PANEL_H
#define SOCCERWINDOW2_QT_HEATMAP_PANEL_H

// first: moc of Qt 6 fails to parse <concepts> of libstdc++ 13 if options.h is
// read before the headers of Qt
#include <QWidget>

#include "heatmap_settings.h"
#include "main_data.h"
#include "options.h"

#include <optional>
#include <vector>

class QButtonGroup;
class QCheckBox;
class QComboBox;
class QEvent;
class QHideEvent;
class QLabel;
class QLineEdit;
class QPushButton;
class QSlider;
class QSpinBox;

/*!
  \class HeatmapPanel
  \brief a tab of HeatmapWindow: choose the heatmap of a source to be drawn
  and how it is drawn (docs/plan/2026-12-25-00_heatmap.md 4.3, 4.4, 4.5, D11).
  That of Options::HEATMAP_DEBUG_LOG does not have the options that the
  debug logs do not use: keeping the last heatmap, and the range of all the
  frames (D12, D14). That of Options::HEATMAP_DEBUG_CLIENT has the options
  of the file (S45).

  The options of the source (Options::HeatmapOptions) are changed at once,
  and the field is drawn again (configured()). Those changed are written in
  ~/.soccerwindow2 when the panel is hidden: the window is closed, or another
  tab is shown (HeatmapSettings).
*/
class HeatmapPanel
    : public QWidget {

    Q_OBJECT

private:

    //! a check box of an option
    struct Check {
        QCheckBox * box_;
        bool Options::HeatmapOptions::* option_;
    };

    //! a slider and a spin box of the same percentage
    struct Percentage {
        QSlider * slider_;
        QSpinBox * spin_;
    };

    const MainData & M_main_data;
    const Options::HeatmapSource M_source;
    Options::HeatmapOptions & M_options; //!< those of the source
    HeatmapSettings M_settings;

    std::vector< Check > M_checks;

    QComboBox * M_name_combo;
    QLabel * M_state_label; //!< which heatmap is drawn in the frame shown

    QComboBox * M_colors_combo;
    Percentage M_opacity;
    Percentage M_fade;

    QButtonGroup * M_range_buttons; //!< the IDs are Options::HeatmapRange
    QLineEdit * M_min_edit;
    QLineEdit * M_max_edit;
    QPushButton * M_now_button;
    QLabel * M_range_label; //!< the range used now, or why the fixed one is wrong

    QSpinBox * M_decimals_spin;

public:

    HeatmapPanel( const MainData & main_data,
                  const Options::HeatmapSource source,
                  QWidget * parent = nullptr );
    ~HeatmapPanel() override;

    //! show the heatmaps that can be chosen and which of them is drawn: a file or
    //! a debug log is opened, or the frame or the agent selected is changed
    void updateState();

signals:

    //! the button to open another file is pushed. Only that of Options::HEATMAP_FILE has it.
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
    QCheckBox * createCheck( const QString & text,
                             const QString & name,
                             bool Options::HeatmapOptions::* option );
    Percentage createPercentage( const QString & name );

    //! show the values of the options, except for those of updateState()
    void readOptions();

    //! show the names of the heatmaps, if they are changed, and the one chosen
    void updateNames();

    //! which heatmap is drawn, or why no heatmap is drawn
    QString stateText( const std::optional< MainData::CurrentHeatmap > & current ) const;
    //! stateText() of Options::HEATMAP_FILE
    QString fileStateText( const std::optional< MainData::CurrentHeatmap > & current ) const;
    //! stateText() of Options::HEATMAP_DEBUG_LOG: the reasons are checked as
    //! MainData::getCurrentHeatmap() does
    QString debugLogStateText( const std::optional< MainData::CurrentHeatmap > & current ) const;
    //! stateText() of Options::HEATMAP_DEBUG_CLIENT: the reasons are checked
    //! as MainData::getCurrentHeatmap() does, and the discarded heatmaps (S43)
    QString debugClientStateText( const std::optional< MainData::CurrentHeatmap > & current ) const;

    //! the fields that are not used with the other options are disabled
    void updateEnabled( const bool is_drawn );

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
