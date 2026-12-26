// -*-c++-*-

/*!
  \file heatmap_window.cpp
  \brief the window to choose the heatmap and how it is drawn Source File.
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

#include "heatmap_painter.h"
#include "main_data.h"
#include "options.h"
#include "ui_palette.h"

#include <cmath>
#include <optional>
#include <string>
#include <vector>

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
HeatmapWindow::HeatmapWindow( const MainData & main_data,
                              QWidget * parent )
    : QDialog( parent ),
      M_main_data( main_data )
{
    this->setWindowTitle( tr( "Heatmap" ) );

    QVBoxLayout * layout = new QVBoxLayout( this );
    layout->addWidget( createHeatmapBox() );
    layout->addWidget( createColorsBox() );
    layout->addWidget( createRangeBox() );
    layout->addWidget( createFieldBox() );
    layout->addStretch( 1 );

    QDialogButtonBox * buttons = new QDialogButtonBox( QDialogButtonBox::Close );
    connect( buttons, &QDialogButtonBox::rejected,
             this, &QDialog::close );
    layout->addWidget( buttons );

    // the Enter key in a field does not push a button
    for ( QPushButton * button : this->findChildren< QPushButton * >() )
    {
        button->setAutoDefault( false );
    }

    readOptions();
    updateNames();
}

/*-------------------------------------------------------------------*/
/*!

*/
HeatmapWindow::~HeatmapWindow()
{
    M_settings.writeChanged();
}

/*-------------------------------------------------------------------*/
/*!

*/
QWidget *
HeatmapWindow::createHeatmapBox()
{
    QGroupBox * box = new QGroupBox( tr( "Heatmap" ) );
    QVBoxLayout * layout = new QVBoxLayout( box );

    M_show_check = new QCheckBox( tr( "Show the heatmap" ) );
    M_show_check->setObjectName( "show" );
    connect( M_show_check, &QCheckBox::clicked,
             this, [this]( const bool on )
               {
                   Options::instance().setShowHeatmap( on );
                   handleChange();
               } );
    layout->addWidget( M_show_check );

    QHBoxLayout * row = new QHBoxLayout();
    M_name_combo = new QComboBox();
    M_name_combo->setObjectName( "name" );
    M_name_combo->setToolTip( tr( "The heatmaps in the file, by their names" ) );
    M_name_combo->setSizeAdjustPolicy( QComboBox::AdjustToMinimumContentsLengthWithIcon );
    M_name_combo->setMinimumContentsLength( 16 );
    connect( M_name_combo, QOverload< int >::of( &QComboBox::activated ),
             this, [this]()
               {
                   Options::instance().setHeatmapName( M_name_combo->currentText().toStdString() );
                   handleChange();
               } );
    QPushButton * open_button = new QPushButton( tr( "Open..." ) );
    open_button->setObjectName( "open" );
    open_button->setToolTip( tr( "Open a file of heatmaps (File > Open Heatmap...)" ) );
    connect( open_button, &QPushButton::clicked,
             this, &HeatmapWindow::openRequested );
    row->addWidget( M_name_combo, 1 );
    row->addWidget( open_button );
    layout->addLayout( row );

    M_state_label = new QLabel();
    M_state_label->setObjectName( "state" );
    layout->addWidget( M_state_label );

    M_keep_last_check = new QCheckBox( tr( "Keep the last one in the frames without a heatmap" ) );
    M_keep_last_check->setObjectName( "keep_last" );
    M_keep_last_check->setToolTip( tr( "Off: nothing is drawn in those frames.\n"
                                       "On: the time of the one kept is shown in the legend." ) );
    connect( M_keep_last_check, &QCheckBox::clicked,
             this, [this]( const bool on )
               {
                   Options::instance().setHeatmapKeepLast( on );
                   handleChange();
               } );
    layout->addWidget( M_keep_last_check );
    return box;
}

/*-------------------------------------------------------------------*/
/*!

*/
HeatmapWindow::Percentage
HeatmapWindow::createPercentage( const QString & name )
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
HeatmapWindow::createColorsBox()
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
                   Options::instance().setHeatmapColors( static_cast< Options::HeatmapColors >( M_colors_combo->currentData().toInt() ) );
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
                   Options::instance().setHeatmapOpacity( value / 100.0 );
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
                   Options::instance().setHeatmapFade( value / 100.0 );
                   handleChange();
               } );
    add_percentage( tr( "Fade the low values:" ), M_fade );

    M_smooth_check = new QCheckBox( tr( "Smooth the colors between the cells" ) );
    M_smooth_check->setObjectName( "smooth" );
    connect( M_smooth_check, &QCheckBox::clicked,
             this, [this]( const bool on )
               {
                   Options::instance().setHeatmapSmooth( on );
                   handleChange();
               } );
    form->addRow( QString(), M_smooth_check );
    return box;
}

/*-------------------------------------------------------------------*/
/*!

*/
QWidget *
HeatmapWindow::createRangeBox()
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
    layout->addWidget( create_radio( tr( "All the frames" ), "range_all", Options::HEATMAP_RANGE_ALL,
                                     tr( "From the minimum to the maximum of all the frames:\n"
                                         "a color means the same value in any frame" ) ) );
    layout->addWidget( create_radio( tr( "The frame shown" ), "range_frame", Options::HEATMAP_RANGE_FRAME,
                                     tr( "From the minimum to the maximum of the frame shown" ) ) );

    M_min_edit = new QLineEdit();
    M_min_edit->setObjectName( "min" );
    M_max_edit = new QLineEdit();
    M_max_edit->setObjectName( "max" );
    for ( QLineEdit * edit : { M_min_edit, M_max_edit } )
    {
        connect( edit, &QLineEdit::textEdited,
                 this, &HeatmapWindow::readFixedRange );
    }
    M_now_button = new QPushButton( tr( "Now" ) );
    M_now_button->setObjectName( "now" );
    M_now_button->setToolTip( tr( "Take the range used now as the fixed one" ) );
    connect( M_now_button, &QPushButton::clicked,
             this, &HeatmapWindow::fixCurrentRange );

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
                   Options::instance().setHeatmapRange( static_cast< Options::HeatmapRange >( M_range_buttons->checkedId() ) );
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
HeatmapWindow::createFieldBox()
{
    QGroupBox * box = new QGroupBox( tr( "On the field" ) );
    QVBoxLayout * layout = new QVBoxLayout( box );

    const auto create_check = [this]( const QString & text, const char * name, void ( Options::*set )( bool ) ) {
        QCheckBox * check = new QCheckBox( text );
        check->setObjectName( name );
        connect( check, &QCheckBox::clicked,
                 this, [this, set]( const bool on )
                   {
                       ( Options::instance().*set )( on );
                       handleChange();
                   } );
        return check;
    };
    M_legend_check = create_check( tr( "Legend" ), "legend", &Options::setShowHeatmapLegend );
    M_border_check = create_check( tr( "Border of the grid" ), "border", &Options::setShowHeatmapBorder );
    M_border_check->setToolTip( tr( "Drawn if the grid covers only a part of the pitch" ) );
    layout->addWidget( M_legend_check );
    layout->addWidget( M_border_check );

    M_numbers_check = create_check( tr( "Numbers in the cells, when zoomed in" ), "numbers", &Options::setShowHeatmapNumbers );
    M_values_check = create_check( tr( "Values in the cells, when zoomed in" ), "values", &Options::setShowHeatmapValues );
    const QString tip = tr( "Written when the cells are larger than the texts on the screen." );
    M_values_check->setToolTip( tip );
    M_numbers_check->setToolTip( tip + QLatin1Char( '\n' )
                                 + tr( "The numbers written by the agent (NAME#index),"
                                       " or those counted from 0 at the left top of the grid" ) );
    M_decimals_spin = new QSpinBox();
    M_decimals_spin->setObjectName( "decimals" );
    M_decimals_spin->setRange( 0, 9 );
    M_decimals_spin->setToolTip( tr( "Of the values in the cells and in the status bar" ) );
    connect( M_decimals_spin, QOverload< int >::of( &QSpinBox::valueChanged ),
             this, [this]( const int value )
               {
                   Options::instance().setHeatmapDecimals( value );
                   handleChange();
               } );
    QHBoxLayout * row = new QHBoxLayout();
    row->addWidget( M_values_check );
    row->addStretch( 1 );
    row->addWidget( new QLabel( tr( "Decimal places:" ) ) );
    row->addWidget( M_decimals_spin );
    layout->addWidget( M_numbers_check );
    layout->addLayout( row );
    return box;
}

/*-------------------------------------------------------------------*/
/*!

*/
void
HeatmapWindow::readOptions()
{
    const Options & opt = Options::instance();
    M_show_check->setChecked( opt.showHeatmap() );
    M_keep_last_check->setChecked( opt.heatmapKeepLast() );
    M_colors_combo->setCurrentIndex( M_colors_combo->findData( static_cast< int >( opt.heatmapColors() ) ) );
    for ( const auto & [ widgets, rate ] : { std::make_pair( M_opacity, opt.heatmapOpacity() ),
                                             std::make_pair( M_fade, opt.heatmapFade() ) } )
    {
        // the option is not rounded to 1 % until it is changed here
        const QSignalBlocker slider_blocker( widgets.slider_ );
        const QSignalBlocker spin_blocker( widgets.spin_ );
        widgets.slider_->setValue( percent( rate ) );
        widgets.spin_->setValue( percent( rate ) );
    }
    M_smooth_check->setChecked( opt.heatmapSmooth() );
    M_range_buttons->button( opt.heatmapRange() )->setChecked( true );
    M_min_edit->setText( QString::number( opt.heatmapFixedMin(), 'g', 15 ) );
    M_max_edit->setText( QString::number( opt.heatmapFixedMax(), 'g', 15 ) );
    M_legend_check->setChecked( opt.showHeatmapLegend() );
    M_border_check->setChecked( opt.showHeatmapBorder() );
    M_values_check->setChecked( opt.showHeatmapValues() );
    M_numbers_check->setChecked( opt.showHeatmapNumbers() );
    {
        const QSignalBlocker blocker( M_decimals_spin );
        M_decimals_spin->setValue( opt.heatmapDecimals() );
    }
}

/*-------------------------------------------------------------------*/
/*!

*/
void
HeatmapWindow::updateNames()
{
    M_name_combo->clear();
    for ( const std::string & name : M_main_data.heatmapHolder().names( AgentID() ) )
    {
        M_name_combo->addItem( QString::fromStdString( name ) );
    }
    M_name_combo->setCurrentIndex( M_name_combo->findText( QString::fromStdString( Options::instance().heatmapName() ) ) );
    M_show_check->setChecked( Options::instance().showHeatmap() );
    updateState();
}

/*-------------------------------------------------------------------*/
/*!

*/
void
HeatmapWindow::updateState()
{
    const std::optional< MainData::CurrentHeatmap > current = M_main_data.getCurrentHeatmap();
    const MonitorViewData::ConstPtr view = M_main_data.getCurrentViewData();

    QString state;
    if ( M_name_combo->count() == 0 )
    {
        state = tr( "No file is open." );
    }
    else if ( ! Options::instance().showHeatmap() )
    {
        state = tr( "Not shown." );
    }
    else if ( ! current )
    {
        state = tr( "No heatmap in this frame." );
    }
    else if ( ! current->heatmap_ )
    {
        state = tr( "The data of this frame are broken." );
    }
    else if ( ! current->entry_->time_ )
    {
        state = tr( "The heatmap of the whole game." );
    }
    else
    {
        const QString time = HeatmapPainter::get_time_text( *current->entry_->time_ );
        state = ( view && view->time() == *current->entry_->time_
                  ? tr( "The heatmap of %1." ).arg( time )
                  : tr( "The last one is kept: the heatmap of %1." ).arg( time ) );
    }
    M_state_label->setText( state );

    const QString error = fixedRangeError();
    M_range_label->setText( ! error.isEmpty() ? error
                            : current ? tr( "Now: %1" ).arg( range_text( HeatmapPainter::get_style( *current ).range_ ) )
                            : tr( "Now: -" ) );
    UIPalette::markWrongText( M_range_label, ! error.isEmpty() );
    updateEnabled();
}

/*-------------------------------------------------------------------*/
/*!

*/
void
HeatmapWindow::updateEnabled()
{
    const Options & opt = Options::instance();
    M_name_combo->setEnabled( M_name_combo->count() > 0 );

    const bool is_fade_used = ( opt.heatmapColors() != Options::HEATMAP_BLUE_RED );
    M_fade.slider_->setEnabled( is_fade_used );
    M_fade.spin_->setEnabled( is_fade_used );

    const bool is_fixed = ( opt.heatmapRange() == Options::HEATMAP_RANGE_FIXED );
    M_min_edit->setEnabled( is_fixed );
    M_max_edit->setEnabled( is_fixed );
    M_now_button->setEnabled( ! is_fixed && M_main_data.getCurrentHeatmap() );
}

/*-------------------------------------------------------------------*/
/*!

*/
void
HeatmapWindow::handleChange()
{
    updateState();
    emit configured();
}

/*-------------------------------------------------------------------*/
/*!

*/
QString
HeatmapWindow::fixedRangeError() const
{
    if ( Options::instance().heatmapRange() != Options::HEATMAP_RANGE_FIXED )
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
HeatmapWindow::readFixedRange()
{
    if ( fixedRangeError().isEmpty() )
    {
        Options::instance().setHeatmapFixedRange( M_min_edit->text().toDouble(), M_max_edit->text().toDouble() );
    }
    handleChange();
}

/*-------------------------------------------------------------------*/
/*!

*/
void
HeatmapWindow::fixCurrentRange()
{
    const std::optional< MainData::CurrentHeatmap > current = M_main_data.getCurrentHeatmap();
    if ( ! current )
    {
        return;
    }

    M_min_edit->setText( QString::number( current->range_.min_, 'g', 15 ) );
    M_max_edit->setText( QString::number( current->range_.max_, 'g', 15 ) );
    M_range_buttons->button( Options::HEATMAP_RANGE_FIXED )->setChecked( true );
    Options::instance().setHeatmapRange( Options::HEATMAP_RANGE_FIXED );
    readFixedRange();
}

/*-------------------------------------------------------------------*/
/*!

*/
void
HeatmapWindow::changeEvent( QEvent * event )
{
    QDialog::changeEvent( event );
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
HeatmapWindow::hideEvent( QHideEvent * event )
{
    M_settings.writeChanged();
    QDialog::hideEvent( event );
}
