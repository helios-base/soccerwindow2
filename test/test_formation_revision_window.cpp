// -*-c++-*-

/*!
  \file test_formation_revision_window.cpp
  \brief tests of the revision history in the formation editor window: the
  saves with the memo dialog
  (docs/plan/2026-11-30-00_formation-revision-history.md 4.2, §6)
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

#include "formation_edit_data.h"
#include "formation_editor_window.h"
#include "formation_revision_store.h"
#include "main_data.h"
#include "options.h"

#include "modal_closer.h"
#include "test_environment.h"

#include <memory>
#include <vector>

#ifndef SOCCERWINDOW2_TEST_DATA_DIR
#error "SOCCERWINDOW2_TEST_DATA_DIR is not defined."
#endif

namespace {

//! the test formation: 5 data
const QString CONF = QStringLiteral( SOCCERWINDOW2_TEST_DATA_DIR "/formation_undo.conf" );

QByteArray
readFile( const QString & path )
{
    QFile file( path );
    if ( ! file.open( QIODevice::ReadOnly ) )
    {
        return QByteArray();
    }
    return file.readAll();
}

bool
writeFile( const QString & path,
           const QByteArray & bytes )
{
    QFile file( path );
    return file.open( QIODevice::WriteOnly )
        && file.write( bytes ) == bytes.size();
}

/*!
  what the memo dialog showed, and how it is answered
*/
struct MemoAnswer {
    // the answer
    bool accept_ = true;
    QString memo_;
    int set_continue_ = -1; //!< -1: as shown, 0: unchecked, 1: checked

    // what was shown
    int shown_ = 0;
    bool note_visible_ = false;
    QString note_;
    QString summary_;
    bool continue_enabled_ = false;
    bool continue_checked_ = false;
    QString change_summary_;
    QString change_memo_;
    bool change_memo_visible_ = false;
};

//! answer the memo dialog by the answer, and record what it showed
void
answerMemo( QWidget * w,
            MemoAnswer * answer )
{
    QDialog * dialog = qobject_cast< QDialog * >( w );
    QLabel * note = w->findChild< QLabel * >( QStringLiteral( "formation_memo_note" ) );
    QLabel * summary = w->findChild< QLabel * >( QStringLiteral( "formation_memo_summary" ) );
    QCheckBox * cont = w->findChild< QCheckBox * >( QStringLiteral( "formation_memo_continue" ) );
    QLabel * change_summary = w->findChild< QLabel * >( QStringLiteral( "formation_memo_change_summary" ) );
    QPlainTextEdit * change_memo = w->findChild< QPlainTextEdit * >( QStringLiteral( "formation_memo_change_memo" ) );
    QPlainTextEdit * memo = w->findChild< QPlainTextEdit * >( QStringLiteral( "formation_memo_text" ) );
    if ( ! dialog || ! note || ! summary || ! cont || ! change_summary || ! change_memo || ! memo )
    {
        qWarning( "the widgets of the memo dialog are not found" );
        w->close();
        return;
    }

    ++answer->shown_;
    answer->note_visible_ = note->isVisibleTo( w );
    answer->note_ = note->text();
    answer->summary_ = summary->text();
    answer->continue_enabled_ = cont->isEnabled();
    answer->continue_checked_ = cont->isChecked();
    answer->change_summary_ = change_summary->text();
    answer->change_memo_ = change_memo->toPlainText();
    answer->change_memo_visible_ = change_memo->isVisibleTo( w );

    if ( answer->set_continue_ >= 0 )
    {
        cont->setChecked( answer->set_continue_ == 1 );
    }
    memo->setPlainText( answer->memo_ );

    if ( answer->accept_ )
    {
        dialog->accept();
    }
    else
    {
        dialog->reject();
    }
}

}

/*-------------------------------------------------------------------*/
class TestFormationRevisionWindow
    : public QObject {

    Q_OBJECT

private:

    QTemporaryDir M_tmp_dir;
    int M_count = 0;
    QString M_path; //!< the copy of the test formation opened

    std::unique_ptr< MainData > M_main_data;
    std::unique_ptr< FormationEditorWindow > M_window;

    template < typename T >
    T * find( const char * name )
      {
          return M_window->findChild< T * >( QLatin1String( name ) );
      }

    QAction * saveAction() { return find< QAction >( "formation_editor_save" ); }
    QAction * saveAsAction() { return find< QAction >( "formation_editor_save_as" ); }

    std::shared_ptr< FormationEditData > editData()
      {
          return M_main_data->formationEditData();
      }

    //! add a data of the ball position (an edit to save)
    bool addData( const double x,
                  const double y )
      {
          editData()->moveBallTo( x, y );
          return editData()->addData().empty();
      }

    //! the revisions of the history of a file
    std::vector< FormationRevision > revisionsOf( const QString & path )
      {
          return FormationRevisionStore( FormationRevisionStore::make_default_root( path ) ).list();
      }

    //! open a formation by the entry of --fedit-conf (S21 of the undo plan)
    bool openByOption( const QString & path )
      {
          std::vector< QByteArray > args = { "soccerwindow2", "--fedit-conf", QFile::encodeName( path ) };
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

    //! save by the Save action, with the memo dialog answered
    void save( MemoAnswer * answer,
               const QMessageBox::StandardButton message_answer = QMessageBox::NoButton,
               QStringList * closed = nullptr,
               QStringList * messages = nullptr )
      {
          ModalCloser closer( message_answer );
          closer.setHandler( QStringLiteral( "formation_memo_dialog" ),
                             [answer]( QWidget * w ) { answerMemo( w, answer ); } );
          saveAction()->trigger();
          if ( closed ) *closed = closer.closed();
          if ( messages ) *messages = closer.messages();
      }

    //
    // the revision history dock (Phase 3)
    //

    QTreeWidget * revisionTree() { return find< QTreeWidget >( "formation_revision_tree" ); }
    QPushButton * button( const char * name ) { return find< QPushButton >( name ); }
    QString detailsText() { return find< QLabel >( "formation_revision_details" )->text(); }
    QPlainTextEdit * revisionMemo() { return find< QPlainTextEdit >( "formation_revision_memo" ); }
    QTreeWidget * notesTree() { return find< QTreeWidget >( "formation_revision_notes" ); }

    /*!
      three saves: an external revision of the contents opened, and a change
      of three saves ("first", "second", and the one without a memo)
    */
    void makeHistory()
      {
          const char * memos[] = { "first", "second", "" };
          const double ys[] = { 10.0, -10.0, 20.0 };
          for ( int i = 0; i < 3; ++i )
          {
              QVERIFY( addData( 10.0, ys[i] ) );
              MemoAnswer answer;
              answer.memo_ = QString::fromLatin1( memos[i] );
              save( &answer );
              QCOMPARE( answer.shown_, 1 );
          }
          QCOMPARE( revisionsOf( M_path ).size(), std::size_t( 4 ) );
      }

    //! open a background formation by File > Open background formation
    void openBackgroundByMenu( const QString & path )
      {
          ModalCloser closer;
          closer.setHandler( QStringLiteral( "QFileDialog" ),
                             [&path]( QWidget * w )
                               {
                                   QFileDialog * dialog = qobject_cast< QFileDialog * >( w );
                                   QLineEdit * name = ( dialog
                                                        ? dialog->findChild< QLineEdit * >( QStringLiteral( "fileNameEdit" ) )
                                                        : nullptr );
                                   if ( ! name )
                                   {
                                       w->close();
                                       return;
                                   }
                                   name->setText( path );
                                   QMetaObject::invokeMethod( dialog, "accept", Qt::DirectConnection );
                               } );
          for ( QAction * action : M_window->findChildren< QAction * >() )
          {
              if ( action->text() == QStringLiteral( "Open background formation" ) )
              {
                  action->trigger();
              }
          }
      }

    //! answer an input dialog with the text
    static void answerInput( QWidget * w,
                             const QString & text )
      {
          QInputDialog * dialog = qobject_cast< QInputDialog * >( w );
          if ( ! dialog )
          {
              w->close();
              return;
          }
          dialog->setTextValue( text );
          dialog->accept();
      }

private slots:

    void initTestCase()
      {
          QVERIFY( M_tmp_dir.isValid() );
      }

    void init()
      {
          // a copy of the test formation in a new directory: the history is
          // made next to it
          ++M_count;
          const QString dir = M_tmp_dir.filePath( QStringLiteral( "dir-%1" ).arg( M_count ) );
          QVERIFY( QDir().mkpath( dir ) );
          M_path = dir + QStringLiteral( "/normal.conf" );
          // the bytes are written to a new file: QFile::copy() would copy
          // the permissions, and the test data is read-only in distcheck
          const QByteArray bytes = readFile( CONF );
          QVERIFY( ! bytes.isEmpty() );
          QVERIFY( writeFile( M_path, bytes ) );

          M_main_data = std::make_unique< MainData >();
          M_window = std::make_unique< FormationEditorWindow >( *M_main_data, nullptr );

          Options & opt = Options::instance();
          opt.setFeditPairMode( false );
          opt.setFeditSnapMode( false );
          opt.setFeditPlayerAutoMove( false );
          opt.setFeditDataAutoSelect( false );
          opt.setFeditBallSyncMove( false );

          M_window->show();
          QVERIFY( QTest::qWaitForWindowExposed( M_window.get() ) );
          QVERIFY( openByOption( M_path ) );
          QVERIFY( editData() );
          QVERIFY( saveAction() );
          QVERIFY( saveAsAction() );
      }

    void cleanup()
      {
          M_window.reset();
          M_main_data.reset();
      }

    void saveRecordsRevision();
    void memoCancelled();
    void saveWithoutChange();
    void continueChange();
    void closeWithMemo();
    void closeCancelledByMemo();
    void changedOutside();
    void historyNotWritable();
    void saveAs();

    // Phase 3
    void historyDock();
    void listOfChanges();
    void selectChange();
    void mergeAndSplit();
    void editMemo();
    void notes();
    void deleteRevisions();
    void exportRevision();

    // Phase 4
    void compareRevision();
    void backgroundFromFile();
    void restoreRevision();
    void importBackups();
};

/*-------------------------------------------------------------------*/
void
TestFormationRevisionWindow::saveRecordsRevision()
{
    const QByteArray original = readFile( M_path );
    QVERIFY( addData( 10.0, 10.0 ) );
    QVERIFY( editData()->isModified() );

    MemoAnswer answer;
    answer.memo_ = QStringLiteral( "意図: 右の前のデータを足す" );
    QStringList closed;
    save( &answer, QMessageBox::NoButton, &closed );

    QCOMPARE( answer.shown_, 1 );
    QCOMPARE( closed, QStringList() << QStringLiteral( "FormationMemoDialog" ) );
    // the history starts: where it is
    QVERIFY( answer.note_visible_ );
    QVERIFY( answer.note_.contains( QStringLiteral( ".formation-history" ) ) );
    QCOMPARE( answer.summary_, QStringLiteral( "Data 5 -> 6: +1" ) );
    QVERIFY( answer.continue_enabled_ );
    QVERIFY( ! answer.continue_checked_ );
    QVERIFY( ! editData()->isModified() );

    // the contents before the save, and the save
    const std::vector< FormationRevision > revisions = revisionsOf( M_path );
    QCOMPARE( revisions.size(), std::size_t( 2 ) );
    const FormationRevisionStore store( FormationRevisionStore::make_default_root( M_path ) );
    QCOMPARE( revisions[0].kind_, QStringLiteral( "external" ) );
    QCOMPARE( readFile( store.confPath( revisions[0].id_ ) ), original );
    QCOMPARE( revisions[1].kind_, QStringLiteral( "save" ) );
    QCOMPARE( revisions[1].parent_, revisions[0].id_ );
    QCOMPARE( revisions[1].memo_, answer.memo_ );
    QCOMPARE( revisions[1].summary_, QStringLiteral( "Data 5 -> 6: +1" ) );
    QCOMPARE( readFile( store.confPath( revisions[1].id_ ) ), readFile( M_path ) );

    // no copy of the old automatic backup (D6)
    QCOMPARE( QDir( QFileInfo( M_path ).absolutePath() ).entryList( QStringList() << "normal.conf_*", QDir::Files ).size(), 0 );

    QVERIFY( M_window->statusBar()->currentMessage().contains( revisions[1].id_ ) );
}

/*-------------------------------------------------------------------*/
void
TestFormationRevisionWindow::memoCancelled()
{
    const QByteArray original = readFile( M_path );
    QVERIFY( addData( 10.0, 10.0 ) );

    // Cancel of the memo dialog cancels the save (D5)
    MemoAnswer answer;
    answer.accept_ = false;
    save( &answer );

    QCOMPARE( answer.shown_, 1 );
    QCOMPARE( readFile( M_path ), original );
    QVERIFY( editData()->isModified() );
    QVERIFY( ! QFileInfo::exists( QFileInfo( M_path ).absolutePath() + QStringLiteral( "/.formation-history" ) ) );
}

/*-------------------------------------------------------------------*/
void
TestFormationRevisionWindow::saveWithoutChange()
{
    QVERIFY( addData( 10.0, 10.0 ) );
    MemoAnswer first;
    save( &first );
    QCOMPARE( first.shown_, 1 );
    QCOMPARE( revisionsOf( M_path ).size(), std::size_t( 2 ) );

    // no memo dialog and no revision (S9)
    MemoAnswer second;
    QStringList closed;
    save( &second, QMessageBox::NoButton, &closed );
    QCOMPARE( second.shown_, 0 );
    QVERIFY( closed.isEmpty() );
    QCOMPARE( revisionsOf( M_path ).size(), std::size_t( 2 ) );
    QVERIFY( M_window->statusBar()->currentMessage().contains( QStringLiteral( "no revision" ) ) );
}

/*-------------------------------------------------------------------*/
void
TestFormationRevisionWindow::continueChange()
{
    QVERIFY( addData( 10.0, 10.0 ) );
    MemoAnswer first;
    first.memo_ = QStringLiteral( "intent" );
    save( &first );
    QVERIFY( ! first.continue_checked_ );

    // the next save continues the change by default (D10)
    QVERIFY( addData( 10.0, -10.0 ) );
    MemoAnswer second;
    second.memo_ = QStringLiteral( "tweak" );
    save( &second );
    QCOMPARE( second.shown_, 1 );
    QVERIFY( second.continue_enabled_ );
    QVERIFY( second.continue_checked_ );
    QCOMPARE( second.summary_, QStringLiteral( "Data 6 -> 7: +1" ) );
    QCOMPARE( second.change_summary_, QStringLiteral( "Data 5 -> 7: +2" ) );
    QCOMPARE( second.change_memo_, QStringLiteral( "intent" ) );
    QVERIFY( second.change_memo_visible_ );

    // unchecked: a new change
    QVERIFY( addData( -10.0, 10.0 ) );
    MemoAnswer third;
    third.memo_ = QStringLiteral( "another" );
    third.set_continue_ = 0;
    save( &third );
    QVERIFY( third.continue_checked_ );
    QCOMPARE( third.change_memo_, QStringLiteral( "intent\n\ntweak" ) );

    const std::vector< FormationRevision > revisions = revisionsOf( M_path );
    QCOMPARE( revisions.size(), std::size_t( 4 ) );
    QVERIFY( ! revisions[1].continues_ );
    QVERIFY( revisions[2].continues_ );
    QCOMPARE( revisions[2].memo_, QStringLiteral( "tweak" ) );
    QVERIFY( ! revisions[3].continues_ );
    QCOMPARE( revisions[3].memo_, QStringLiteral( "another" ) );
}

/*-------------------------------------------------------------------*/
void
TestFormationRevisionWindow::closeWithMemo()
{
    QVERIFY( addData( 10.0, 10.0 ) );

    // "Data is changed. Save?" Yes, then the memo
    MemoAnswer answer;
    answer.memo_ = QStringLiteral( "saved at close" );
    ModalCloser closer( QMessageBox::Yes );
    closer.setHandler( QStringLiteral( "formation_memo_dialog" ),
                       [&answer]( QWidget * w ) { answerMemo( w, &answer ); } );
    M_window->close();

    QCOMPARE( closer.closed(), QStringList() << QStringLiteral( "QMessageBox" ) << QStringLiteral( "FormationMemoDialog" ) );
    QVERIFY( ! M_window->isVisible() );
    const std::vector< FormationRevision > revisions = revisionsOf( M_path );
    QCOMPARE( revisions.size(), std::size_t( 2 ) );
    QCOMPARE( revisions[1].memo_, QStringLiteral( "saved at close" ) );
}

/*-------------------------------------------------------------------*/
void
TestFormationRevisionWindow::closeCancelledByMemo()
{
    const QByteArray original = readFile( M_path );
    QVERIFY( addData( 10.0, 10.0 ) );

    // Cancel of the memo dialog keeps the window and the changes (S11)
    MemoAnswer answer;
    answer.accept_ = false;
    ModalCloser closer( QMessageBox::Yes );
    closer.setHandler( QStringLiteral( "formation_memo_dialog" ),
                       [&answer]( QWidget * w ) { answerMemo( w, &answer ); } );
    M_window->close();

    QCOMPARE( answer.shown_, 1 );
    QVERIFY( M_window->isVisible() );
    QVERIFY( editData()->isModified() );
    QCOMPARE( readFile( M_path ), original );
}

/*-------------------------------------------------------------------*/
void
TestFormationRevisionWindow::changedOutside()
{
    QVERIFY( addData( 10.0, 10.0 ) );
    MemoAnswer first;
    save( &first );

    // changed outside the editor while it is open
    QByteArray outside = readFile( CONF );
    outside.replace( "\"OffensiveHalf\"", "\"SideHalf\"" );
    QVERIFY( writeFile( M_path, outside ) );

    QVERIFY( addData( 10.0, -10.0 ) );
    MemoAnswer second;
    save( &second );
    QCOMPARE( second.shown_, 1 );
    QVERIFY( second.note_visible_ );
    QVERIFY( second.note_.contains( QStringLiteral( "changed outside" ) ) );
    QVERIFY( second.continue_enabled_ );
    QVERIFY( ! second.continue_checked_ );

    const std::vector< FormationRevision > revisions = revisionsOf( M_path );
    QCOMPARE( revisions.size(), std::size_t( 4 ) );
    QCOMPARE( revisions[2].kind_, QStringLiteral( "external" ) );
    QCOMPARE( readFile( FormationRevisionStore( FormationRevisionStore::make_default_root( M_path ) ).confPath( revisions[2].id_ ) ),
              outside );
    QCOMPARE( revisions[3].parent_, revisions[2].id_ );
}

/*-------------------------------------------------------------------*/
void
TestFormationRevisionWindow::historyNotWritable()
{
    // a file of the name of the history directory
    QVERIFY( writeFile( QFileInfo( M_path ).absolutePath() + QStringLiteral( "/.formation-history" ), "file" ) );
    QVERIFY( addData( 10.0, 10.0 ) );

    // "Save anyway?" Yes, then the formation is saved with a warning
    MemoAnswer answer;
    QStringList closed;
    QStringList messages;
    save( &answer, QMessageBox::Yes, &closed, &messages );

    QCOMPARE( answer.shown_, 1 );
    QCOMPARE( closed,
              QStringList() << QStringLiteral( "FormationMemoDialog" )
              << QStringLiteral( "QMessageBox" ) << QStringLiteral( "QMessageBox" ) );
    QCOMPARE( messages.size(), 2 );
    QVERIFY( messages[0].contains( QStringLiteral( "Save anyway?" ) ) );
    QVERIFY( messages[1].contains( QStringLiteral( "Saved the formation, but could not record" ) ) );

    QVERIFY( ! editData()->isModified() );
    const std::optional< FormationContents > saved = FormationContents::create_from_file( M_path.toStdString() );
    QVERIFY( saved );
    QCOMPARE( saved->state_.data_->dataCont().size(), std::size_t( 6 ) );
}

/*-------------------------------------------------------------------*/
void
TestFormationRevisionWindow::saveAs()
{
    QVERIFY( addData( 10.0, 10.0 ) );
    MemoAnswer first;
    first.memo_ = QStringLiteral( "first" );
    save( &first );
    const std::vector< FormationRevision > origin = revisionsOf( M_path );
    QCOMPARE( origin.size(), std::size_t( 2 ) );

    // Save As to a new file: a new history with the origin (S10)
    QVERIFY( addData( 10.0, -10.0 ) );
    const QString other = QFileInfo( M_path ).absolutePath() + QStringLiteral( "/other" ); // .conf is added
    MemoAnswer answer;
    answer.memo_ = QStringLiteral( "copied" );
    {
        ModalCloser closer;
        closer.setHandler( QStringLiteral( "QFileDialog" ),
                           [other]( QWidget * w )
                             {
                                 // The dialog starts with the current file selected, and
                                 // selectFile() may be overridden while the directory is
                                 // loaded: the path is typed in the file name field.
                                 QFileDialog * dialog = qobject_cast< QFileDialog * >( w );
                                 QLineEdit * name = ( dialog
                                                      ? dialog->findChild< QLineEdit * >( QStringLiteral( "fileNameEdit" ) )
                                                      : nullptr );
                                 if ( ! name )
                                 {
                                     qWarning( "the file name field of the file dialog is not found" );
                                     w->close();
                                     return;
                                 }
                                 name->setText( other );
                                 // accept() is protected in Qt6: through the slot
                                 QMetaObject::invokeMethod( dialog, "accept", Qt::DirectConnection );
                             } );
        closer.setHandler( QStringLiteral( "formation_memo_dialog" ),
                           [&answer]( QWidget * w ) { answerMemo( w, &answer ); } );
        saveAsAction()->trigger();
    }

    const QString other_conf = other + QStringLiteral( ".conf" );
    QVERIFY( QFileInfo::exists( other_conf ) );
    QCOMPARE( answer.shown_, 1 );
    QVERIFY( ! answer.continue_enabled_ );
    QCOMPARE( answer.summary_, QStringLiteral( "Data 6 -> 7: +1" ) );
    QVERIFY( M_window->windowTitle().contains( QStringLiteral( "other.conf" ) ) );

    const std::vector< FormationRevision > revisions = revisionsOf( other_conf );
    QCOMPARE( revisions.size(), std::size_t( 1 ) );
    QCOMPARE( revisions[0].memo_, QStringLiteral( "copied" ) );
    QCOMPARE( revisions[0].origin_file_, QStringLiteral( "../../normal.conf" ) );
    QCOMPARE( revisions[0].origin_revision_, origin[1].id_ );
    QCOMPARE( revisionsOf( M_path ).size(), std::size_t( 2 ) );

    // Save goes to the new file, and continues its change by default
    QVERIFY( addData( -10.0, 10.0 ) );
    MemoAnswer next;
    save( &next );
    QVERIFY( next.continue_checked_ );
    QCOMPARE( revisionsOf( other_conf ).size(), std::size_t( 2 ) );
    QCOMPARE( revisionsOf( M_path ).size(), std::size_t( 2 ) );
}

/*-------------------------------------------------------------------*/
void
TestFormationRevisionWindow::historyDock()
{
    QDockWidget * dock = find< QDockWidget >( "formation_revision_dock" );
    QAction * action = find< QAction >( "formation_editor_show_revision_history" );
    QVERIFY( dock );
    QVERIFY( action );

    // hidden at first, and View > Revision History shows it (S14)
    QVERIFY( dock->isHidden() );
    QVERIFY( ! action->isChecked() );
    bool in_menu = false;
    for ( QAction * menu : M_window->menuBar()->actions() )
    {
        in_menu = in_menu || ( menu->menu() && menu->menu()->actions().contains( action ) );
    }
    QVERIFY( in_menu );

    action->trigger();
    QVERIFY( dock->isVisible() );

    // the state is kept by the settings: saved when the window is deleted
    M_window.reset();
    M_window = std::make_unique< FormationEditorWindow >( *M_main_data, nullptr );
    M_window->show();
    QVERIFY( QTest::qWaitForWindowExposed( M_window.get() ) );
    dock = find< QDockWidget >( "formation_revision_dock" );
    QVERIFY( dock->isVisible() );

    // hidden again for the other tests
    find< QAction >( "formation_editor_show_revision_history" )->trigger();
    QVERIFY( dock->isHidden() );
}

/*-------------------------------------------------------------------*/
void
TestFormationRevisionWindow::listOfChanges()
{
    // no revisions yet
    QTreeWidget * tree = revisionTree();
    QVERIFY( tree );
    QCOMPARE( tree->topLevelItemCount(), 0 );
    QVERIFY( find< QLabel >( "formation_revision_file" )->text().contains( QStringLiteral( "no revisions yet" ) ) );

    // updated at each save
    makeHistory();
    QVERIFY( find< QLabel >( "formation_revision_file" )->text().contains( QStringLiteral( "4 revisions in 2 changes" ) ) );

    // the newest change first, its revisions newest first (S14, S28, D16)
    QCOMPARE( tree->topLevelItemCount(), 2 );
    QTreeWidgetItem * change = tree->topLevelItem( 0 );
    QCOMPARE( change->childCount(), 3 );
    QCOMPARE( change->text( 1 ), QStringLiteral( "first" ) );
    QCOMPARE( change->text( 2 ), QStringLiteral( "3 revisions" ) );
    QCOMPARE( change->child( 0 )->text( 1 ), QString() );
    QCOMPARE( change->child( 1 )->text( 1 ), QStringLiteral( "second" ) );
    QCOMPARE( change->child( 2 )->text( 1 ), QStringLiteral( "first" ) );
    QCOMPARE( change->child( 2 )->text( 2 ), QStringLiteral( "Data 5 -> 6: +1" ) );

    QTreeWidgetItem * external = tree->topLevelItem( 1 );
    QCOMPARE( external->childCount(), 0 );
    QCOMPARE( external->text( 1 ), QStringLiteral( "(external)" ) );
    QCOMPARE( external->text( 2 ), QStringLiteral( "First revision: 5 data" ) );

    // the base revision and its change in bold
    QVERIFY( change->font( 0 ).bold() );
    QVERIFY( change->child( 0 )->font( 0 ).bold() );
    QVERIFY( ! change->child( 1 )->font( 0 ).bold() );
    QVERIFY( ! external->font( 0 ).bold() );

    // a file that could not be read is counted, after Refresh (S6)
    QLabel * problems = find< QLabel >( "formation_revision_problems" );
    QVERIFY( problems->isHidden() );
    QVERIFY( writeFile( FormationRevisionStore::make_default_root( M_path )
                        + QStringLiteral( "/20261130T000000Z-00000000.json" ),
                        "{ broken" ) );
    button( "formation_revision_refresh" )->click();
    QVERIFY( ! problems->isHidden() );
    QCOMPARE( problems->text(), QStringLiteral( "1 file in the history could not be read." ) );
    QCOMPARE( tree->topLevelItemCount(), 2 );
}

/*-------------------------------------------------------------------*/
void
TestFormationRevisionWindow::selectChange()
{
    makeHistory();
    QTreeWidget * tree = revisionTree();

    // the change: the summary of the whole change and its memos (S26, S28)
    tree->setCurrentItem( tree->topLevelItem( 0 ) );
    QVERIFY( detailsText().contains( QStringLiteral( "Change of 3 revisions" ) ) );
    QVERIFY( detailsText().contains( QStringLiteral( "Changes of the whole change: Data 5 -> 8: +3" ) ) );
    QVERIFY( revisionMemo()->isReadOnly() );
    QCOMPARE( revisionMemo()->toPlainText(), QStringLiteral( "first\n\nsecond" ) );
    QVERIFY( ! button( "formation_revision_save_memo" )->isEnabled() );
    QVERIFY( button( "formation_revision_merge" )->isEnabled() ); // the external revision before it
    QVERIFY( ! button( "formation_revision_split" )->isEnabled() );
    QVERIFY( button( "formation_revision_export" )->isEnabled() );
    QVERIFY( button( "formation_revision_delete" )->isEnabled() );

    // a revision of the change
    tree->setCurrentItem( tree->topLevelItem( 0 )->child( 1 ) );
    const std::vector< FormationRevision > revisions = revisionsOf( M_path );
    QVERIFY( detailsText().contains( QStringLiteral( "Kind: save" ) ) );
    QVERIFY( detailsText().contains( QStringLiteral( "ID: " ) + revisions[2].id_ ) );
    QVERIFY( detailsText().contains( QStringLiteral( "Parent: " ) + revisions[1].id_ ) );
    QVERIFY( detailsText().contains( QStringLiteral( "Changes: Data 6 -> 7: +1" ) ) );
    QVERIFY( ! revisionMemo()->isReadOnly() );
    QCOMPARE( revisionMemo()->toPlainText(), QStringLiteral( "second" ) );
    QVERIFY( ! button( "formation_revision_merge" )->isEnabled() );
    QVERIFY( button( "formation_revision_split" )->isEnabled() );

    // the first revision of the change cannot be split
    tree->setCurrentItem( tree->topLevelItem( 0 )->child( 2 ) );
    QVERIFY( ! button( "formation_revision_split" )->isEnabled() );

    // the first revision has no parent to merge with
    tree->setCurrentItem( tree->topLevelItem( 1 ) );
    QVERIFY( ! button( "formation_revision_merge" )->isEnabled() );
    QVERIFY( detailsText().contains( QStringLiteral( "Parent: none" ) ) );
}

/*-------------------------------------------------------------------*/
void
TestFormationRevisionWindow::mergeAndSplit()
{
    makeHistory();
    QTreeWidget * tree = revisionTree();
    const QString second = revisionsOf( M_path )[2].id_;

    // Split Here at "second": a new change starts at it (S29)
    tree->setCurrentItem( tree->topLevelItem( 0 )->child( 1 ) );
    button( "formation_revision_split" )->click();
    QCOMPARE( tree->topLevelItemCount(), 3 );
    QVERIFY( ! revisionsOf( M_path )[2].continues_ );
    QCOMPARE( tree->topLevelItem( 0 )->childCount(), 2 );
    QCOMPARE( tree->currentItem(), tree->topLevelItem( 0 ) ); // the new change

    // Merge with Previous: back to one change
    QVERIFY( button( "formation_revision_merge" )->isEnabled() );
    button( "formation_revision_merge" )->click();
    QCOMPARE( tree->topLevelItemCount(), 2 );
    QCOMPARE( tree->topLevelItem( 0 )->childCount(), 3 );
    QCOMPARE( revisionsOf( M_path )[2].id_, second );
    QVERIFY( revisionsOf( M_path )[2].continues_ );
    QCOMPARE( tree->currentItem(), tree->topLevelItem( 0 ) );

    // the change of the saves merged with the external revision
    button( "formation_revision_merge" )->click();
    QCOMPARE( tree->topLevelItemCount(), 1 );
    QCOMPARE( tree->topLevelItem( 0 )->childCount(), 4 );
    QVERIFY( ! button( "formation_revision_merge" )->isEnabled() );
}

/*-------------------------------------------------------------------*/
void
TestFormationRevisionWindow::editMemo()
{
    makeHistory();
    QTreeWidget * tree = revisionTree();

    tree->setCurrentItem( tree->topLevelItem( 0 )->child( 0 ) );
    QPushButton * save_memo = button( "formation_revision_save_memo" );
    QVERIFY( ! save_memo->isEnabled() );

    revisionMemo()->setPlainText( QStringLiteral( "third\nwith two lines" ) );
    QVERIFY( save_memo->isEnabled() );
    save_memo->click();

    const FormationRevision rev = revisionsOf( M_path )[3];
    QCOMPARE( rev.memo_, QStringLiteral( "third\nwith two lines" ) );
    QVERIFY( rev.memo_updated_at_.isValid() );

    // the row stays selected, and the list shows the first line
    QCOMPARE( tree->currentItem(), tree->topLevelItem( 0 )->child( 0 ) );
    QCOMPARE( tree->currentItem()->text( 1 ), QStringLiteral( "third" ) );
    QVERIFY( detailsText().contains( QStringLiteral( "Memo changed: " ) ) );
    QVERIFY( ! save_memo->isEnabled() );
}

/*-------------------------------------------------------------------*/
void
TestFormationRevisionWindow::notes()
{
    makeHistory();
    QTreeWidget * tree = revisionTree();
    QTreeWidget * notes = notesTree();
    const QString last = revisionsOf( M_path )[3].id_;
    const FormationRevisionStore store( FormationRevisionStore::make_default_root( M_path ) );

    // a note on the change is added to its last revision
    tree->setCurrentItem( tree->topLevelItem( 0 ) );
    {
        ModalCloser closer;
        closer.setHandler( QStringLiteral( "QInputDialog" ),
                           []( QWidget * w ) { answerInput( w, QStringLiteral( "効果あり" ) ); } );
        button( "formation_revision_add_note" )->click();
    }
    QCOMPARE( notes->topLevelItemCount(), 1 );
    QCOMPARE( notes->topLevelItem( 0 )->text( 2 ), QStringLiteral( "効果あり" ) );
    QCOMPARE( store.notes( last ).size(), std::size_t( 1 ) );

    // shown with the revision too, and not with another revision
    tree->setCurrentItem( tree->topLevelItem( 0 )->child( 0 ) );
    QCOMPARE( notes->topLevelItemCount(), 1 );
    tree->setCurrentItem( tree->topLevelItem( 0 )->child( 1 ) );
    QCOMPARE( notes->topLevelItemCount(), 0 );

    // edit
    tree->setCurrentItem( tree->topLevelItem( 0 )->child( 0 ) );
    notes->setCurrentItem( notes->topLevelItem( 0 ) );
    {
        ModalCloser closer;
        closer.setHandler( QStringLiteral( "QInputDialog" ),
                           []( QWidget * w ) { answerInput( w, QStringLiteral( "3 試合で効果あり" ) ); } );
        button( "formation_revision_edit_note" )->click();
    }
    QCOMPARE( store.notes( last ).at( 0 ).text_, QStringLiteral( "3 試合で効果あり" ) );
    QVERIFY( store.notes( last ).at( 0 ).updated_at_.isValid() );
    QCOMPARE( notes->topLevelItem( 0 )->text( 2 ), QStringLiteral( "3 試合で効果あり" ) );

    // remove: No keeps it, Yes removes it
    notes->setCurrentItem( notes->topLevelItem( 0 ) );
    {
        ModalCloser closer( QMessageBox::No );
        button( "formation_revision_remove_note" )->click();
    }
    QCOMPARE( store.notes( last ).size(), std::size_t( 1 ) );
    notes->setCurrentItem( notes->topLevelItem( 0 ) );
    {
        ModalCloser closer( QMessageBox::Yes );
        button( "formation_revision_remove_note" )->click();
    }
    QVERIFY( store.notes( last ).empty() );
    QCOMPARE( notes->topLevelItemCount(), 0 );
}

/*-------------------------------------------------------------------*/
void
TestFormationRevisionWindow::deleteRevisions()
{
    makeHistory();
    QTreeWidget * tree = revisionTree();
    const QString external = revisionsOf( M_path )[0].id_;

    // No keeps the revision (S17)
    tree->setCurrentItem( tree->topLevelItem( 1 ) );
    {
        ModalCloser closer( QMessageBox::No );
        button( "formation_revision_delete" )->click();
        QCOMPARE( closer.closed(), QStringList() << QStringLiteral( "QMessageBox" ) );
    }
    QCOMPARE( revisionsOf( M_path ).size(), std::size_t( 4 ) );

    // Yes deletes it; its child keeps the parent
    tree->setCurrentItem( tree->topLevelItem( 1 ) );
    {
        ModalCloser closer( QMessageBox::Yes );
        button( "formation_revision_delete" )->click();
    }
    QCOMPARE( revisionsOf( M_path ).size(), std::size_t( 3 ) );
    QCOMPARE( tree->topLevelItemCount(), 1 );
    tree->setCurrentItem( tree->topLevelItem( 0 )->child( 2 ) );
    QVERIFY( detailsText().contains( QStringLiteral( "Parent: " ) + external + QStringLiteral( " (removed)" ) ) );
    tree->setCurrentItem( tree->topLevelItem( 0 ) );
    QVERIFY( ! button( "formation_revision_merge" )->isEnabled() );

    // the row of a change deletes all its revisions, with the base revision
    {
        ModalCloser closer( QMessageBox::Yes );
        button( "formation_revision_delete" )->click();
        QCOMPARE( closer.messages().size(), 1 );
        QVERIFY( closer.messages().at( 0 ).contains( QStringLiteral( "3 revisions" ) ) );
    }
    QVERIFY( revisionsOf( M_path ).empty() );
    QCOMPARE( tree->topLevelItemCount(), 0 );

    // the next save records the contents on the disk again (S8, S17)
    QVERIFY( addData( -10.0, -10.0 ) );
    MemoAnswer answer;
    save( &answer );
    QCOMPARE( answer.shown_, 1 );
    const std::vector< FormationRevision > revisions = revisionsOf( M_path );
    QCOMPARE( revisions.size(), std::size_t( 2 ) );
    QCOMPARE( revisions[0].kind_, QStringLiteral( "external" ) );
    QCOMPARE( revisions[1].parent_, revisions[0].id_ );
}

/*-------------------------------------------------------------------*/
void
TestFormationRevisionWindow::exportRevision()
{
    makeHistory();
    QTreeWidget * tree = revisionTree();
    const QString target = QFileInfo( M_path ).absolutePath() + QStringLiteral( "/exported.conf" );

    // the row of a change: its last revision (S18, S28)
    tree->setCurrentItem( tree->topLevelItem( 0 ) );
    {
        ModalCloser closer;
        closer.setHandler( QStringLiteral( "QFileDialog" ),
                           [&target]( QWidget * w )
                             {
                                 QFileDialog * dialog = qobject_cast< QFileDialog * >( w );
                                 QLineEdit * name = ( dialog
                                                      ? dialog->findChild< QLineEdit * >( QStringLiteral( "fileNameEdit" ) )
                                                      : nullptr );
                                 if ( ! name )
                                 {
                                     w->close();
                                     return;
                                 }
                                 name->setText( target );
                                 QMetaObject::invokeMethod( dialog, "accept", Qt::DirectConnection );
                             } );
        button( "formation_revision_export" )->click();
    }
    QCOMPARE( readFile( target ), readFile( M_path ) );
}

/*-------------------------------------------------------------------*/
void
TestFormationRevisionWindow::compareRevision()
{
    makeHistory();
    QTreeWidget * tree = revisionTree();
    QPushButton * compare = button( "formation_revision_compare" );
    QLabel * label = find< QLabel >( "formation_editor_compared" );
    QVERIFY( ! editData()->comparedFormation() );
    QVERIFY( label->isHidden() );

    // the external revision compared, over the background (S16, D20)
    tree->setCurrentItem( tree->topLevelItem( 1 ) );
    QVERIFY( ! compare->isChecked() );
    compare->click();
    QVERIFY( editData()->comparedFormation() );
    QCOMPARE( editData()->comparedFormation()->toData()->dataCont().size(), std::size_t( 5 ) );
    QVERIFY( ! editData()->backgroundFormation() ); // not the background
    QVERIFY( compare->isChecked() );

    // shown in the status bar, the title, and the list (D18)
    const QString text = QStringLiteral( "Compared: revision " )
        + revisionsOf( M_path )[0].created_at_.toLocalTime().toString( QStringLiteral( "yyyy-MM-dd HH:mm" ) );
    QVERIFY( ! label->isHidden() );
    QCOMPARE( label->text(), text );
    QVERIFY( M_window->windowTitle().endsWith( QStringLiteral( "[" ) + text + QStringLiteral( "]" ) ) );
    QVERIFY( ! tree->topLevelItem( 1 )->icon( 0 ).isNull() );
    QVERIFY( tree->topLevelItem( 0 )->icon( 0 ).isNull() );
    QVERIFY( ! find< QAction >( "formation_editor_close_background" )->isEnabled() ); // no background

    // another revision (the last one of the change) replaces it
    tree->setCurrentItem( tree->topLevelItem( 0 ) );
    QVERIFY( ! compare->isChecked() );
    compare->click();
    QCOMPARE( editData()->comparedFormation()->toData()->dataCont().size(), std::size_t( 8 ) );
    QVERIFY( compare->isChecked() );
    tree->setCurrentItem( tree->topLevelItem( 0 )->child( 0 ) ); // the same revision
    QVERIFY( compare->isChecked() );
    QVERIFY( ! tree->topLevelItem( 0 )->icon( 0 ).isNull() ); // the change
    QVERIFY( ! tree->topLevelItem( 0 )->child( 0 )->icon( 0 ).isNull() );
    QVERIFY( tree->topLevelItem( 0 )->child( 1 )->icon( 0 ).isNull() );
    QVERIFY( tree->topLevelItem( 1 )->icon( 0 ).isNull() );

    // the second click removes it
    compare->click();
    QVERIFY( ! editData()->comparedFormation() );
    QVERIFY( ! compare->isChecked() );
    QVERIFY( label->isHidden() );
    QVERIFY( ! M_window->windowTitle().contains( QStringLiteral( "[" ) ) );
    QVERIFY( tree->topLevelItem( 0 )->icon( 0 ).isNull() );

    // removed with the revision deleted
    tree->setCurrentItem( tree->topLevelItem( 1 ) );
    compare->click();
    QVERIFY( editData()->comparedFormation() );
    {
        ModalCloser closer( QMessageBox::Yes );
        button( "formation_revision_delete" )->click();
    }
    QVERIFY( ! editData()->comparedFormation() );
    QVERIFY( label->isHidden() );

    // forgotten when a file is opened
    tree->setCurrentItem( tree->topLevelItem( 0 ) );
    compare->click();
    QVERIFY( compare->isChecked() );
    QVERIFY( openByOption( M_path ) );
    QVERIFY( ! editData()->comparedFormation() );
    QVERIFY( label->isHidden() );
    tree->setCurrentItem( tree->topLevelItem( 0 ) );
    QVERIFY( ! compare->isChecked() );
}

/*-------------------------------------------------------------------*/
void
TestFormationRevisionWindow::backgroundFromFile()
{
    makeHistory();
    QTreeWidget * tree = revisionTree();
    QLabel * background_label = find< QLabel >( "formation_editor_background" );
    QLabel * compared_label = find< QLabel >( "formation_editor_compared" );
    QAction * close = find< QAction >( "formation_editor_close_background" );
    QVERIFY( background_label->isHidden() );
    QVERIFY( ! close->isEnabled() );

    // File > Open background formation
    openBackgroundByMenu( CONF );
    const rcsc::Formation::ConstPtr background = editData()->backgroundFormation();
    QVERIFY( background );
    QCOMPARE( background_label->text(), QStringLiteral( "Background: formation_undo.conf" ) );
    QVERIFY( M_window->windowTitle().endsWith( QStringLiteral( "[Background: formation_undo.conf]" ) ) );
    QVERIFY( close->isEnabled() );

    // a revision compared over it: the three layers (D20)
    tree->setCurrentItem( tree->topLevelItem( 0 ) );
    button( "formation_revision_compare" )->click();
    QVERIFY( editData()->comparedFormation() );
    QCOMPARE( editData()->backgroundFormation(), background );
    QVERIFY( ! background_label->isHidden() );
    QVERIFY( ! compared_label->isHidden() );
    QVERIFY( M_window->windowTitle().endsWith( QStringLiteral( "[Background: formation_undo.conf, " )
                                               + compared_label->text() + QStringLiteral( "]" ) ) );

    // File > Close background formation removes only the background (D19)
    close->trigger();
    QVERIFY( ! editData()->backgroundFormation() );
    QVERIFY( editData()->comparedFormation() );
    QVERIFY( background_label->isHidden() );
    QVERIFY( ! compared_label->isHidden() );
    QVERIFY( ! close->isEnabled() );
    QVERIFY( M_window->windowTitle().endsWith( QStringLiteral( "[" ) + compared_label->text() + QStringLiteral( "]" ) ) );

    // Compare removes only the revision compared
    openBackgroundByMenu( CONF );
    button( "formation_revision_compare" )->click();
    QVERIFY( ! editData()->comparedFormation() );
    QVERIFY( editData()->backgroundFormation() );
    QVERIFY( compared_label->isHidden() );
    QVERIFY( ! background_label->isHidden() );
}

/*-------------------------------------------------------------------*/
void
TestFormationRevisionWindow::restoreRevision()
{
    makeHistory();
    QTreeWidget * tree = revisionTree();
    QPushButton * restore = button( "formation_revision_restore" );
    const QString external = revisionsOf( M_path )[0].id_;
    QCOMPARE( editData()->formationData()->dataCont().size(), std::size_t( 8 ) );
    const std::size_t steps = editData()->history().undoCount();

    // the same contents: nothing is done
    tree->setCurrentItem( tree->topLevelItem( 0 ) );
    restore->click();
    QCOMPARE( editData()->history().undoCount(), steps );
    QVERIFY( M_window->statusBar()->currentMessage().contains( QStringLiteral( "same" ) ) );

    // not while an operation on the field is recorded (S11 of the undo plan)
    tree->setCurrentItem( tree->topLevelItem( 1 ) );
    editData()->beginEdit( "Drag", false );
    restore->click();
    editData()->cancelEdit();
    QCOMPARE( editData()->formationData()->dataCont().size(), std::size_t( 8 ) );
    QVERIFY( M_window->statusBar()->currentMessage().contains( QStringLiteral( "Finish the operation" ) ) );

    // one step of Undo (S15)
    restore->click();
    QCOMPARE( editData()->formationData()->dataCont().size(), std::size_t( 5 ) );
    QCOMPARE( editData()->history().undoCount(), steps + 1 );
    QCOMPARE( editData()->undoName(), std::string( "Restore Revision" ) );
    QVERIFY( editData()->isModified() );
    find< QAction >( "formation_editor_undo" )->trigger();
    QCOMPARE( editData()->formationData()->dataCont().size(), std::size_t( 8 ) );
    find< QAction >( "formation_editor_redo" )->trigger();
    QCOMPARE( editData()->formationData()->dataCont().size(), std::size_t( 5 ) );

    // the save records the revision restored, as a new change (S27, S35)
    MemoAnswer answer;
    answer.memo_ = QStringLiteral( "back to the start" );
    save( &answer );
    QCOMPARE( answer.shown_, 1 );
    QVERIFY( answer.continue_enabled_ );
    QVERIFY( ! answer.continue_checked_ );
    const std::vector< FormationRevision > revisions = revisionsOf( M_path );
    QCOMPARE( revisions.size(), std::size_t( 5 ) );
    QCOMPARE( revisions[4].restored_from_, external );
    QVERIFY( ! revisions[4].continues_ );
    QCOMPARE( revisions[4].summary_, QStringLiteral( "Data 8 -> 5: -3" ) );

    tree->setCurrentItem( tree->topLevelItem( 0 ) );
    QVERIFY( detailsText().contains( QStringLiteral( "Restored from: " ) + external ) );
}

/*-------------------------------------------------------------------*/
void
TestFormationRevisionWindow::importBackups()
{
    // another file with old backups
    const QString dir = QFileInfo( M_path ).absolutePath();
    const QString path = dir + QStringLiteral( "/other.conf" );
    QByteArray changed = readFile( CONF );
    changed.replace( "\"OffensiveHalf\"", "\"SideHalf\"" );
    QVERIFY( writeFile( path, changed ) );
    QVERIFY( writeFile( dir + QStringLiteral( "/other.conf_20261120-100000" ), readFile( CONF ) ) );
    QVERIFY( writeFile( dir + QStringLiteral( "/other.conf_20261120-110000" ), changed ) );

    // found when the file is opened (S19)
    QWidget * backups = find< QLabel >( "formation_revision_backups" )->parentWidget();
    QVERIFY( backups->isHidden() );
    QVERIFY( openByOption( path ) );
    QVERIFY( ! backups->isHidden() );
    QCOMPARE( find< QLabel >( "formation_revision_backups" )->text(),
              QStringLiteral( "2 old backup files can be imported into the history." ) );

    // No: nothing is imported
    {
        ModalCloser closer( QMessageBox::No );
        button( "formation_revision_import" )->click();
        QCOMPARE( closer.closed(), QStringList() << QStringLiteral( "QMessageBox" ) );
    }
    QVERIFY( revisionsOf( path ).empty() );

    // Yes: imported, and the result is shown
    {
        ModalCloser closer( QMessageBox::Yes );
        button( "formation_revision_import" )->click();
        QCOMPARE( closer.messages().size(), 2 );
        QVERIFY( closer.messages().at( 1 ).contains( QStringLiteral( "Imported 2 old backup files." ) ) );
    }
    const std::vector< FormationRevision > revisions = revisionsOf( path );
    QCOMPARE( revisions.size(), std::size_t( 2 ) );
    QCOMPARE( revisions[1].kind_, QStringLiteral( "imported" ) );
    QCOMPARE( revisions[1].parent_, revisions[0].id_ );
    QVERIFY( backups->isHidden() );

    QTreeWidget * tree = revisionTree();
    QCOMPARE( tree->topLevelItemCount(), 2 );
    QCOMPARE( tree->topLevelItem( 0 )->text( 1 ), QStringLiteral( "(imported)" ) );
    tree->setCurrentItem( tree->topLevelItem( 0 ) );
    QVERIFY( detailsText().contains( QStringLiteral( "Source: other.conf_20261120-110000" ) ) );

    // the file has the contents of the last backup: its revision becomes the base
    QVERIFY( tree->topLevelItem( 0 )->font( 0 ).bold() );
    QVERIFY( ! tree->topLevelItem( 1 )->font( 0 ).bold() );
}

SOCCERWINDOW2_GUI_TEST_MAIN( TestFormationRevisionWindow )
#include "test_formation_revision_window.moc"
