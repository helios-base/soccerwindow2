// -*-c++-*-

/*!
  \file fake_librcsc_version.cpp
  \brief rcsc::version() of a librcsc of another version, loaded by LD_PRELOAD
  in test/smoke_librcsc_version.sh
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

/*
  The dynamic linker takes the definitions in the libraries of LD_PRELOAD
  before those of librcsc, so soccerwindow2 calls this rcsc::version() and
  finds a librcsc of another version than the header files used to build it
  (docs/plan/2026-12-29-00_librcsc-version-check.md S7). Only the version
  differs: the other functions are those of the real librcsc.

  This library is not linked with librcsc. Only the declaration of
  rcsc/version.h is used, so that the name of the function is the same.
*/

#include <rcsc/version.h>

namespace rcsc {

const char *
version()
{
    // a version that librcsc does not have
    return "19700101.01";
}

}
