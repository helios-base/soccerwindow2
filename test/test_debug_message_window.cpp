// -*-c++-*-

/*!
  \file test_debug_message_window.cpp
  \brief unit test of the debug log made again by the offline client from the
  window of the debug messages (docs/plan/2026-12-25-00_heatmap.md 4.8, S40)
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
#include "main_window.h"
#include "options.h"

#include "modal_closer.h"
#include "test_environment.h"

#include <memory>
#include <string>

#ifndef SOCCERWINDOW2_TEST_DATA_DIR
#error "SOCCERWINDOW2_TEST_DATA_DIR is not defined."
#endif

namespace {

const std::string LOG = SOCCERWINDOW2_TEST_DATA_DIR "/head_v5.rcg"; // the cycles 1, 2 and 4
//! only cycle 100: the frame shown (cycle 1) is not in it
const QByteArray OLD_LINES = "100,0 1 M message\n";

}

/*!
  \brief unit test of DebugMessageWindow::runOfflineClient(), called when the
  frame shown is not in the debug log
*/
class TestDebugMessageWindow
    : public QObject {

    Q_OBJECT

private:

    QTemporaryDir M_log_dir; //!< the debug logs and the command
    std::unique_ptr< MainWindow > M_window;

    //! the debug log of left 7 (HELIOS2022 in the game log)
    QString logPath() const
      {
          return M_log_dir.path() + QStringLiteral( "/HELIOS2022-7.log" );
      }

    //! the lines of the debug log of left 7, or "(removed)"
    QByteArray readLog() const;

    //! the main window with the game log, and left 7 selected
    void openMainWindow();

    //! the action of the window of the debug messages
    QAction * findAction( const QString & text ) const;

    //! the texts of the messages shown by the window of the debug messages
    QString readMessages() const;

private slots:

    void init();
    void cleanup();

    void keptWithoutCommand();
    void madeAgainByCommand();
};

/*-------------------------------------------------------------------*/
QByteArray
TestDebugMessageWindow::readLog() const
{
    QFile file( logPath() );
    if ( ! file.open( QIODevice::ReadOnly ) )
    {
        return QByteArray( "(removed)" );
    }
    return file.readAll();
}

/*-------------------------------------------------------------------*/
void
TestDebugMessageWindow::openMainWindow()
{
    M_window = std::make_unique< MainWindow >();
    M_window->init();
    M_window->show();
    QVERIFY( QTest::qWaitForWindowExposed( M_window.get() ) );
    M_window->openRCG( QString::fromStdString( LOG ) );
    Options & opt = Options::instance();
    opt.setDebugLogDir( M_log_dir.path().toStdString() );
    opt.setSelectedNumber( rcsc::LEFT, 7 );

    // the messages of level 1 are shown, also with the buttons of the levels
    // saved by the window of the last test
    QAction * level = findAction( "System" );
    QVERIFY( level );
    if ( ! level->isChecked() ) level->trigger();
    QVERIFY( level->isChecked() );
}

/*-------------------------------------------------------------------*/
QAction *
TestDebugMessageWindow::findAction( const QString & text ) const
{
    DebugMessageWindow * messages = M_window->findChild< DebugMessageWindow * >();
    if ( messages )
    {
        for ( QAction * action : messages->findChildren< QAction * >() )
        {
            if ( action->text() == text ) return action;
        }
    }
    qCritical( "no action [%s]", qPrintable( text ) );
    return nullptr;
}

/*-------------------------------------------------------------------*/
QString
TestDebugMessageWindow::readMessages() const
{
    QString result;
    DebugMessageWindow * messages = M_window->findChild< DebugMessageWindow * >();
    if ( messages )
    {
        for ( const QTextEdit * edit : messages->findChildren< QTextEdit * >() )
        {
            result += edit->toPlainText();
        }
    }
    return result;
}

/*-------------------------------------------------------------------*/
void
TestDebugMessageWindow::init()
{
    QVERIFY( M_log_dir.isValid() );
    QFile file( logPath() );
    QVERIFY( file.open( QIODevice::WriteOnly ) );
    QCOMPARE( file.write( OLD_LINES ), qint64( OLD_LINES.size() ) );
}

/*-------------------------------------------------------------------*/
void
TestDebugMessageWindow::cleanup()
{
    M_window.reset();
    Options::instance().setOfflineTeamCommandLeft( "" );
}

/*-------------------------------------------------------------------*/
//! no command is chosen: the log is kept. It was removed before the command
//! was decided.
void
TestDebugMessageWindow::keptWithoutCommand()
{
    Options::instance().setOfflineTeamCommandLeft( "" );
    openMainWindow();
    if ( QTest::currentTestFailed() ) return;
    QAction * show = M_window->findChild< QAction * >( "show_debug_message_window" );
    QVERIFY( show );

    // shown: the window tries to make the log again by the offline client.
    // The error and the selection of the command are closed.
    ModalCloser closer;
    show->trigger();
    QTRY_COMPARE( closer.closed(), QStringList() << "QMessageBox" << "QFileDialog" );
    QCOMPARE( closer.messages(), QStringList( "Empty team command!" ) );
    QCOMPARE( readLog(), OLD_LINES );

    // "Synchronize with Field": the same
    QAction * synchronize = findAction( "Synchronize with Field" );
    QVERIFY( synchronize );
    synchronize->trigger();
    QTRY_COMPARE( closer.closed().size(), 4 );
    QCOMPARE( closer.closed().mid( 2 ), QStringList() << "QMessageBox" << "QFileDialog" );
    QCOMPARE( readLog(), OLD_LINES );
}

/*-------------------------------------------------------------------*/
//! the command is run: the old log is removed before it, and the log made
//! by it is read
void
TestDebugMessageWindow::madeAgainByCommand()
{
    // the command fails if the old log is still there
    const QString command = M_log_dir.path() + QStringLiteral( "/offline.sh" );
    {
        QFile file( command );
        QVERIFY( file.open( QIODevice::WriteOnly ) );
        const QByteArray script = QByteArray( "#!/bin/sh\n" )
            + "[ -e '" + QFile::encodeName( logPath() ) + "' ] && exit 1\n"
            + "printf '1,0 1 M made again\\n' > '" + QFile::encodeName( logPath() ) + "'\n";
        QCOMPARE( file.write( script ), qint64( script.size() ) );
        file.close();
        QVERIFY( file.setPermissions( QFile::ReadOwner | QFile::WriteOwner | QFile::ExeOwner ) );
    }
    Options::instance().setOfflineTeamCommandLeft( command.toStdString() );
    openMainWindow();
    if ( QTest::currentTestFailed() ) return;
    QAction * show = M_window->findChild< QAction * >( "show_debug_message_window" );
    QVERIFY( show );

    ModalCloser closer;
    show->trigger();
    QTRY_VERIFY2( readMessages().contains( "made again" ), qPrintable( readMessages() ) );
    QCOMPARE( closer.closed(), QStringList() );
    QCOMPARE( readLog(), QByteArray( "1,0 1 M made again\n" ) );
}

SOCCERWINDOW2_GUI_TEST_MAIN( TestDebugMessageWindow )
#include "test_debug_message_window.moc"
