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

          M_main_data.reset( new MainData() );
          M_window.reset( new FormationEditorWindow( *M_main_data, nullptr ) );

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

SOCCERWINDOW2_GUI_TEST_MAIN( TestFormationRevisionWindow )
#include "test_formation_revision_window.moc"
