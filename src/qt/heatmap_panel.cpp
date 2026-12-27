// -*-c++-*-

/*!
  \file heatmap_panel.cpp
  \brief the widgets to choose the heatmap of a source and how it is drawn Source File.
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

#include "heatmap_panel.h"

#include "debug_log_data.h"
#include "heatmap_painter.h"
#include "ui_palette.h"

#include <cmath>
#include <string>

namespace {

/*-------------------------------------------------------------------*/
//! the colors from the minimum to the maximum, for the list of the colors
QPixmap
make_color_pixmap( const Options::HeatmapColors colors,
                   const QSize & size )
{
    const HeatmapPainter::Style style{ { 0.0, 1.0 }, colors, 0.0, false };
    QPixmap pixmap( size );
    pixmap.fill( HeatmapPainter::make_color_bar( style, size.width() ).pixelColor( 1, 0 ) );
    QPainter painter( &pixmap );
    painter.drawImage( pixmap.rect(), HeatmapPainter::make_color_bar( style, size.width() ) );
    return pixmap;
}

/*-------------------------------------------------------------------*/
QString
range_text( const rcsc::Heatmap::Range & range )
{
    return QObject::tr( "%1 to %2" ).arg( range.min_, 0, 'g', 6 ).arg( range.max_, 0, 'g', 6 );
}

/*-------------------------------------------------------------------*/
int
percent( const double rate )
{
    return static_cast< int >( std::lround( rate * 100.0 ) );
}

}

/*-------------------------------------------------------------------*/
/*!

*/
HeatmapPanel::HeatmapPanel( const MainData & main_data,
                            const Options::HeatmapSource source,
                            QWidget * parent )
    : QWidget( parent ),
      M_main_data( main_data ),
      M_source( source ),
      M_options( Options::instance().getHeatmapOptions( source ) ),
      M_settings( source )
{
    QVBoxLayout * layout = new QVBoxLayout( this );
    layout->addWidget( createHeatmapBox() );
    layout->addWidget( createColorsBox() );
    layout->addWidget( createRangeBox() );
    layout->addWidget( createFieldBox() );
    layout->addStretch( 1 );

    readOptions();
    updateState();
}

/*-------------------------------------------------------------------*/
/*!

*/
HeatmapPanel::~HeatmapPanel()
{
    M_settings.writeChanged();
}

/*-------------------------------------------------------------------*/
/*!

*/
QWidget *
HeatmapPanel::createHeatmapBox()
{
    QGroupBox * box = new QGroupBox( tr( "Heatmap" ) );
    QVBoxLayout * layout = new QVBoxLayout( box );
    layout->addWidget( createCheck( tr( "Show the heatmap" ), QStringLiteral( "show" ), &Options::HeatmapOptions::is_shown_ ) );

    QHBoxLayout * row = new QHBoxLayout();
    M_name_combo = new QComboBox();
    M_name_combo->setObjectName( "name" );
    switch ( M_source ) {
    case Options::HEATMAP_FILE:
        M_name_combo->setToolTip( tr( "The heatmaps in the file, by their names" ) );
        break;
    case Options::HEATMAP_DEBUG_LOG:
        M_name_combo->setToolTip( tr( "The heatmaps of the player or the coach selected, by their names,\n"
                                      "in the cycle that the window of the debug messages has read" ) );
        break;
    case Options::HEATMAP_DEBUG_CLIENT:
        M_name_combo->setToolTip( tr( "The heatmaps received from the debug client\n"
                                      "of the player or the coach selected, by their names" ) );
        break;
    }
    M_name_combo->setSizeAdjustPolicy( QComboBox::AdjustToMinimumContentsLengthWithIcon );
    M_name_combo->setMinimumContentsLength( 16 );
    connect( M_name_combo, QOverload< int >::of( &QComboBox::activated ),
             this, [this]()
               {
                   M_options.name_ = M_name_combo->currentText().toStdString();
                   handleChange();
               } );
    row->addWidget( M_name_combo, 1 );
    if ( M_source == Options::HEATMAP_FILE )
    {
        QPushButton * open_button = new QPushButton( tr( "Open..." ) );
        open_button->setObjectName( "open" );
        open_button->setToolTip( tr( "Open a file of heatmaps (File > Open Heatmap...)" ) );
        connect( open_button, &QPushButton::clicked,
                 this, &HeatmapPanel::openRequested );
        row->addWidget( open_button );
    }
    layout->addLayout( row );

    M_state_label = new QLabel();
    M_state_label->setObjectName( "state" );
    layout->addWidget( M_state_label );

    // a heatmap of a debug log is drawn only in the frame of its time (D12).
    // the debug clients keep those of all the frames, as the file (S45).
    if ( M_source != Options::HEATMAP_DEBUG_LOG )
    {
        QCheckBox * keep_last = createCheck( tr( "Keep the last one in the frames without a heatmap" ), QStringLiteral( "keep_last" ),
                                             &Options::HeatmapOptions::keeps_last_ );
        keep_last->setToolTip( tr( "Off: nothing is drawn in those frames.\n"
                                   "On: the time of the one kept is shown in the legend." ) );
        layout->addWidget( keep_last );
    }
    return box;
}

/*-------------------------------------------------------------------*/
/*!

*/
QCheckBox *
HeatmapPanel::createCheck( const QString & text,
                           const QString & name,
                           bool Options::HeatmapOptions::* option )
{
    QCheckBox * box = new QCheckBox( text );
    box->setObjectName( name );
    connect( box, &QCheckBox::clicked,
             this, [this, option]( const bool on )
               {
                   M_options.*option = on;
                   handleChange();
               } );
    M_checks.push_back( Check{ box, option } );
    return box;
}

/*-------------------------------------------------------------------*/
/*!

*/
HeatmapPanel::Percentage
HeatmapPanel::createPercentage( const QString & name )
{
    const Percentage result{ new QSlider( Qt::Horizontal ), new QSpinBox() };
    result.slider_->setObjectName( name + QStringLiteral( "_slider" ) );
    result.slider_->setRange( 0, 100 );
    result.slider_->setPageStep( 10 );
    result.spin_->setObjectName( name );
    result.spin_->setRange( 0, 100 );
    result.spin_->setSuffix( QStringLiteral( " %" ) );
    connect( result.slider_, &QSlider::valueChanged,
             result.spin_, &QSpinBox::setValue );
    connect( result.spin_, QOverload< int >::of( &QSpinBox::valueChanged ),
             result.slider_, &QSlider::setValue );
    return result;
}

/*-------------------------------------------------------------------*/
/*!

*/
QWidget *
HeatmapPanel::createColorsBox()
{
    QGroupBox * box = new QGroupBox( tr( "Colors" ) );
    QFormLayout * form = new QFormLayout( box );

    M_colors_combo = new QComboBox();
    M_colors_combo->setObjectName( "colors" );
    const QSize icon_size( 96, 12 );
    M_colors_combo->setIconSize( icon_size );
    const auto add_colors = [&]( const QString & text, const Options::HeatmapColors colors ) {
        M_colors_combo->addItem( QIcon( make_color_pixmap( colors, icon_size ) ), text, static_cast< int >( colors ) );
    };
    add_colors( tr( "Inferno" ), Options::HEATMAP_INFERNO );
    add_colors( tr( "Thermo" ), Options::HEATMAP_THERMO );
    add_colors( tr( "Red" ), Options::HEATMAP_RED );
    add_colors( tr( "Blue and red (0 is white)" ), Options::HEATMAP_BLUE_RED );
    connect( M_colors_combo, QOverload< int >::of( &QComboBox::activated ),
             this, [this]()
               {
                   M_options.colors_ = static_cast< Options::HeatmapColors >( M_colors_combo->currentData().toInt() );
                   handleChange();
               } );
    form->addRow( tr( "Colors:" ), M_colors_combo );

    const auto add_percentage = [&]( const QString & label, const Percentage & p ) {
        QHBoxLayout * row = new QHBoxLayout();
        row->addWidget( p.slider_, 1 );
        row->addWidget( p.spin_ );
        form->addRow( label, row );
    };

    M_opacity = createPercentage( QStringLiteral( "opacity" ) );
    connect( M_opacity.spin_, QOverload< int >::of( &QSpinBox::valueChanged ),
             this, [this]( const int value )
               {
                   M_options.opacity_ = value / 100.0;
                   handleChange();
               } );
    add_percentage( tr( "Opacity:" ), M_opacity );

    M_fade = createPercentage( QStringLiteral( "fade" ) );
    M_fade.spin_->setToolTip( tr( "The low values are blended with the ground:\n"
                                  "the opacity grows from the minimum over this part of the range." ) );
    M_fade.slider_->setToolTip( M_fade.spin_->toolTip() );
    connect( M_fade.spin_, QOverload< int >::of( &QSpinBox::valueChanged ),
             this, [this]( const int value )
               {
                   M_options.fade_ = value / 100.0;
                   handleChange();
               } );
    add_percentage( tr( "Fade the low values:" ), M_fade );

    form->addRow( QString(), createCheck( tr( "Smooth the colors between the cells" ), QStringLiteral( "smooth" ),
                                          &Options::HeatmapOptions::is_smooth_ ) );
    return box;
}

/*-------------------------------------------------------------------*/
/*!

*/
QWidget *
HeatmapPanel::createRangeBox()
{
    QGroupBox * box = new QGroupBox( tr( "Range of the colors" ) );
    QVBoxLayout * layout = new QVBoxLayout( box );

    M_range_buttons = new QButtonGroup( this );
    const auto create_radio = [&]( const QString & text, const char * name, const Options::HeatmapRange range, const QString & tip ) {
        QRadioButton * radio = new QRadioButton( text );
        radio->setObjectName( name );
        radio->setToolTip( tip );
        M_range_buttons->addButton( radio, range );
        return radio;
    };
    // the range of all the frames of a debug log is not found (D14).
    // the debug clients keep those of all the frames, as the file (S45).
    if ( M_source != Options::HEATMAP_DEBUG_LOG )
    {
        layout->addWidget( create_radio( tr( "All the frames" ), "range_all", Options::HEATMAP_RANGE_ALL,
                                         tr( "From the minimum to the maximum of all the frames:\n"
                                             "a color means the same value in any frame" ) ) );
    }
    layout->addWidget( create_radio( tr( "The frame shown" ), "range_frame", Options::HEATMAP_RANGE_FRAME,
                                     tr( "From the minimum to the maximum written with the heatmap of the frame shown.\n"
                                         "The writer may have given a wider range than that of the values." ) ) );

    M_min_edit = new QLineEdit();
    M_min_edit->setObjectName( "min" );
    M_max_edit = new QLineEdit();
    M_max_edit->setObjectName( "max" );
    for ( QLineEdit * edit : { M_min_edit, M_max_edit } )
    {
        connect( edit, &QLineEdit::textEdited,
                 this, &HeatmapPanel::readFixedRange );
    }
    M_now_button = new QPushButton( tr( "Now" ) );
    M_now_button->setObjectName( "now" );
    M_now_button->setToolTip( tr( "Take the range used now as the fixed one" ) );
    connect( M_now_button, &QPushButton::clicked,
             this, &HeatmapPanel::fixCurrentRange );

    QHBoxLayout * row = new QHBoxLayout();
    row->addWidget( create_radio( tr( "Fixed:" ), "range_fixed", Options::HEATMAP_RANGE_FIXED,
                                  tr( "From and to the values given" ) ) );
    row->addWidget( M_min_edit, 1 );
    row->addWidget( new QLabel( tr( "to" ) ) );
    row->addWidget( M_max_edit, 1 );
    row->addWidget( M_now_button );
    layout->addLayout( row );

    connect( M_range_buttons, QOverload< QAbstractButton * >::of( &QButtonGroup::buttonClicked ),
             this, [this]()
               {
                   M_options.range_ = static_cast< Options::HeatmapRange >( M_range_buttons->checkedId() );
                   handleChange();
               } );

    M_range_label = new QLabel();
    M_range_label->setObjectName( "range_state" );
    layout->addWidget( M_range_label );
    return box;
}

/*-------------------------------------------------------------------*/
/*!

*/
QWidget *
HeatmapPanel::createFieldBox()
{
    QGroupBox * box = new QGroupBox( tr( "On the field" ) );
    QVBoxLayout * layout = new QVBoxLayout( box );

    layout->addWidget( createCheck( tr( "Legend" ), QStringLiteral( "legend" ), &Options::HeatmapOptions::has_legend_ ) );
    QCheckBox * border = createCheck( tr( "Border of the grid" ), QStringLiteral( "border" ), &Options::HeatmapOptions::has_border_ );
    border->setToolTip( tr( "Drawn if the grid covers only a part of the pitch" ) );
    layout->addWidget( border );

    QCheckBox * numbers = createCheck( tr( "Numbers in the cells, when zoomed in" ), QStringLiteral( "numbers" ),
                                       &Options::HeatmapOptions::has_numbers_ );
    QCheckBox * values = createCheck( tr( "Values in the cells, when zoomed in" ), QStringLiteral( "values" ),
                                      &Options::HeatmapOptions::has_values_ );
    const QString tip = tr( "Written when the cells are larger than the texts on the screen." );
    values->setToolTip( tip );
    numbers->setToolTip( tip + QLatin1Char( '\n' )
                         + tr( "The numbers written by the agent (NAME#index),"
                               " or those counted from 0 at the left top of the grid" ) );
    M_decimals_spin = new QSpinBox();
    M_decimals_spin->setObjectName( "decimals" );
    M_decimals_spin->setRange( 0, 9 );
    M_decimals_spin->setToolTip( tr( "Of the values in the cells and in the status bar" ) );
    connect( M_decimals_spin, QOverload< int >::of( &QSpinBox::valueChanged ),
             this, [this]( const int value )
               {
                   M_options.decimals_ = value;
                   handleChange();
               } );
    QHBoxLayout * row = new QHBoxLayout();
    row->addWidget( values );
    row->addStretch( 1 );
    row->addWidget( new QLabel( tr( "Decimal places:" ) ) );
    row->addWidget( M_decimals_spin );
    layout->addWidget( numbers );
    layout->addLayout( row );
    return box;
}

/*-------------------------------------------------------------------*/
/*!

*/
void
HeatmapPanel::readOptions()
{
    M_colors_combo->setCurrentIndex( M_colors_combo->findData( static_cast< int >( M_options.colors_ ) ) );
    for ( const auto & [ widgets, rate ] : { std::make_pair( M_opacity, M_options.opacity_ ),
                                             std::make_pair( M_fade, M_options.fade_ ) } )
    {
        // the option is not rounded to 1 % until it is changed here
        const QSignalBlocker slider_blocker( widgets.slider_ );
        const QSignalBlocker spin_blocker( widgets.spin_ );
        widgets.slider_->setValue( percent( rate ) );
        widgets.spin_->setValue( percent( rate ) );
    }
    // HeatmapSettings does not let the debug logs have HEATMAP_RANGE_ALL, which has no button
    if ( QAbstractButton * const button = M_range_buttons->button( M_options.range_ ) )
    {
        button->setChecked( true );
    }
    M_min_edit->setText( QString::number( M_options.fixed_min_, 'g', 15 ) );
    M_max_edit->setText( QString::number( M_options.fixed_max_, 'g', 15 ) );
    {
        const QSignalBlocker blocker( M_decimals_spin );
        M_decimals_spin->setValue( M_options.decimals_ );
    }
}

/*-------------------------------------------------------------------*/
/*!

*/
void
HeatmapPanel::updateNames()
{
    QStringList names;
    for ( const std::string & name : M_main_data.getHeatmapNames( M_source ) )
    {
        names << QString::fromStdString( name );
    }

    // the list may be open: it is changed only if the heatmaps are
    QStringList items;
    for ( int i = 0; i < M_name_combo->count(); ++i )
    {
        items << M_name_combo->itemText( i );
    }
    if ( items != names )
    {
        M_name_combo->clear();
        M_name_combo->addItems( names );
    }
    M_name_combo->setCurrentIndex( names.indexOf( QString::fromStdString( M_options.name_ ) ) );
}

/*-------------------------------------------------------------------*/
/*!

*/
QString
HeatmapPanel::stateText( const std::optional< MainData::CurrentHeatmap > & current ) const
{
    switch ( M_source ) {
    case Options::HEATMAP_FILE:
        return fileStateText( current );
    case Options::HEATMAP_DEBUG_LOG:
        return debugLogStateText( current );
    case Options::HEATMAP_DEBUG_CLIENT:
        break;
    }
    return debugClientStateText( current );
}

/*-------------------------------------------------------------------*/
/*!

*/
QString
HeatmapPanel::fileStateText( const std::optional< MainData::CurrentHeatmap > & current ) const
{
    if ( M_name_combo->count() == 0 )
    {
        return tr( "No file is open." );
    }
    if ( ! M_options.is_shown_ )
    {
        return tr( "Not shown." );
    }
    if ( ! current )
    {
        return tr( "No heatmap in this frame." );
    }
    if ( ! current->heatmap_ )
    {
        return tr( "The data of this frame are broken." );
    }
    if ( ! current->time_ )
    {
        return tr( "The heatmap of the whole game." );
    }

    const QString time = HeatmapPainter::get_time_text( *current->time_ );
    const MonitorViewData::ConstPtr view = M_main_data.getCurrentViewData();
    return ( view && view->time() == *current->time_
             ? tr( "The heatmap of %1." ).arg( time )
             : tr( "The last one is kept: the heatmap of %1." ).arg( time ) );
}

/*-------------------------------------------------------------------*/
/*!

*/
QString
HeatmapPanel::debugLogStateText( const std::optional< MainData::CurrentHeatmap > & current ) const
{
    const AgentID agent = Options::instance().selectedAgent();
    if ( agent.isNull() )
    {
        return tr( "Select the player or the coach whose debug log has the heatmaps." );
    }

    const QString agent_text = HeatmapPainter::get_agent_text( agent );
    const std::shared_ptr< const DebugLogData > data = M_main_data.debugLogHolder().getData( agent.unum() );
    if ( ! data )
    {
        return tr( "The window of the debug messages has not read the debug log of %1." ).arg( agent_text );
    }

    const QString data_time = HeatmapPainter::get_time_text( data->time() );
    if ( data->heatmapCont().empty() )
    {
        return tr( "No heatmap of %1 in %2, which the window of the debug messages has read." ).arg( agent_text, data_time );
    }
    if ( ! M_options.is_shown_ )
    {
        return tr( "Not shown." );
    }
    if ( M_options.name_.empty() )
    {
        return tr( "Choose a heatmap." );
    }

    const DebugLogData::HeatmapT * const heatmap = data->findHeatmap( M_options.name_ );
    if ( ! heatmap )
    {
        // kept: it is drawn again in a cycle that has it
        return tr( "No heatmap \"%1\" of %2 in %3." ).arg( QString::fromStdString( M_options.name_ ), agent_text, data_time );
    }

    const MonitorViewData::ConstPtr view = M_main_data.getCurrentViewData();
    if ( ! view
         || view->time() != data->time() )
    {
        return tr( "The window of the debug messages has read %1, not this frame.\n"
                   "Synchronize it with the field." ).arg( data_time );
    }
    if ( ( heatmap->level_ & M_main_data.debugLogHolder().level() ) == 0 )
    {
        return tr( "Its level is off in the window of the debug messages." );
    }
    if ( ! heatmap->range_ )
    {
        return tr( "No cell of it has a value." );
    }
    if ( ! current
         || ! current->heatmap_ )
    {
        return tr( "The data of this heatmap are broken." );
    }

    return tr( "The heatmap of %1, by %2." ).arg( data_time, HeatmapPainter::get_agent_text( current->agent_ ) );
}

/*-------------------------------------------------------------------*/
/*!

*/
QString
HeatmapPanel::debugClientStateText( const std::optional< MainData::CurrentHeatmap > & current ) const
{
    const AgentID agent = Options::instance().selectedAgent();
    if ( agent.isNull() )
    {
        return tr( "Select the player or the coach whose debug client sends the heatmaps." );
    }

    const QString agent_text = HeatmapPainter::get_agent_text( agent );
    const DebugClientHeatmapHolder & heatmaps = M_main_data.viewHolder().debugClientHeatmapHolder();
    const MonitorViewData::ConstPtr view = M_main_data.getCurrentViewData();
    const std::optional< rcsc::GameTime > frame_time = ( view
                                                         ? std::optional< rcsc::GameTime >( MainData::get_debug_client_time( *view ) )
                                                         : std::nullopt );
    // the limit of the memory (S43)
    const bool is_discarded = ( frame_time
                                && heatmaps.discardedTime()
                                && *frame_time < *heatmaps.discardedTime() );
    const QString discarded_text
        = ( is_discarded
            ? tr( "The heatmaps before %1 were discarded,\n"
                  "because they were more than %2 MB." )
            .arg( HeatmapPainter::get_time_text( *heatmaps.discardedTime() ) )
            .arg( heatmaps.maxSize() / ( 1024 * 1024 ) )
            : QString() );

    const HeatmapHolder * const holder = heatmaps.find( agent );
    if ( ! holder )
    {
        return ( is_discarded
                 ? discarded_text
                 : tr( "No heatmap has been received from %1." ).arg( agent_text ) );
    }
    if ( ! M_options.is_shown_ )
    {
        return tr( "Not shown." );
    }
    if ( M_options.name_.empty() )
    {
        return tr( "Choose a heatmap." );
    }

    if ( ! current )
    {
        const QString name = QString::fromStdString( M_options.name_ );
        if ( is_discarded )
        {
            return discarded_text;
        }
        if ( ! holder->range( M_options.name_ ) )
        {
            const std::vector< std::string > names = holder->names();
            return ( std::find( names.begin(), names.end(), M_options.name_ ) == names.end()
                     // kept: it is drawn for another agent that has it
                     ? tr( "No heatmap \"%1\" has been received from %2." ).arg( name, agent_text )
                     : tr( "No cell of \"%1\" of %2 has a value." ).arg( name, agent_text ) );
        }
        return ( frame_time
                 ? tr( "No heatmap \"%1\" of %2 in %3." ).arg( name, agent_text, HeatmapPainter::get_time_text( *frame_time ) )
                 : tr( "No game log is open." ) );
    }
    if ( ! current->heatmap_ )
    {
        return tr( "The data of this heatmap are broken." );
    }

    const QString time = HeatmapPainter::get_time_text( *current->time_ );
    return ( frame_time && *frame_time == *current->time_
             ? tr( "The heatmap of %1, by %2." ).arg( time, agent_text )
             : tr( "The last one is kept: the heatmap of %1, by %2." ).arg( time, agent_text ) );
}

/*-------------------------------------------------------------------*/
/*!

*/
void
HeatmapPanel::updateState()
{
    updateNames();
    // opening a file shows its heatmap
    for ( const Check & check : M_checks )
    {
        check.box_->setChecked( M_options.*check.option_ );
    }

    const std::optional< MainData::CurrentHeatmap > current = M_main_data.getCurrentHeatmap( M_source );
    M_state_label->setText( stateText( current ) );

    const QString error = fixedRangeError();
    M_range_label->setText( ! error.isEmpty() ? error
                            : current ? tr( "Now: %1" ).arg( range_text( HeatmapPainter::get_style( *current ).range_ ) )
                            : tr( "Now: -" ) );
    UIPalette::markWrongText( M_range_label, ! error.isEmpty() );
    updateEnabled( current.has_value() );
}

/*-------------------------------------------------------------------*/
/*!

*/
void
HeatmapPanel::updateEnabled( const bool is_drawn )
{
    M_name_combo->setEnabled( M_name_combo->count() > 0 );

    const bool is_fade_used = ( M_options.colors_ != Options::HEATMAP_BLUE_RED );
    M_fade.slider_->setEnabled( is_fade_used );
    M_fade.spin_->setEnabled( is_fade_used );

    const bool is_fixed = ( M_options.range_ == Options::HEATMAP_RANGE_FIXED );
    M_min_edit->setEnabled( is_fixed );
    M_max_edit->setEnabled( is_fixed );
    M_now_button->setEnabled( ! is_fixed && is_drawn );
}

/*-------------------------------------------------------------------*/
/*!

*/
void
HeatmapPanel::handleChange()
{
    updateState();
    emit configured();
}

/*-------------------------------------------------------------------*/
/*!

*/
QString
HeatmapPanel::fixedRangeError() const
{
    if ( M_options.range_ != Options::HEATMAP_RANGE_FIXED )
    {
        return QString();
    }

    bool is_min_ok = false;
    bool is_max_ok = false;
    const double min = M_min_edit->text().toDouble( &is_min_ok );
    const double max = M_max_edit->text().toDouble( &is_max_ok );
    if ( ! is_min_ok || ! is_max_ok
         || ! std::isfinite( min ) || ! std::isfinite( max ) )
    {
        return tr( "The fixed range is two numbers." );
    }
    if ( min >= max )
    {
        return tr( "The first number must be less than the second one." );
    }
    return QString();
}

/*-------------------------------------------------------------------*/
/*!

*/
void
HeatmapPanel::readFixedRange()
{
    if ( fixedRangeError().isEmpty() )
    {
        M_options.fixed_min_ = M_min_edit->text().toDouble();
        M_options.fixed_max_ = M_max_edit->text().toDouble();
    }
    handleChange();
}

/*-------------------------------------------------------------------*/
/*!

*/
void
HeatmapPanel::fixCurrentRange()
{
    const std::optional< MainData::CurrentHeatmap > current = M_main_data.getCurrentHeatmap( M_source );
    if ( ! current )
    {
        return;
    }

    M_min_edit->setText( QString::number( current->range_.min_, 'g', 15 ) );
    M_max_edit->setText( QString::number( current->range_.max_, 'g', 15 ) );
    M_range_buttons->button( Options::HEATMAP_RANGE_FIXED )->setChecked( true );
    M_options.range_ = Options::HEATMAP_RANGE_FIXED;
    readFixedRange();
}

/*-------------------------------------------------------------------*/
/*!

*/
void
HeatmapPanel::changeEvent( QEvent * event )
{
    QWidget::changeEvent( event );
    if ( event->type() == QEvent::PaletteChange
         || event->type() == QEvent::ApplicationPaletteChange )
    {
        updateState();
    }
}

/*-------------------------------------------------------------------*/
/*!

*/
void
HeatmapPanel::hideEvent( QHideEvent * event )
{
    M_settings.writeChanged();
    QWidget::hideEvent( event );
}
