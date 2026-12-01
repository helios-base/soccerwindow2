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
#include "formation_contents.h"
#include "formation_editor_window.h"
#include "formation_revision_store.h"
#include "main_window.h"
#include "options.h"

#include "test_environment.h"

#include <cmath>
#include <ctime>
#include <functional>
#include <iostream>
#include <optional>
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


QByteArray
read_file( const QString & path )
{
    QFile file( path );
    return file.open( QIODevice::ReadOnly ) ? file.readAll() : QByteArray();
}

bool
write_file( const QString & path,
            const QByteArray & bytes )
{
    QFile file( path );
    return file.open( QIODevice::WriteOnly )
        && file.write( bytes ) == bytes.size();
}

/*!
  \brief a formation file changed for the example history: the JSON object
  is changed by the function, and the version is set
*/
QByteArray
make_variant( const QByteArray & bytes,
              const QString & version,
              const std::function< void( QJsonObject * ) > & change )
{
    QJsonObject root = QJsonDocument::fromJson( bytes ).object();
    change( &root );
    root.insert( QStringLiteral( "version" ), version );
    return QJsonDocument( root ).toJson( QJsonDocument::Indented );
}

/*!
  \brief move the players of the numbers in all the data of a formation
  file, in x
*/
void
move_players( QJsonObject * root,
              const std::vector< int > & numbers,
              const double dx )
{
    QJsonArray data = root->value( QStringLiteral( "data" ) ).toArray();
    for ( QJsonValueRef value : data )
    {
        QJsonObject d = value.toObject();
        for ( const int num : numbers )
        {
            QJsonObject p = d.value( QString::number( num ) ).toObject();
            p.insert( QStringLiteral( "x" ), std::round( ( p.value( QStringLiteral( "x" ) ).toDouble() + dx ) * 100.0 ) / 100.0 );
            d.insert( QString::number( num ), p );
        }
        value = d;
    }
    root->insert( QStringLiteral( "data" ), data );
}

//! rename the role of a number in a formation file
void
rename_role( QJsonObject * root,
             const int number,
             const QString & name )
{
    QJsonArray roles = root->value( QStringLiteral( "role" ) ).toArray();
    for ( QJsonValueRef value : roles )
    {
        QJsonObject role = value.toObject();
        if ( role.value( QStringLiteral( "number" ) ).toInt() == number )
        {
            role.insert( QStringLiteral( "name" ), name );
            value = role;
        }
    }
    root->insert( QStringLiteral( "role" ), roles );
}

/*!
  \brief the example history of the manual of the revision history
  (docs/plan/2026-11-30-00_formation-revision-history.md S24, D22): an
  external revision of the formation, a change of three saves that lower
  the defense line, with a note, and a save that pushes the forwards
  forward. The file is written with the contents of the last revision.
  \param conf the copy of the formation file, in a temporary directory
  \return false if it could not be made
*/
bool
make_example_history( const QString & conf )
{
    const QByteArray original = read_file( conf );
    if ( original.isEmpty() )
    {
        return false;
    }

    struct Example {
        const char * time_; //!< created_at in UTC (the images are taken in UTC)
        const char * kind_;
        const char * memo_;
        bool continues_;
        QByteArray bytes_;
    };

    std::vector< Example > examples;
    examples.push_back( Example{ "2026-11-28T09:00:00.000Z", "external", "", false, original } );
    examples.push_back( Example{ "2026-11-28T09:20:00.000Z", "save", "Lower the defense line against fast breaks", false,
                                 make_variant( examples.back().bytes_, QStringLiteral( "20261128-092000" ),
                                               []( QJsonObject * root ) { move_players( root, { 2, 3, 4, 5 }, -2.0 ); } ) } );
    examples.push_back( Example{ "2026-11-28T09:31:00.000Z", "save", "Lower the defensive half too", true,
                                 make_variant( examples.back().bytes_, QStringLiteral( "20261128-093100" ),
                                               []( QJsonObject * root ) { move_players( root, { 6 }, -1.5 ); } ) } );
    examples.push_back( Example{ "2026-11-28T09:45:00.000Z", "save", "", true,
                                 make_variant( examples.back().bytes_, QStringLiteral( "20261128-094500" ),
                                               []( QJsonObject * root ) { rename_role( root, 6, QStringLiteral( "Anchor" ) ); } ) } );
    examples.push_back( Example{ "2026-11-30T10:05:00.000Z", "save", "Push the forwards forward", false,
                                 make_variant( examples.back().bytes_, QStringLiteral( "20261130-100500" ),
                                               []( QJsonObject * root ) { move_players( root, { 9, 10, 11 }, 2.0 ); } ) } );

    FormationRevisionStore store( FormationRevisionStore::make_default_root( conf ) );
    const QString work_file = QFileInfo( conf ).absolutePath() + QStringLiteral( "/.example.conf" );

    std::optional< FormationContents > previous;
    QString previous_id;
    QString changed_id; // the last revision of the change
    for ( const Example & example : examples )
    {
        if ( ! write_file( work_file, example.bytes_ ) )
        {
            return false;
        }
        const std::optional< FormationContents > contents = FormationContents::create_from_file( QFile::encodeName( work_file ).toStdString() );
        if ( ! contents )
        {
            std::cerr << "capture_formation_editor: could not read the example revision" << std::endl;
            return false;
        }

        FormationRevision rev;
        rev.kind_ = QString::fromLatin1( example.kind_ );
        rev.created_at_ = QDateTime::fromString( QString::fromLatin1( example.time_ ), Qt::ISODateWithMs );
        rev.author_ = QStringLiteral( "user" );
        rev.file_ = QFileInfo( conf ).fileName();
        rev.conf_version_ = QJsonDocument::fromJson( example.bytes_ ).object().value( QStringLiteral( "version" ) ).toString();
        rev.method_ = QString::fromStdString( contents->method_ );
        rev.contents_hash_ = FormationRevisionStore::make_contents_hash( *contents );
        rev.parent_ = previous_id;
        rev.summary_against_ = previous_id;
        rev.summary_ = FormationRevisionStore::make_summary_text( previous, ! previous_id.isEmpty(), *contents );
        rev.memo_ = QString::fromLatin1( example.memo_ );
        rev.continues_ = example.continues_;

        QString error;
        if ( ! store.add( &rev, example.bytes_, &error ) )
        {
            std::cerr << "capture_formation_editor: " << error.toStdString() << std::endl;
            return false;
        }

        previous = contents;
        previous_id = rev.id_;
        if ( example.continues_ )
        {
            changed_id = rev.id_;
        }
    }
    QFile::remove( work_file );

    // the effect found by games, added to the last revision of the change
    FormationRevisionNote note;
    note.revision_ = changed_id;
    note.author_ = QStringLiteral( "user" );
    note.created_at_ = QDateTime::fromString( QStringLiteral( "2026-11-29T15:00:00.000Z" ), Qt::ISODateWithMs );
    note.text_ = QStringLiteral( "3 games against the test team: fewer goals from fast breaks (5 -> 2)" );
    if ( ! store.addNote( &note ) )
    {
        return false;
    }

    return write_file( conf, examples.back().bytes_ );
}

/*!
  \brief answer the memo dialog shown by the next save: write the memo, and
  save the image of the dialog if name is not empty, then accept or reject
*/
void
answer_memo_dialog( const QString & memo,
                    const QDir & dir,
                    const QString & name,
                    const bool accept,
                    bool * ok )
{
    QTimer::singleShot( 200, [=]()
      {
          QDialog * dialog = qobject_cast< QDialog * >( QApplication::activeModalWidget() );
          QPlainTextEdit * text = ( dialog
                                    ? dialog->findChild< QPlainTextEdit * >( QStringLiteral( "formation_memo_text" ) )
                                    : nullptr );
          if ( ! text )
          {
              std::cerr << "capture_formation_editor: the memo dialog is not shown" << std::endl;
              *ok = false;
              if ( dialog )
              {
                  dialog->reject();
              }
              return;
          }

          text->setPlainText( memo );
          if ( ! name.isEmpty() )
          {
              text->clearFocus();
              *ok &= save( dialog, dir, name );
          }

          if ( accept )
          {
              dialog->accept();
          }
          else
          {
              dialog->reject();
          }
      } );
}

/*!
  \brief the images of the revision history
  (docs/plan/2026-11-30-00_formation-revision-history.md S24, D22, D23): the
  editor with the dock, the field with a revision compared over the
  background formation, and the memo dialog of a save continuing a change.
  The example history is made next to a copy of the formation.
*/
bool
capture_revision_history( FormationEditorWindow * editor,
                          FieldCanvas * canvas,
                          const QString & conf,
                          const QString & background,
                          const QString & work_dir,
                          const QDir & dir )
{
    const QString copy = work_dir + QLatin1Char( '/' ) + QFileInfo( conf ).fileName();
    if ( ! QDir().mkpath( work_dir )
         || ! write_file( copy, read_file( conf ) )
         || ! make_example_history( copy ) )
    {
        std::cerr << "capture_formation_editor: could not make the example history" << std::endl;
        return false;
    }

    // the copy opened, with the background formation, as by the command line
    std::vector< QByteArray > options = { "soccerwindow2", "--fedit-conf", QFile::encodeName( copy ) };
    if ( ! background.isEmpty() )
    {
        options.push_back( "--fedit-back" );
        options.push_back( QFile::encodeName( background ) );
    }
    std::vector< char * > option_argv;
    for ( QByteArray & o : options )
    {
        option_argv.push_back( o.data() );
    }
    if ( ! Options::instance().parseCmdLine( static_cast< int >( option_argv.size() ), option_argv.data() )
         || ! editor->openFilesByOption() )
    {
        std::cerr << "capture_formation_editor: could not open the copy of the formation" << std::endl;
        return false;
    }

    QDockWidget * dock = editor->findChild< QDockWidget * >( QStringLiteral( "formation_revision_dock" ) );
    QTreeWidget * tree = editor->findChild< QTreeWidget * >( QStringLiteral( "formation_revision_tree" ) );
    QSpinBox * index = editor->findChild< QSpinBox * >( QStringLiteral( "formation_editor_index" ) );
    if ( ! dock || ! tree || ! index || tree->topLevelItemCount() != 3 )
    {
        std::cerr << "capture_formation_editor: the revision history is not shown" << std::endl;
        return false;
    }

    bool ok = true;

    // the editor with the dock: the change of three saves, expanded and selected
    dock->show();
    editor->resize( 1240, 720 );
    QTreeWidgetItem * change = tree->topLevelItem( 1 );
    change->setExpanded( true );
    tree->setCurrentItem( change );
    editor->statusBar()->clearMessage();
    QTest::qWait( 200 );
    ok &= save( editor, dir, QStringLiteral( "formation-editor-history.png" ) );

    // the first revision compared, over the background formation, in our half
    index->setValue( std::min( 3, index->maximum() ) );
    tree->setCurrentItem( tree->topLevelItem( 2 ) );
    if ( QPushButton * compare = editor->findChild< QPushButton * >( QStringLiteral( "formation_revision_compare" ) ) )
    {
        compare->click();
    }
    {
        Options & opt = Options::instance();
        opt.fitToScreen();
        opt.setFocusPoint( qRound( opt.absScreenX( -12.0 ) ), qRound( opt.absScreenY( 0.0 ) ) );
        opt.zoomIn();
        canvas->repaint();
        ok &= save( canvas, dir, QStringLiteral( "formation-editor-compare.png" ) );
    }

    // two saves that remove a data: the memo dialog of the second save
    // continues the change of the first one
    QAction * remove = editor->findChild< QAction * >( QStringLiteral( "formation_editor_delete_data" ) );
    QAction * save_action = editor->findChild< QAction * >( QStringLiteral( "formation_editor_save" ) );
    if ( ! remove || ! save_action )
    {
        return false;
    }

    index->setValue( index->maximum() );
    remove->trigger();
    answer_memo_dialog( QStringLiteral( "Remove the data that are not used" ), dir, QString(), true, &ok );
    save_action->trigger();

    index->setValue( index->maximum() );
    remove->trigger();
    answer_memo_dialog( QStringLiteral( "Remove another one" ), dir, QStringLiteral( "formation-editor-memo.png" ), false, &ok );
    save_action->trigger();

    return ok;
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

    // the times of the revision history are shown in UTC, so that the images
    // do not depend on the place they are taken
    qputenv( "TZ", "UTC" );
    tzset();

    QApplication app( argc, argv );

    const QStringList args = QCoreApplication::arguments();
    if ( args.size() != 3
         && args.size() != 4 )
    {
        std::cerr << "Usage: capture_formation_editor FORMATION_CONF OUTPUT_DIR [BACKGROUND_CONF]" << std::endl;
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

    // the revision history, with a copy of the formation
    const QString background = ( args.size() == 4
                                 ? QFileInfo( args.at( 3 ) ).absoluteFilePath()
                                 : QString() );
    ok &= capture_revision_history( editor, canvas, conf, background,
                                    tmp_dir.filePath( QStringLiteral( "formations" ) ), dir );

    return ok ? 0 : 1;
}
