// -*-c++-*-

/*!
  \file test_formation_edit_history.cpp
  \brief tests of the undo and redo of the formation editor: FormationEditHistory
  and FormationEditData (docs/plan/2026-11-28-01_formation-editor-undo.md 4.1, §6)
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
#include "formation_edit_history.h"
#include "options.h"

#include "test_environment.h"

#include <rcsc/formation/formation.h>
#include <rcsc/formation/formation_dt.h>

#include <array>
#include <cmath>
#include <memory>
#include <optional>
#include <string>
#include <vector>

#ifndef SOCCERWINDOW2_TEST_DATA_DIR
#error "SOCCERWINDOW2_TEST_DATA_DIR is not defined."
#endif

namespace {

/*!
  the formation of the tests: 5 data, symmetric. The pair of the player 3 is
  -1 in the file, after the player 2 who refers to it (librcsc L4 reads it
  as 3 <-> 2. S19).
*/
const std::string CONF = SOCCERWINDOW2_TEST_DATA_DIR "/formation_undo.conf";

//! the paired numbers of the test formation, as read by librcsc
const std::array< int, 11 > PAIRS = { 0, 3, 2, 5, 4, 0, 8, 7, 10, 9, 0 };

QString
pointText( const rcsc::Vector2D & p )
{
    return QString( "(%1,%2)" ).arg( p.x, 0, 'f', 2 ).arg( p.y, 0, 'f', 2 );
}

QString
dataText( const rcsc::FormationData::Data & d )
{
    QString text = pointText( d.ball_ ) + ":";
    for ( const rcsc::Vector2D & p : d.players_ )
    {
        text += ' ' + pointText( p );
    }
    return text;
}

/*!
  everything that undo restores, as a text to compare: the training data,
  the roles, the data on the field, the current index, the positions of
  the trained model at a ball position that is not a data, and the
  triangulation
*/
QString
describe( const FormationEditData & edit )
{
    QStringList lines;

    rcsc::FormationData::ConstPtr data = edit.formationData();
    lines << QString( "data %1" ).arg( data ? int( data->dataCont().size() ) : -1 );
    if ( data )
    {
        for ( const rcsc::FormationData::Data & d : data->dataCont() )
        {
            lines << dataText( d );
        }
    }

    rcsc::Formation::ConstPtr f = edit.formation();
    if ( f )
    {
        for ( int num = 1; num <= 11; ++num )
        {
            lines << QString( "role %1 %2 type=%3 side=%4 pair=%5" )
                .arg( num )
                .arg( QString::fromStdString( f->roleName( num ) ) )
                .arg( int( f->roleType( num ).type() ) )
                .arg( int( f->roleType( num ).side() ) )
                .arg( f->pairedNumber( num ) );
        }

        std::vector< rcsc::Vector2D > positions;
        f->getPositions( rcsc::Vector2D( 12.3, -7.8 ), positions );
        QString model = "model";
        for ( const rcsc::Vector2D & p : positions )
        {
            model += ' ' + pointText( p );
        }
        lines << model;
    }

    lines << "field " + dataText( edit.currentState() );
    lines << QString( "index %1" ).arg( edit.currentIndex() );
    lines << QString( "triangles %1 edges %2" )
        .arg( edit.triangulation().triangles().size() )
        .arg( edit.triangulation().edges().size() );

    return lines.join( '\n' );
}

int
dataCount( const FormationEditData & edit )
{
    return edit.formationData()
        ? static_cast< int >( edit.formationData()->dataCont().size() )
        : -1;
}

std::array< std::string, 11 >
roleNames( const FormationEditData & edit )
{
    return edit.formation()->roleNames();
}

std::array< rcsc::RoleType, 11 >
roleTypes( const FormationEditData & edit )
{
    return edit.formation()->roleTypes();
}

//! a state of the history (for FormationEditHistory) told by its current index
FormationEditState
stateWithIndex( const int index )
{
    FormationEditState state;
    state.current_index_ = index;
    return state;
}

//! add a step to the history: an operation that changes the state told by its index
void
addStep( FormationEditHistory & h,
         const std::string & name,
         const int before,
         const int after )
{
    h.beginRecord( name, stateWithIndex( before ) );
    h.endRecord( stateWithIndex( after ) );
}

}

/*-------------------------------------------------------------------*/
class TestFormationEditHistory
    : public QObject {

    Q_OBJECT

private:

    QTemporaryDir M_tmp_dir;

    //! open the test formation
    std::shared_ptr< FormationEditData > open()
      {
          std::shared_ptr< FormationEditData > edit = std::make_shared< FormationEditData >();
          if ( ! edit->openConf( CONF ) )
          {
              return std::shared_ptr< FormationEditData >();
          }
          return edit;
      }

    //! open the test formation, with the data of the index on the field
    std::shared_ptr< FormationEditData > openOnData( const int index )
      {
          std::shared_ptr< FormationEditData > edit = open();
          if ( ! edit )
          {
              return edit;
          }

          Options & opt = Options::instance();
          opt.setFeditPlayerAutoMove( true );
          const bool ok = edit->setCurrentIndex( index );
          opt.setFeditPlayerAutoMove( false );
          return ok ? edit : std::shared_ptr< FormationEditData >();
      }

private slots:

    void init()
      {
          // the modes are set by each test (§6)
          Options & opt = Options::instance();
          opt.setFeditPairMode( false );
          opt.setFeditSnapMode( false );
          opt.setFeditPlayerAutoMove( false );
          opt.setFeditDataAutoSelect( false );
          opt.setFeditBallSyncMove( false );
      }

    void history();
    void historyLimit();
    void historyRecord();
    void historyMerge();
    void openedFormation();
    void addData();
    void pairModeAdd();
    void failedAdd();
    void pairModeInsertOnCenter();
    void failedReplace();
    void nestedRecord();
    void cancelledRecord();
    void redoClearedByNewEdit();
    void applyExchangesPairs();
    void applyWithoutChange();
    void failedApply();
    void deleteAndChangeIndex();
    void editBallAndPlayer();
    void openTrainingData();
    void modified();
    void positionPrecision();
    void dragPlayer();
    void pairModeDrag();
    void dragBall();
    void placeBall();
    void reverseY();
    void unreleasedDrag();

    // the revision history (docs/plan/2026-11-30-00_formation-revision-history.md)
    void restoreRevision();
    void restoreWithoutChange();
    void failedRestore();
    void backgroundFormation();
    void comparedFormation();
};

/*-------------------------------------------------------------------*/
//! FormationEditHistory: steps, undo, redo and their names
void
TestFormationEditHistory::history()
{
    FormationEditHistory h;
    QCOMPARE( h.limit(), std::size_t( 100 ) );
    QVERIFY( ! h.canUndo() );
    QVERIFY( ! h.canRedo() );
    QCOMPARE( h.undoName(), std::string() );
    QVERIFY( h.undoState() == nullptr );

    addStep( h, "A", 0, 1 );
    addStep( h, "B", 1, 2 );
    QCOMPARE( h.undoCount(), std::size_t( 2 ) );
    QCOMPARE( h.undoName(), std::string( "B" ) );
    QCOMPARE( h.undoState()->current_index_, 1 );

    // undo B: the state before B is restored, and the current one is kept to redo
    h.undone( stateWithIndex( 2 ) );
    QCOMPARE( h.undoName(), std::string( "A" ) );
    QCOMPARE( h.redoName(), std::string( "B" ) );
    QCOMPARE( h.redoState()->current_index_, 2 );

    // redo B
    h.redone( stateWithIndex( 1 ) );
    QCOMPARE( h.undoName(), std::string( "B" ) );
    QCOMPARE( h.undoState()->current_index_, 1 );
    QVERIFY( ! h.canRedo() );

    // a new step after undo clears the steps to redo
    h.undone( stateWithIndex( 2 ) );
    QVERIFY( h.canRedo() );
    addStep( h, "C", 3, 4 );
    QVERIFY( ! h.canRedo() );
    QCOMPARE( h.undoCount(), std::size_t( 2 ) );

    h.clear();
    QVERIFY( ! h.canUndo() );
    QVERIFY( ! h.canRedo() );
}

/*-------------------------------------------------------------------*/
//! the oldest step is removed over the limit (S6)
void
TestFormationEditHistory::historyLimit()
{
    FormationEditHistory h( 3 );
    for ( int i = 0; i < 5; ++i )
    {
        addStep( h, std::to_string( i ), i, i + 1 );
    }
    QCOMPARE( h.undoCount(), std::size_t( 3 ) );

    QStringList names;
    while ( h.canUndo() )
    {
        names << QString::fromStdString( h.undoName() );
        h.undone( stateWithIndex( -1 ) );
    }
    QCOMPARE( names, QStringList() << "4" << "3" << "2" );
    QCOMPARE( h.redoCount(), std::size_t( 3 ) );
}

/*-------------------------------------------------------------------*/
//! FormationEditHistory: nested records make one step, only with a change (S7, S8)
void
TestFormationEditHistory::historyRecord()
{
    FormationEditHistory h;

    // only the outermost record makes the step, with the snapshot before it
    h.beginRecord( "Outer", stateWithIndex( 0 ) );
    h.beginRecord( "Inner", stateWithIndex( 1 ) );
    h.endRecord( stateWithIndex( 2 ) );
    QVERIFY( h.isRecording() );
    QCOMPARE( h.undoCount(), std::size_t( 0 ) );
    h.endRecord( stateWithIndex( 2 ) );
    QVERIFY( ! h.isRecording() );
    QCOMPARE( h.undoCount(), std::size_t( 1 ) );
    QCOMPARE( h.undoName(), std::string( "Outer" ) );
    QCOMPARE( h.undoState()->current_index_, 0 );

    // no change: no step
    h.beginRecord( "Nothing", stateWithIndex( 2 ) );
    h.endRecord( stateWithIndex( 2 ) );
    QCOMPARE( h.undoCount(), std::size_t( 1 ) );

    // no undo while recording
    h.beginRecord( "Cancelled", stateWithIndex( 2 ) );
    QVERIFY( ! h.canUndo() );
    QVERIFY( h.undoState() == nullptr );
    h.undone( stateWithIndex( 3 ) );
    QCOMPARE( h.undoCount(), std::size_t( 1 ) );

    // cancelled: the snapshot before it is returned to restore, and no step
    std::optional< FormationEditState > before = h.cancelRecord();
    QVERIFY( before.has_value() );
    QCOMPARE( before->current_index_, 2 );
    QVERIFY( ! h.isRecording() );
    QVERIFY( h.canUndo() );
    QCOMPARE( h.undoCount(), std::size_t( 1 ) );

    // an inner record cancelled: the outer one still makes the step
    h.beginRecord( "Outer 2", stateWithIndex( 2 ) );
    h.beginRecord( "Inner 2", stateWithIndex( 3 ) );
    before = h.cancelRecord();
    QVERIFY( before.has_value() );
    QCOMPARE( before->current_index_, 3 );
    QVERIFY( h.isRecording() );
    h.endRecord( stateWithIndex( 4 ) );
    QCOMPARE( h.undoCount(), std::size_t( 2 ) );
    QCOMPARE( h.undoName(), std::string( "Outer 2" ) );
    QCOMPARE( h.undoState()->current_index_, 2 );

    // nothing to end or cancel
    QVERIFY( ! h.cancelRecord().has_value() );
    h.endRecord( stateWithIndex( 5 ) );
    QCOMPARE( h.undoCount(), std::size_t( 2 ) );

    // no redo while recording
    h.undone( stateWithIndex( 4 ) );
    QVERIFY( h.canRedo() );
    h.beginRecord( "Cleared", stateWithIndex( 2 ) );
    QVERIFY( ! h.canRedo() );
    QVERIFY( h.redoState() == nullptr );

    // clear() also clears the records
    h.clear();
    QVERIFY( ! h.isRecording() );
    QVERIFY( ! h.canUndo() );
    QVERIFY( ! h.canRedo() );
}

/*-------------------------------------------------------------------*/
//! FormationEditHistory: consecutive records that merge make one step (D7)
void
TestFormationEditHistory::historyMerge()
{
    FormationEditHistory h;

    // consecutive: one step, with the snapshot before the first one
    h.beginRecord( "Move Ball", stateWithIndex( 0 ), true );
    h.endRecord( stateWithIndex( 1 ) );
    h.beginRecord( "Move Ball", stateWithIndex( 1 ), true );
    h.endRecord( stateWithIndex( 2 ) );
    QCOMPARE( h.undoCount(), std::size_t( 1 ) );
    QCOMPARE( h.undoState()->current_index_, 0 );

    // a record without a change does not end them
    h.beginRecord( "Move Ball", stateWithIndex( 2 ), true );
    h.endRecord( stateWithIndex( 2 ) );
    h.beginRecord( "Move Ball", stateWithIndex( 2 ), true );
    h.endRecord( stateWithIndex( 3 ) );
    QCOMPARE( h.undoCount(), std::size_t( 1 ) );

    // records that do not merge, or of another name, are steps
    h.beginRecord( "Move Ball", stateWithIndex( 3 ) );
    h.endRecord( stateWithIndex( 4 ) );
    QCOMPARE( h.undoCount(), std::size_t( 2 ) );
    h.beginRecord( "Move Ball", stateWithIndex( 4 ), true );
    h.endRecord( stateWithIndex( 5 ) );
    h.beginRecord( "Other", stateWithIndex( 5 ), true );
    h.endRecord( stateWithIndex( 6 ) );
    QCOMPARE( h.undoCount(), std::size_t( 4 ) );

    // after undo and redo, a new step
    h.beginRecord( "Other", stateWithIndex( 6 ), true );
    h.endRecord( stateWithIndex( 7 ) );
    QCOMPARE( h.undoCount(), std::size_t( 4 ) );
    h.undone( stateWithIndex( 7 ) );
    h.redone( stateWithIndex( 5 ) );
    h.beginRecord( "Other", stateWithIndex( 7 ), true );
    h.endRecord( stateWithIndex( 8 ) );
    QCOMPARE( h.undoCount(), std::size_t( 5 ) );

    // back to the snapshot of the step: the step is removed, and the next
    // record is a new step
    h.beginRecord( "Other", stateWithIndex( 8 ), true );
    h.endRecord( stateWithIndex( 7 ) );
    QCOMPARE( h.undoCount(), std::size_t( 4 ) );
    QCOMPARE( h.undoName(), std::string( "Other" ) );
    QCOMPARE( h.undoState()->current_index_, 5 );
    h.beginRecord( "Other", stateWithIndex( 7 ), true );
    h.endRecord( stateWithIndex( 9 ) );
    QCOMPARE( h.undoCount(), std::size_t( 5 ) );

    // after undo, a new step: not merged into the step before the one undone
    h.clear();
    h.beginRecord( "Move Ball", stateWithIndex( 0 ), true );
    h.endRecord( stateWithIndex( 1 ) );
    h.beginRecord( "Move Ball", stateWithIndex( 1 ) );
    h.endRecord( stateWithIndex( 2 ) );
    h.beginRecord( "Move Ball", stateWithIndex( 2 ), true );
    h.endRecord( stateWithIndex( 3 ) );
    QCOMPARE( h.undoCount(), std::size_t( 3 ) );
    h.undone( stateWithIndex( 3 ) );
    h.beginRecord( "Move Ball", stateWithIndex( 2 ), true );
    h.endRecord( stateWithIndex( 4 ) );
    QCOMPARE( h.undoCount(), std::size_t( 3 ) );
    QCOMPARE( h.undoState()->current_index_, 2 );

    // clear() ends them
    h.clear();
    h.beginRecord( "Move Ball", stateWithIndex( 0 ), true );
    h.endRecord( stateWithIndex( 1 ) );
    QCOMPARE( h.undoCount(), std::size_t( 1 ) );
}

/*-------------------------------------------------------------------*/
//! an opened formation: not modified, no history, the pairs refer to each other (L4)
void
TestFormationEditHistory::openedFormation()
{
    std::shared_ptr< FormationEditData > edit = open();
    QVERIFY( edit );
    QCOMPARE( dataCount( *edit ), 5 );
    QVERIFY( ! edit->isModified() );
    QVERIFY( ! edit->canUndo() );
    QVERIFY( ! edit->canRedo() );
    QCOMPARE( edit->formation()->positionPairs(), PAIRS );
}

/*-------------------------------------------------------------------*/
//! undo and redo of Add Data restore everything, including the model
void
TestFormationEditHistory::addData()
{
    std::shared_ptr< FormationEditData > edit = open();
    QVERIFY( edit );

    edit->moveBallTo( 10.0, 5.0 ); // not recorded
    const QString before = describe( *edit );

    QCOMPARE( edit->addData(), std::string() );
    QCOMPARE( dataCount( *edit ), 6 );
    QCOMPARE( edit->currentIndex(), 5 );
    QVERIFY( edit->canUndo() );
    QCOMPARE( edit->undoName(), std::string( "Add Data" ) );
    QCOMPARE( edit->history().undoCount(), std::size_t( 1 ) );
    const QString after = describe( *edit );
    QVERIFY( after != before );

    QVERIFY( edit->undo() );
    QCOMPARE( describe( *edit ), before );
    QVERIFY( ! edit->canUndo() );
    QVERIFY( edit->canRedo() );
    QCOMPARE( edit->redoName(), std::string( "Add Data" ) );

    QVERIFY( edit->redo() );
    QCOMPARE( describe( *edit ), after );
    QVERIFY( ! edit->canRedo() );

    QVERIFY( ! edit->redo() );
    QCOMPARE( describe( *edit ), after );
}

/*-------------------------------------------------------------------*/
//! the two data of the pair mode are one step
void
TestFormationEditHistory::pairModeAdd()
{
    Options::instance().setFeditPairMode( true );

    std::shared_ptr< FormationEditData > edit = open();
    QVERIFY( edit );

    edit->moveBallTo( 10.0, 5.0 );
    const QString before = describe( *edit );

    QCOMPARE( edit->addData(), std::string() );
    QCOMPARE( dataCount( *edit ), 7 );
    QCOMPARE( edit->history().undoCount(), std::size_t( 1 ) );

    QVERIFY( edit->undo() );
    QCOMPARE( describe( *edit ), before );
}

/*-------------------------------------------------------------------*/
//! failed Add Data: an error, nothing changed, no step (S7, S8)
void
TestFormationEditHistory::failedAdd()
{
    std::shared_ptr< FormationEditData > edit = open();
    QVERIFY( edit );

    // too near the data at (0, 0)
    const QString opened = describe( *edit );
    QVERIFY( ! edit->addData().empty() );
    QCOMPARE( describe( *edit ), opened );
    QVERIFY( ! edit->canUndo() );

    // the pair mode: the first data can be added, but its pair is too near
    // a data (20, 10) whose pair does not exist
    edit->moveBallTo( 20.0, 10.0 );
    QCOMPARE( edit->addData(), std::string() );
    QCOMPARE( dataCount( *edit ), 6 );

    Options::instance().setFeditPairMode( true );
    edit->moveBallTo( 20.0, -10.3 );
    const QString before = describe( *edit );
    QVERIFY( ! edit->addData().empty() );
    QCOMPARE( describe( *edit ), before );
    QCOMPARE( edit->history().undoCount(), std::size_t( 1 ) );
}

/*-------------------------------------------------------------------*/
//! Insert Data in the pair mode with the ball on the center line: one data, as Add Data (S7)
void
TestFormationEditHistory::pairModeInsertOnCenter()
{
    Options::instance().setFeditPairMode( true );

    std::shared_ptr< FormationEditData > edit = open();
    QVERIFY( edit );

    edit->moveBallTo( 15.0, 0.0 );
    const QString before = describe( *edit );

    QCOMPARE( edit->insertData( 1 ), std::string() );
    QCOMPARE( dataCount( *edit ), 6 );
    QCOMPARE( edit->formationData()->data( 1 )->ball_.x, 15.0 );
    QCOMPARE( edit->currentIndex(), 1 );
    QCOMPARE( edit->undoName(), std::string( "Insert Data" ) );

    QVERIFY( edit->undo() );
    QCOMPARE( describe( *edit ), before );

    // off the center line: two data
    edit->moveBallTo( 15.0, 5.0 );
    QCOMPARE( edit->insertData( 1 ), std::string() );
    QCOMPARE( dataCount( *edit ), 7 );
    QCOMPARE( edit->history().undoCount(), std::size_t( 1 ) );
}

/*-------------------------------------------------------------------*/
//! Replace Data in the pair mode fails as a whole if its pair cannot be added (S7)
void
TestFormationEditHistory::failedReplace()
{
    std::shared_ptr< FormationEditData > edit = open();
    QVERIFY( edit );

    // (20, 10) without its pair, and (20.2, -10) near the place of its pair
    edit->moveBallTo( 20.0, 10.0 );
    QCOMPARE( edit->addData(), std::string() );
    const int index = edit->currentIndex();
    edit->moveBallTo( 20.2, -10.0 );
    QCOMPARE( edit->addData(), std::string() );
    QCOMPARE( dataCount( *edit ), 7 );

    Options::instance().setFeditPairMode( true );
    edit->moveBallTo( 20.0, 10.0 );
    edit->movePlayerTo( 11, 25.0, 3.0 );
    const QString before = describe( *edit );
    const std::size_t steps = edit->history().undoCount();

    QVERIFY( ! edit->replaceData( index ).empty() );
    QCOMPARE( describe( *edit ), before );
    QCOMPARE( edit->history().undoCount(), steps );

    // without the pair mode, it is replaced
    Options::instance().setFeditPairMode( false );
    QCOMPARE( edit->replaceData( index ), std::string() );
    QCOMPARE( edit->undoName(), std::string( "Replace Data" ) );
    QCOMPARE( edit->formationData()->data( index )->players_[10].x, 25.0 );
    QVERIFY( edit->undo() );
    QCOMPARE( describe( *edit ), before );
}

/*-------------------------------------------------------------------*/
//! nested recordings make one step, and undo is refused while recording (S8)
void
TestFormationEditHistory::nestedRecord()
{
    std::shared_ptr< FormationEditData > edit = open();
    QVERIFY( edit );

    edit->moveBallTo( 10.0, 5.0 );
    QCOMPARE( edit->addData(), std::string() );
    const QString before = describe( *edit );

    edit->beginEdit( "Outer" );
    QVERIFY( edit->isRecording() );
    edit->moveBallTo( -10.0, -5.0 );
    QCOMPARE( edit->addData(), std::string() );
    edit->moveBallTo( -10.0, 15.0 );
    QCOMPARE( edit->addData(), std::string() );

    QVERIFY( ! edit->canUndo() );
    QVERIFY( ! edit->undo() );
    QCOMPARE( dataCount( *edit ), 8 );

    edit->endEdit();
    QVERIFY( ! edit->isRecording() );
    QCOMPARE( edit->history().undoCount(), std::size_t( 2 ) );
    QCOMPARE( edit->undoName(), std::string( "Outer" ) );

    QVERIFY( edit->undo() );
    QCOMPARE( describe( *edit ), before );
    QCOMPARE( edit->undoName(), std::string( "Add Data" ) );
}

/*-------------------------------------------------------------------*/
//! a cancelled recording restores the state before it, without a step
void
TestFormationEditHistory::cancelledRecord()
{
    std::shared_ptr< FormationEditData > edit = open();
    QVERIFY( edit );

    const QString before = describe( *edit );

    edit->beginEdit( "Cancelled" );
    edit->moveBallTo( 10.0, 5.0 );
    QCOMPARE( edit->addData(), std::string() );
    edit->cancelEdit();

    QCOMPARE( describe( *edit ), before );
    QVERIFY( ! edit->canUndo() );

    // an edit without any change makes no step
    edit->beginEdit( "Nothing" );
    edit->endEdit();
    QVERIFY( ! edit->canUndo() );
}

/*-------------------------------------------------------------------*/
//! a new edit after undo clears redo
void
TestFormationEditHistory::redoClearedByNewEdit()
{
    std::shared_ptr< FormationEditData > edit = open();
    QVERIFY( edit );

    edit->moveBallTo( 10.0, 5.0 );
    QCOMPARE( edit->addData(), std::string() );
    QVERIFY( edit->undo() );
    QVERIFY( edit->canRedo() );

    edit->moveBallTo( -10.0, 5.0 );
    QCOMPARE( edit->addData(), std::string() );
    QVERIFY( ! edit->canRedo() );
    QCOMPARE( edit->history().undoCount(), std::size_t( 1 ) );
}

/*-------------------------------------------------------------------*/
//! Apply exchanges the pairs (2-3, 4-5 to 2-4, 3-5) as one step, and undo restores them (S5)
void
TestFormationEditHistory::applyExchangesPairs()
{
    std::shared_ptr< FormationEditData > edit = open();
    QVERIFY( edit );

    const QString before = describe( *edit );

    std::array< std::string, 11 > names = roleNames( *edit );
    std::array< rcsc::RoleType, 11 > types = roleTypes( *edit );
    const std::array< int, 11 > pairs = { 0, 4, 5, 2, 3, 0, 8, 7, 10, 9, 0 };
    names[1] = "LeftBack";
    types[5] = rcsc::RoleType( rcsc::RoleType::Defender, rcsc::RoleType::Center );
    std::vector< rcsc::Vector2D > players = edit->currentState().players_;
    players[6].assign( 1.234, -2.345 );

    QCOMPARE( edit->applyRolesAndPositions( names, types, pairs,
                                            rcsc::Vector2D( 3.0, 4.0 ), players ),
              std::string() );
    QCOMPARE( edit->formation()->positionPairs(), pairs );
    QCOMPARE( edit->formation()->roleName( 2 ), std::string( "LeftBack" ) );
    QCOMPARE( edit->formation()->roleType( 6 ).type(), rcsc::RoleType::Defender );
    QCOMPARE( edit->currentState().ball_.x, 3.0 );
    QCOMPARE( edit->currentState().players_[6].x, 1.23 ); // rounded
    QCOMPARE( edit->undoName(), std::string( "Apply" ) );
    QCOMPARE( edit->history().undoCount(), std::size_t( 1 ) );
    QVERIFY( edit->isModified() );
    const QString after = describe( *edit );

    QVERIFY( edit->undo() );
    QCOMPARE( describe( *edit ), before );
    QCOMPARE( edit->formation()->positionPairs(), PAIRS );
    QVERIFY( ! edit->isModified() );

    QVERIFY( edit->redo() );
    QCOMPARE( describe( *edit ), after );
}

/*-------------------------------------------------------------------*/
//! Apply without any change makes no step (S8)
void
TestFormationEditHistory::applyWithoutChange()
{
    std::shared_ptr< FormationEditData > edit = open();
    QVERIFY( edit );

    const rcsc::FormationData::Data state = edit->currentState();
    QCOMPARE( edit->applyRolesAndPositions( roleNames( *edit ), roleTypes( *edit ),
                                            edit->formation()->positionPairs(),
                                            state.ball_, state.players_ ),
              std::string() );
    QVERIFY( ! edit->canUndo() );
    QVERIFY( ! edit->isModified() );

    // Fit Model is not recorded (the contents are not changed)
    edit->fitModel();
    QVERIFY( ! edit->canUndo() );
    QVERIFY( ! edit->isModified() );
}

/*-------------------------------------------------------------------*/
//! Apply with illegal values: an error, nothing changed, no step (S7)
void
TestFormationEditHistory::failedApply()
{
    std::shared_ptr< FormationEditData > edit = open();
    QVERIFY( edit );

    const QString before = describe( *edit );
    const rcsc::FormationData::Data state = edit->currentState();
    std::vector< rcsc::Vector2D > players = state.players_;
    players[0].assign( -40.0, 1.0 );

    // a one-way pair: 3 refers to 2, but 2 refers to 4
    const std::array< int, 11 > one_way = { 0, 4, 2, 2, 0, 0, 8, 7, 10, 9, 0 };
    QVERIFY( ! edit->applyRolesAndPositions( roleNames( *edit ), roleTypes( *edit ),
                                             one_way, state.ball_, players ).empty() );
    QCOMPARE( describe( *edit ), before );

    // an empty role name, after the pairs are set
    std::array< std::string, 11 > names = roleNames( *edit );
    names[10].clear();
    const std::array< int, 11 > pairs = { 0, 4, 5, 2, 3, 0, 8, 7, 10, 9, 0 };
    QVERIFY( ! edit->applyRolesAndPositions( names, roleTypes( *edit ),
                                             pairs, state.ball_, players ).empty() );
    QCOMPARE( describe( *edit ), before );
    QVERIFY( ! edit->canUndo() );
}

/*-------------------------------------------------------------------*/
//! Delete Data and Change Data Index
void
TestFormationEditHistory::deleteAndChangeIndex()
{
    std::shared_ptr< FormationEditData > edit = open();
    QVERIFY( edit );

    QVERIFY( edit->setCurrentIndex( 2 ) );
    const QString before = describe( *edit );

    QCOMPARE( edit->deleteData( 2 ), std::string() );
    QCOMPARE( dataCount( *edit ), 4 );
    QCOMPARE( edit->currentIndex(), -1 );
    QCOMPARE( edit->undoName(), std::string( "Delete Data" ) );
    QVERIFY( edit->undo() );
    QCOMPARE( describe( *edit ), before );

    QCOMPARE( edit->changeDataIndex( 0, 3 ), std::string() );
    QCOMPARE( edit->formationData()->data( 3 )->ball_.x, 0.0 );
    QCOMPARE( edit->formationData()->data( 3 )->ball_.y, 0.0 );
    QCOMPARE( edit->undoName(), std::string( "Change Data Index" ) );
    QVERIFY( edit->undo() );
    QCOMPARE( describe( *edit ), before );

    // an illegal index: no step
    QVERIFY( ! edit->deleteData( 5 ).empty() );
    QCOMPARE( describe( *edit ), before );
    QCOMPARE( edit->history().undoCount(), std::size_t( 0 ) );
}

/*-------------------------------------------------------------------*/
//! the coordinates edited in the data list
void
TestFormationEditHistory::editBallAndPlayer()
{
    std::shared_ptr< FormationEditData > edit = open();
    QVERIFY( edit );

    const QString before = describe( *edit );

    QCOMPARE( edit->replaceBall( 1, -29.0, -21.0 ), std::string() );
    QCOMPARE( edit->undoName(), std::string( "Edit Ball" ) );
    QCOMPARE( edit->formationData()->data( 1 )->ball_.y, -21.0 );

    QCOMPARE( edit->replacePlayer( 1, 7, 1.5, 2.5 ), std::string() );
    QCOMPARE( edit->undoName(), std::string( "Edit Player 7" ) );
    QCOMPARE( edit->formationData()->data( 1 )->players_[6].y, 2.5 );

    QVERIFY( edit->undo() );
    QVERIFY( edit->undo() );
    QCOMPARE( describe( *edit ), before );
}

/*-------------------------------------------------------------------*/
//! Open Training Data is one step; a failed one changes nothing (S2, S7)
void
TestFormationEditHistory::openTrainingData()
{
    QVERIFY( M_tmp_dir.isValid() );
    const std::string dat = QDir( M_tmp_dir.path() ).filePath( "training.dat" ).toStdString();

    // the training data with one more data
    {
        std::shared_ptr< FormationEditData > edit = open();
        QVERIFY( edit );
        edit->moveBallTo( 10.0, 5.0 );
        QCOMPARE( edit->addData(), std::string() );
        QVERIFY( edit->saveDataAs( dat ) );
    }

    std::shared_ptr< FormationEditData > edit = open();
    QVERIFY( edit );
    const QString before = describe( *edit );

    QVERIFY( ! edit->openData( dat + ".none" ) );
    QCOMPARE( describe( *edit ), before );
    QVERIFY( ! edit->canUndo() );

    QVERIFY( edit->openData( dat ) );
    QCOMPARE( dataCount( *edit ), 6 );
    QCOMPARE( edit->undoName(), std::string( "Open Training Data" ) );
    QVERIFY( edit->isModified() );

    QVERIFY( edit->undo() );
    QCOMPARE( describe( *edit ), before );
    QVERIFY( ! edit->isModified() );
}

/*-------------------------------------------------------------------*/
//! isModified(): compared with the contents opened or saved (S9)
void
TestFormationEditHistory::modified()
{
    QVERIFY( M_tmp_dir.isValid() );
    const std::string saved = QDir( M_tmp_dir.path() ).filePath( "saved.conf" ).toStdString();

    std::shared_ptr< FormationEditData > edit = open();
    QVERIFY( edit );
    QVERIFY( ! edit->isModified() );

    edit->moveBallTo( 10.0, 5.0 );
    QVERIFY( ! edit->isModified() ); // the field is not saved

    QCOMPARE( edit->addData(), std::string() );
    QVERIFY( edit->isModified() );
    QVERIFY( edit->undo() );
    QVERIFY( ! edit->isModified() );
    QVERIFY( edit->redo() );
    QVERIFY( edit->isModified() );

    QVERIFY( edit->saveConfAs( saved ) );
    QVERIFY( ! edit->isModified() );
    QVERIFY( edit->undo() );
    QVERIFY( edit->isModified() );
    QVERIFY( edit->redo() );
    QVERIFY( ! edit->isModified() );

    // the history is kept after saving
    QVERIFY( edit->canUndo() );

    // a new formation is modified until it is saved
    FormationEditData created;
    QVERIFY( created.newFormation( rcsc::FormationDT::NAME ) );
    QVERIFY( created.isModified() );
    QVERIFY( ! created.canUndo() );
    QVERIFY( created.saveConfAs( saved ) );
    QVERIFY( ! created.isModified() );
}

/*-------------------------------------------------------------------*/
/*!
  the positions are compared at the precision saved in a file (S22). A
  position snapped to the grid can differ in the last bits from the same
  position read from a file. Replacing a data with it is not a change.
*/
void
TestFormationEditHistory::positionPrecision()
{
    // the states: a difference in the last bits is not a change, 0.01 is
    {
        FormationEditState a;
        a.field_data_.ball_.assign( 0.3, -12.0 );
        FormationEditState b = a;
        b.field_data_.ball_.x = std::nextafter( 0.3, 1.0 );
        QVERIFY( b.field_data_.ball_.x != a.field_data_.ball_.x );
        QVERIFY( a.isSameAs( b ) );
        b.field_data_.ball_.x = 0.31;
        QVERIFY( ! a.isSameAs( b ) );
    }

    QVERIFY( M_tmp_dir.isValid() );
    const std::string saved = QDir( M_tmp_dir.path() ).filePath( "precision.conf" ).toStdString();

    std::shared_ptr< FormationEditData > edit = open();
    QVERIFY( edit );

    // the player 7 of the data 0 at x = 0.3, rounded as read from a file
    QCOMPARE( edit->replacePlayer( 0, 7, 0.3, -12.0 ), std::string() );
    QVERIFY( edit->saveConfAs( saved ) );
    QVERIFY( ! edit->isModified() );
    const std::size_t steps = edit->history().undoCount();

    // the data 0 on the field
    Options & opt = Options::instance();
    opt.setFeditPlayerAutoMove( true );
    QVERIFY( edit->setCurrentIndex( 0 ) );
    opt.setFeditPlayerAutoMove( false );

    // snapped to the grid 0.1: 3 * 0.1 differs from 0.3 in the last bits
    opt.setFeditSnapMode( true );
    opt.setFeditGridSize( 0.1 );
    edit->movePlayerTo( 7, 0.33, -12.0 );
    QVERIFY( edit->currentState().players_[6].x != edit->formationData()->data( 0 )->players_[6].x );

    // not a change: no step, not modified
    QCOMPARE( edit->replaceData( 0 ), std::string() );
    QCOMPARE( edit->history().undoCount(), steps );
    QVERIFY( ! edit->isModified() );

    // 0.4 is a change
    edit->movePlayerTo( 7, 0.43, -12.0 );
    QCOMPARE( edit->replaceData( 0 ), std::string() );
    QCOMPARE( edit->history().undoCount(), steps + 1 );
    QCOMPARE( edit->undoName(), std::string( "Replace Data" ) );
    QVERIFY( edit->isModified() );
}

/*-------------------------------------------------------------------*/
/*!
  a drag on the field is one step "Move Player N". Pressing does not write
  the position, and a click without a move is no step. No undo while
  dragging (S11, S14).
*/
void
TestFormationEditHistory::dragPlayer()
{
    // the player 7 of the data 0 is at (0, -12)
    std::shared_ptr< FormationEditData > edit = openOnData( 0 );
    QVERIFY( edit );
    const QString before = describe( *edit );

    // a click without a move
    QVERIFY( edit->selectObject( 0.5, -12.5 ) );
    QCOMPARE( edit->selectType(), FormationEditData::SELECT_PLAYER );
    QCOMPARE( edit->selectIndex(), 6 );
    QVERIFY( edit->isRecording() );
    QCOMPARE( describe( *edit ), before );
    QVERIFY( edit->releaseObject() );
    QVERIFY( ! edit->isRecording() );
    QCOMPARE( edit->history().undoCount(), std::size_t( 0 ) );
    QVERIFY( ! edit->releaseObject() );

    // a drag
    QVERIFY( edit->selectObject( 0.5, -12.5 ) );
    QVERIFY( edit->moveSelectObjectTo( 3.0, -10.0 ) );
    QVERIFY( edit->moveSelectObjectTo( 5.0, -9.0 ) );
    QVERIFY( edit->releaseObject() );
    QCOMPARE( edit->history().undoCount(), std::size_t( 1 ) );
    QCOMPARE( edit->undoName(), std::string( "Move Player 7" ) );
    QCOMPARE( edit->currentState().players_[6].x, 5.0 );
    QCOMPARE( edit->currentState().players_[6].y, -9.0 );
    const QString after = describe( *edit );

    // no undo while dragging
    QVERIFY( edit->selectObject( 5.0, -9.0 ) );
    QVERIFY( ! edit->canUndo() );
    QVERIFY( ! edit->undo() );
    QVERIFY( edit->releaseObject() );
    QCOMPARE( edit->history().undoCount(), std::size_t( 1 ) );

    QVERIFY( edit->undo() );
    QCOMPARE( describe( *edit ), before );
    QVERIFY( edit->redo() );
    QCOMPARE( describe( *edit ), after );
}

/*-------------------------------------------------------------------*/
//! a drag in the pair mode moves the paired player too; undo puts both back
void
TestFormationEditHistory::pairModeDrag()
{
    // the ball of the data 0 is on the center line, and 7 and 8 are paired
    std::shared_ptr< FormationEditData > edit = openOnData( 0 );
    QVERIFY( edit );
    Options::instance().setFeditPairMode( true );
    const QString before = describe( *edit );

    QVERIFY( edit->selectObject( 0.0, -12.0 ) );
    QVERIFY( edit->moveSelectObjectTo( 4.0, -10.0 ) );
    QVERIFY( edit->releaseObject() );
    QCOMPARE( edit->history().undoCount(), std::size_t( 1 ) );
    QCOMPARE( edit->currentState().players_[6].y, -10.0 );
    QCOMPARE( edit->currentState().players_[7].x, 4.0 );
    QCOMPARE( edit->currentState().players_[7].y, 10.0 );

    QVERIFY( edit->undo() );
    QCOMPARE( describe( *edit ), before );
}

/*-------------------------------------------------------------------*/
//! a drag of the ball: Data Auto Select changes the index, and undo puts it back
void
TestFormationEditHistory::dragBall()
{
    std::shared_ptr< FormationEditData > edit = openOnData( 0 );
    QVERIFY( edit );
    Options & opt = Options::instance();
    opt.setFeditDataAutoSelect( true );
    opt.setFeditPlayerAutoMove( true );
    const QString before = describe( *edit );

    // onto the ball of the data 1
    QVERIFY( edit->selectObject( 0.3, 0.3 ) );
    QCOMPARE( edit->selectType(), FormationEditData::SELECT_BALL );
    QVERIFY( edit->moveSelectObjectTo( -30.0, -20.0 ) );
    QVERIFY( edit->releaseObject() );
    QCOMPARE( edit->undoName(), std::string( "Move Ball" ) );
    QCOMPARE( edit->currentIndex(), 1 );
    QCOMPARE( edit->currentState().players_[6].x, -18.0 );

    QVERIFY( edit->undo() );
    QCOMPARE( describe( *edit ), before );
    QCOMPARE( edit->currentIndex(), 0 );
}

/*-------------------------------------------------------------------*/
/*!
  the ball moved by the right button and by drags: consecutive moves are one
  step "Move Ball", which goes back to the state before the first one.
  Another operation between them starts a new step (D7).
*/
void
TestFormationEditHistory::placeBall()
{
    // the ball of the data 0 is at (0, 0)
    std::shared_ptr< FormationEditData > edit = openOnData( 0 );
    QVERIFY( edit );
    const QString before = describe( *edit );

    edit->placeBallAt( 10.0, 5.0 );
    QCOMPARE( edit->history().undoCount(), std::size_t( 1 ) );
    QCOMPARE( edit->undoName(), std::string( "Move Ball" ) );
    QCOMPARE( edit->currentState().ball_.x, 10.0 );

    // more moves by the right button and by a drag: the same step
    edit->placeBallAt( 20.0, -5.0 );
    QVERIFY( edit->selectObject( 20.0, -5.0 ) );
    QVERIFY( edit->moveSelectObjectTo( 25.0, -6.0 ) );
    QVERIFY( edit->releaseObject() );
    QCOMPARE( edit->history().undoCount(), std::size_t( 1 ) );
    QCOMPARE( edit->currentState().ball_.x, 25.0 );

    QVERIFY( edit->undo() );
    QCOMPARE( describe( *edit ), before );
    QCOMPARE( edit->history().undoCount(), std::size_t( 0 ) );

    // after undo, a move is a new step
    QVERIFY( edit->redo() );
    edit->placeBallAt( 10.0, 5.0 );
    QCOMPARE( edit->history().undoCount(), std::size_t( 2 ) );

    // another operation between moves: a new step for the next move
    QVERIFY( edit->selectObject( 0.0, -12.0 ) );
    QVERIFY( edit->moveSelectObjectTo( 5.0, -9.0 ) );
    QVERIFY( edit->releaseObject() );
    edit->placeBallAt( -10.0, 0.0 );
    QCOMPARE( edit->history().undoCount(), std::size_t( 4 ) );
    QCOMPARE( edit->undoName(), std::string( "Move Ball" ) );

    // the ball back to where the moves started: no step
    edit->placeBallAt( 10.0, 5.0 );
    QCOMPARE( edit->history().undoCount(), std::size_t( 3 ) );
    QCOMPARE( edit->undoName(), std::string( "Move Player 7" ) );
}

/*-------------------------------------------------------------------*/
//! ReverseY is one step
void
TestFormationEditHistory::reverseY()
{
    // the ball of the data 1 is at (-30, -20)
    std::shared_ptr< FormationEditData > edit = openOnData( 1 );
    QVERIFY( edit );
    const QString before = describe( *edit );

    edit->reverseY();
    QCOMPARE( edit->history().undoCount(), std::size_t( 1 ) );
    QCOMPARE( edit->undoName(), std::string( "ReverseY" ) );
    QCOMPARE( edit->currentState().ball_.y, 20.0 );
    // 2 and 3 are paired: 3 takes the place of 2, reversed
    QCOMPARE( edit->currentState().players_[2].y, 16.0 );

    QVERIFY( edit->undo() );
    QCOMPARE( describe( *edit ), before );
}

/*-------------------------------------------------------------------*/
//! a drag not released is ended by the next selection (S14)
void
TestFormationEditHistory::unreleasedDrag()
{
    std::shared_ptr< FormationEditData > edit = openOnData( 0 );
    QVERIFY( edit );

    QVERIFY( edit->selectObject( 0.0, -12.0 ) );
    QVERIFY( edit->moveSelectObjectTo( 5.0, -9.0 ) );

    // the player 8 at (0, 12)
    QVERIFY( edit->selectObject( 0.0, 12.0 ) );
    QCOMPARE( edit->history().undoCount(), std::size_t( 1 ) );
    QCOMPARE( edit->undoName(), std::string( "Move Player 7" ) );
    QVERIFY( edit->isRecording() );
    QCOMPARE( edit->selectIndex(), 7 );

    QVERIFY( edit->releaseObject() );
    QCOMPARE( edit->history().undoCount(), std::size_t( 1 ) );
}

/*-------------------------------------------------------------------*/
//! restoring a revision is one step "Restore Revision" (S15 of the revision history)
void
TestFormationEditHistory::restoreRevision()
{
    std::shared_ptr< FormationEditData > edit = open();
    QVERIFY( edit );
    const std::optional< FormationContents > revision = FormationContents::create_from_file( CONF );
    QVERIFY( revision );
    const std::string id = "20261130T000000Z-00000001";

    // edits after the revision: a data and a role name
    edit->moveBallTo( 10.0, 10.0 );
    QCOMPARE( edit->addData(), std::string() );
    std::array< std::string, 11 > names = roleNames( *edit );
    names[6] = "SideHalf";
    const rcsc::FormationData::Data field = edit->currentState();
    QCOMPARE( edit->applyRolesAndPositions( names, roleTypes( *edit ), edit->formation()->positionPairs(),
                                            field.ball_, field.players_ ),
              std::string() );
    edit->moveBallTo( 5.0, -5.0 );
    QVERIFY( edit->isModified() );
    const std::size_t steps = edit->history().undoCount();
    const QString before = describe( *edit );

    QCOMPARE( edit->restoreContents( *revision, id ), std::string() );
    QCOMPARE( edit->undoName(), std::string( "Restore Revision" ) );
    QCOMPARE( edit->history().undoCount(), steps + 1 );
    QVERIFY( edit->contents()->hasSameContents( *revision ) );
    QCOMPARE( dataCount( *edit ), 5 );
    QCOMPARE( edit->formation()->roleName( 7 ), std::string( "OffensiveHalf" ) );
    QVERIFY( ! edit->isModified() ); // the same as the file opened
    QCOMPARE( edit->contents()->state_.restored_from_, id );

    // the ball stays, no data is selected, and the players are moved by the model restored
    QCOMPARE( pointText( edit->currentState().ball_ ), QStringLiteral( "(5.00,-5.00)" ) );
    QCOMPARE( edit->currentIndex(), -1 );
    std::vector< rcsc::Vector2D > positions;
    edit->formation()->getPositions( rcsc::Vector2D( 5.0, -5.0 ), positions );
    QCOMPARE( pointText( edit->currentState().players_[6] ), pointText( positions[6] ) );
    const QString after = describe( *edit );

    // undo forgets the revision restored
    QVERIFY( edit->undo() );
    QCOMPARE( describe( *edit ), before );
    QVERIFY( edit->contents()->state_.restored_from_.empty() );

    QVERIFY( edit->redo() );
    QCOMPARE( describe( *edit ), after );
    QCOMPARE( edit->contents()->state_.restored_from_, id );

    // the save records the restore, and forgets it
    QTemporaryDir dir;
    QVERIFY( dir.isValid() );
    QVERIFY( edit->saveConfAs( dir.filePath( "saved.conf" ).toStdString() ) );
    QVERIFY( edit->contents()->state_.restored_from_.empty() );
}

/*-------------------------------------------------------------------*/
//! restoring the same contents makes no step (S15)
void
TestFormationEditHistory::restoreWithoutChange()
{
    std::shared_ptr< FormationEditData > edit = open();
    QVERIFY( edit );
    const std::optional< FormationContents > revision = FormationContents::create_from_file( CONF );
    QVERIFY( revision );

    QCOMPARE( edit->restoreContents( *revision, "20261130T000000Z-00000001" ), std::string() );
    QVERIFY( ! edit->canUndo() );
    QVERIFY( edit->contents()->state_.restored_from_.empty() );
}

/*-------------------------------------------------------------------*/
//! a revision of another method, or with illegal pairs, is not restored (S15)
void
TestFormationEditHistory::failedRestore()
{
    std::shared_ptr< FormationEditData > edit = open();
    QVERIFY( edit );
    edit->moveBallTo( 10.0, 10.0 );
    QCOMPARE( edit->addData(), std::string() );
    const std::size_t steps = edit->history().undoCount();
    const QString before = describe( *edit );

    std::optional< FormationContents > other_method = FormationContents::create_from_file( CONF );
    QVERIFY( other_method );
    other_method->method_ = "Static";
    QVERIFY( ! edit->restoreContents( *other_method, "20261130T000000Z-00000001" ).empty() );
    QCOMPARE( describe( *edit ), before );
    QCOMPARE( edit->history().undoCount(), steps );

    // 2 <-> 4, but 4 <-> 5
    std::optional< FormationContents > illegal_pairs = FormationContents::create_from_file( CONF );
    QVERIFY( illegal_pairs );
    illegal_pairs->state_.position_pairs_[1] = 4;
    QVERIFY( ! edit->restoreContents( *illegal_pairs, "20261130T000000Z-00000001" ).empty() );
    QCOMPARE( describe( *edit ), before );
    QCOMPARE( edit->history().undoCount(), steps );
    QVERIFY( edit->contents()->state_.restored_from_.empty() );
}

/*-------------------------------------------------------------------*/
//! the background formation is removed, and kept if a file could not be read (S16)
void
TestFormationEditHistory::backgroundFormation()
{
    std::shared_ptr< FormationEditData > edit = open();
    QVERIFY( edit );
    QVERIFY( ! edit->backgroundFormation() );

    QVERIFY( edit->openBackgroundConf( CONF ) );
    const rcsc::Formation::ConstPtr background = edit->backgroundFormation();
    QVERIFY( background );
    QVERIFY( ! edit->backgroundTriangulation().triangles().empty() );

    QVERIFY( ! edit->openBackgroundConf( CONF + ".no-such-file" ) );
    QCOMPARE( edit->backgroundFormation(), background );
    QVERIFY( ! edit->backgroundTriangulation().triangles().empty() );

    edit->clearBackgroundConf();
    QVERIFY( ! edit->backgroundFormation() );
    QVERIFY( edit->backgroundTriangulation().triangles().empty() );
}

/*-------------------------------------------------------------------*/
//! the formation compared is another layer than the background (S16, D20 of the revision history)
void
TestFormationEditHistory::comparedFormation()
{
    std::shared_ptr< FormationEditData > edit = open();
    QVERIFY( edit );
    QVERIFY( ! edit->comparedFormation() );

    QVERIFY( edit->openBackgroundConf( CONF ) );
    const rcsc::Formation::ConstPtr background = edit->backgroundFormation();

    QVERIFY( edit->openComparedConf( CONF ) );
    const rcsc::Formation::ConstPtr compared = edit->comparedFormation();
    QVERIFY( compared );
    QVERIFY( compared != background );
    QVERIFY( ! edit->comparedTriangulation().triangles().empty() );
    QCOMPARE( edit->backgroundFormation(), background );

    // kept if a file could not be read
    QVERIFY( ! edit->openComparedConf( CONF + ".no-such-file" ) );
    QCOMPARE( edit->comparedFormation(), compared );

    // removed without the background, and the background without it
    edit->clearComparedConf();
    QVERIFY( ! edit->comparedFormation() );
    QVERIFY( edit->comparedTriangulation().triangles().empty() );
    QCOMPARE( edit->backgroundFormation(), background );

    QVERIFY( edit->openComparedConf( CONF ) );
    edit->clearBackgroundConf();
    QVERIFY( edit->comparedFormation() );
}

SOCCERWINDOW2_GUI_TEST_MAIN( TestFormationEditHistory )

#include "test_formation_edit_history.moc"
