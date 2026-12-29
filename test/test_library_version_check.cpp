// -*-c++-*-

/*!
  \file test_library_version_check.cpp
  \brief unit test of LibraryVersionCheck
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

#include "library_version_check.h"

#include "modal_closer.h"
#include "test_environment.h"

/*!
  \brief unit test of LibraryVersionCheck
  (docs/plan/2026-12-29-00_librcsc-version-check.md 4.1, S4, S5, D4)

  The warning and the dialog are checked with given versions. The warning
  printed by main() when another librcsc is loaded is checked by the smoke
  test soccerwindow2_librcsc_version (test/smoke_librcsc_version.sh).
*/
class TestLibraryVersionCheck
    : public QObject {

    Q_OBJECT

private slots:

    void checkLibrcscVersion();
    void createLibrcscWarning();
    void showWarning();
};

/*-------------------------------------------------------------------*/
//! the test program loads the librcsc of the header files used to build it
void
TestLibraryVersionCheck::checkLibrcscVersion()
{
    QVERIFY2( LibraryVersionCheck::check_librcsc_version(),
              "another librcsc is loaded: is it in LD_LIBRARY_PATH?" );
}

/*-------------------------------------------------------------------*/
//! the warning: the two versions and what to do, in three lines
void
TestLibraryVersionCheck::createLibrcscWarning()
{
    QCOMPARE( LibraryVersionCheck::create_librcsc_warning( QStringLiteral( "20000101.01" ),
                                                           QStringLiteral( "20000102.01" ) ),
              QStringLiteral( "librcsc 20000101.01 is loaded, but soccerwindow2 is built with librcsc 20000102.01.\n"
                              "soccerwindow2 may not work correctly.\n"
                              "Remove the directory of the loaded librcsc from LD_LIBRARY_PATH,"
                              " or build soccerwindow2 again with it." ) );
}

/*-------------------------------------------------------------------*/
//! a message box of a warning over the parent, with the text given
void
TestLibraryVersionCheck::showWarning()
{
    QWidget parent;
    parent.show();

    const QString warning = LibraryVersionCheck::create_librcsc_warning( QStringLiteral( "20000101.01" ),
                                                                         QStringLiteral( "20000102.01" ) );

    // what the message box was when it was shown
    QWidget * shown_parent = nullptr;
    QMessageBox::Icon icon = QMessageBox::NoIcon;
    QString title;
    QList< QAbstractButton * > buttons;

    ModalCloser closer;
    closer.setHandler( QStringLiteral( "QMessageBox" ),
                       [&]( QWidget * w )
                         {
                             QMessageBox * box = qobject_cast< QMessageBox * >( w );
                             QVERIFY( box );
                             shown_parent = box->parentWidget();
                             icon = box->icon();
                             title = box->windowTitle();
                             buttons = box->buttons();
                             box->button( QMessageBox::Ok )->click();
                         } );

    // returns when the message box is closed
    LibraryVersionCheck::show_warning( &parent, warning );

    QCOMPARE( closer.closed(), QStringList( "QMessageBox" ) );
    QCOMPARE( closer.messages(), QStringList( warning ) );
    QCOMPARE( shown_parent, &parent );
    QCOMPARE( icon, QMessageBox::Warning );
    QCOMPARE( title, QStringLiteral( "Warning" ) );
    QCOMPARE( buttons.size(), 1 );
}

SOCCERWINDOW2_GUI_TEST_MAIN( TestLibraryVersionCheck )
#include "test_library_version_check.moc"
