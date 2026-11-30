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

#include "field_canvas.h"
#include "formation_data_view.h"
#include "formation_edit_data.h"
#include "formation_editor_window.h"
#include "main_data.h"
#include "options.h"

#include "test_environment.h"

#include <cmath>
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
  an input dialog (New formation) is accepted, a message box is answered by
  the given button if any, and the others are rejected.
  A test fails, instead of waiting forever, if an unexpected warning is shown.
*/
class ModalCloser
    : public QObject {
private:
    QTimer M_timer;
    QStringList M_closed;
    QMessageBox::StandardButton M_message_answer;

public:
    explicit
    ModalCloser( const QMessageBox::StandardButton message_answer = QMessageBox::NoButton )
        : M_message_answer( message_answer )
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
                         QMessageBox * box = qobject_cast< QMessageBox * >( w );
                         if ( QInputDialog * input = qobject_cast< QInputDialog * >( w ) )
                         {
                             input->accept();
                         }
                         else if ( box
                                   && M_message_answer != QMessageBox::NoButton
                                   && box->button( M_message_answer ) )
                         {
                             box->button( M_message_answer )->click();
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

/*!
  a window that stands for the main window, where the field is operated:
  a button and a line edit to have the focus
*/
class OtherWindow
    : public QWidget {
public:
    QPushButton * M_button;
    QLineEdit * M_line_edit;

    OtherWindow()
        : M_button( new QPushButton( "button" ) ),
          M_line_edit( new QLineEdit() )
      {
          QVBoxLayout * layout = new QVBoxLayout( this );
          layout->addWidget( M_button );
          layout->addWidget( M_line_edit );
      }

    //! show and activate it
    bool activate()
      {
          this->show();
          if ( ! QTest::qWaitForWindowExposed( this ) )
          {
              return false;
          }
          QApplication::setActiveWindow( this );
          return QTest::qWaitForWindowActive( this );
      }
};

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
    QAction * reverseYAction() { return find< QAction >( "formation_editor_reverse_y" ); }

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
    void keysInOtherWindow();
    void keysDisabledWhileHidden();
    void reverseY();
    void fieldCanvas();
    void columnWidths();
    void droppedIndex();
    void indexColumnNotEdited();
    void savePromptCancelled();
    void gridSizeRange();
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

/*-------------------------------------------------------------------*/
/*!
  the keys work in another window (the main window) while the editor is
  shown. A line edit with the focus takes them for its own undo (S15).
*/
void
TestFormationEditorWindow::keysInOtherWindow()
{
    editData()->moveBallTo( 10.0, 5.0 );
    addDataAction()->trigger();
    QCOMPARE( dataCount(), 6 );

    OtherWindow other;
    QVERIFY( other.activate() );

    other.M_button->setFocus();
    QTest::keySequence( other.M_button, QKeySequence( QKeySequence::Undo ) );
    QCOMPARE( dataCount(), 5 );
    QTest::keySequence( other.M_button, QKeySequence( QKeySequence::Redo ) );
    QCOMPARE( dataCount(), 6 );

    other.M_line_edit->setFocus();
    QTest::keyClicks( other.M_line_edit, "abc" );
    QTest::keySequence( other.M_line_edit, QKeySequence( QKeySequence::Undo ) );
    QVERIFY( other.M_line_edit->text() != QLatin1String( "abc" ) );
    QCOMPARE( dataCount(), 6 );
}

/*-------------------------------------------------------------------*/
//! the editor hidden: Undo and Redo are disabled, and their keys do nothing (S15)
void
TestFormationEditorWindow::keysDisabledWhileHidden()
{
    editData()->moveBallTo( 10.0, 5.0 );
    addDataAction()->trigger();
    QVERIFY( undoAction()->isEnabled() );

    M_window->hide();
    QVERIFY( ! undoAction()->isEnabled() );
    QCOMPARE( undoAction()->text(), QString( "Undo Add Data" ) );

    OtherWindow other;
    QVERIFY( other.activate() );
    other.M_button->setFocus();
    QTest::keySequence( other.M_button, QKeySequence( QKeySequence::Undo ) );
    QCOMPARE( dataCount(), 6 );

    M_window->show();
    QVERIFY( QTest::qWaitForWindowExposed( M_window.get() ) );
    QVERIFY( undoAction()->isEnabled() );
}

/*-------------------------------------------------------------------*/
//! ReverseY is one step, and the views are updated (S14)
void
TestFormationEditorWindow::reverseY()
{
    // the data 1 on the field: the ball at (-30, -20)
    Options::instance().setFeditPlayerAutoMove( true );
    indexSpinBox()->setValue( 2 );
    QCOMPARE( editData()->currentState().ball_.y, -20.0 );

    reverseYAction()->trigger();
    QCOMPARE( editData()->currentState().ball_.y, 20.0 );
    QVERIFY( undoAction()->isEnabled() );
    QCOMPARE( undoAction()->text(), QString( "Undo ReverseY" ) );

    undoAction()->trigger();
    QCOMPARE( editData()->currentState().ball_.y, -20.0 );
    QCOMPARE( editData()->currentIndex(), 1 );
}

/*-------------------------------------------------------------------*/
/*!
  a drag and the right button on the field (FieldCanvas): a step for the
  drag, and one for the consecutive moves of the ball (D7). feditEdited()
  updates Undo, as connected by the main window. A click without a move is
  no step (S14).
*/
void
TestFormationEditorWindow::fieldCanvas()
{
    // the data 0 on the field: the player 7 at (0, -12)
    Options::instance().setFeditPlayerAutoMove( true );
    indexSpinBox()->setValue( 1 );
    Options::instance().setFeditPlayerAutoMove( false );

    FieldCanvas canvas( *M_main_data );
    connect( &canvas, SIGNAL( feditEdited() ), M_window.get(), SLOT( updateUndoActions() ) );
    QSignalSpy edited( &canvas, SIGNAL( feditEdited() ) );

    canvas.resize( 640, 480 );
    canvas.show();
    QVERIFY( QTest::qWaitForWindowExposed( &canvas ) );
    canvas.repaint(); // the scale and the center of the field

    const Options & opt = Options::instance();
    const auto screen = [&opt]( const double x, const double y )
                          {
                              return QPoint( qRound( opt.absScreenX( x ) ),
                                             qRound( opt.absScreenY( y ) ) );
                          };

    const rcsc::Vector2D p7 = editData()->currentState().players_[6];
    const QPoint from = screen( p7.x, p7.y );
    const QPoint to = screen( p7.x + 5.0, p7.y + 3.0 );

    // a click without a move
    QTest::mousePress( &canvas, Qt::LeftButton, Qt::NoModifier, from );
    QVERIFY( editData()->isRecording() );
    QTest::mouseRelease( &canvas, Qt::LeftButton, Qt::NoModifier, from );
    QVERIFY( ! editData()->isRecording() );
    QCOMPARE( editData()->history().undoCount(), std::size_t( 0 ) );

    // a drag
    // FieldCanvas takes the moves after the first one as a drag
    QTest::mousePress( &canvas, Qt::LeftButton, Qt::NoModifier, from );
    for ( const QPoint & p : { ( from + to ) / 2, to } )
    {
        QMouseEvent move( QEvent::MouseMove, QPointF( p ), QPointF( canvas.mapToGlobal( p ) ),
                          Qt::NoButton, Qt::LeftButton, Qt::NoModifier );
        QApplication::sendEvent( &canvas, &move );
    }
    QTest::mouseRelease( &canvas, Qt::LeftButton, Qt::NoModifier, to );
    QCOMPARE( edited.count(), 2 );
    QCOMPARE( editData()->history().undoCount(), std::size_t( 1 ) );
    QVERIFY( editData()->currentState().players_[6].dist( p7 ) > 4.0 );
    QVERIFY( undoAction()->isEnabled() );
    QCOMPARE( undoAction()->text(), QString( "Undo Move Player 7" ) );

    // the right button, twice: one step (D7)
    QTest::mousePress( &canvas, Qt::RightButton, Qt::NoModifier, screen( 10.0, 5.0 ) );
    QTest::mouseRelease( &canvas, Qt::RightButton, Qt::NoModifier, screen( 10.0, 5.0 ) );
    QTest::mousePress( &canvas, Qt::RightButton, Qt::NoModifier, screen( 20.0, -5.0 ) );
    QTest::mouseRelease( &canvas, Qt::RightButton, Qt::NoModifier, screen( 20.0, -5.0 ) );
    QCOMPARE( edited.count(), 4 );
    QCOMPARE( editData()->history().undoCount(), std::size_t( 2 ) );
    QCOMPARE( undoAction()->text(), QString( "Undo Move Ball" ) );

    undoAction()->trigger();
    undoAction()->trigger();
    QCOMPARE( editData()->currentState().players_[6].x, p7.x );
    QCOMPARE( editData()->currentState().players_[6].y, p7.y );
}

/*-------------------------------------------------------------------*/
/*!
  the X and Y columns of the data list show the values without cutting them,
  even in a narrow window. The window in its size hint (its first size on a
  large screen; the screen of the offscreen platform is small) has the three
  columns in the list. The X and Y columns share the width when the window
  is widened (S16).
*/
void
TestFormationEditorWindow::columnWidths()
{
    FormationDataView * view = dataView();
    const auto columns = [view]()
                           {
                               return view->columnWidth( 0 ) + view->columnWidth( 1 ) + view->columnWidth( 2 );
                           };
    const int value_width = view->fontMetrics().horizontalAdvance( QStringLiteral( "-54.50" ) );

    // narrower than the size hint (the minimum width): not cut, with a scroll bar
    M_window->resize( M_window->minimumWidth(), M_window->height() );
    QCoreApplication::processEvents();
    QVERIFY( view->viewport()->width() < view->columnWidth( 0 ) + 2 * value_width );
    QVERIFY( view->columnWidth( 1 ) > value_width );
    QVERIFY( view->columnWidth( 2 ) > value_width );

    M_window->resize( M_window->sizeHint() );
    QCoreApplication::processEvents();
    QVERIFY( view->columnWidth( 1 ) > value_width );
    QVERIFY( view->columnWidth( 2 ) > value_width );
    QVERIFY( columns() <= view->viewport()->width() + 1 );

    const int x_width = view->columnWidth( 1 );
    M_window->resize( M_window->width() + 200, M_window->height() );
    QCoreApplication::processEvents();
    QVERIFY( view->columnWidth( 1 ) > x_width );
    QVERIFY( std::abs( view->columnWidth( 1 ) - view->columnWidth( 2 ) ) <= 1 );
    QVERIFY( std::abs( columns() - view->viewport()->width() ) <= 1 );
}

/*-------------------------------------------------------------------*/
/*!
  a data dropped in the list goes where the drop indicator shows, dragged
  down or up (S16)
*/
void
TestFormationEditorWindow::droppedIndex()
{
    // down: below the data 2, or above it
    QCOMPARE( FormationDataView::droppedIndex( 0, 2, false ), 2 );
    QCOMPARE( FormationDataView::droppedIndex( 0, 2, true ), 1 );
    // up: below the data 1 (it went above the data 1), or above it
    QCOMPARE( FormationDataView::droppedIndex( 3, 1, false ), 2 );
    QCOMPARE( FormationDataView::droppedIndex( 3, 1, true ), 1 );
    // to the top
    QCOMPARE( FormationDataView::droppedIndex( 3, 0, true ), 0 );
    // onto itself, or next to it: not moved
    QCOMPARE( FormationDataView::droppedIndex( 2, 2, false ), 2 );
    QCOMPARE( FormationDataView::droppedIndex( 2, 2, true ), 2 );
    QCOMPARE( FormationDataView::droppedIndex( 2, 1, false ), 2 );
    QCOMPARE( FormationDataView::droppedIndex( 2, 3, true ), 2 );
}

/*-------------------------------------------------------------------*/
/*!
  the index column of the data list is not edited, and a double click on it
  expands the data; the coordinates are edited (S16)
*/
void
TestFormationEditorWindow::indexColumnNotEdited()
{
    FormationDataView * view = dataView();
    QTreeWidgetItem * item = view->topLevelItem( 1 );
    QVERIFY( item );

    view->editItem( item, 0 );
    QVERIFY( ! view->isEditing() );
    view->editItem( item->child( 6 ), 0 );
    QVERIFY( ! view->isEditing() );

    view->editItem( item, 1 );
    QVERIFY( view->isEditing() );
    QTest::keyClick( QApplication::focusWidget(), Qt::Key_Escape );
    QVERIFY( ! view->isEditing() );

    // a double click as from a mouse: press, release, double click, release
    // (QTest::mouseDClick() sends only the double click). The window in its
    // size hint (its first size on a large screen): in the minimum width of
    // the offscreen platform, the list can be narrower than the index column,
    // depending on the fonts.
    M_window->resize( M_window->sizeHint() );
    QCoreApplication::processEvents();
    QVERIFY( ! item->isExpanded() );
    const QRect rect = view->visualItemRect( item );
    const QPoint index_pos( view->columnWidth( 0 ) / 2, rect.center().y() );
    QVERIFY( view->viewport()->rect().contains( index_pos ) );
    QCOMPARE( view->itemAt( index_pos ), item );
    QTest::mouseClick( view->viewport(), Qt::LeftButton, Qt::NoModifier, index_pos );
    QTest::mouseDClick( view->viewport(), Qt::LeftButton, Qt::NoModifier, index_pos );
    QTest::mouseRelease( view->viewport(), Qt::LeftButton, Qt::NoModifier, index_pos );
    QVERIFY( item->isExpanded() );
    QVERIFY( ! view->isEditing() );
}

/*-------------------------------------------------------------------*/
/*!
  Yes to "Data is changed. Save?", then the file dialog of Save As
  cancelled: the window is not closed, and the changes are kept (S16)
*/
void
TestFormationEditorWindow::savePromptCancelled()
{
    // a new formation has no file, and is modified until saved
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
    }
    QVERIFY( editData()->isModified() );
    const std::shared_ptr< FormationEditData > created = editData();

    {
        ModalCloser closer( QMessageBox::Yes );
        QVERIFY( ! M_window->close() );
        QCOMPARE( closer.closed(), QStringList() << "QMessageBox" << "QFileDialog" );
    }
    QVERIFY( M_window->isVisible() );
    QCOMPARE( editData(), created );
    QVERIFY( editData()->isModified() );

    // Cancel
    {
        ModalCloser closer( QMessageBox::Cancel );
        QVERIFY( ! M_window->close() );
    }
    QVERIFY( M_window->isVisible() );
}

/*-------------------------------------------------------------------*/
//! the grid size of the tool bar is in the range that the editor takes (S16)
void
TestFormationEditorWindow::gridSizeRange()
{
    QDoubleSpinBox * grid = M_window->findChild< QDoubleSpinBox * >();
    QVERIFY( grid );
    QCOMPARE( grid->minimum(), 0.1 );
    QCOMPARE( grid->maximum(), 2.0 );
}

SOCCERWINDOW2_GUI_TEST_MAIN( TestFormationEditorWindow )

#include "test_formation_editor_window.moc"
