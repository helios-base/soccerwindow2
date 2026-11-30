// -*-c++-*-

/*!
  \file capture_formation_editor.cpp
  \brief take the screenshots of the formation editor for its manual
  (docs/formation-editor.md, docs/plan/2026-11-28-01_formation-editor-undo.md
  4.3, D8).

  Usage: capture_formation_editor FORMATION_CONF OUTPUT_DIR

  It starts MainWindow on the offscreen platform with a temporary home
  directory, as the GUI tests do (~/.soccerwindow2 is neither read nor
  modified), opens FORMATION_CONF in the formation editor (--fedit-conf)
  with the light color scheme, and saves the images in OUTPUT_DIR.
  The images of the manual are taken from HELIOS-Base's
  src/formations-dt/normal-formation.conf (D9). The test
  formation_editor_capture runs it with the test formation, so that it
  keeps working.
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
#include "formation_editor_window.h"
#include "main_window.h"
#include "options.h"

#include "test_environment.h"

#include <iostream>
#include <vector>

namespace {

//! the size of the main window
const char * MAIN_WINDOW_GEOMETRY = "960x720";


/*!
  \brief save the image of the widget
  \return false if it could not be saved
*/
bool
save( QWidget * widget,
      const QDir & dir,
      const QString & name )
{
    if ( ! widget )
    {
        std::cerr << "capture_formation_editor: no widget for " << name.toStdString() << std::endl;
        return false;
    }

    const QString path = dir.filePath( name );
    const QPixmap pixmap = widget->grab();
    if ( pixmap.isNull()
         || ! pixmap.save( path, "PNG" ) )
    {
        std::cerr << "capture_formation_editor: could not save " << path.toStdString() << std::endl;
        return false;
    }

    std::cout << path.toStdString() << " " << pixmap.width() << "x" << pixmap.height() << std::endl;
    return true;
}

}

/*-------------------------------------------------------------------*/
int
main( int argc, char ** argv )
{
    QTemporaryDir tmp_dir;
    if ( ! set_test_environment( tmp_dir ) )
    {
        return 1;
    }

    QApplication app( argc, argv );

    const QStringList args = QCoreApplication::arguments();
    if ( args.size() != 3 )
    {
        std::cerr << "Usage: capture_formation_editor FORMATION_CONF OUTPUT_DIR" << std::endl;
        return 2;
    }

    const QString conf = QFileInfo( args.at( 1 ) ).absoluteFilePath();
    QDir dir( args.at( 2 ) );
    if ( ! QFileInfo( conf ).isFile() )
    {
        std::cerr << "capture_formation_editor: no file " << conf.toStdString() << std::endl;
        return 1;
    }
    if ( ! dir.mkpath( QStringLiteral( "." ) ) )
    {
        std::cerr << "capture_formation_editor: could not make " << dir.path().toStdString() << std::endl;
        return 1;
    }

    // the same steps as main(), with the options of the command line
    MainWindow win;

    std::vector< QByteArray > options = { "soccerwindow2",
                                          "--geometry", MAIN_WINDOW_GEOMETRY,
                                          "--ui-color-scheme", "light",
                                          "--fedit-conf", QFile::encodeName( conf ) };
    std::vector< char * > option_argv;
    for ( QByteArray & o : options )
    {
        option_argv.push_back( o.data() );
    }
    if ( ! Options::instance().parseCmdLine( static_cast< int >( option_argv.size() ), option_argv.data() ) )
    {
        return 1;
    }

    win.show();
    win.init();
    if ( ! QTest::qWaitForWindowExposed( &win ) )
    {
        std::cerr << "capture_formation_editor: the main window is not shown" << std::endl;
        return 1;
    }

    FormationEditorWindow * editor = win.findChild< FormationEditorWindow * >();
    FieldCanvas * canvas = win.findChild< FieldCanvas * >();
    if ( ! editor
         || ! editor->isVisible()
         || ! canvas )
    {
        std::cerr << "capture_formation_editor: the formation editor is not opened" << std::endl;
        return 1;
    }
    if ( ! QTest::qWaitForWindowExposed( editor ) )
    {
        std::cerr << "capture_formation_editor: the formation editor is not shown" << std::endl;
        return 1;
    }

    // the first size on a large screen (the screen of the offscreen platform
    // is small), and without the focus in a line edit
    editor->resize( editor->sizeHint() );
    if ( QWidget * focus = QApplication::focusWidget() )
    {
        focus->clearFocus();
    }

    // a data with the ball at the center (the third data of normal-formation.conf)
    if ( QSpinBox * index = editor->findChild< QSpinBox * >( QStringLiteral( "formation_editor_index" ) ) )
    {
        index->setValue( std::min( 3, index->maximum() ) );
    }
    QTest::qWait( 100 );
    canvas->repaint();

    bool ok = true;
    ok &= save( editor, dir, QStringLiteral( "formation-editor-window.png" ) );
    ok &= save( canvas, dir, QStringLiteral( "formation-editor-field.png" ) );
    ok &= save( editor->findChild< QToolBar * >(), dir, QStringLiteral( "formation-editor-toolbar.png" ) );

    // the field around the center, where the ball of the data chosen is,
    // zoomed in twice
    {
        Options & opt = Options::instance();
        opt.setFocusPoint( qRound( opt.absScreenX( 0.0 ) ), qRound( opt.absScreenY( 0.0 ) ) );
        opt.zoomIn();
        opt.zoomIn();
        canvas->repaint();
        ok &= save( canvas, dir, QStringLiteral( "formation-editor-field-detail.png" ) );
    }

    return ok ? 0 : 1;
}
