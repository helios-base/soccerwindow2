// -*-c++-*-

/*!
  \file test_heatmap_window.cpp
  \brief unit test of the window of the heatmaps, its settings, and the
  values in the status bar
  (docs/plan/2026-12-25-00_heatmap.md 4.3, 4.4, 4.5, D6, D7, D11 to D15,
  S24, S25, S27, S34, S42, S44, S45, S47)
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

#include "debug_message_window.h"
#include "field_canvas.h"
#include "heatmap_panel.h"
#include "heatmap_settings.h"
#include "heatmap_window.h"
#include "main_data.h"
#include "main_window.h"
#include "options.h"

#include "modal_closer.h"
#include "test_environment.h"

#include <cmath>
#include <string>
#include <vector>

#ifndef SOCCERWINDOW2_TEST_DATA_DIR
#error "SOCCERWINDOW2_TEST_DATA_DIR is not defined."
#endif

namespace {

const std::string LOG = SOCCERWINDOW2_TEST_DATA_DIR "/head_v5.rcg"; // the cycles 1, 2 and 4
const std::string HEATMAPS = SOCCERWINDOW2_TEST_DATA_DIR "/heatmap_python.txt";

//! the options of the heatmaps of the file
Options::HeatmapOptions &
file_options()
{
    return Options::instance().getHeatmapOptions( Options::HEATMAP_FILE );
}

//! the options of the heatmaps of the debug logs
Options::HeatmapOptions &
log_options()
{
    return Options::instance().getHeatmapOptions( Options::HEATMAP_DEBUG_LOG );
}

//! the options of the heatmaps of the debug clients
Options::HeatmapOptions &
client_options()
{
    return Options::instance().getHeatmapOptions( Options::HEATMAP_DEBUG_CLIENT );
}

//! the default options of the debug clients: the range of the frame (S45)
Options::HeatmapOptions
default_client_options()
{
    Options::HeatmapOptions opt;
    opt.range_ = Options::HEATMAP_RANGE_FRAME;
    return opt;
}

//! receive a heatmap from a debug client, as rcsc::DebugClient sends it
void
receive_heatmap( MainData & main_data,
                 const char * time,
                 const char * agent,
                 const char * text )
{
    const std::string message = std::string( "(debug-heatmap " ) + time + " (" + agent + ") " + text + ")";
    main_data.receiveDebugClientPacket( message.c_str() );
}

//! the settings in the group of ~/.soccerwindow2 as "key=value", in the order of the keys
QStringList
saved_settings( const QString & group )
{
    QSettings settings( QDir::homePath() + "/.soccerwindow2", QSettings::IniFormat );
    settings.beginGroup( group );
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

//! write a debug log
bool
write_log( const QTemporaryDir & dir,
           const QString & file_name,
           const QByteArray & text )
{
    QFile file( dir.path() + "/" + file_name );
    return file.open( QIODevice::WriteOnly )
        && file.write( text ) == text.size();
}

//! the texts of the items of a combo box
QStringList
items_of( const QComboBox * combo )
{
    QStringList result;
    for ( int i = 0; i < combo->count(); ++i ) result << combo->itemText( i );
    return result;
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
  \brief unit test of HeatmapPanel, HeatmapWindow, HeatmapSettings and MainWindow with them
*/
class TestHeatmapWindow
    : public QObject {

    Q_OBJECT

private:

    MainData M_main_data;

    template< typename Widget >
    Widget * find( QWidget & parent,
                   const char * name )
      {
          Widget * widget = parent.findChild< Widget * >( name );
          if ( ! widget ) qCritical( "no widget [%s]", name );
          return widget;
      }

    QString text( QWidget & parent,
                  const char * name )
      {
          return find< QLabel >( parent, name )->text();
      }

private slots:

    void initTestCase();
    void init();

    void nothingOpen();
    void names();
    void states();
    void debugLogs();
    void choiceByDebugLog();
    void debugClients();
    void options_data();
    void options();
    void percentages();
    void ranges();
    void wrongRange_data();
    void wrongRange();
    void rangeNow();
    void tabs();
    void settings();
    void settingsOfDebugLog();
    void settingsOfDebugClient();
    void wrongSettings();
    void commandLine();
    void mainWindow();
    void statusBar();
    void debugMessageWindow();
    void openDebugView();
};

/*-------------------------------------------------------------------*/
void
TestHeatmapWindow::initTestCase()
{
    QVERIFY( M_main_data.openRCG( LOG ) );
}

/*-------------------------------------------------------------------*/
//! the default options, no settings saved, no debug log, and the file of the
//! heatmaps. M_main_data receives no heatmap of the debug clients.
void
TestHeatmapWindow::init()
{
    QFile::remove( QDir::homePath() + "/.soccerwindow2" );
    Options & opt = Options::instance();
    file_options() = Options::HeatmapOptions();
    log_options() = Options::HeatmapOptions();
    log_options().range_ = Options::HEATMAP_RANGE_FRAME;
    client_options() = default_client_options();
    opt.setHeatmapFile( "" );
    opt.setSelectedNumber( rcsc::LEFT, 0 );
    M_main_data.clearDebugLog();
    M_main_data.setDebugLogLevel( 0xffffffff, true );
    std::string error;
    QVERIFY2( M_main_data.openHeatmap( HEATMAPS, &error ), error.c_str() );
    M_main_data.setViewDataIndex( 0 );
}

/*-------------------------------------------------------------------*/
void
TestHeatmapWindow::nothingOpen()
{
    MainData main_data;
    HeatmapPanel file( main_data, Options::HEATMAP_FILE );
    HeatmapPanel log( main_data, Options::HEATMAP_DEBUG_LOG );
    HeatmapPanel client( main_data, Options::HEATMAP_DEBUG_CLIENT );
    QCOMPARE( text( file, "state" ), QString( "No file is open." ) );
    QCOMPARE( text( log, "state" ), QString( "Select the player or the coach whose debug log has the heatmaps." ) );
    QCOMPARE( text( client, "state" ), QString( "Select the player or the coach whose debug client sends the heatmaps." ) );
    for ( HeatmapPanel * panel : { &file, &log, &client } )
    {
        QCOMPARE( text( *panel, "range_state" ), QString( "Now: -" ) );
        QVERIFY( ! find< QComboBox >( *panel, "name" )->isEnabled() );
        QVERIFY( ! find< QPushButton >( *panel, "now" )->isEnabled() );
    }

    QSignalSpy spy( &file, &HeatmapPanel::openRequested );
    find< QPushButton >( file, "open" )->click();
    QCOMPARE( spy.count(), 1 );
    // the debug logs are opened by the window of the debug messages
    QVERIFY( ! log.findChild< QPushButton * >( "open" ) );
    // the options that the debug logs do not use (D12, D14)
    QVERIFY( file.findChild< QCheckBox * >( "keep_last" ) );
    QVERIFY( file.findChild< QRadioButton * >( "range_all" ) );
    QVERIFY( ! log.findChild< QCheckBox * >( "keep_last" ) );
    QVERIFY( ! log.findChild< QRadioButton * >( "range_all" ) );
    QVERIFY( find< QRadioButton >( log, "range_frame" )->isChecked() );
    // the debug clients keep the heatmaps of all the frames, as the file (S45)
    QVERIFY( ! client.findChild< QPushButton * >( "open" ) );
    QVERIFY( client.findChild< QCheckBox * >( "keep_last" ) );
    QVERIFY( client.findChild< QRadioButton * >( "range_all" ) );
    QVERIFY( find< QRadioButton >( client, "range_frame" )->isChecked() );
    QVERIFY( find< QRadioButton >( file, "range_all" )->isChecked() );
}

/*-------------------------------------------------------------------*/
//! the heatmaps in the file, chosen by their names (D3)
void
TestHeatmapWindow::names()
{
    HeatmapPanel panel( M_main_data, Options::HEATMAP_FILE );
    QSignalSpy spy( &panel, &HeatmapPanel::configured );
    QComboBox * name = find< QComboBox >( panel, "name" );
    QCOMPARE( items_of( name ), QStringList( { "whole", "frame", "numbers", "empty" } ) );
    QCOMPARE( name->currentText(), QString( "whole" ) );

    choose( name, 1 );
    QCOMPARE( name->currentText(), QString( "frame" ) );
    QCOMPARE( file_options().name_, std::string( "frame" ) );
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
    file_options().is_shown_ = false;
    QVERIFY2( M_main_data.openHeatmap( path, &error ), error.c_str() );
    panel.updateState();
    QCOMPARE( items_of( name ), QStringList( { "other", "frame" } ) );
    QCOMPARE( name->currentText(), QString( "frame" ) );
    QVERIFY( find< QCheckBox >( panel, "show" )->isChecked() );
    QCOMPARE( spy.count(), 1 );
}

/*-------------------------------------------------------------------*/
//! which heatmap is drawn in each frame, and the range of its colors
void
TestHeatmapWindow::states()
{
    HeatmapPanel panel( M_main_data, Options::HEATMAP_FILE );
    QCOMPARE( text( panel, "state" ), QString( "The heatmap of the whole game." ) );
    QCOMPARE( text( panel, "range_state" ), QString( "Now: 0 to 6" ) );

    choose( find< QComboBox >( panel, "name" ), 1 );
    QCOMPARE( text( panel, "state" ), QString( "The heatmap of 1." ) );
    QCOMPARE( text( panel, "range_state" ), QString( "Now: -1 to 3" ) );

    // the cycle 4 has no heatmap
    M_main_data.setViewDataIndex( 2 );
    panel.updateState();
    QCOMPARE( text( panel, "state" ), QString( "No heatmap in this frame." ) );
    QCOMPARE( text( panel, "range_state" ), QString( "Now: -" ) );
    find< QCheckBox >( panel, "keep_last" )->click();
    QCOMPARE( text( panel, "state" ), QString( "The last one is kept: the heatmap of 2." ) );

    find< QCheckBox >( panel, "show" )->click();
    QVERIFY( ! file_options().is_shown_ );
    QCOMPARE( text( panel, "state" ), QString( "Not shown." ) );
}

/*-------------------------------------------------------------------*/
//! the heatmaps in the cycle of the debug log of the agent selected that the
//! window of the debug messages has read, and why none is drawn
//! (docs/plan/2026-12-25-00_heatmap.md 4.4, D12 to D14)
void
TestHeatmapWindow::debugLogs()
{
    Options & opt = Options::instance();
    QTemporaryDir dir;
    const std::string path = dir.path().toStdString();
    QVERIFY( write_log( dir, "Test-7.log",
                        "1,0 262144 h value 1 1 0 0 1 1 0 5 v 5\n"
                        "1,0 262144 h whole 1 1 0 0 1 1 0 7 v 7\n"
                        "1,0 262144 h value 1 1 0 0 1 1 0 6 v 6\n"
                        "1,0 262144 h none 1 1 0 0 1 1 nan nan v nan\n"
                        "1,0 262144 h broken 1 1 0 0 1 1 0 1 v 1 2\n"
                        "2,0 262144 h other 1 1 0 0 1 1 0 8 v 8\n"
                        "4,0 1 M no heatmap\n" ) );
    QVERIFY( write_log( dir, "Test-8.log", "1,0 1 M message\n" ) );

    HeatmapPanel panel( M_main_data, Options::HEATMAP_DEBUG_LOG );
    HeatmapPanel of_file( M_main_data, Options::HEATMAP_FILE );
    QComboBox * name = find< QComboBox >( panel, "name" );
    QCOMPARE( text( panel, "state" ), QString( "Select the player or the coach whose debug log has the heatmaps." ) );

    opt.setSelectedNumber( rcsc::LEFT, 7 );
    panel.updateState();
    QCOMPARE( text( panel, "state" ), QString( "The window of the debug messages has not read the debug log of left 7." ) );
    // opened, and not read yet
    QVERIFY( M_main_data.setDebugLogDir( "Test", rcsc::LEFT, 7, path ) );
    panel.updateState();
    QCOMPARE( name->count(), 0 );
    QCOMPARE( text( panel, "state" ), QString( "The window of the debug messages has not read the debug log of left 7." ) );

    // the first name is chosen when a cycle is read
    QVERIFY( M_main_data.seekDebugLogData( 7, rcsc::GameTime( 1, 0 ) ) );
    panel.updateState();
    QCOMPARE( items_of( name ), QStringList( { "value", "whole", "none", "broken" } ) );
    QCOMPARE( name->currentText(), QString( "value" ) );
    QCOMPARE( text( panel, "state" ), QString( "The heatmap of 1, by left 7." ) );
    // the last one of the name
    QCOMPARE( text( panel, "range_state" ), QString( "Now: 0 to 6" ) );
    choose( name, 1 );
    QCOMPARE( log_options().name_, std::string( "whole" ) );
    QCOMPARE( text( panel, "range_state" ), QString( "Now: 0 to 7" ) );

    // another frame: not followed without the synchronization
    M_main_data.setViewDataIndex( 1 );
    panel.updateState();
    QCOMPARE( text( panel, "state" ), QString( "The window of the debug messages has read 1, not this frame.\n"
                                               "Synchronize it with the field." ) );
    QCOMPARE( text( panel, "range_state" ), QString( "Now: -" ) );

    // the next cycle: another list. The name chosen is kept.
    QVERIFY( M_main_data.incrementDebugLogCycle( 7 ) );
    panel.updateState();
    QCOMPARE( items_of( name ), QStringList( "other" ) );
    QCOMPARE( name->currentIndex(), -1 );
    QCOMPARE( log_options().name_, std::string( "whole" ) );
    QCOMPARE( text( panel, "state" ), QString( "No heatmap \"whole\" of left 7 in 2." ) );
    // no heatmap in the cycle
    QVERIFY( M_main_data.seekDebugLogData( 7, rcsc::GameTime( 4, 0 ) ) );
    M_main_data.setViewDataIndex( 2 );
    panel.updateState();
    QCOMPARE( name->count(), 0 );
    QCOMPARE( text( panel, "state" ), QString( "No heatmap of left 7 in 4, which the window of the debug messages has read." ) );

    // back to the cycle that has the name
    QVERIFY( M_main_data.seekDebugLogData( 7, rcsc::GameTime( 1, 0 ) ) );
    M_main_data.setViewDataIndex( 0 );
    panel.updateState();
    QCOMPARE( name->currentText(), QString( "whole" ) );
    QCOMPARE( text( panel, "state" ), QString( "The heatmap of 1, by left 7." ) );

    // the level, the button to show it, no value, and broken data
    M_main_data.setDebugLogLevel( 262144, false );
    panel.updateState();
    QCOMPARE( text( panel, "state" ), QString( "Its level is off in the window of the debug messages." ) );
    QCOMPARE( text( panel, "range_state" ), QString( "Now: -" ) );
    M_main_data.setDebugLogLevel( 262144, true );
    find< QCheckBox >( panel, "show" )->click();
    QCOMPARE( text( panel, "state" ), QString( "Not shown." ) );
    find< QCheckBox >( panel, "show" )->click();
    choose( name, 2 );
    QCOMPARE( text( panel, "state" ), QString( "No cell of it has a value." ) );
    choose( name, 3 );
    QCOMPARE( text( panel, "state" ), QString( "The data of this heatmap are broken." ) );
    choose( name, 1 );

    // the other agents: a log without a heatmap, and no log
    opt.setSelectedNumber( rcsc::LEFT, 8 );
    QVERIFY( M_main_data.setDebugLogDir( "Test", rcsc::LEFT, 8, path ) );
    QVERIFY( M_main_data.seekDebugLogData( 8, rcsc::GameTime( 1, 0 ) ) );
    panel.updateState();
    QCOMPARE( name->count(), 0 );
    QCOMPARE( text( panel, "state" ), QString( "No heatmap of left 8 in 1, which the window of the debug messages has read." ) );
    opt.setSelectedNumber( rcsc::RIGHT, 12 );
    panel.updateState();
    QCOMPARE( text( panel, "state" ), QString( "The window of the debug messages has not read the debug log of right coach." ) );

    // the logs are closed (D15)
    opt.setSelectedNumber( rcsc::LEFT, 7 );
    M_main_data.clearDebugLog();
    panel.updateState();
    QCOMPARE( name->count(), 0 );
    QCOMPARE( text( panel, "state" ), QString( "The window of the debug messages has not read the debug log of left 7." ) );
    QCOMPARE( log_options().name_, std::string( "whole" ) );

    // those of the file are not changed by the logs and the agent
    of_file.updateState();
    QCOMPARE( items_of( find< QComboBox >( of_file, "name" ) ), QStringList( { "whole", "frame", "numbers", "empty" } ) );
    QCOMPARE( file_options().name_, std::string( "whole" ) );
    QCOMPARE( text( of_file, "state" ), QString( "The heatmap of the whole game." ) );
}

/*-------------------------------------------------------------------*/
//! what is chosen when a cycle of a debug log is read: the first one in
//! the cycle, if none is chosen (docs/plan/2026-12-25-00_heatmap.md 4.4)
void
TestHeatmapWindow::choiceByDebugLog()
{
    QTemporaryDir dir;
    const std::string path = dir.path().toStdString();
    QVERIFY( write_log( dir, "Test-7.log",
                        "1,0 1 M message\n"
                        "2,0 262144 h first 1 1 0 0 1 1 0 5 v 5\n"
                        "2,0 262144 h second 1 1 0 0 1 1 0 7 v 7\n" ) );
    QVERIFY( write_log( dir, "Test-8.log",
                        "1,0 262144 h eighth 1 1 0 0 1 1 0 3 v 3\n"
                        "2,0 1 M message\n" ) );

    MainData main_data;
    const auto chosen = []() { return QString::fromStdString( log_options().name_ ); };
    log_options().is_shown_ = false;

    // opened, and a cycle without a heatmap read
    QVERIFY( main_data.setDebugLogDir( "Test", rcsc::LEFT, 7, path ) );
    QCOMPARE( chosen(), QString() );
    QVERIFY( main_data.seekDebugLogData( 7, rcsc::GameTime( 1, 0 ) ) );
    QCOMPARE( chosen(), QString() );
    // the first one, but it is not shown against the choice of the user
    QVERIFY( main_data.incrementDebugLogCycle( 7 ) );
    QCOMPARE( chosen(), QString( "first" ) );
    QVERIFY( ! log_options().is_shown_ );

    // the choice is kept: another cycle, another agent, the logs closed
    log_options().name_ = "second";
    QVERIFY( main_data.decrementDebugLogCycle( 7 ) );
    QVERIFY( main_data.incrementDebugLogCycle( 7 ) );
    QCOMPARE( chosen(), QString( "second" ) );
    QVERIFY( main_data.setDebugLogDir( "Test", rcsc::LEFT, 8, path ) );
    QVERIFY( main_data.seekDebugLogData( 8, rcsc::GameTime( 1, 0 ) ) );
    QCOMPARE( chosen(), QString( "second" ) );
    main_data.clearDebugLog();
    QCOMPARE( chosen(), QString( "second" ) );
    log_options().name_.clear();
    QVERIFY( main_data.setDebugLogDir( "Test", rcsc::LEFT, 8, path ) );
    QVERIFY( main_data.seekDebugLogData( 8, rcsc::GameTime( 1, 0 ) ) );
    QCOMPARE( chosen(), QString( "eighth" ) );
    // chosen when the window moves to the previous cycle too
    log_options().name_.clear();
    QVERIFY( main_data.seekDebugLogData( 8, rcsc::GameTime( 2, 0 ) ) );
    QCOMPARE( chosen(), QString() );
    QVERIFY( main_data.decrementDebugLogCycle( 8 ) );
    QCOMPARE( chosen(), QString( "eighth" ) );

    // the options of the file and of the logs are independent (D11)
    QCOMPARE( file_options().name_, std::string( "whole" ) );
    QVERIFY( file_options().is_shown_ );
    std::string error;
    file_options().name_ = "first";
    QVERIFY( main_data.openHeatmap( HEATMAPS, &error ) );
    QCOMPARE( file_options().name_, std::string( "whole" ) );
    QCOMPARE( chosen(), QString( "eighth" ) );
    QVERIFY( ! log_options().is_shown_ );

    // another game log: the cycles read of the debug logs are removed (D15)
    Options::instance().setSelectedNumber( rcsc::LEFT, 8 );
    QCOMPARE( main_data.getHeatmapNames( Options::HEATMAP_DEBUG_LOG ), std::vector< std::string >( { "eighth" } ) );
    QVERIFY( main_data.openRCG( LOG ) );
    QVERIFY( main_data.getHeatmapNames( Options::HEATMAP_DEBUG_LOG ).empty() );
    QCOMPARE( main_data.getHeatmapNames( Options::HEATMAP_FILE ).size(), std::size_t( 4 ) );
}

/*-------------------------------------------------------------------*/
//! the heatmaps received from the debug client of the agent selected: that
//! of the frame shown, without the synchronization, and why none is drawn
//! (docs/plan/2026-12-25-00_heatmap.md 4.5, S42, S44, S45)
void
TestHeatmapWindow::debugClients()
{
    Options & opt = Options::instance();
    MainData main_data;
    QVERIFY( main_data.openRCG( LOG ) );
    main_data.setViewDataIndex( 0 );
    HeatmapPanel panel( main_data, Options::HEATMAP_DEBUG_CLIENT );
    QComboBox * name = find< QComboBox >( panel, "name" );
    QCOMPARE( text( panel, "state" ), QString( "Select the player or the coach whose debug client sends the heatmaps." ) );
    opt.setSelectedNumber( rcsc::LEFT, 7 );
    panel.updateState();
    QCOMPARE( text( panel, "state" ), QString( "No heatmap has been received from left 7." ) );
    QCOMPARE( name->count(), 0 );

    // the first name received is chosen (S44)
    receive_heatmap( main_data, "1,0", "l 7", "value 1 1 0 0 1 1 0 5 v 5" );
    receive_heatmap( main_data, "1,0", "l 7", "whole 1 1 0 0 1 1 0 7 v 7" );
    receive_heatmap( main_data, "1,0", "l 7", "none 1 1 0 0 1 1 nan nan v nan" );
    receive_heatmap( main_data, "1,0", "l 7", "broken 1 1 0 0 1 1 0 1 v 1" );
    receive_heatmap( main_data, "2,0", "l 7", "value 1 1 0 0 1 1 0 6 v 6" );
    // only the data of the first one of a name are checked (S20)
    receive_heatmap( main_data, "2,0", "l 7", "broken 1 1 0 0 1 1 0 1 v 1 2" );
    panel.updateState();
    QCOMPARE( items_of( name ), QStringList( { "value", "whole", "none", "broken" } ) );
    QCOMPARE( name->currentText(), QString( "value" ) );
    QCOMPARE( client_options().name_, std::string( "value" ) );
    QCOMPARE( text( panel, "state" ), QString( "The heatmap of 1, by left 7." ) );
    // the range of the frame by default, and that of all the frames (S45)
    QCOMPARE( text( panel, "range_state" ), QString( "Now: 0 to 5" ) );
    find< QRadioButton >( panel, "range_all" )->click();
    QCOMPARE( text( panel, "range_state" ), QString( "Now: 0 to 6" ) );
    find< QRadioButton >( panel, "range_frame" )->click();

    // the frames are followed without the synchronization (S42)
    main_data.setViewDataIndex( 1 );
    panel.updateState();
    QCOMPARE( text( panel, "state" ), QString( "The heatmap of 2, by left 7." ) );
    QCOMPARE( text( panel, "range_state" ), QString( "Now: 0 to 6" ) );
    choose( name, 1 );
    QCOMPARE( client_options().name_, std::string( "whole" ) );
    QCOMPARE( text( panel, "state" ), QString( "No heatmap \"whole\" of left 7 in 2." ) );
    QCOMPARE( text( panel, "range_state" ), QString( "Now: -" ) );
    find< QCheckBox >( panel, "keep_last" )->click();
    QCOMPARE( text( panel, "state" ), QString( "The last one is kept: the heatmap of 1, by left 7." ) );
    find< QCheckBox >( panel, "keep_last" )->click();

    // no value, broken data, and the button to show it
    choose( name, 2 );
    QCOMPARE( text( panel, "state" ), QString( "No cell of \"none\" of left 7 has a value." ) );
    choose( name, 3 );
    QCOMPARE( text( panel, "state" ), QString( "The data of this heatmap are broken." ) );
    find< QCheckBox >( panel, "show" )->click();
    QCOMPARE( text( panel, "state" ), QString( "Not shown." ) );
    find< QCheckBox >( panel, "show" )->click();
    choose( name, 0 );

    // received while the frame is shown
    main_data.setViewDataIndex( 2 );
    panel.updateState();
    QCOMPARE( text( panel, "state" ), QString( "No heatmap \"value\" of left 7 in 4." ) );
    receive_heatmap( main_data, "4,0", "l 7", "value 1 1 0 0 1 1 0 2 v 2" );
    panel.updateState();
    QCOMPARE( text( panel, "state" ), QString( "The heatmap of 4, by left 7." ) );
    QCOMPARE( text( panel, "range_state" ), QString( "Now: 0 to 2" ) );

    // another agent: its own names. The name chosen is kept.
    receive_heatmap( main_data, "4,0", "r 12", "coach 1 1 0 0 1 1 0 1 v 1" );
    opt.setSelectedNumber( rcsc::RIGHT, 12 );
    panel.updateState();
    QCOMPARE( items_of( name ), QStringList( "coach" ) );
    QCOMPARE( name->currentIndex(), -1 );
    QCOMPARE( text( panel, "state" ), QString( "No heatmap \"value\" has been received from right coach." ) );
    choose( name, 0 );
    QCOMPARE( text( panel, "state" ), QString( "The heatmap of 4, by right coach." ) );
    opt.setSelectedNumber( rcsc::RIGHT, 7 );
    panel.updateState();
    QCOMPARE( name->count(), 0 );
    QCOMPARE( text( panel, "state" ), QString( "No heatmap has been received from right 7." ) );
    QCOMPARE( main_data.getHeatmapNames( Options::HEATMAP_DEBUG_CLIENT ), std::vector< std::string >() );

    // another game log, or the connection to a server: they are removed
    opt.setSelectedNumber( rcsc::LEFT, 7 );
    QVERIFY( main_data.openRCG( LOG ) );
    panel.updateState();
    QCOMPARE( name->count(), 0 );
    QCOMPARE( text( panel, "state" ), QString( "No heatmap has been received from left 7." ) );
    QCOMPARE( client_options().name_, std::string( "coach" ) );

    // the others are not changed (D11)
    QCOMPARE( file_options().name_, std::string( "whole" ) );
    QCOMPARE( log_options().name_, std::string() );
    QVERIFY( file_options().is_shown_ && log_options().is_shown_ );
}

/*-------------------------------------------------------------------*/
void
TestHeatmapWindow::options_data()
{
    QTest::addColumn< int >( "source" );
    QTest::newRow( "file" ) << int( Options::HEATMAP_FILE );
    QTest::newRow( "debug log" ) << int( Options::HEATMAP_DEBUG_LOG );
    QTest::newRow( "debug client" ) << int( Options::HEATMAP_DEBUG_CLIENT );
}

/*-------------------------------------------------------------------*/
//! the check boxes and the colors: the options are changed at once, and the
//! field is drawn again. Those of the other sources are not changed (D11).
void
TestHeatmapWindow::options()
{
    QFETCH( int, source );

    Options::HeatmapOptions & opt = Options::instance().getHeatmapOptions( static_cast< Options::HeatmapSource >( source ) );
    // those of the other sources before
    std::vector< Options::HeatmapOptions * > others;
    for ( const Options::HeatmapSource s : Options::HEATMAP_SOURCES )
    {
        if ( s != source ) others.push_back( &Options::instance().getHeatmapOptions( s ) );
    }
    QCOMPARE( others.size(), std::size_t( 2 ) );
    const Options::HeatmapOptions & other = *others.front();
    const Options::HeatmapOptions & another = *others.back();
    HeatmapPanel panel( M_main_data, static_cast< Options::HeatmapSource >( source ) );
    QSignalSpy spy( &panel, &HeatmapPanel::configured );
    int count = 0;

    const struct {
        const char * name_;
        bool Options::HeatmapOptions::* option_;
    } checks[] = {
        { "show", &Options::HeatmapOptions::is_shown_ },
        { "keep_last", &Options::HeatmapOptions::keeps_last_ },
        { "smooth", &Options::HeatmapOptions::is_smooth_ },
        { "legend", &Options::HeatmapOptions::has_legend_ },
        { "border", &Options::HeatmapOptions::has_border_ },
        { "values", &Options::HeatmapOptions::has_values_ },
        { "numbers", &Options::HeatmapOptions::has_numbers_ },
    };
    for ( const auto & c : checks )
    {
        // a heatmap of a debug log is drawn only in the frame of its time (D12)
        if ( source == Options::HEATMAP_DEBUG_LOG
             && c.option_ == &Options::HeatmapOptions::keeps_last_ )
        {
            QVERIFY( ! panel.findChild< QCheckBox * >( c.name_ ) );
            continue;
        }
        QCheckBox * check = find< QCheckBox >( panel, c.name_ );
        for ( int i = 0; i < 2; ++i )
        {
            const bool before = opt.*c.option_;
            const bool other_before = other.*c.option_;
            const bool another_before = another.*c.option_;
            QVERIFY2( check->isChecked() == before, c.name_ );
            check->click();
            QVERIFY2( opt.*c.option_ == ! before, c.name_ );
            QVERIFY2( other.*c.option_ == other_before, c.name_ );
            QVERIFY2( another.*c.option_ == another_before, c.name_ );
            QCOMPARE( spy.count(), ++count );
        }
    }

    QComboBox * colors = find< QComboBox >( panel, "colors" );
    QCOMPARE( colors->count(), 4 );
    QCOMPARE( colors->currentIndex(), 0 );
    const char * const names[] = { "inferno", "thermo", "red", "blue-red" };
    for ( int i = 1; i < 4; ++i )
    {
        choose( colors, i );
        QCOMPARE( opt.colorsName(), std::string( names[i] ) );
        QCOMPARE( spy.count(), ++count );
        // no low value to be faded in the colors of the both signs
        QCOMPARE( find< QSpinBox >( panel, "fade" )->isEnabled(), i != 3 );
    }
    QCOMPARE( text( panel, "range_state" ), QString( source == Options::HEATMAP_FILE ? "Now: -6 to 6" : "Now: -" ) );

    find< QSpinBox >( panel, "decimals" )->setValue( 5 );
    QCOMPARE( opt.decimals_, 5 );
    QCOMPARE( spy.count(), ++count );

    for ( const Options::HeatmapOptions * o : others )
    {
        QCOMPARE( o->colorsName(), std::string( "inferno" ) );
        QCOMPARE( o->decimals_, 3 );
    }
}

/*-------------------------------------------------------------------*/
//! the slider and the spin box of the same value
void
TestHeatmapWindow::percentages()
{
    Options::HeatmapOptions & opt = file_options();
    opt.opacity_ = 0.123;
    HeatmapPanel panel( M_main_data, Options::HEATMAP_FILE );
    QSignalSpy spy( &panel, &HeatmapPanel::configured );
    QSpinBox * opacity = find< QSpinBox >( panel, "opacity" );
    QSlider * opacity_slider = find< QSlider >( panel, "opacity_slider" );
    QCOMPARE( opacity->value(), 12 );
    QCOMPARE( opacity_slider->value(), 12 );
    QCOMPARE( opt.opacity_, 0.123 ); // not rounded until it is changed here

    opacity->setValue( 50 );
    QCOMPARE( opacity_slider->value(), 50 );
    QCOMPARE( opt.opacity_, 0.5 );
    QCOMPARE( spy.count(), 1 );
    opacity_slider->setValue( 70 );
    QCOMPARE( opacity->value(), 70 );
    QCOMPARE( opt.opacity_, 0.7 );
    QCOMPARE( spy.count(), 2 );

    find< QSlider >( panel, "fade_slider" )->setValue( 0 );
    QCOMPARE( find< QSpinBox >( panel, "fade" )->value(), 0 );
    QCOMPARE( opt.fade_, 0.0 );
    QCOMPARE( opt.opacity_, 0.7 );
    QCOMPARE( spy.count(), 3 );
}

/*-------------------------------------------------------------------*/
void
TestHeatmapWindow::ranges()
{
    Options::HeatmapOptions & opt = file_options();
    opt.name_ = "frame";
    HeatmapPanel panel( M_main_data, Options::HEATMAP_FILE );
    QSignalSpy spy( &panel, &HeatmapPanel::configured );
    QLineEdit * min = find< QLineEdit >( panel, "min" );
    QLineEdit * max = find< QLineEdit >( panel, "max" );
    QVERIFY( find< QRadioButton >( panel, "range_all" )->isChecked() );
    QVERIFY( ! min->isEnabled() && ! max->isEnabled() );

    find< QRadioButton >( panel, "range_frame" )->click();
    QCOMPARE( opt.range_, Options::HEATMAP_RANGE_FRAME );
    QCOMPARE( text( panel, "range_state" ), QString( "Now: -1 to 1" ) );
    QCOMPARE( spy.count(), 1 );

    find< QRadioButton >( panel, "range_fixed" )->click();
    QCOMPARE( opt.range_, Options::HEATMAP_RANGE_FIXED );
    QCOMPARE( text( panel, "range_state" ), QString( "Now: 0 to 1" ) );
    QVERIFY( min->isEnabled() && max->isEnabled() );
    QVERIFY( ! find< QPushButton >( panel, "now" )->isEnabled() );

    max->selectAll();
    QTest::keyClicks( max, "2.5e1" );
    QCOMPARE( opt.fixed_max_, 25.0 );
    min->selectAll();
    QTest::keyClicks( min, "-3" );
    QCOMPARE( opt.fixed_min_, -3.0 );
    QCOMPARE( text( panel, "range_state" ), QString( "Now: -3 to 25" ) );

    find< QRadioButton >( panel, "range_all" )->click();
    QCOMPARE( opt.range_, Options::HEATMAP_RANGE_ALL );
    QCOMPARE( text( panel, "range_state" ), QString( "Now: -1 to 3" ) );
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

    Options::HeatmapOptions & opt = file_options();
    opt.range_ = Options::HEATMAP_RANGE_FIXED;
    opt.fixed_min_ = 10.0;
    opt.fixed_max_ = 20.0;
    HeatmapPanel panel( M_main_data, Options::HEATMAP_FILE );
    const auto type = [&]( const char * name, const QString & value ) {
        QLineEdit * edit = find< QLineEdit >( panel, name );
        edit->selectAll();
        QTest::keyClick( edit, Qt::Key_Delete );
        QTest::keyClicks( edit, value );
    };
    type( "min", min );
    type( "max", max );
    QCOMPARE( text( panel, "range_state" ), error );
    QVERIFY( opt.fixed_min_ < opt.fixed_max_ );
    QVERIFY( std::isfinite( opt.fixed_min_ ) && std::isfinite( opt.fixed_max_ ) );

    // not an error while the fixed range is not used
    find< QRadioButton >( panel, "range_all" )->click();
    QCOMPARE( text( panel, "range_state" ), QString( "Now: 0 to 6" ) );
}

/*-------------------------------------------------------------------*/
//! the button to take the range used now as the fixed one
void
TestHeatmapWindow::rangeNow()
{
    Options::HeatmapOptions & opt = file_options();
    opt.name_ = "frame";
    opt.range_ = Options::HEATMAP_RANGE_FRAME;
    HeatmapPanel panel( M_main_data, Options::HEATMAP_FILE );
    find< QPushButton >( panel, "now" )->click();
    QVERIFY( find< QRadioButton >( panel, "range_fixed" )->isChecked() );
    QCOMPARE( opt.range_, Options::HEATMAP_RANGE_FIXED );
    QCOMPARE( opt.fixed_min_, -1.0 );
    QCOMPARE( opt.fixed_max_, 1.0 );
    QCOMPARE( find< QLineEdit >( panel, "min" )->text(), QString( "-1" ) );

    // kept in the other frames
    M_main_data.setViewDataIndex( 1 );
    panel.updateState();
    QCOMPARE( text( panel, "range_state" ), QString( "Now: -1 to 1" ) );
}

/*-------------------------------------------------------------------*/
//! a tab for each source: the file, the debug logs and the debug clients (D11)
void
TestHeatmapWindow::tabs()
{
    QTemporaryDir dir;
    QVERIFY( write_log( dir, "Test-7.log", "1,0 262144 h value 1 1 0 0 1 1 0 5 v 5\n" ) );
    const std::string path = dir.path().toStdString();

    MainData main_data;
    QVERIFY( main_data.openRCG( LOG ) );
    main_data.setViewDataIndex( 0 );
    std::string error;
    QVERIFY2( main_data.openHeatmap( HEATMAPS, &error ), error.c_str() );
    HeatmapWindow window( main_data );
    QTabWidget * tab = find< QTabWidget >( window, "sources" );
    QCOMPARE( tab->count(), 3 );
    QCOMPARE( tab->tabText( 0 ), QString( "File" ) );
    QCOMPARE( tab->tabText( 1 ), QString( "Debug Log" ) );
    QCOMPARE( tab->tabText( 2 ), QString( "Debug Client" ) );
    QCOMPARE( tab->currentIndex(), 0 );
    HeatmapPanel * file = find< HeatmapPanel >( window, "file" );
    HeatmapPanel * log = find< HeatmapPanel >( window, "debug_log" );
    HeatmapPanel * client = find< HeatmapPanel >( window, "debug_client" );
    QVERIFY( tab->widget( 0 ) == file && tab->widget( 1 ) == log && tab->widget( 2 ) == client );

    // all the tabs are updated and tell the changes
    QSignalSpy configured( &window, &HeatmapWindow::configured );
    QSignalSpy open_requested( &window, &HeatmapWindow::openRequested );
    QVERIFY( main_data.setDebugLogDir( "Test", rcsc::LEFT, 7, path ) );
    QVERIFY( main_data.seekDebugLogData( 7, rcsc::GameTime( 1, 0 ) ) );
    receive_heatmap( main_data, "1,0", "l 7", "value 1 1 0 0 1 1 0 5 v 5" );
    file_options().name_ = "frame";
    Options::instance().setSelectedNumber( rcsc::LEFT, 7 );
    window.updateState();
    QCOMPARE( text( *file, "state" ), QString( "The heatmap of 1." ) );
    QCOMPARE( text( *log, "state" ), QString( "The heatmap of 1, by left 7." ) );
    QCOMPARE( text( *client, "state" ), QString( "The heatmap of 1, by left 7." ) );
    find< QCheckBox >( *file, "legend" )->click();
    QCOMPARE( configured.count(), 1 );
    find< QCheckBox >( *log, "border" )->click();
    QCOMPARE( configured.count(), 2 );
    find< QCheckBox >( *client, "values" )->click();
    QCOMPARE( configured.count(), 3 );
    find< QPushButton >( *file, "open" )->click();
    QCOMPARE( open_requested.count(), 1 );

    // the first tab that has a heatmap is shown at first
    const auto first_tab = [this]( const MainData & data ) {
        return find< QTabWidget >( *std::make_unique< HeatmapWindow >( data ), "sources" )->currentIndex();
    };
    MainData empty;
    QCOMPARE( first_tab( empty ), 0 );
    receive_heatmap( empty, "1,0", "l 7", "value 1 1 0 0 1 1 0 5 v 5" );
    QCOMPARE( first_tab( empty ), 2 );
    QVERIFY( empty.setDebugLogDir( "Test", rcsc::LEFT, 7, path ) );
    QVERIFY( empty.seekDebugLogData( 7, rcsc::GameTime( 1, 0 ) ) );
    QCOMPARE( first_tab( empty ), 1 );
}

/*-------------------------------------------------------------------*/
//! only the settings changed are written, when the window is closed (S25)
void
TestHeatmapWindow::settings()
{
    QVERIFY( write_settings( "[HeatmapFile]\nfade=0.5\n\n[Other]\nkey=1\n" ) );
    {
        HeatmapWindow window( M_main_data );
        HeatmapPanel & panel = *find< HeatmapPanel >( window, "file" );
        window.show();
        window.close();
        QCOMPARE( saved_settings( "HeatmapFile" ), QStringList( "fade=0.5" ) );

        window.show();
        choose( find< QComboBox >( panel, "colors" ), 1 );
        choose( find< QComboBox >( panel, "name" ), 1 );
        find< QCheckBox >( panel, "legend" )->click();
        find< QCheckBox >( panel, "show" )->click();
        QCOMPARE( saved_settings( "HeatmapFile" ), QStringList( "fade=0.5" ) );
        window.close();
        QCOMPARE( saved_settings( "HeatmapFile" ), QStringList( { "colors=thermo", "fade=0.5", "legend=false" } ) );

        // all the others
        window.show();
        find< QSpinBox >( panel, "opacity" )->setValue( 55 );
        find< QSpinBox >( panel, "fade" )->setValue( 10 );
        find< QCheckBox >( panel, "smooth" )->click();
        find< QCheckBox >( panel, "keep_last" )->click();
        find< QCheckBox >( panel, "border" )->click();
        find< QCheckBox >( panel, "values" )->click();
        find< QCheckBox >( panel, "numbers" )->click();
        find< QSpinBox >( panel, "decimals" )->setValue( 1 );
        file_options().fixed_min_ = -0.1;
        file_options().fixed_max_ = 12.5;
        find< QRadioButton >( panel, "range_fixed" )->click();
        // without closing it: written when it is destroyed
    }
    const QStringList all = { "border=false", "colors=thermo", "decimals=1", "fade=0.1", "fixed_range=-0.1,12.5",
                              "keep_last=true", "legend=false", "numbers=true", "opacity=0.55", "range=fixed",
                              "smooth=true", "values=true" };
    QCOMPARE( saved_settings( "HeatmapFile" ), all );
    QCOMPARE( saved_settings( "HeatmapDebugLog" ), QStringList() );
    QCOMPARE( saved_settings( "Other" ), QStringList( "key=1" ) );

    // read again
    file_options() = Options::HeatmapOptions();
    file_options().name_ = "whole";
    HeatmapSettings::read();
    const Options::HeatmapOptions & opt = file_options();
    QCOMPARE( opt.colors_, Options::HEATMAP_THERMO );
    QCOMPARE( opt.opacity_, 0.55 );
    QCOMPARE( opt.fade_, 0.1 );
    QVERIFY( opt.is_smooth_ );
    QCOMPARE( opt.range_, Options::HEATMAP_RANGE_FIXED );
    QCOMPARE( opt.fixed_min_, -0.1 );
    QCOMPARE( opt.fixed_max_, 12.5 );
    QVERIFY( opt.keeps_last_ );
    QVERIFY( ! opt.has_legend_ );
    QVERIFY( ! opt.has_border_ );
    QVERIFY( opt.has_values_ );
    QVERIFY( opt.has_numbers_ );
    QCOMPARE( opt.decimals_, 1 );
    QCOMPARE( opt.name_, std::string( "whole" ) );
    QVERIFY( opt.is_shown_ );
}

/*-------------------------------------------------------------------*/
//! the settings of the debug logs, in their own group: written also when another tab is shown
void
TestHeatmapWindow::settingsOfDebugLog()
{
    HeatmapWindow window( M_main_data );
    HeatmapPanel & panel = *find< HeatmapPanel >( window, "debug_log" );
    QTabWidget * tab = find< QTabWidget >( window, "sources" );
    window.show();
    tab->setCurrentIndex( 1 );
    choose( find< QComboBox >( panel, "colors" ), 2 );
    QCOMPARE( saved_settings( "HeatmapDebugLog" ), QStringList() );
    tab->setCurrentIndex( 0 );
    QCOMPARE( saved_settings( "HeatmapDebugLog" ), QStringList( "colors=red" ) );
    tab->setCurrentIndex( 1 );
    find< QSpinBox >( panel, "opacity" )->setValue( 30 );
    window.close();
    QCOMPARE( saved_settings( "HeatmapDebugLog" ), QStringList( { "colors=red", "opacity=0.3" } ) );
    QCOMPARE( saved_settings( "HeatmapFile" ), QStringList() );

    log_options() = Options::HeatmapOptions();
    HeatmapSettings::read();
    QCOMPARE( log_options().colors_, Options::HEATMAP_RED );
    QCOMPARE( log_options().opacity_, 0.3 );
    QCOMPARE( file_options().colors_, Options::HEATMAP_INFERNO );
    QCOMPARE( file_options().opacity_, 0.8 );

    // the options that the debug logs do not use, written by hand (D12, D14)
    QVERIFY( write_settings( "[HeatmapDebugLog]\nrange=all\nkeep_last=true\n"
                             "[HeatmapFile]\nrange=frame\nkeep_last=true\n" ) );
    HeatmapSettings::read();
    QCOMPARE( log_options().range_, Options::HEATMAP_RANGE_FRAME );
    QVERIFY( ! log_options().keeps_last_ );
    QCOMPARE( file_options().range_, Options::HEATMAP_RANGE_FRAME );
    QVERIFY( file_options().keeps_last_ );
    QVERIFY( write_settings( "[HeatmapDebugLog]\nrange=fixed\n" ) );
    HeatmapSettings::read();
    QCOMPARE( log_options().range_, Options::HEATMAP_RANGE_FIXED );
}

/*-------------------------------------------------------------------*/
//! the settings of the debug clients, in their own group. They may keep the
//! last one and use the range of all the frames (S45).
void
TestHeatmapWindow::settingsOfDebugClient()
{
    {
        HeatmapWindow window( M_main_data );
        HeatmapPanel & panel = *find< HeatmapPanel >( window, "debug_client" );
        window.show();
        find< QTabWidget >( window, "sources" )->setCurrentIndex( 2 );
        choose( find< QComboBox >( panel, "colors" ), 3 );
        find< QCheckBox >( panel, "keep_last" )->click();
        find< QRadioButton >( panel, "range_all" )->click();
        window.close();
    }
    QCOMPARE( saved_settings( "HeatmapDebugClient" ), QStringList( { "colors=blue-red", "keep_last=true", "range=all" } ) );
    QCOMPARE( saved_settings( "HeatmapDebugLog" ), QStringList() );
    QCOMPARE( saved_settings( "HeatmapFile" ), QStringList() );

    client_options() = default_client_options();
    HeatmapSettings::read();
    QCOMPARE( client_options().colors_, Options::HEATMAP_BLUE_RED );
    QVERIFY( client_options().keeps_last_ );
    QCOMPARE( client_options().range_, Options::HEATMAP_RANGE_ALL );
    QCOMPARE( file_options().colors_, Options::HEATMAP_INFERNO );
    QCOMPARE( log_options().colors_, Options::HEATMAP_INFERNO );

    // the range of the frame by default, which is not written
    QVERIFY( write_settings( "[HeatmapDebugClient]\nopacity=0.4\n" ) );
    client_options() = default_client_options();
    HeatmapSettings::read();
    QCOMPARE( client_options().range_, Options::HEATMAP_RANGE_FRAME );
    QCOMPARE( client_options().opacity_, 0.4 );
    {
        HeatmapWindow window( M_main_data );
        window.show();
        find< QSpinBox >( *find< HeatmapPanel >( window, "debug_client" ), "decimals" )->setValue( 2 );
        window.close();
    }
    QCOMPARE( saved_settings( "HeatmapDebugClient" ), QStringList( { "decimals=2", "opacity=0.4" } ) );
}

/*-------------------------------------------------------------------*/
//! the settings that cannot be read: the default values
void
TestHeatmapWindow::wrongSettings()
{
    QVERIFY( write_settings( "[HeatmapFile]\n"
                             "colors=rainbow\n"
                             "opacity=x\n"
                             "fade=nan\n"
                             "range=none\n"
                             "fixed_range=2, 1\n"
                             "decimals=\n" ) );
    HeatmapSettings::read();
    const Options::HeatmapOptions & opt = file_options();
    QCOMPARE( opt.colors_, Options::HEATMAP_INFERNO );
    QCOMPARE( opt.opacity_, 0.8 );
    QCOMPARE( opt.fade_, 0.25 );
    QCOMPARE( opt.range_, Options::HEATMAP_RANGE_ALL );
    QCOMPARE( opt.fixed_min_, 0.0 );
    QCOMPARE( opt.fixed_max_, 1.0 );
    QCOMPARE( opt.decimals_, 3 );

    // out of the range: the nearest value
    QVERIFY( write_settings( "[HeatmapFile]\nopacity=5\nfade=-1\ndecimals=1e10\nfixed_range=1\n" ) );
    HeatmapSettings::read();
    QCOMPARE( opt.opacity_, 1.0 );
    QCOMPARE( opt.fade_, 0.0 );
    QCOMPARE( opt.decimals_, 9 );
    QCOMPARE( opt.fixed_min_, 0.0 );
}

/*-------------------------------------------------------------------*/
//! the values of the command line are used only in the run (D7), for the file
void
TestHeatmapWindow::commandLine()
{
    Options & opt = Options::instance();
    QVERIFY( write_settings( "[HeatmapFile]\ncolors=red\nopacity=0.5\nfade=0.75\n" ) );
    HeatmapSettings::read();
    QByteArray args[] = { "soccerwindow2", "--heatmap-colors", "thermo", "--heatmap-opacity=0.9" };
    char * argv[] = { args[0].data(), args[1].data(), args[2].data(), args[3].data(), nullptr };
    QVERIFY( opt.parseCmdLine( 4, argv ) );
    QCOMPARE( file_options().colors_, Options::HEATMAP_THERMO );
    QCOMPARE( file_options().opacity_, 0.9 );
    QCOMPARE( file_options().fade_, 0.75 );
    QCOMPARE( log_options().colors_, Options::HEATMAP_INFERNO );
    QCOMPARE( log_options().opacity_, 0.8 );
    QCOMPARE( client_options().colors_, Options::HEATMAP_INFERNO );
    QCOMPARE( client_options().opacity_, 0.8 );

    HeatmapPanel panel( M_main_data, Options::HEATMAP_FILE );
    panel.show();
    find< QCheckBox >( panel, "smooth" )->click();
    panel.close();
    QCOMPARE( saved_settings( "HeatmapFile" ), QStringList( { "colors=red", "fade=0.75", "opacity=0.5", "smooth=true" } ) );
    // changed in the window
    panel.show();
    find< QSpinBox >( panel, "opacity" )->setValue( 60 );
    panel.close();
    QCOMPARE( saved_settings( "HeatmapFile" ), QStringList( { "colors=red", "fade=0.75", "opacity=0.6", "smooth=true" } ) );
}

/*-------------------------------------------------------------------*/
//! View > Heatmap..., with the files opened by File > Open Heatmap... and the frames
void
TestHeatmapWindow::mainWindow()
{
    file_options().name_.clear();
    QVERIFY( write_settings( "[HeatmapFile]\ncolors=blue-red\n" ) );

    MainWindow window;
    window.init();
    window.show();
    QVERIFY( QTest::qWaitForWindowExposed( &window ) );
    window.openRCG( QString::fromStdString( LOG ) );
    QCOMPARE( file_options().colors_, Options::HEATMAP_BLUE_RED );
    FieldCanvas * canvas = window.findChild< FieldCanvas * >();
    QVERIFY( canvas );

    QVERIFY( ! window.findChild< HeatmapWindow * >() );
    QAction * action = find< QAction >( window, "show_heatmap_window" );
    QCOMPARE( action->text(), QString( "Heatmap..." ) );
    action->trigger();
    HeatmapWindow * heatmap = window.findChild< HeatmapWindow * >();
    QVERIFY( heatmap && heatmap->isVisible() && ! heatmap->isModal() );
    HeatmapPanel & panel = *find< HeatmapPanel >( *heatmap, "file" );
    QCOMPARE( find< QComboBox >( panel, "colors" )->currentIndex(), 3 );
    QCOMPARE( text( panel, "state" ), QString( "No file is open." ) );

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
    find< QPushButton >( panel, "open" )->click();
    QCOMPARE( closer.messages(), QStringList() );
    QComboBox * name = find< QComboBox >( panel, "name" );
    QCOMPARE( name->currentText(), QString( "whole" ) );
    choose( name, 1 );
    QCOMPARE( text( panel, "state" ), QString( "The heatmap of 1." ) );

    // the field is drawn again
    const QImage before = canvas->grab().toImage();
    choose( find< QComboBox >( panel, "colors" ), 1 );
    QVERIFY( canvas->grab().toImage() != before );

    // the next frames
    QAction * forward = find< QAction >( window, "log_player_one_step_forward" );
    QVERIFY( forward );
    forward->trigger();
    QTRY_COMPARE( text( panel, "state" ), QString( "The heatmap of 2." ) );
    forward->trigger();
    QTRY_COMPARE( text( panel, "state" ), QString( "No heatmap in this frame." ) );

    // the same window again, with the settings written
    heatmap->close();
    QCOMPARE( saved_settings( "HeatmapFile" ), QStringList( "colors=thermo" ) );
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
    file_options().name_ = "frame";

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
    QVERIFY( text( window, "position" ).startsWith( "(" ) );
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

/*-------------------------------------------------------------------*/
//! the debug log opened by the window of the debug messages: the heatmap in
//! the cycle that the window has read is drawn in the frame of its time, as
//! the shapes are, with the heatmap of the file (D12, D13, D15)
void
TestHeatmapWindow::debugMessageWindow()
{
    Options & opt = Options::instance();
    opt.setHeatmapFile( HEATMAPS );
    QTemporaryDir dir;
    // the names of the teams in the game log
    QVERIFY( write_log( dir, "CYRUS-7.log", "2,0 262144 h other 1 1 -10 -10 20 20 0 1 v 1\n" ) );
    QVERIFY( write_log( dir, "HELIOS2022-7.log",
                        "1,0 1 M message\n"
                        "1,0 262144 h value 1 1 -10 -10 20 20 0 1 v 1\n"
                        "2,0 1 M message\n"
                        "2,0 262144 h value 1 1 -10 -10 20 20 0 4 v 4\n"
                        "4,0 1 M message\n" ) );

    MainWindow window;
    window.init();
    window.show();
    QVERIFY( QTest::qWaitForWindowExposed( &window ) );
    window.openRCG( QString::fromStdString( LOG ) );
    opt.setDebugLogDir( dir.path().toStdString() );
    opt.setSelectedNumber( rcsc::LEFT, 7 );
    FieldCanvas * canvas = window.findChild< FieldCanvas * >();
    QVERIFY( canvas );
    find< QAction >( window, "show_heatmap_window" )->trigger();
    HeatmapWindow * heatmap = window.findChild< HeatmapWindow * >();
    QVERIFY( heatmap );
    HeatmapPanel & file = *find< HeatmapPanel >( *heatmap, "file" );
    HeatmapPanel & log = *find< HeatmapPanel >( *heatmap, "debug_log" );
    QComboBox * name = find< QComboBox >( log, "name" );
    const QString not_read = QStringLiteral( "The window of the debug messages has not read the debug log of %1." );
    const QString not_synchronized = QStringLiteral( "The window of the debug messages has read %1, not this frame.\n"
                                                     "Synchronize it with the field." );
    QCOMPARE( text( log, "state" ), not_read.arg( "left 7" ) );
    canvas->grab(); // the scale is decided
    QTest::mouseMove( canvas, QPoint( qRound( opt.screenX( -5.0 ) ), qRound( opt.screenY( -5.0 ) ) ) );
    QCoreApplication::processEvents();
    const auto position_starts_with = [&]( const QString & expected ) {
        return text( window, "position" ).startsWith( expected + "  (" );
    };
    QVERIFY2( position_starts_with( "whole: 6.000" ), qPrintable( text( window, "position" ) ) );

    // the log of the player selected is opened and read when the window is shown
    ModalCloser closer;
    QAction * show = find< QAction >( window, "show_debug_message_window" );
    show->trigger();
    QTRY_COMPARE( text( log, "state" ), QString( "The heatmap of 1, by left 7." ) );
    QCOMPARE( items_of( name ), QStringList( "value" ) );
    QCOMPARE( log_options().name_, std::string( "value" ) );
    QVERIFY2( position_starts_with( "whole: 6.000  value (left 7): 1.000" ), qPrintable( text( window, "position" ) ) );
    const QImage first = canvas->grab().toImage();

    // the actions of the window of the debug messages
    DebugMessageWindow * messages = window.findChild< DebugMessageWindow * >();
    QVERIFY( messages );
    const auto action_of = [&]( const QString & action_text ) -> QAction * {
        for ( QAction * action : messages->findChildren< QAction * >() )
        {
            if ( action->text() == action_text ) return action;
        }
        qCritical( "no action [%s]", qPrintable( action_text ) );
        return nullptr;
    };

    // the frames are changed: the window is not synchronized with them
    QAction * forward = find< QAction >( window, "log_player_one_step_forward" );
    QAction * back = find< QAction >( window, "log_player_one_step_back" );
    forward->trigger();
    QTRY_COMPARE( text( log, "state" ), not_synchronized.arg( "1" ) );
    QVERIFY2( position_starts_with( "whole: 6.000" ), qPrintable( text( window, "position" ) ) );
    QVERIFY( canvas->grab().toImage() != first );

    // synchronized by the user
    action_of( "Synchronize with Field" )->trigger();
    QTRY_COMPARE( text( log, "state" ), QString( "The heatmap of 2, by left 7." ) );
    QVERIFY2( position_starts_with( "whole: 6.000  value (left 7): 4.000" ), qPrintable( text( window, "position" ) ) );
    // the cycle of the window changed: the field follows it
    action_of( "Decrement" )->trigger();
    QTRY_COMPARE( text( log, "state" ), QString( "The heatmap of 1, by left 7." ) );
    QVERIFY2( position_starts_with( "whole: 6.000  value (left 7): 1.000" ), qPrintable( text( window, "position" ) ) );
    QCOMPARE( canvas->grab().toImage(), first );

    // the button of its level (262144, the 19th) in the window (D13)
    QAction * level = action_of( "Analyzer" );
    if ( ! level->isChecked() ) level->trigger(); // the level is on without the settings, though its button is not
    level->trigger();
    QTRY_COMPARE( text( log, "state" ), QString( "Its level is off in the window of the debug messages." ) );
    QVERIFY2( position_starts_with( "whole: 6.000" ), qPrintable( text( window, "position" ) ) );
    level->trigger();
    QTRY_COMPARE( text( log, "state" ), QString( "The heatmap of 1, by left 7." ) );

    // only that of the debug log
    find< QCheckBox >( file, "show" )->click();
    forward->trigger();
    action_of( "Synchronize with Field" )->trigger();
    QTRY_COMPARE( text( log, "state" ), QString( "The heatmap of 2, by left 7." ) );
    QVERIFY2( position_starts_with( "value (left 7): 4.000" ), qPrintable( text( window, "position" ) ) );
    find< QCheckBox >( file, "show" )->click();

    // the player nearest to the ball is selected: that of the frame drawn now
    forward->trigger();
    opt.setSelectedNumber( rcsc::LEFT, 1 );
    opt.setAgentSelectType( Options::SELECT_AUTO_LEFT );
    back->trigger();
    canvas->grab();
    opt.setAgentSelectType( Options::SELECT_FIX );
    QVERIFY( opt.selectedNumber() > 1 );
    QCOMPARE( text( log, "state" ),
              ( opt.selectedNumber() == 7
                ? QString( "The heatmap of 2, by left 7." )
                : not_read.arg( QString( "left %1" ).arg( opt.selectedNumber() ) ) ) );

    // the player of the right team: its log is read when the window is shown
    // again. The name chosen is kept.
    show->trigger();
    opt.setSelectedNumber( rcsc::RIGHT, 7 );
    show->trigger();
    QTRY_COMPARE( items_of( name ), QStringList( "other" ) );
    QCOMPARE( text( log, "state" ), QString( "No heatmap \"value\" of right 7 in 2." ) );
    choose( name, 0 );
    QCOMPARE( text( log, "state" ), QString( "The heatmap of 2, by right 7." ) );

    // "Clear data" of the window: the field is drawn again without it (D15)
    const QImage before_clear = canvas->grab().toImage();
    action_of( "Clear data" )->trigger();
    QCOMPARE( text( log, "state" ), not_read.arg( "right 7" ) );
    QCOMPARE( text( file, "state" ), QString( "The heatmap of the whole game." ) );
    QVERIFY( canvas->grab().toImage() != before_clear );
    QCOMPARE( closer.messages(), QStringList() );
    QVERIFY( QFile::exists( dir.path() + "/HELIOS2022-7.log" ) );
    QVERIFY( QFile::exists( dir.path() + "/CYRUS-7.log" ) );
    opt.setHeatmapFile( "" );
}

/*-------------------------------------------------------------------*/
//! File > Open Debug View: the heatmaps in the files of the debug clients
//! (.dcl) follow the frames, without the switch of the debug view
//! (docs/plan/2026-12-25-00_heatmap.md 4.5, S42, S46, S47)
void
TestHeatmapWindow::openDebugView()
{
    Options & opt = Options::instance();
    QTemporaryDir dir;
    // as rcsc::DebugClient writes them: the name of the team in the game log
    QVERIFY( write_log( dir, "HELIOS2022-7.dcl",
                        "%% step 1,0\n"
                        "%% debug [(debug-heatmap 1,0 (l 7) value 1 1 -10 -10 20 20 0 1 v 1)]\n"
                        "%% step 2,0\n"
                        "%% debug [(debug-heatmap 2,0 (l 7) value 1 1 -10 -10 20 20 0 4 v 4)]\n" ) );

    MainWindow window;
    window.init();
    window.show();
    QVERIFY( QTest::qWaitForWindowExposed( &window ) );
    window.openRCG( QString::fromStdString( LOG ) );
    opt.setSelectedNumber( rcsc::LEFT, 7 );
    opt.setDebugLogDir( dir.path().toStdString() ); // the directory first chosen
    FieldCanvas * canvas = window.findChild< FieldCanvas * >();
    QVERIFY( canvas );
    find< QAction >( window, "show_heatmap_window" )->trigger();
    HeatmapWindow * heatmap = window.findChild< HeatmapWindow * >();
    QVERIFY( heatmap );
    HeatmapPanel & client = *find< HeatmapPanel >( *heatmap, "debug_client" );
    QCOMPARE( text( client, "state" ), QString( "No heatmap has been received from left 7." ) );
    canvas->grab(); // the scale is decided
    QTest::mouseMove( canvas, QPoint( qRound( opt.screenX( -5.0 ) ), qRound( opt.screenY( -5.0 ) ) ) );
    QCoreApplication::processEvents();
    const auto position_starts_with = [&]( const QString & expected ) {
        return text( window, "position" ).startsWith( expected );
    };
    QVERIFY2( position_starts_with( "(" ), qPrintable( text( window, "position" ) ) );
    const QImage without = canvas->grab().toImage();

    ModalCloser closer;
    closer.setHandler( QStringLiteral( "DirSelector" ),
                       []( QWidget * w )
                         {
                             QMetaObject::invokeMethod( w, "accept", Qt::DirectConnection );
                         } );
    find< QAction >( window, "open_debug_view" )->trigger();
    QCOMPARE( closer.messages(), QStringList() );
    QTRY_COMPARE( text( client, "state" ), QString( "The heatmap of 1, by left 7." ) );
    QCOMPARE( items_of( find< QComboBox >( client, "name" ) ), QStringList( "value" ) );
    QVERIFY2( position_starts_with( "value (left 7): 1.000  (" ), qPrintable( text( window, "position" ) ) );
    const QImage first = canvas->grab().toImage();
    QVERIFY( first != without );

    // the debug view is not shown: the heatmap is still drawn (S47)
    opt.toggleShowDebugView();
    QCOMPARE( canvas->grab().toImage(), first );
    opt.toggleShowDebugView();

    // the next frames
    QAction * forward = find< QAction >( window, "log_player_one_step_forward" );
    QVERIFY( forward );
    forward->trigger();
    QTRY_COMPARE( text( client, "state" ), QString( "The heatmap of 2, by left 7." ) );
    QVERIFY2( position_starts_with( "value (left 7): 4.000  (" ), qPrintable( text( window, "position" ) ) );
    forward->trigger();
    QTRY_COMPARE( text( client, "state" ), QString( "No heatmap \"value\" of left 7 in 4." ) );
    QVERIFY2( position_starts_with( "(" ), qPrintable( text( window, "position" ) ) );
    const QImage none = canvas->grab().toImage();
    find< QCheckBox >( client, "keep_last" )->click();
    QCOMPARE( text( client, "state" ), QString( "The last one is kept: the heatmap of 2, by left 7." ) );
    QVERIFY( canvas->grab().toImage() != none );
}

SOCCERWINDOW2_GUI_TEST_MAIN( TestHeatmapWindow )
#include "test_heatmap_window.moc"
