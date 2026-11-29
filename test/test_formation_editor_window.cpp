// -*-c++-*-

/*!
  \file test_formation_editor_window.cpp
  \brief tests of Undo and Redo of FormationEditorWindow
  (docs/plan/2026-11-28-01_formation-editor-undo.md 4.1, §6)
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

#include "formation_data_view.h"
#include "formation_edit_data.h"
#include "formation_editor_window.h"
#include "main_data.h"
#include "options.h"

#include "test_environment.h"

#include <memory>
#include <vector>

#ifndef SOCCERWINDOW2_TEST_DATA_DIR
#error "SOCCERWINDOW2_TEST_DATA_DIR is not defined."
#endif

namespace {

//! the formation of the tests (see test_formation_edit_history.cpp)
const QByteArray CONF = SOCCERWINDOW2_TEST_DATA_DIR "/formation_undo.conf";

/*!
  closes the modal dialogs shown while it lives, and records their classes:
  an input dialog (New formation) is accepted, the others are rejected.
  A test fails, instead of waiting forever, if an unexpected warning is shown.
*/
class ModalCloser
    : public QObject {
private:
    QTimer M_timer;
    QStringList M_closed;

public:
    ModalCloser()
      {
          connect( &M_timer, &QTimer::timeout,
                   [this]()
                     {
                         QWidget * w = QApplication::activeModalWidget();
                         if ( ! w )
                         {
                             return;
                         }
                         M_closed << QString::fromLatin1( w->metaObject()->className() );
                         if ( QInputDialog * input = qobject_cast< QInputDialog * >( w ) )
                         {
                             input->accept();
                         }
                         else if ( QDialog * dialog = qobject_cast< QDialog * >( w ) )
                         {
                             dialog->reject();
                         }
                         else
                         {
                             w->close();
                         }
                     } );
          M_timer.start( 20 );
      }

    const QStringList & closed() const
      {
          return M_closed;
      }
};

//! the ball, the players and the index on the field, as a text to compare
QString
fieldText( const FormationEditData & edit )
{
    const rcsc::FormationData::Data & state = edit.currentState();
    QString text = QString( "index=%1 ball=(%2,%3)" )
        .arg( edit.currentIndex() )
        .arg( state.ball_.x, 0, 'f', 2 )
        .arg( state.ball_.y, 0, 'f', 2 );
    for ( const rcsc::Vector2D & p : state.players_ )
    {
        text += QString( " (%1,%2)" ).arg( p.x, 0, 'f', 2 ).arg( p.y, 0, 'f', 2 );
    }
    return text;
}

}

/*-------------------------------------------------------------------*/
class TestFormationEditorWindow
    : public QObject {

    Q_OBJECT

private:

    std::unique_ptr< MainData > M_main_data;
    std::unique_ptr< FormationEditorWindow > M_window;

    template < typename T >
    T * find( const char * name )
      {
          return M_window->findChild< T * >( QLatin1String( name ) );
      }

    QAction * undoAction() { return find< QAction >( "formation_editor_undo" ); }
    QAction * redoAction() { return find< QAction >( "formation_editor_redo" ); }
    QAction * addDataAction() { return find< QAction >( "formation_editor_add_data" ); }
    QAction * deleteDataAction() { return find< QAction >( "formation_editor_delete_data" ); }
    QSpinBox * indexSpinBox() { return find< QSpinBox >( "formation_editor_index" ); }
    FormationDataView * dataView() { return find< FormationDataView >( "formation_editor_data_view" ); }
    QPushButton * applyButton() { return find< QPushButton >( "formation_editor_apply" ); }

    std::shared_ptr< FormationEditData > editData()
      {
          return M_main_data->formationEditData();
      }

    int dataCount()
      {
          return static_cast< int >( editData()->formationData()->dataCont().size() );
      }

    //! open the test formation by the entry of --fedit-conf (S13)
    bool openByOption()
      {
          std::vector< QByteArray > args = { "soccerwindow2", "--fedit-conf", CONF };
          std::vector< char * > argv;
          for ( QByteArray & a : args )
          {
              argv.push_back( a.data() );
          }
          if ( ! Options::instance().parseCmdLine( static_cast< int >( argv.size() ), argv.data() ) )
          {
              return false;
          }
          return M_window->openFilesByOption();
      }

private slots:

    void init()
      {
          M_main_data.reset( new MainData() );
          M_window.reset( new FormationEditorWindow( *M_main_data, nullptr ) );

          // the modes are set after the window is created, because the
          // window reads them from the settings (S13)
          Options & opt = Options::instance();
          opt.setFeditPairMode( false );
          opt.setFeditSnapMode( false );
          opt.setFeditPlayerAutoMove( false );
          opt.setFeditDataAutoSelect( false );
          opt.setFeditBallSyncMove( false );
          opt.setFeditAutoBackup( false );

          M_window->show();
          QVERIFY( QTest::qWaitForWindowExposed( M_window.get() ) );
          QVERIFY( openByOption() );
          QVERIFY( editData() );
          QCOMPARE( dataCount(), 5 );
      }

    void cleanup()
      {
          M_window.reset();
          M_main_data.reset();
      }

    void editMenu();
    void undoRedoAddData();
    void keys();
    void fieldKeptAfterUndo();
    void applyWithoutChange();
    void noUndoWhileEditing();
    void historyClearedByOpen();
    void historyClearedByNew();
};

/*-------------------------------------------------------------------*/
//! Undo and Redo at the top of the Edit menu, with the standard keys (S10)
void
TestFormationEditorWindow::editMenu()
{
    QMenu * edit_menu = nullptr;
    for ( QAction * act : M_window->menuBar()->actions() )
    {
        if ( act->menu()
             && act->text() == QLatin1String( "&Edit" ) )
        {
            edit_menu = act->menu();
        }
    }
    QVERIFY( edit_menu );

    const QList< QAction * > actions = edit_menu->actions();
    QVERIFY( actions.size() > 3 );
    QCOMPARE( actions.at( 0 ), undoAction() );
    QCOMPARE( actions.at( 1 ), redoAction() );
    QVERIFY( actions.at( 2 )->isSeparator() );

    QCOMPARE( undoAction()->shortcuts(), QKeySequence::keyBindings( QKeySequence::Undo ) );
    QCOMPARE( redoAction()->shortcuts(), QKeySequence::keyBindings( QKeySequence::Redo ) );

    QVERIFY( ! undoAction()->isEnabled() );
    QVERIFY( ! redoAction()->isEnabled() );
    QCOMPARE( undoAction()->text(), QString( "Undo" ) );
    QCOMPARE( redoAction()->text(), QString( "Redo" ) );
}

/*-------------------------------------------------------------------*/
//! Undo and Redo of Add Data: the list, the index, the texts of the items
void
TestFormationEditorWindow::undoRedoAddData()
{
    editData()->moveBallTo( 10.0, 5.0 );

    addDataAction()->trigger();
    QCOMPARE( dataCount(), 6 );
    QCOMPARE( dataView()->topLevelItemCount(), 6 );
    QCOMPARE( indexSpinBox()->maximum(), 6 );
    QCOMPARE( indexSpinBox()->value(), 6 );
    QVERIFY( undoAction()->isEnabled() );
    QCOMPARE( undoAction()->text(), QString( "Undo Add Data" ) );
    QVERIFY( ! redoAction()->isEnabled() );

    undoAction()->trigger();
    QCOMPARE( dataCount(), 5 );
    QCOMPARE( dataView()->topLevelItemCount(), 5 );
    QCOMPARE( indexSpinBox()->maximum(), 5 );
    QCOMPARE( indexSpinBox()->value(), 0 );
    QVERIFY( ! undoAction()->isEnabled() );
    QCOMPARE( undoAction()->text(), QString( "Undo" ) );
    QVERIFY( redoAction()->isEnabled() );
    QCOMPARE( redoAction()->text(), QString( "Redo Add Data" ) );

    redoAction()->trigger();
    QCOMPARE( dataCount(), 6 );
    QCOMPARE( dataView()->topLevelItemCount(), 6 );
    QCOMPARE( indexSpinBox()->value(), 6 );
    QVERIFY( undoAction()->isEnabled() );
    QVERIFY( ! redoAction()->isEnabled() );
}

/*-------------------------------------------------------------------*/
//! the keys of Undo and Redo in the window
void
TestFormationEditorWindow::keys()
{
    editData()->moveBallTo( 10.0, 5.0 );
    addDataAction()->trigger();
    QCOMPARE( dataCount(), 6 );

    QApplication::setActiveWindow( M_window.get() );
    QVERIFY( QTest::qWaitForWindowActive( M_window.get() ) );
    // not in a line edit, which has its own undo
    dataView()->setFocus();

    QTest::keySequence( M_window.get(), QKeySequence( QKeySequence::Undo ) );
    QCOMPARE( dataCount(), 5 );

    QTest::keySequence( M_window.get(), QKeySequence( QKeySequence::Redo ) );
    QCOMPARE( dataCount(), 6 );
}

/*-------------------------------------------------------------------*/
/*!
  The state on the field after undo and redo is the one restored, even with
  Player Auto Move: the index and the list do not select another data while
  they are updated (S12).
*/
void
TestFormationEditorWindow::fieldKeptAfterUndo()
{
    Options::instance().setFeditPlayerAutoMove( true );

    // the last data selected, and its players moved on the field (not recorded)
    indexSpinBox()->setValue( 5 );
    QCOMPARE( editData()->currentIndex(), 4 );
    editData()->movePlayerTo( 11, 33.0, 3.0 );
    const QString before = fieldText( *editData() );

    deleteDataAction()->trigger();
    QCOMPARE( dataCount(), 4 );
    QCOMPARE( editData()->currentIndex(), -1 );
    QCOMPARE( indexSpinBox()->value(), 0 );
    const QString after = fieldText( *editData() );

    undoAction()->trigger();
    QCOMPARE( dataCount(), 5 );
    QCOMPARE( fieldText( *editData() ), before );
    QCOMPARE( indexSpinBox()->value(), 5 );
    QCOMPARE( dataView()->currentItem(), dataView()->topLevelItem( 4 ) );

    // the row of the current data is removed from the list
    redoAction()->trigger();
    QCOMPARE( dataCount(), 4 );
    QCOMPARE( fieldText( *editData() ), after );
    QCOMPARE( indexSpinBox()->value(), 0 );
    QCOMPARE( indexSpinBox()->maximum(), 4 );
}

/*-------------------------------------------------------------------*/
/*!
  Apply without any change just after opening a formation whose pair is -1
  after the player referring to it: no warning and no step (librcsc L4, S19)
*/
void
TestFormationEditorWindow::applyWithoutChange()
{
    ModalCloser closer;

    QVERIFY( applyButton() );
    applyButton()->click();
    QCoreApplication::processEvents();

    QCOMPARE( closer.closed(), QStringList() );
    QVERIFY( ! editData()->canUndo() );
    QVERIFY( ! undoAction()->isEnabled() );
    QVERIFY( ! editData()->isModified() );
}

/*-------------------------------------------------------------------*/
//! no undo while a value of the data list is edited (S11)
void
TestFormationEditorWindow::noUndoWhileEditing()
{
    editData()->moveBallTo( 10.0, 5.0 );
    addDataAction()->trigger();
    QCOMPARE( dataCount(), 6 );

    QApplication::setActiveWindow( M_window.get() );
    QVERIFY( QTest::qWaitForWindowActive( M_window.get() ) );

    FormationDataView * view = dataView();
    view->editItem( view->topLevelItem( 0 ), 1 );
    QVERIFY( view->isEditing() );

    undoAction()->trigger();
    QCOMPARE( dataCount(), 6 );
    redoAction()->trigger();
    QCOMPARE( dataCount(), 6 );

    // cancel the editing
    QWidget * editor = QApplication::focusWidget();
    QVERIFY( editor );
    QTest::keyClick( editor, Qt::Key_Escape );
    QVERIFY( ! view->isEditing() );

    undoAction()->trigger();
    QCOMPARE( dataCount(), 5 );
}

/*-------------------------------------------------------------------*/
//! opening a formation clears the history (S2)
void
TestFormationEditorWindow::historyClearedByOpen()
{
    editData()->moveBallTo( 10.0, 5.0 );
    addDataAction()->trigger();
    undoAction()->trigger();
    QVERIFY( redoAction()->isEnabled() );

    QVERIFY( openByOption() );
    QVERIFY( ! editData()->canUndo() );
    QVERIFY( ! editData()->canRedo() );
    QVERIFY( ! undoAction()->isEnabled() );
    QVERIFY( ! redoAction()->isEnabled() );
}

/*-------------------------------------------------------------------*/
//! New formation clears the history (S2). Not modified, so no question is asked.
void
TestFormationEditorWindow::historyClearedByNew()
{
    editData()->moveBallTo( 10.0, 5.0 );
    addDataAction()->trigger();
    undoAction()->trigger();
    QVERIFY( ! editData()->isModified() );
    // the address of a new one may be the same as the old one's
    const std::weak_ptr< FormationEditData > opened = editData();

    QAction * new_act = nullptr;
    for ( QAction * act : M_window->findChildren< QAction * >() )
    {
        if ( act->text() == QLatin1String( "New formation" ) )
        {
            new_act = act;
        }
    }
    QVERIFY( new_act );

    {
        ModalCloser closer;
        new_act->trigger();
        QCOMPARE( closer.closed(), QStringList() << "QInputDialog" );
    }

    QVERIFY( opened.expired() );
    QCOMPARE( dataCount(), 1 );
    QVERIFY( ! editData()->canUndo() );
    QVERIFY( ! editData()->canRedo() );
    QVERIFY( ! undoAction()->isEnabled() );
    QVERIFY( ! redoAction()->isEnabled() );
}

SOCCERWINDOW2_GUI_TEST_MAIN( TestFormationEditorWindow )

#include "test_formation_editor_window.moc"
