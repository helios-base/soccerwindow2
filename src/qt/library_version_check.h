// -*-c++-*-

/*!
  \file library_version_check.h
  \brief the check of the versions of the libraries loaded at run time Header File.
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

#ifndef SOCCERWINDOW2_QT_LIBRARY_VERSION_CHECK_H
#define SOCCERWINDOW2_QT_LIBRARY_VERSION_CHECK_H

#include <QString>

class QWidget;

/*!
  \class LibraryVersionCheck
  \brief checks that the libraries loaded at run time are the versions used to
  build soccerwindow2, and warns if not
  (docs/plan/2026-12-29-00_librcsc-version-check.md 4.1, D1, D2, D4)

  The file name of librcsc (librcsc.so.SOVERSION) does not change with its
  version, so the dynamic linker may load another librcsc, e.g. an old one in
  LD_LIBRARY_PATH, which is searched before the library path recorded in the
  executable (RUNPATH). soccerwindow2 does not stop then, but warns on the
  standard error and, if it shows the window, by a dialog (D1, D2).

  main() calls these functions: the warning is a matter of the startup, and no
  other class keeps it.
*/
class LibraryVersionCheck {
public:

    /*!
      \brief check that the librcsc loaded is the version of the header files
      used to build soccerwindow2
      \return the result of rcsc::check_library_version()
    */
    static
    bool check_librcsc_version();

    /*!
      \brief create the warning when the versions of librcsc differ
      \param loaded_version the version of librcsc loaded (rcsc::version())
      \param built_version the version of the header files (RCSC_VERSION_STRING)
      \return the warning in three lines, without the name of the program and
      "warning:" at the beginning
    */
    static
    QString create_librcsc_warning( const QString & loaded_version,
                                    const QString & built_version );

    /*!
      \brief show a warning by a message box over the parent
      \param parent the parent of the message box
      \param warning the text shown
    */
    static
    void show_warning( QWidget * parent,
                       const QString & warning );
};

#endif
