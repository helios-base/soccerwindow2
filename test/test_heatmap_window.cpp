// -*-c++-*-

/*!
  \file test_heatmap_window.cpp
  \brief unit test of the window of the heatmaps, its settings, and the
  value in the status bar
  (docs/plan/2026-12-25-00_heatmap.md 4.3, D6, D7, S24, S25, S27)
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
#include <QtTest>

#include "field_canvas.h"
#include "heatmap_settings.h"
#include "heatmap_window.h"
#include "main_data.h"
#include "main_window.h"
#include "options.h"

#include "modal_closer.h"
#include "test_environment.h"

#include <cmath>
#include <string>

#ifndef SOCCERWINDOW2_TEST_DATA_DIR
#error "SOCCERWINDOW2_TEST_DATA_DIR is not defined."
#endif

namespace {

const std::string LOG = SOCCERWINDOW2_TEST_DATA_DIR "/head_v5.rcg"; // the cycles 1, 2 and 4
const std::string HEATMAPS = SOCCERWINDOW2_TEST_DATA_DIR "/heatmap_python.txt";

//! the settings of the heatmaps in ~/.soccerwindow2 as "key=value", in the order of the keys
QStringList
saved_settings()
{
    QSettings settings( QDir::homePath() + "/.soccerwindow2", QSettings::IniFormat );
    settings.beginGroup( "Heatmap" );
    QStringList result;
    for ( const QString & key : settings.childKeys() )
    {
        const QStringList list = settings.value( key ).toStringList(); // a list, or empty for a number or a truth value
        result << key + "=" + ( list.isEmpty() ? settings.value( key ).toString() : list.join( ',' ) );
    }
    return result;
}

//! replace ~/.soccerwindow2
bool
write_settings( const QByteArray & text )
{
    QFile file( QDir::homePath() + "/.soccerwindow2" );
    return file.open( QIODevice::WriteOnly )
        && file.write( text ) == text.size();
}

//! choose an item of a combo box as a user does
void
choose( QComboBox * combo,
        const int index )
{
    while ( combo->currentIndex() != index )
    {
        const int before = combo->currentIndex();
        QTest::keyClick( combo, before < index ? Qt::Key_Down : Qt::Key_Up );
        if ( combo->currentIndex() == before ) return;
    }
}

}

/*!
  \brief unit test of HeatmapWindow, HeatmapSettings and MainWindow with them
*/
class TestHeatmapWindow
    : public QObject {

    Q_OBJECT

private:

    MainData M_main_data;

    template< typename Widget >
    Widget * find( QWidget & window,
                   const char * name )
      {
          Widget * widget = window.findChild< Widget * >( name );
          if ( ! widget ) qCritical( "no widget [%s]", name );
          return widget;
      }

    QString text( QWidget & window,
                  const char * name )
      {
          return find< QLabel >( window, name )->text();
      }

private slots:

    void initTestCase();
    void init();

    void noFile();
    void names();
    void states();
    void options();
    void percentages();
    void ranges();
    void wrongRange_data();
    void wrongRange();
    void rangeNow();
    void settings();
    void wrongSettings();
    void commandLine();
    void mainWindow();
    void statusBar();
};

/*-------------------------------------------------------------------*/
void
TestHeatmapWindow::initTestCase()
{
    QVERIFY( M_main_data.openRCG( LOG ) );
}

/*-------------------------------------------------------------------*/
//! the default options, no settings saved, and the file of the heatmaps
void
TestHeatmapWindow::init()
{
    QFile::remove( QDir::homePath() + "/.soccerwindow2" );
    Options & opt = Options::instance();
    opt.setHeatmapColors( Options::HEATMAP_INFERNO );
    opt.setHeatmapOpacity( 0.8 );
    opt.setHeatmapFade( 0.25 );
    opt.setHeatmapSmooth( false );
    opt.setHeatmapRange( Options::HEATMAP_RANGE_ALL );
    opt.setHeatmapFixedRange( 0.0, 1.0 );
    opt.setHeatmapKeepLast( false );
    opt.setShowHeatmapLegend( true );
    opt.setShowHeatmapBorder( true );
    opt.setShowHeatmapValues( false );
    opt.setShowHeatmapNumbers( false );
    opt.setHeatmapDecimals( 3 );
    opt.setHeatmapFile( "" );
    opt.setHeatmapName( "" );
    std::string error;
    QVERIFY2( M_main_data.openHeatmap( HEATMAPS, &error ), error.c_str() );
    M_main_data.setViewDataIndex( 0 );
}

/*-------------------------------------------------------------------*/
void
TestHeatmapWindow::noFile()
{
    MainData main_data;
    Options::instance().setHeatmapName( "" );
    HeatmapWindow window( main_data );
    QCOMPARE( text( window, "state" ), QString( "No file is open." ) );
    QCOMPARE( text( window, "range_state" ), QString( "Now: -" ) );
    QVERIFY( ! find< QComboBox >( window, "name" )->isEnabled() );
    QVERIFY( ! find< QPushButton >( window, "now" )->isEnabled() );

    QSignalSpy spy( &window, &HeatmapWindow::openRequested );
    find< QPushButton >( window, "open" )->click();
    QCOMPARE( spy.count(), 1 );
}

/*-------------------------------------------------------------------*/
//! the heatmaps in the file, chosen by their names (D3)
void
TestHeatmapWindow::names()
{
    Options & opt = Options::instance();
    HeatmapWindow window( M_main_data );
    QSignalSpy spy( &window, &HeatmapWindow::configured );
    QComboBox * name = find< QComboBox >( window, "name" );
    QStringList names;
    for ( int i = 0; i < name->count(); ++i ) names << name->itemText( i );
    QCOMPARE( names, QStringList( { "whole", "frame", "numbers", "empty" } ) );
    QCOMPARE( name->currentText(), QString( "whole" ) );

    choose( name, 1 );
    QCOMPARE( name->currentText(), QString( "frame" ) );
    QCOMPARE( opt.heatmapName(), std::string( "frame" ) );
    QCOMPARE( spy.count(), 1 );

    // another file has the same name: it is still chosen
    QTemporaryDir dir;
    const std::string path = dir.path().toStdString() + "/other.txt";
    {
        QFile file( QString::fromStdString( path ) );
        QVERIFY( file.open( QIODevice::WriteOnly ) );
        file.write( "* 0 h other 1 1 0 0 1 1 5 5 v 5\n* 0 h frame 1 1 0 0 1 1 5 5 v 5\n" );
    }
    std::string error;
    opt.setShowHeatmap( false );
    QVERIFY2( M_main_data.openHeatmap( path, &error ), error.c_str() );
    window.updateNames();
    QCOMPARE( name->count(), 2 );
    QCOMPARE( name->currentText(), QString( "frame" ) );
    QVERIFY( find< QCheckBox >( window, "show" )->isChecked() );
    QCOMPARE( spy.count(), 1 );
}

/*-------------------------------------------------------------------*/
//! which heatmap is drawn in each frame, and the range of its colors
void
TestHeatmapWindow::states()
{
    HeatmapWindow window( M_main_data );
    QCOMPARE( text( window, "state" ), QString( "The heatmap of the whole game." ) );
    QCOMPARE( text( window, "range_state" ), QString( "Now: 0 to 6" ) );

    choose( find< QComboBox >( window, "name" ), 1 );
    QCOMPARE( text( window, "state" ), QString( "The heatmap of 1." ) );
    QCOMPARE( text( window, "range_state" ), QString( "Now: -1 to 3" ) );

    // the cycle 4 has no heatmap
    M_main_data.setViewDataIndex( 2 );
    window.updateState();
    QCOMPARE( text( window, "state" ), QString( "No heatmap in this frame." ) );
    QCOMPARE( text( window, "range_state" ), QString( "Now: -" ) );
    find< QCheckBox >( window, "keep_last" )->click();
    QCOMPARE( text( window, "state" ), QString( "The last one is kept: the heatmap of 2." ) );

    find< QCheckBox >( window, "show" )->click();
    QVERIFY( ! Options::instance().showHeatmap() );
    QCOMPARE( text( window, "state" ), QString( "Not shown." ) );
}

/*-------------------------------------------------------------------*/
//! the check boxes and the colors: the options are changed at once, and the field is drawn again
void
TestHeatmapWindow::options()
{
    Options & opt = Options::instance();
    HeatmapWindow window( M_main_data );
    QSignalSpy spy( &window, &HeatmapWindow::configured );
    int count = 0;

    const struct {
        const char * name_;
        bool ( Options::*get_ )() const;
    } checks[] = {
        { "show", &Options::showHeatmap },
        { "keep_last", &Options::heatmapKeepLast },
        { "smooth", &Options::heatmapSmooth },
        { "legend", &Options::showHeatmapLegend },
        { "border", &Options::showHeatmapBorder },
        { "values", &Options::showHeatmapValues },
        { "numbers", &Options::showHeatmapNumbers },
    };
    for ( const auto & c : checks )
    {
        QCheckBox * check = find< QCheckBox >( window, c.name_ );
        for ( int i = 0; i < 2; ++i )
        {
            const bool before = ( opt.*c.get_ )();
            QVERIFY2( check->isChecked() == before, c.name_ );
            check->click();
            QVERIFY2( ( opt.*c.get_ )() == ! before, c.name_ );
            QCOMPARE( spy.count(), ++count );
        }
    }

    QComboBox * colors = find< QComboBox >( window, "colors" );
    QCOMPARE( colors->count(), 4 );
    QCOMPARE( colors->currentIndex(), 0 );
    const char * const names[] = { "inferno", "thermo", "red", "blue-red" };
    for ( int i = 1; i < 4; ++i )
    {
        choose( colors, i );
        QCOMPARE( opt.heatmapColorsName(), std::string( names[i] ) );
        QCOMPARE( spy.count(), ++count );
        // no low value to be faded in the colors of the both signs
        QCOMPARE( find< QSpinBox >( window, "fade" )->isEnabled(), i != 3 );
    }
    QCOMPARE( text( window, "range_state" ), QString( "Now: -6 to 6" ) );

    find< QSpinBox >( window, "decimals" )->setValue( 5 );
    QCOMPARE( opt.heatmapDecimals(), 5 );
    QCOMPARE( spy.count(), ++count );
}

/*-------------------------------------------------------------------*/
//! the slider and the spin box of the same value
void
TestHeatmapWindow::percentages()
{
    Options & opt = Options::instance();
    opt.setHeatmapOpacity( 0.123 );
    HeatmapWindow window( M_main_data );
    QSignalSpy spy( &window, &HeatmapWindow::configured );
    QSpinBox * opacity = find< QSpinBox >( window, "opacity" );
    QSlider * opacity_slider = find< QSlider >( window, "opacity_slider" );
    QCOMPARE( opacity->value(), 12 );
    QCOMPARE( opacity_slider->value(), 12 );
    QCOMPARE( opt.heatmapOpacity(), 0.123 ); // not rounded until it is changed here

    opacity->setValue( 50 );
    QCOMPARE( opacity_slider->value(), 50 );
    QCOMPARE( opt.heatmapOpacity(), 0.5 );
    QCOMPARE( spy.count(), 1 );
    opacity_slider->setValue( 70 );
    QCOMPARE( opacity->value(), 70 );
    QCOMPARE( opt.heatmapOpacity(), 0.7 );
    QCOMPARE( spy.count(), 2 );

    find< QSlider >( window, "fade_slider" )->setValue( 0 );
    QCOMPARE( find< QSpinBox >( window, "fade" )->value(), 0 );
    QCOMPARE( opt.heatmapFade(), 0.0 );
    QCOMPARE( opt.heatmapOpacity(), 0.7 );
    QCOMPARE( spy.count(), 3 );
}

/*-------------------------------------------------------------------*/
void
TestHeatmapWindow::ranges()
{
    Options & opt = Options::instance();
    opt.setHeatmapName( "frame" );
    HeatmapWindow window( M_main_data );
    QSignalSpy spy( &window, &HeatmapWindow::configured );
    QLineEdit * min = find< QLineEdit >( window, "min" );
    QLineEdit * max = find< QLineEdit >( window, "max" );
    QVERIFY( find< QRadioButton >( window, "range_all" )->isChecked() );
    QVERIFY( ! min->isEnabled() && ! max->isEnabled() );

    find< QRadioButton >( window, "range_frame" )->click();
    QCOMPARE( opt.heatmapRange(), Options::HEATMAP_RANGE_FRAME );
    QCOMPARE( text( window, "range_state" ), QString( "Now: -1 to 1" ) );
    QCOMPARE( spy.count(), 1 );

    find< QRadioButton >( window, "range_fixed" )->click();
    QCOMPARE( opt.heatmapRange(), Options::HEATMAP_RANGE_FIXED );
    QCOMPARE( text( window, "range_state" ), QString( "Now: 0 to 1" ) );
    QVERIFY( min->isEnabled() && max->isEnabled() );
    QVERIFY( ! find< QPushButton >( window, "now" )->isEnabled() );

    max->selectAll();
    QTest::keyClicks( max, "2.5e1" );
    QCOMPARE( opt.heatmapFixedMax(), 25.0 );
    min->selectAll();
    QTest::keyClicks( min, "-3" );
    QCOMPARE( opt.heatmapFixedMin(), -3.0 );
    QCOMPARE( text( window, "range_state" ), QString( "Now: -3 to 25" ) );

    find< QRadioButton >( window, "range_all" )->click();
    QCOMPARE( opt.heatmapRange(), Options::HEATMAP_RANGE_ALL );
    QCOMPARE( text( window, "range_state" ), QString( "Now: -1 to 3" ) );
}

/*-------------------------------------------------------------------*/
void
TestHeatmapWindow::wrongRange_data()
{
    QTest::addColumn< QString >( "min" );
    QTest::addColumn< QString >( "max" );
    QTest::addColumn< QString >( "error" );

    QTest::newRow( "empty" ) << "" << "1" << "The fixed range is two numbers.";
    QTest::newRow( "not a number" ) << "0" << "x" << "The fixed range is two numbers.";
    QTest::newRow( "nan" ) << "0" << "nan" << "The fixed range is two numbers.";
    QTest::newRow( "infinity" ) << "0" << "inf" << "The fixed range is two numbers.";
    QTest::newRow( "the same" ) << "1" << "1" << "The first number must be less than the second one.";
    QTest::newRow( "reversed" ) << "2" << "1" << "The first number must be less than the second one.";
}

/*-------------------------------------------------------------------*/
//! told, and the range before is used
void
TestHeatmapWindow::wrongRange()
{
    QFETCH( QString, min );
    QFETCH( QString, max );
    QFETCH( QString, error );

    Options & opt = Options::instance();
    opt.setHeatmapRange( Options::HEATMAP_RANGE_FIXED );
    opt.setHeatmapFixedRange( 10.0, 20.0 );
    HeatmapWindow window( M_main_data );
    const auto type = [&]( const char * name, const QString & value ) {
        QLineEdit * edit = find< QLineEdit >( window, name );
        edit->selectAll();
        QTest::keyClick( edit, Qt::Key_Delete );
        QTest::keyClicks( edit, value );
    };
    type( "min", min );
    type( "max", max );
    QCOMPARE( text( window, "range_state" ), error );
    QVERIFY( opt.heatmapFixedMin() < opt.heatmapFixedMax() );
    QVERIFY( std::isfinite( opt.heatmapFixedMin() ) && std::isfinite( opt.heatmapFixedMax() ) );

    // not an error while the fixed range is not used
    find< QRadioButton >( window, "range_all" )->click();
    QCOMPARE( text( window, "range_state" ), QString( "Now: 0 to 6" ) );
}

/*-------------------------------------------------------------------*/
//! the button to take the range used now as the fixed one
void
TestHeatmapWindow::rangeNow()
{
    Options & opt = Options::instance();
    opt.setHeatmapName( "frame" );
    opt.setHeatmapRange( Options::HEATMAP_RANGE_FRAME );
    HeatmapWindow window( M_main_data );
    find< QPushButton >( window, "now" )->click();
    QVERIFY( find< QRadioButton >( window, "range_fixed" )->isChecked() );
    QCOMPARE( opt.heatmapRange(), Options::HEATMAP_RANGE_FIXED );
    QCOMPARE( opt.heatmapFixedMin(), -1.0 );
    QCOMPARE( opt.heatmapFixedMax(), 1.0 );
    QCOMPARE( find< QLineEdit >( window, "min" )->text(), QString( "-1" ) );

    // kept in the other frames
    M_main_data.setViewDataIndex( 1 );
    window.updateState();
    QCOMPARE( text( window, "range_state" ), QString( "Now: -1 to 1" ) );
}

/*-------------------------------------------------------------------*/
//! only the settings changed are written, when the window is closed (S25)
void
TestHeatmapWindow::settings()
{
    Options & opt = Options::instance();
    QVERIFY( write_settings( "[Heatmap]\nfade=0.5\n\n[Other]\nkey=1\n" ) );
    {
        HeatmapWindow window( M_main_data );
        window.show();
        window.close();
        QCOMPARE( saved_settings(), QStringList( "fade=0.5" ) );

        window.show();
        choose( find< QComboBox >( window, "colors" ), 1 );
        choose( find< QComboBox >( window, "name" ), 1 );
        find< QCheckBox >( window, "legend" )->click();
        find< QCheckBox >( window, "show" )->click();
        QCOMPARE( saved_settings(), QStringList( "fade=0.5" ) );
        window.close();
        QCOMPARE( saved_settings(), QStringList( { "colors=thermo", "fade=0.5", "legend=false" } ) );

        // all the others
        window.show();
        find< QSpinBox >( window, "opacity" )->setValue( 55 );
        find< QSpinBox >( window, "fade" )->setValue( 10 );
        find< QCheckBox >( window, "smooth" )->click();
        find< QCheckBox >( window, "keep_last" )->click();
        find< QCheckBox >( window, "border" )->click();
        find< QCheckBox >( window, "values" )->click();
        find< QCheckBox >( window, "numbers" )->click();
        find< QSpinBox >( window, "decimals" )->setValue( 1 );
        opt.setHeatmapFixedRange( -0.1, 12.5 );
        find< QRadioButton >( window, "range_fixed" )->click();
        // without closing it: written when it is destroyed
    }
    const QStringList all = { "border=false", "colors=thermo", "decimals=1", "fade=0.1", "fixed_range=-0.1,12.5",
                              "keep_last=true", "legend=false", "numbers=true", "opacity=0.55", "range=fixed",
                              "smooth=true", "values=true" };
    QCOMPARE( saved_settings(), all );
    QCOMPARE( QSettings( QDir::homePath() + "/.soccerwindow2", QSettings::IniFormat ).value( "Other/key" ).toInt(), 1 );

    // read again
    QVERIFY( QFile::rename( QDir::homePath() + "/.soccerwindow2", QDir::homePath() + "/saved" ) );
    init();
    if ( QTest::currentTestFailed() ) return;
    QVERIFY( QFile::rename( QDir::homePath() + "/saved", QDir::homePath() + "/.soccerwindow2" ) );
    HeatmapSettings::read();
    QCOMPARE( opt.heatmapColors(), Options::HEATMAP_THERMO );
    QCOMPARE( opt.heatmapOpacity(), 0.55 );
    QCOMPARE( opt.heatmapFade(), 0.1 );
    QVERIFY( opt.heatmapSmooth() );
    QCOMPARE( opt.heatmapRange(), Options::HEATMAP_RANGE_FIXED );
    QCOMPARE( opt.heatmapFixedMin(), -0.1 );
    QCOMPARE( opt.heatmapFixedMax(), 12.5 );
    QVERIFY( opt.heatmapKeepLast() );
    QVERIFY( ! opt.showHeatmapLegend() );
    QVERIFY( ! opt.showHeatmapBorder() );
    QVERIFY( opt.showHeatmapValues() );
    QVERIFY( opt.showHeatmapNumbers() );
    QCOMPARE( opt.heatmapDecimals(), 1 );
    QCOMPARE( opt.heatmapName(), std::string( "whole" ) );
    QVERIFY( opt.showHeatmap() );
}

/*-------------------------------------------------------------------*/
//! the settings that cannot be read: the default values
void
TestHeatmapWindow::wrongSettings()
{
    QVERIFY( write_settings( "[Heatmap]\n"
                             "colors=rainbow\n"
                             "opacity=x\n"
                             "fade=nan\n"
                             "range=none\n"
                             "fixed_range=2, 1\n"
                             "decimals=\n" ) );
    HeatmapSettings::read();
    Options & opt = Options::instance();
    QCOMPARE( opt.heatmapColors(), Options::HEATMAP_INFERNO );
    QCOMPARE( opt.heatmapOpacity(), 0.8 );
    QCOMPARE( opt.heatmapFade(), 0.25 );
    QCOMPARE( opt.heatmapRange(), Options::HEATMAP_RANGE_ALL );
    QCOMPARE( opt.heatmapFixedMin(), 0.0 );
    QCOMPARE( opt.heatmapFixedMax(), 1.0 );
    QCOMPARE( opt.heatmapDecimals(), 3 );

    // out of the range: the nearest value
    QVERIFY( write_settings( "[Heatmap]\nopacity=5\ndecimals=1e10\nfixed_range=1\n" ) );
    HeatmapSettings::read();
    QCOMPARE( opt.heatmapOpacity(), 1.0 );
    QCOMPARE( opt.heatmapDecimals(), 9 );
    QCOMPARE( opt.heatmapFixedMin(), 0.0 );
}

/*-------------------------------------------------------------------*/
//! the values of the command line are used only in the run (D7)
void
TestHeatmapWindow::commandLine()
{
    Options & opt = Options::instance();
    QVERIFY( write_settings( "[Heatmap]\ncolors=red\nopacity=0.5\nfade=0.75\n" ) );
    HeatmapSettings::read();
    QByteArray args[] = { "soccerwindow2", "--heatmap-colors", "thermo", "--heatmap-opacity=0.9" };
    char * argv[] = { args[0].data(), args[1].data(), args[2].data(), args[3].data(), nullptr };
    QVERIFY( opt.parseCmdLine( 4, argv ) );
    QCOMPARE( opt.heatmapColors(), Options::HEATMAP_THERMO );
    QCOMPARE( opt.heatmapOpacity(), 0.9 );
    QCOMPARE( opt.heatmapFade(), 0.75 );

    HeatmapWindow window( M_main_data );
    window.show();
    find< QCheckBox >( window, "smooth" )->click();
    window.close();
    QCOMPARE( saved_settings(), QStringList( { "colors=red", "fade=0.75", "opacity=0.5", "smooth=true" } ) );
    // changed in the window
    window.show();
    find< QSpinBox >( window, "opacity" )->setValue( 60 );
    window.close();
    QCOMPARE( saved_settings(), QStringList( { "colors=red", "fade=0.75", "opacity=0.6", "smooth=true" } ) );
}

/*-------------------------------------------------------------------*/
//! View > Heatmap..., with the files opened by File > Open Heatmap... and the frames
void
TestHeatmapWindow::mainWindow()
{
    Options & opt = Options::instance();
    opt.setHeatmapName( "" );
    QVERIFY( write_settings( "[Heatmap]\ncolors=blue-red\n" ) );

    MainWindow window;
    window.init();
    window.show();
    QVERIFY( QTest::qWaitForWindowExposed( &window ) );
    window.openRCG( QString::fromStdString( LOG ) );
    QCOMPARE( opt.heatmapColors(), Options::HEATMAP_BLUE_RED );
    FieldCanvas * canvas = window.findChild< FieldCanvas * >();
    QVERIFY( canvas );

    QVERIFY( ! window.findChild< HeatmapWindow * >() );
    QAction * action = find< QAction >( window, "show_heatmap_window" );
    QCOMPARE( action->text(), QString( "Heatmap..." ) );
    action->trigger();
    HeatmapWindow * heatmap = window.findChild< HeatmapWindow * >();
    QVERIFY( heatmap && heatmap->isVisible() && ! heatmap->isModal() );
    QCOMPARE( find< QComboBox >( *heatmap, "colors" )->currentIndex(), 3 );
    QCOMPARE( text( *heatmap, "state" ), QString( "No file is open." ) );

    // open a file by its button
    ModalCloser closer;
    closer.setHandler( QStringLiteral( "QFileDialog" ),
                       []( QWidget * w )
                         {
                             if ( QLineEdit * name = w->findChild< QLineEdit * >( QStringLiteral( "fileNameEdit" ) ) )
                             {
                                 name->setText( QString::fromStdString( HEATMAPS ) );
                             }
                             QMetaObject::invokeMethod( w, "accept", Qt::DirectConnection );
                         } );
    find< QPushButton >( *heatmap, "open" )->click();
    QCOMPARE( closer.messages(), QStringList() );
    QComboBox * name = find< QComboBox >( *heatmap, "name" );
    QCOMPARE( name->currentText(), QString( "whole" ) );
    choose( name, 1 );
    QCOMPARE( text( *heatmap, "state" ), QString( "The heatmap of 1." ) );

    // the field is drawn again
    const QImage before = canvas->grab().toImage();
    choose( find< QComboBox >( *heatmap, "colors" ), 1 );
    QVERIFY( canvas->grab().toImage() != before );

    // the next frames
    QAction * forward = find< QAction >( window, "log_player_one_step_forward" );
    QVERIFY( forward );
    forward->trigger();
    QTRY_COMPARE( text( *heatmap, "state" ), QString( "The heatmap of 2." ) );
    forward->trigger();
    QTRY_COMPARE( text( *heatmap, "state" ), QString( "No heatmap in this frame." ) );

    // the same window again, with the settings written
    heatmap->close();
    QCOMPARE( saved_settings(), QStringList( "colors=thermo" ) );
    action->trigger();
    QCOMPARE( window.findChildren< HeatmapWindow * >().size(), 1 );
    QVERIFY( heatmap->isVisible() );
}

/*-------------------------------------------------------------------*/
//! the value at the mouse, which changes with the frames
void
TestHeatmapWindow::statusBar()
{
    Options & opt = Options::instance();
    opt.setHeatmapFile( HEATMAPS );
    opt.setHeatmapName( "frame" );

    MainWindow window;
    window.init();
    window.show();
    QVERIFY( QTest::qWaitForWindowExposed( &window ) );
    window.openRCG( QString::fromStdString( LOG ) );
    FieldCanvas * canvas = window.findChild< FieldCanvas * >();
    QVERIFY( canvas );
    canvas->grab(); // the scale is decided

    const auto move = [&]( const double x, const double y ) {
        QTest::mouseMove( canvas, QPoint( qRound( opt.screenX( x ) ), qRound( opt.screenY( y ) ) ) );
        QCoreApplication::processEvents();
        // without the coordinates, which are rounded to the pixels
        const QString label = text( window, "position" );
        return label.left( label.lastIndexOf( QLatin1Char( '(' ) ) ).trimmed();
    };
    QCOMPARE( move( 17.0, 12.0 ), QString( "frame: 1.000" ) );
    QVERIFY( text( window, "position" ).contains( "(1" ) );
    QCOMPARE( move( 0.0, 0.0 ), QString() );
    QCOMPARE( move( -28.0, 7.0 ), QString() ); // the area of the cycle 2

    QAction * forward = find< QAction >( window, "log_player_one_step_forward" );
    QVERIFY( forward );
    forward->trigger();
    // the mouse does not move
    QTRY_VERIFY2( text( window, "position" ).startsWith( "frame: 0.500  (" ), qPrintable( text( window, "position" ) ) );
    forward->trigger();
    QTRY_VERIFY2( text( window, "position" ).startsWith( "(" ), qPrintable( text( window, "position" ) ) );
    opt.setHeatmapFile( "" );
}

SOCCERWINDOW2_GUI_TEST_MAIN( TestHeatmapWindow )
#include "test_heatmap_window.moc"
