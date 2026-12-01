// -*-c++-*-

/*!
  \file test_formation_revision_tracker.cpp
  \brief tests of the revisions recorded at the opens and the saves of a
  formation file, without the window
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

#include <QtTest>

#include "formation_contents.h"
#include "formation_edit_data.h"
#include "formation_revision_store.h"
#include "formation_revision_tracker.h"
#include "options.h"

#include <memory>
#include <optional>
#include <string>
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
  the formation editor without the window: the edit data and the tracker,
  saved in the same order as FormationEditorWindow::saveConfTo() (S11)
*/
class Editor {
public:
    FormationEditData M_edit;
    FormationRevisionTracker M_tracker;

    //! open a file
    FormationRevisionTracker::OpenResult open( const QString & path )
      {
          if ( ! M_edit.openConf( path.toStdString() ) )
          {
              qWarning( "could not open %s", qPrintable( path ) );
              return FormationRevisionTracker::OpenResult();
          }
          return M_tracker.open( path, *M_edit.savedContents() );
      }

    //! add a data of the ball position with the players on the field
    bool addData( const double x,
                  const double y )
      {
          M_edit.moveBallTo( x, y );
          return M_edit.addData().empty();
      }

    //! decide what a save records (kept in the tracker)
    FormationRevisionTracker::SavePreview decide( const QString & save_path )
      {
          return M_tracker.decideRevisions( save_path, *M_edit.contents(), M_edit.savedContents() );
      }

    /*!
      save as the window does, with the memo dialog answered by the memo
      \param id the revision of the save, or empty if it is not recorded
      \return what the save recorded
    */
    FormationRevisionTracker::SavePreview save( const QString & save_path,
                                                const QString & memo,
                                                const bool continues,
                                                QString * id = nullptr,
                                                QString * error = nullptr )
      {
          const FormationRevisionTracker::SavePreview preview = decide( save_path );

          M_tracker.recordBeforeSave( error );

          if ( ! M_edit.saveConfAs( save_path.toStdString() ) )
          {
              qWarning( "could not save %s", qPrintable( save_path ) );
              return preview;
          }

          if ( M_tracker.recordAfterSave( memo, continues, error )
               && preview.needs_recording_
               && id )
          {
              *id = M_tracker.baseId();
          }
          return preview;
      }
};

//! the revisions of the history of a file
std::vector< FormationRevision >
revisionsOf( const QString & conf_path )
{
    return FormationRevisionStore( FormationRevisionStore::make_default_root( conf_path ) ).list();
}

}

/*-------------------------------------------------------------------*/
class TestFormationRevisionTracker
    : public QObject {

    Q_OBJECT

private:

    QTemporaryDir M_tmp_dir;
    int M_count = 0;

    //! a copy of the test formation in a new directory
    QString copyConf( const QString & name = QStringLiteral( "normal.conf" ) )
      {
          ++M_count;
          const QString dir = M_tmp_dir.filePath( QStringLiteral( "dir-%1" ).arg( M_count ) );
          if ( ! QDir().mkpath( dir ) )
          {
              qFatal( "could not make %s", qPrintable( dir ) );
          }
          const QString path = dir + QLatin1Char( '/' ) + name;
          // the bytes are written to a new file: QFile::copy() would copy
          // the permissions, and the test data is read-only in distcheck
          const QByteArray bytes = readFile( CONF );
          if ( bytes.isEmpty()
               || ! writeFile( path, bytes ) )
          {
              qFatal( "could not copy the test formation" );
          }
          return path;
      }

    //! the original bytes with the names of the offensive halves changed
    static QByteArray changedOutside()
      {
          QByteArray bytes = readFile( CONF );
          bytes.replace( "\"OffensiveHalf\"", "\"SideHalf\"" );
          return bytes;
      }

private slots:

    void initTestCase()
      {
          QVERIFY( M_tmp_dir.isValid() );
      }

    void init()
      {
          Options & opt = Options::instance();
          opt.setFeditPairMode( false );
          opt.setFeditSnapMode( false );
          opt.setFeditPlayerAutoMove( false );
          opt.setFeditDataAutoSelect( false );
          opt.setFeditBallSyncMove( false );
      }

    void utilities();
    void openWithoutHistory();
    void firstSave();
    void saveWithoutChange();
    void continueChange();
    void openOlderRevision();
    void openChangedOutside();
    void changedOutsideBeforeSave();
    void unreadableFile();
    void saveAsAnotherFile();
    void newFormation();
    void recordFailure();
    void externalNotRecorded();
    void recordWithoutDecision();
    void forgetRevisions();

    // Phase 4
    void restoredFrom();
    void findBackups();
    void importBackups();
    void importIntoHistory();
};

/*-------------------------------------------------------------------*/
void
TestFormationRevisionTracker::utilities()
{
    QCOMPARE( FormationRevisionTracker::read_version( readFile( CONF ) ), QStringLiteral( "test" ) );
    QVERIFY( FormationRevisionTracker::read_version( "not a formation" ).isEmpty() );
    QVERIFY( ! FormationRevisionTracker::get_current_author().isEmpty() );
}

/*-------------------------------------------------------------------*/
void
TestFormationRevisionTracker::openWithoutHistory()
{
    const QString path = copyConf();

    // nothing is written if the file has no history (S7)
    Editor editor;
    const FormationRevisionTracker::OpenResult result = editor.open( path );
    QVERIFY( ! result.recorded_ );
    QVERIFY( result.base_id_.isEmpty() );
    QVERIFY( result.error_.isEmpty() );
    QVERIFY( editor.M_tracker.baseId().isEmpty() );
    QCOMPARE( editor.M_tracker.confPath(), QFileInfo( path ).absoluteFilePath() );
    QVERIFY( ! QFileInfo::exists( QFileInfo( path ).absolutePath() + QStringLiteral( "/.formation-history" ) ) );

    // deciding writes nothing
    QVERIFY( editor.addData( 10.0, 10.0 ) );
    editor.decide( path );
    QVERIFY( ! QFileInfo::exists( QFileInfo( path ).absolutePath() + QStringLiteral( "/.formation-history" ) ) );
}

/*-------------------------------------------------------------------*/
void
TestFormationRevisionTracker::firstSave()
{
    const QString path = copyConf();
    const QByteArray original = readFile( path );

    Editor editor;
    editor.open( path );
    QVERIFY( editor.addData( 10.0, 10.0 ) );

    // the contents on the disk are recorded before the first save (S8)
    const FormationRevisionTracker::SavePreview preview = editor.decide( path );
    QCOMPARE( preview.file_name_, QStringLiteral( "normal.conf" ) );
    QCOMPARE( preview.history_dir_, FormationRevisionStore::make_default_root( path ) );
    QVERIFY( preview.history_is_new_ );
    QVERIFY( preview.needs_recording_ );
    QVERIFY( ! preview.changed_outside_ ); // the history is new
    QCOMPARE( preview.summary_, QStringLiteral( "Data 5 -> 6: +1" ) );
    QVERIFY( preview.can_continue_ );
    QVERIFY( ! preview.continue_by_default_ );
    QVERIFY( ! QFileInfo::exists( preview.history_dir_ ) ); // nothing is written yet

    QString id;
    QString error;
    editor.save( path, QStringLiteral( "意図: データを足す" ), false, &id, &error );
    QVERIFY2( ! id.isEmpty(), qPrintable( error ) );
    QCOMPARE( editor.M_tracker.baseId(), id );

    const std::vector< FormationRevision > revisions = revisionsOf( path );
    QCOMPARE( revisions.size(), std::size_t( 2 ) );

    const FormationRevision & external = revisions[0];
    QCOMPARE( external.kind_, QStringLiteral( "external" ) );
    QVERIFY( external.parent_.isEmpty() );
    QCOMPARE( external.conf_version_, QStringLiteral( "test" ) );
    QCOMPARE( external.file_, QStringLiteral( "normal.conf" ) );
    QCOMPARE( external.method_, QStringLiteral( "DelaunayTriangulation" ) );
    QCOMPARE( external.summary_, QStringLiteral( "First revision: 5 data" ) );
    QCOMPARE( external.author_, FormationRevisionTracker::get_current_author() );
    QCOMPARE( readFile( FormationRevisionStore( preview.history_dir_ ).confPath( external.id_ ) ), original );

    const FormationRevision & save = revisions[1];
    QCOMPARE( save.id_, id );
    QCOMPARE( save.kind_, QStringLiteral( "save" ) );
    QCOMPARE( save.parent_, external.id_ );
    QCOMPARE( save.memo_, QStringLiteral( "意図: データを足す" ) );
    QCOMPARE( save.summary_, QStringLiteral( "Data 5 -> 6: +1" ) );
    QCOMPARE( save.summary_against_, external.id_ );
    QVERIFY( ! save.continues_ );
    QCOMPARE( save.contents_hash_, FormationRevisionStore::make_contents_hash( *editor.M_edit.contents() ) );
    QCOMPARE( save.conf_version_, QString::fromStdString( editor.M_edit.formation()->version() ) );
    QCOMPARE( readFile( FormationRevisionStore( preview.history_dir_ ).confPath( save.id_ ) ), readFile( path ) );
    QCOMPARE( save.method_, QStringLiteral( "DelaunayTriangulation" ) );
    QVERIFY( save.origin_file_.isEmpty() );

    // the hash of the file written is the hash of the contents saved
    QCOMPARE( FormationRevisionStore::make_contents_hash( *FormationContents::create_from_file( path.toStdString() ) ),
              save.contents_hash_ );

    // no copy of the old automatic backup (D6)
    QCOMPARE( QDir( QFileInfo( path ).absolutePath() ).entryList( QStringList() << "normal.conf_*", QDir::Files ).size(), 0 );
}

/*-------------------------------------------------------------------*/
void
TestFormationRevisionTracker::saveWithoutChange()
{
    const QString path = copyConf();

    Editor editor;
    editor.open( path );
    QVERIFY( editor.addData( 10.0, 10.0 ) );
    QString id;
    editor.save( path, QStringLiteral( "memo" ), false, &id );
    QVERIFY( ! id.isEmpty() );
    const QByteArray saved = readFile( path );

    // only the version changes: no revision (S9)
    QTest::qWait( 1100 ); // the version is the time to the second
    const FormationRevisionTracker::SavePreview preview = editor.decide( path );
    QVERIFY( ! preview.needs_recording_ );
    QVERIFY( ! preview.changed_outside_ );

    // nothing is recorded before and after the save
    QVERIFY( editor.M_tracker.recordBeforeSave() );
    QCOMPARE( revisionsOf( path ).size(), std::size_t( 2 ) );
    QVERIFY( editor.M_edit.saveConfAs( path.toStdString() ) );
    QVERIFY( editor.M_tracker.recordAfterSave( QString(), false ) );
    QVERIFY( readFile( path ) != saved ); // the version changed
    QCOMPARE( revisionsOf( path ).size(), std::size_t( 2 ) );
    QCOMPARE( editor.M_tracker.baseId(), id );

    // the save decided ended
    QVERIFY( ! editor.M_tracker.recordAfterSave( QString(), false ) );

    // the file with the new version is the same revision
    Editor reopened;
    const FormationRevisionTracker::OpenResult result = reopened.open( path );
    QVERIFY( ! result.recorded_ );
    QCOMPARE( result.base_id_, id );
}

/*-------------------------------------------------------------------*/
void
TestFormationRevisionTracker::continueChange()
{
    const QString path = copyConf();

    Editor editor;
    editor.open( path );
    QVERIFY( editor.addData( 10.0, 10.0 ) );
    QString first;
    editor.save( path, QStringLiteral( "intent" ), false, &first );
    QVERIFY( ! first.isEmpty() );

    // the next save of this editor continues the change by default (D10)
    QVERIFY( editor.addData( 10.0, -10.0 ) );
    FormationRevisionTracker::SavePreview preview = editor.decide( path );
    QVERIFY( preview.needs_recording_ );
    QVERIFY( preview.can_continue_ );
    QVERIFY( preview.continue_by_default_ );
    QCOMPARE( preview.change_memos_, QStringList() << QStringLiteral( "intent" ) );
    QCOMPARE( preview.summary_, QStringLiteral( "Data 6 -> 7: +1" ) );
    // the whole change from the parent of its first revision (the external revision)
    QCOMPARE( preview.change_summary_, QStringLiteral( "Data 5 -> 7: +2" ) );

    QString second;
    editor.save( path, QStringLiteral( "tweak" ), true, &second );
    QVERIFY( ! second.isEmpty() );

    QVERIFY( editor.addData( -10.0, 10.0 ) );
    preview = editor.decide( path );
    QVERIFY( preview.continue_by_default_ );
    QCOMPARE( preview.change_memos_, QStringList() << QStringLiteral( "intent" ) << QStringLiteral( "tweak" ) );
    QCOMPARE( preview.change_summary_, QStringLiteral( "Data 5 -> 8: +3" ) );

    // a new change
    QString third;
    editor.save( path, QStringLiteral( "another" ), false, &third );

    std::vector< FormationRevision > revisions = revisionsOf( path );
    QCOMPARE( revisions.size(), std::size_t( 4 ) );
    QVERIFY( ! revisions[1].continues_ );
    QCOMPARE( revisions[2].id_, second );
    QCOMPARE( revisions[2].parent_, first );
    QVERIFY( revisions[2].continues_ );
    QCOMPARE( revisions[2].memo_, QStringLiteral( "tweak" ) );
    QCOMPARE( revisions[3].id_, third );
    QVERIFY( ! revisions[3].continues_ );

    QVERIFY( editor.addData( -10.0, -10.0 ) );
    preview = editor.decide( path );
    QCOMPARE( preview.change_memos_, QStringList() << QStringLiteral( "another" ) );
    QCOMPARE( preview.change_summary_, QStringLiteral( "Data 7 -> 9: +2" ) );

    // not by default after opening the file again
    Editor reopened;
    reopened.open( path );
    QCOMPARE( reopened.M_tracker.baseId(), third );
    QVERIFY( reopened.addData( -10.0, -10.0 ) );
    preview = reopened.decide( path );
    QVERIFY( preview.can_continue_ );
    QVERIFY( ! preview.continue_by_default_ );
}

/*-------------------------------------------------------------------*/
void
TestFormationRevisionTracker::openOlderRevision()
{
    const QString path = copyConf();
    const QByteArray original = readFile( path );

    Editor editor;
    editor.open( path );
    QVERIFY( editor.addData( 10.0, 10.0 ) );
    editor.save( path, QStringLiteral( "memo" ), false );
    const std::vector< FormationRevision > revisions = revisionsOf( path );
    QCOMPARE( revisions.size(), std::size_t( 2 ) );

    // the older contents back on the disk (e.g. git checkout)
    QVERIFY( writeFile( path, original ) );

    Editor reopened;
    const FormationRevisionTracker::OpenResult result = reopened.open( path );
    QVERIFY( ! result.recorded_ );
    QCOMPARE( result.base_id_, revisions[0].id_ );
    QCOMPARE( revisionsOf( path ).size(), std::size_t( 2 ) );

    // and a save without a change records nothing
    QVERIFY( ! reopened.decide( path ).needs_recording_ );
}

/*-------------------------------------------------------------------*/
void
TestFormationRevisionTracker::openChangedOutside()
{
    const QString path = copyConf();

    Editor editor;
    editor.open( path );
    QVERIFY( editor.addData( 10.0, 10.0 ) );
    QString saved;
    editor.save( path, QStringLiteral( "memo" ), false, &saved );

    // changed outside the editor, then opened: an external revision (S7)
    QVERIFY( writeFile( path, changedOutside() ) );

    Editor reopened;
    const FormationRevisionTracker::OpenResult result = reopened.open( path );
    QVERIFY( result.recorded_ );
    QVERIFY( result.error_.isEmpty() );

    const std::vector< FormationRevision > revisions = revisionsOf( path );
    QCOMPARE( revisions.size(), std::size_t( 3 ) );
    const FormationRevision & external = revisions[2];
    QCOMPARE( result.base_id_, external.id_ );
    QCOMPARE( reopened.M_tracker.baseId(), external.id_ );
    QCOMPARE( external.kind_, QStringLiteral( "external" ) );
    QCOMPARE( external.parent_, saved );
    QCOMPARE( external.summary_,
              QStringLiteral( "Data 6 -> 5: -1. Roles: #7 name OffensiveHalf -> SideHalf; #8 name OffensiveHalf -> SideHalf" ) );
    QCOMPARE( readFile( FormationRevisionStore( FormationRevisionStore::make_default_root( path ) ).confPath( external.id_ ) ),
              changedOutside() );

    // opened again: the same revision
    Editor again;
    QVERIFY( ! again.open( path ).recorded_ );
    QCOMPARE( again.M_tracker.baseId(), external.id_ );
}

/*-------------------------------------------------------------------*/
void
TestFormationRevisionTracker::changedOutsideBeforeSave()
{
    const QString path = copyConf();

    Editor editor;
    editor.open( path );
    QVERIFY( editor.addData( 10.0, 10.0 ) );
    QString saved;
    editor.save( path, QStringLiteral( "memo" ), false, &saved );

    // changed outside while it is open, then saved: the contents on the disk
    // are kept as an external revision (S8)
    QVERIFY( writeFile( path, changedOutside() ) );
    QVERIFY( editor.addData( 10.0, -10.0 ) );

    const FormationRevisionTracker::SavePreview preview = editor.decide( path );
    QVERIFY( preview.needs_recording_ );
    QVERIFY( preview.changed_outside_ );
    QVERIFY( ! preview.history_is_new_ );
    QVERIFY( preview.can_continue_ );
    QVERIFY( ! preview.continue_by_default_ );
    QVERIFY( preview.change_memos_.isEmpty() );
    // against the contents on the disk
    QCOMPARE( preview.summary_,
              QStringLiteral( "Data 5 -> 7: +2. Roles: #7 name SideHalf -> OffensiveHalf; #8 name SideHalf -> OffensiveHalf" ) );

    QString id;
    editor.save( path, QStringLiteral( "after the change outside" ), false, &id );
    QVERIFY( ! id.isEmpty() );

    const std::vector< FormationRevision > revisions = revisionsOf( path );
    QCOMPARE( revisions.size(), std::size_t( 4 ) );
    const FormationRevision & external = revisions[2];
    QCOMPARE( external.kind_, QStringLiteral( "external" ) );
    QCOMPARE( external.parent_, saved );
    QCOMPARE( revisions[3].id_, id );
    QCOMPARE( revisions[3].parent_, external.id_ );
    QCOMPARE( revisions[3].summary_against_, external.id_ );
}

/*-------------------------------------------------------------------*/
void
TestFormationRevisionTracker::unreadableFile()
{
    const QString path = copyConf();

    Editor editor;
    editor.open( path );
    QVERIFY( editor.addData( 10.0, 10.0 ) );
    editor.save( path, QStringLiteral( "memo" ), false );

    // broken outside the editor
    const QByteArray broken = "{ \"version\" : \"broken\", ";
    QVERIFY( writeFile( path, broken ) );

    const FormationRevisionTracker::SavePreview preview = editor.decide( path );
    QVERIFY( preview.needs_recording_ );
    QVERIFY( preview.changed_outside_ );
    QCOMPARE( preview.summary_, QStringLiteral( "The previous contents could not be read: 6 data" ) );

    QString id;
    editor.save( path, QString(), false, &id );
    QVERIFY( ! id.isEmpty() );

    const std::vector< FormationRevision > revisions = revisionsOf( path );
    QCOMPARE( revisions.size(), std::size_t( 4 ) );
    const FormationRevision & external = revisions[2];
    QCOMPARE( external.kind_, QStringLiteral( "external" ) );
    QCOMPARE( external.contents_hash_, FormationRevisionStore::make_raw_hash( broken ) );
    QCOMPARE( external.summary_, QStringLiteral( "Could not be read as a formation" ) );
    QCOMPARE( readFile( FormationRevisionStore( preview.history_dir_ ).confPath( external.id_ ) ), broken );
}

/*-------------------------------------------------------------------*/
void
TestFormationRevisionTracker::saveAsAnotherFile()
{
    const QString path = copyConf();

    Editor editor;
    editor.open( path );
    QVERIFY( editor.addData( 10.0, 10.0 ) );
    QString base;
    editor.save( path, QStringLiteral( "memo" ), false, &base );

    // Save As to a new file: a new history with the origin (S10)
    QVERIFY( editor.addData( 10.0, -10.0 ) );
    const QString other = QFileInfo( path ).absolutePath() + QStringLiteral( "/other.conf" );
    const FormationRevisionTracker::SavePreview preview = editor.decide( other );
    QVERIFY( preview.needs_recording_ );
    QVERIFY( preview.history_is_new_ );
    QVERIFY( ! preview.changed_outside_ );
    QVERIFY( ! preview.can_continue_ );
    // against the contents saved in the origin file
    QCOMPARE( preview.summary_, QStringLiteral( "Data 6 -> 7: +1" ) );

    QString id;
    editor.save( other, QStringLiteral( "copied" ), true, &id );
    QVERIFY( ! id.isEmpty() );
    QCOMPARE( editor.M_tracker.confPath(), other );
    QCOMPARE( editor.M_tracker.baseId(), id );

    const std::vector< FormationRevision > revisions = revisionsOf( other );
    QCOMPARE( revisions.size(), std::size_t( 1 ) );
    QCOMPARE( revisions[0].file_, QStringLiteral( "other.conf" ) );
    QCOMPARE( revisions[0].origin_file_, QStringLiteral( "../../normal.conf" ) );
    QCOMPARE( revisions[0].origin_revision_, base );
    QVERIFY( revisions[0].parent_.isEmpty() );
    QVERIFY( ! revisions[0].continues_ ); // no parent to continue

    // the history of the origin is not changed
    QCOMPARE( revisionsOf( path ).size(), std::size_t( 2 ) );
}

/*-------------------------------------------------------------------*/
void
TestFormationRevisionTracker::newFormation()
{
    Editor editor;
    QVERIFY( editor.M_edit.newFormation( "DelaunayTriangulation" ) );
    editor.M_tracker.reset();

    const QString path = M_tmp_dir.filePath( QStringLiteral( "new.conf" ) );
    const FormationRevisionTracker::SavePreview preview = editor.decide( path );
    QVERIFY( preview.needs_recording_ );
    QVERIFY( ! preview.can_continue_ );
    QVERIFY( preview.summary_.startsWith( QStringLiteral( "First revision: " ) ) );

    QString id;
    editor.save( path, QString(), false, &id );
    QVERIFY( ! id.isEmpty() );
    const std::vector< FormationRevision > revisions = revisionsOf( path );
    QCOMPARE( revisions.size(), std::size_t( 1 ) );
    QVERIFY( revisions[0].parent_.isEmpty() );
    QVERIFY( revisions[0].origin_file_.isEmpty() );
}

/*-------------------------------------------------------------------*/
void
TestFormationRevisionTracker::recordFailure()
{
    const QString path = copyConf();

    // the history directory cannot be made: a file of the name
    const QString history = QFileInfo( path ).absolutePath() + QStringLiteral( "/.formation-history" );
    QVERIFY( writeFile( history, "not a directory" ) );

    Editor editor;
    const FormationRevisionTracker::OpenResult result = editor.open( path );
    QVERIFY( ! result.recorded_ );
    QVERIFY( editor.addData( 10.0, 10.0 ) );

    const FormationRevisionTracker::SavePreview preview = editor.decide( path );
    QVERIFY( preview.needs_recording_ );
    QVERIFY( preview.history_is_new_ );

    QString error;
    QVERIFY( ! editor.M_tracker.recordBeforeSave( &error ) );
    QVERIFY( ! error.isEmpty() );

    QVERIFY( editor.M_edit.saveConfAs( path.toStdString() ) );
    error.clear();
    QVERIFY( ! editor.M_tracker.recordAfterSave( QString(), false, &error ) );
    QVERIFY( ! error.isEmpty() );
    QVERIFY( editor.M_tracker.baseId().isEmpty() );
    QCOMPARE( editor.M_tracker.confPath(), QFileInfo( path ).absoluteFilePath() );
}

/*-------------------------------------------------------------------*/
void
TestFormationRevisionTracker::externalNotRecorded()
{
    const QString path = copyConf();

    Editor editor;
    editor.open( path );
    QVERIFY( editor.addData( 10.0, 10.0 ) );

    // the summary of the preview is made against the contents on the disk
    const FormationRevisionTracker::SavePreview preview = editor.decide( path );
    QVERIFY( preview.needs_recording_ );
    QCOMPARE( preview.summary_, QStringLiteral( "Data 5 -> 6: +1" ) );

    // the contents on the disk cannot be recorded: a file of the name of the
    // history directory
    const QString history = QFileInfo( path ).absolutePath() + QStringLiteral( "/.formation-history" );
    QVERIFY( writeFile( history, "not a directory" ) );
    QString error;
    QVERIFY( ! editor.M_tracker.recordBeforeSave( &error ) );
    QVERIFY( ! error.isEmpty() );

    // saved anyway, and the history can be written again
    QVERIFY( QFile::remove( history ) );
    QVERIFY( editor.M_edit.saveConfAs( path.toStdString() ) );
    error.clear();
    QVERIFY2( editor.M_tracker.recordAfterSave( QStringLiteral( "saved anyway" ), true, &error ),
              qPrintable( error ) );

    // the save has no parent, and its summary is made as the first revision
    const std::vector< FormationRevision > revisions = revisionsOf( path );
    QCOMPARE( revisions.size(), std::size_t( 1 ) );
    const FormationRevision & save = revisions[0];
    QCOMPARE( save.kind_, QStringLiteral( "save" ) );
    QCOMPARE( save.id_, editor.M_tracker.baseId() );
    QVERIFY( save.parent_.isEmpty() );
    QVERIFY( save.summary_against_.isEmpty() );
    QCOMPARE( save.summary_, QStringLiteral( "First revision: 6 data" ) );
    QVERIFY( ! save.continues_ ); // no parent to continue
    QCOMPARE( save.memo_, QStringLiteral( "saved anyway" ) );
}

/*-------------------------------------------------------------------*/
void
TestFormationRevisionTracker::recordWithoutDecision()
{
    const QString path = copyConf();

    Editor editor;
    editor.open( path );

    // the record functions need a save decided by decideRevisions()
    QString error;
    QVERIFY( ! editor.M_tracker.recordBeforeSave( &error ) );
    QVERIFY( ! error.isEmpty() );
    error.clear();
    QVERIFY( ! editor.M_tracker.recordAfterSave( QString(), false, &error ) );
    QVERIFY( ! error.isEmpty() );

    // reset() forgets the save decided
    QVERIFY( editor.addData( 10.0, 10.0 ) );
    editor.decide( path );
    editor.M_tracker.reset();
    QVERIFY( ! editor.M_tracker.recordBeforeSave() );
    QVERIFY( ! QFileInfo::exists( FormationRevisionStore::make_default_root( path ) ) );
}

/*-------------------------------------------------------------------*/
void
TestFormationRevisionTracker::forgetRevisions()
{
    const QString path = copyConf();

    Editor editor;
    editor.open( path );
    QVERIFY( editor.addData( 10.0, 10.0 ) );
    QString saved;
    editor.save( path, QStringLiteral( "memo" ), false, &saved );
    QVERIFY( ! saved.isEmpty() );

    // another revision removed: nothing changes
    editor.M_tracker.forgetRevisions( QStringList() << QStringLiteral( "20261130T000000Z-00000000" ) );
    QCOMPARE( editor.M_tracker.baseId(), saved );
    QVERIFY( editor.addData( 10.0, -10.0 ) );
    QVERIFY( editor.decide( path ).continue_by_default_ );

    // the base revision removed from the history (S17): no base revision,
    // and the contents on the disk are not in the history any more
    QVERIFY( FormationRevisionStore( FormationRevisionStore::make_default_root( path ) ).remove( saved ) );
    editor.M_tracker.forgetRevisions( QStringList() << saved );
    QVERIFY( editor.M_tracker.baseId().isEmpty() );

    const FormationRevisionTracker::SavePreview preview = editor.decide( path );
    QVERIFY( preview.needs_recording_ );
    QVERIFY( preview.changed_outside_ );
    QVERIFY( ! preview.continue_by_default_ );
}

/*-------------------------------------------------------------------*/
void
TestFormationRevisionTracker::restoredFrom()
{
    const QString path = copyConf();
    const FormationRevisionStore store( FormationRevisionStore::make_default_root( path ) );

    Editor editor;
    editor.open( path );
    QVERIFY( editor.addData( 10.0, 10.0 ) );
    QString first;
    editor.save( path, QStringLiteral( "first" ), false, &first );
    const QString external = revisionsOf( path )[0].id_;

    // the contents opened restored (S15), and edited after it
    const std::optional< FormationContents > contents = store.readContents( external );
    QVERIFY( contents );
    QCOMPARE( editor.M_edit.restoreContents( *contents, external.toStdString() ), std::string() );
    QVERIFY( editor.addData( -10.0, 10.0 ) );

    // not continued by default after a restore (S27, S35)
    const FormationRevisionTracker::SavePreview preview = editor.decide( path );
    QVERIFY( preview.needs_recording_ );
    QVERIFY( preview.can_continue_ );
    QVERIFY( ! preview.continue_by_default_ );

    QString second;
    editor.save( path, QStringLiteral( "after the restore" ), false, &second );
    QVERIFY( ! second.isEmpty() );
    QCOMPARE( store.find( second )->restored_from_, external );
    QCOMPARE( store.find( second )->parent_, first );

    // the next save does not write it again, and continues by default
    QVERIFY( editor.addData( -10.0, -10.0 ) );
    QVERIFY( editor.decide( path ).continue_by_default_ );
    QString third;
    editor.save( path, QString(), true, &third );
    QVERIFY( ! third.isEmpty() );
    QVERIFY( store.find( third )->restored_from_.isEmpty() );
}

/*-------------------------------------------------------------------*/
void
TestFormationRevisionTracker::findBackups()
{
    const QString path = copyConf();
    const QString dir = QFileInfo( path ).absolutePath();
    QVERIFY( FormationRevisionTracker::find_backups( path ).empty() );

    // FILE_YYYYmmdd-HHMMSS only (S19)
    const QByteArray bytes = readFile( CONF );
    const char * names[] = {
        "normal.conf_20261120-101010",
        "normal.conf_20261119-235959",
        "normal.conf_bad",
        "normal.conf_20261399-000000", // not a date
        "normal.conf_20261120-101010.bak",
        "other.conf_20261120-101010",
    };
    for ( const char * name : names )
    {
        QVERIFY( writeFile( dir + QLatin1Char( '/' ) + QLatin1String( name ), bytes ) );
    }

    const std::vector< FormationRevisionTracker::Backup > backups = FormationRevisionTracker::find_backups( path );
    QCOMPARE( backups.size(), std::size_t( 2 ) );
    QCOMPARE( backups[0].name_, QStringLiteral( "normal.conf_20261119-235959" ) );
    QCOMPARE( backups[0].path_, dir + QStringLiteral( "/normal.conf_20261119-235959" ) );
    QCOMPARE( backups[0].time_, QDateTime( QDate( 2026, 11, 19 ), QTime( 23, 59, 59 ) ).toUTC() ); // the local time
    QCOMPARE( backups[1].name_, QStringLiteral( "normal.conf_20261120-101010" ) );
}

/*-------------------------------------------------------------------*/
void
TestFormationRevisionTracker::importBackups()
{
    const QString path = copyConf();
    const QString dir = QFileInfo( path ).absolutePath();
    const FormationRevisionStore store( FormationRevisionStore::make_default_root( path ) );

    // the original, a change, the same contents as the one before it, and a broken file
    const QByteArray original = readFile( CONF );
    const QByteArray changed = changedOutside();
    QVERIFY( writeFile( dir + QStringLiteral( "/normal.conf_20261120-100000" ), original ) );
    QVERIFY( writeFile( dir + QStringLiteral( "/normal.conf_20261120-110000" ), changed ) );
    QVERIFY( writeFile( dir + QStringLiteral( "/normal.conf_20261120-120000" ), changed ) );
    QVERIFY( writeFile( dir + QStringLiteral( "/normal.conf_20261120-130000" ), "broken" ) );

    // the file opened without a history: no base revision
    const std::optional< FormationContents > opened = FormationContents::create_from_file( path.toStdString() );
    QVERIFY( opened );
    FormationRevisionTracker tracker;
    QVERIFY( tracker.open( path, *opened ).base_id_.isEmpty() );
    QVERIFY( ! tracker.findBaseRevision( *opened ) );

    // examined without writing
    const FormationRevisionTracker::BackupImport examined = FormationRevisionTracker::examine_backups( path );
    QCOMPARE( examined.imported_, QStringList() << QStringLiteral( "normal.conf_20261120-100000" )
              << QStringLiteral( "normal.conf_20261120-110000" ) );
    QCOMPARE( examined.skipped_, QStringList() << QStringLiteral( "normal.conf_20261120-120000" ) );
    QCOMPARE( examined.problems_.size(), 1 );
    QVERIFY( examined.problems_.at( 0 ).startsWith( QStringLiteral( "normal.conf_20261120-130000: " ) ) );
    QVERIFY( ! store.exists() );

    // imported as examined (S19)
    const FormationRevisionTracker::BackupImport imported = FormationRevisionTracker::import_backups( path );
    QCOMPARE( imported.imported_, examined.imported_ );
    QCOMPARE( imported.skipped_, examined.skipped_ );
    QCOMPARE( imported.problems_, examined.problems_ );

    const std::vector< FormationRevision > revisions = revisionsOf( path );
    QCOMPARE( revisions.size(), std::size_t( 2 ) );
    QCOMPARE( revisions[0].kind_, QStringLiteral( "imported" ) );
    QCOMPARE( revisions[0].source_, QStringLiteral( "normal.conf_20261120-100000" ) );
    QCOMPARE( revisions[0].created_at_, QDateTime( QDate( 2026, 11, 20 ), QTime( 10, 0, 0 ) ).toUTC() );
    QCOMPARE( revisions[0].author_, FormationRevisionTracker::get_current_author() );
    QCOMPARE( revisions[0].file_, QStringLiteral( "normal.conf" ) );
    QCOMPARE( revisions[0].conf_version_, QStringLiteral( "test" ) );
    QVERIFY( revisions[0].parent_.isEmpty() );
    QCOMPARE( revisions[0].summary_, QStringLiteral( "First revision: 5 data" ) );
    QVERIFY( ! revisions[0].continues_ );
    QCOMPARE( readFile( store.confPath( revisions[0].id_ ) ), original );

    QCOMPARE( revisions[1].source_, QStringLiteral( "normal.conf_20261120-110000" ) );
    QCOMPARE( revisions[1].parent_, revisions[0].id_ );
    QCOMPARE( revisions[1].summary_against_, revisions[0].id_ );
    QCOMPARE( revisions[1].summary_,
              QStringLiteral( "Roles: #7 name OffensiveHalf -> SideHalf; #8 name OffensiveHalf -> SideHalf" ) );
    QCOMPARE( readFile( store.confPath( revisions[1].id_ ) ), changed );

    // the backup files are kept
    QCOMPARE( readFile( dir + QStringLiteral( "/normal.conf_20261120-110000" ) ), changed );

    // the tracker of the file opened before the import finds its base
    // revision among the backups imported, without recording anything
    QVERIFY( tracker.findBaseRevision( *opened ) );
    QCOMPARE( tracker.baseId(), revisions[0].id_ );
    QCOMPARE( revisionsOf( path ).size(), std::size_t( 2 ) );

    // imported again: nothing is added
    const FormationRevisionTracker::BackupImport again = FormationRevisionTracker::import_backups( path );
    QVERIFY( again.imported_.isEmpty() );
    QCOMPARE( again.skipped_.size(), 3 );
    QCOMPARE( revisionsOf( path ).size(), std::size_t( 2 ) );
    QVERIFY( FormationRevisionTracker::examine_backups( path ).imported_.isEmpty() );
}

/*-------------------------------------------------------------------*/
void
TestFormationRevisionTracker::importIntoHistory()
{
    const QString path = copyConf();
    const QString dir = QFileInfo( path ).absolutePath();
    const FormationRevisionStore store( FormationRevisionStore::make_default_root( path ) );

    // a history recorded now
    Editor editor;
    editor.open( path );
    QVERIFY( editor.addData( 10.0, 10.0 ) );
    QString saved;
    editor.save( path, QStringLiteral( "memo" ), false, &saved );
    const std::vector< FormationRevision > before = revisionsOf( path );
    QCOMPARE( before.size(), std::size_t( 2 ) );
    const QByteArray external_meta = readFile( store.metaPath( before[0].id_ ) );
    const QByteArray saved_meta = readFile( store.metaPath( before[1].id_ ) );

    // older backups, and one in the future of the same contents as the save
    QVERIFY( writeFile( dir + QStringLiteral( "/normal.conf_20261120-100000" ), readFile( CONF ) ) );
    QVERIFY( writeFile( dir + QStringLiteral( "/normal.conf_20261120-110000" ), changedOutside() ) );
    QVERIFY( writeFile( dir + QStringLiteral( "/normal.conf_20991231-000000" ), readFile( path ) ) );

    const FormationRevisionTracker::BackupImport imported = FormationRevisionTracker::import_backups( path );
    QCOMPARE( imported.imported_.size(), 2 );
    QCOMPARE( imported.skipped_, QStringList() << QStringLiteral( "normal.conf_20991231-000000" ) );

    // the backups come before the history, which is not changed
    const std::vector< FormationRevision > revisions = revisionsOf( path );
    QCOMPARE( revisions.size(), std::size_t( 4 ) );
    QCOMPARE( revisions[0].kind_, QStringLiteral( "imported" ) );
    QCOMPARE( revisions[1].parent_, revisions[0].id_ );
    QCOMPARE( revisions[2].id_, before[0].id_ );
    QCOMPARE( revisions[3].id_, saved );
    QCOMPARE( readFile( store.metaPath( before[0].id_ ) ), external_meta );
    QCOMPARE( readFile( store.metaPath( before[1].id_ ) ), saved_meta );
}

QTEST_GUILESS_MAIN( TestFormationRevisionTracker )
#include "test_formation_revision_tracker.moc"
