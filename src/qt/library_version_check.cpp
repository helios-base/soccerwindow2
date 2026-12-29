// -*-c++-*-

/*!
  \file library_version_check.cpp
  \brief the check of the versions of the libraries loaded at run time Source File.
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

#include "library_version_check.h"

#include <QMessageBox>
#include <QObject>

#include <rcsc/version.h>

/*-------------------------------------------------------------------*/
/*!

*/
bool
LibraryVersionCheck::check_librcsc_version()
{
    // an inline function of rcsc/version.h: RCSC_VERSION_STRING in it is the
    // version of the header files used to build soccerwindow2, and
    // rcsc::version() returns that of the library loaded
    return rcsc::check_library_version();
}

/*-------------------------------------------------------------------*/
/*!

*/
QString
LibraryVersionCheck::create_librcsc_warning( const QString & loaded_version,
                                             const QString & built_version )
{
    // the cause is usually LD_LIBRARY_PATH, searched before RUNPATH
    // (docs/plan/2026-12-29-00_librcsc-version-check.md S5)
    return QStringLiteral( "librcsc %1 is loaded, but " PACKAGE_NAME " is built with librcsc %2.\n"
                           PACKAGE_NAME " may not work correctly.\n"
                           "Remove the directory of the loaded librcsc from LD_LIBRARY_PATH,"
                           " or build " PACKAGE_NAME " again with it." )
        .arg( loaded_version, built_version );
}

/*-------------------------------------------------------------------*/
/*!

*/
void
LibraryVersionCheck::show_warning( QWidget * parent,
                                   const QString & warning )
{
    // the same title as the other warnings of the main window
    QMessageBox::warning( parent,
                          QObject::tr( "Warning" ),
                          warning,
                          QMessageBox::Ok, QMessageBox::NoButton );
}
