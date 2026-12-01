// -*-c++-*-

/*!
  \file formation_revision_view.cpp
  \brief the list of the revisions of a formation file in the formation
  editor Source File.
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

#include "formation_revision_view.h"

#include "formation_revision_tracker.h"

#include <QColor>
#include <QDateTime>
#include <QDir>
#include <QFileDialog>
#include <QFileInfo>
#include <QFont>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QIcon>
#include <QInputDialog>
#include <QLabel>
#include <QMessageBox>
#include <QPainter>
#include <QPixmap>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QSplitter>
#include <QTreeWidget>
#include <QVBoxLayout>

#include <algorithm>
#include <set>

namespace {

//! the index of the change of a row, in the list of the changes
const int CHANGE_ROLE = Qt::UserRole;

//! the index of the revision of a row, in the list of the revisions, or -1 for a change
const int REVISION_ROLE = Qt::UserRole + 1;

//! the ID of the revision of a note
const int NOTE_REVISION_ROLE = Qt::UserRole;

//! the ID of a note
const int NOTE_ID_ROLE = Qt::UserRole + 1;

//! the text of a note
const int NOTE_TEXT_ROLE = Qt::UserRole + 2;

//! the columns of the list (D16)
enum ListColumn {
    TIME_COLUMN = 0,
    MEMO_COLUMN = 1,
    SUMMARY_COLUMN = 2,
};

//! the color of the triangulation of the background formation (FormationEditorPainter)
const QColor BACKGROUND_COLOR( 0, 127, 255 );

//! the icon of the revision shown as the background formation (D18)
QIcon
make_background_icon()
{
    QPixmap pixmap( 12, 12 );
    pixmap.fill( Qt::transparent );
    QPainter painter( &pixmap );
    painter.setRenderHint( QPainter::Antialiasing );
    painter.setPen( Qt::NoPen );
    painter.setBrush( BACKGROUND_COLOR );
    painter.drawEllipse( QRectF( 1.0, 1.0, 10.0, 10.0 ) );
    return QIcon( pixmap );
}

//! the local time to the second, for the details
QString
make_time_text( const QDateTime & time )
{
    return time.toLocalTime().toString( QStringLiteral( "yyyy-MM-dd HH:mm:ss" ) );
}

//! the local time to the minute, for the list
QString
make_short_time_text( const QDateTime & time )
{
    return time.toLocalTime().toString( QStringLiteral( "yyyy-MM-dd HH:mm" ) );
}

//! the local times of the first and the last revisions of a change
QString
make_time_range_text( const QDateTime & first,
                      const QDateTime & last )
{
    const QDateTime first_local = first.toLocalTime();
    const QDateTime last_local = last.toLocalTime();
    const QString first_text = first_local.toString( QStringLiteral( "yyyy-MM-dd HH:mm" ) );

    if ( first_local.date() == last_local.date() )
    {
        return first_text + QStringLiteral( " - " ) + last_local.toString( QStringLiteral( "HH:mm" ) );
    }
    return first_text + QStringLiteral( " - " ) + last_local.toString( QStringLiteral( "yyyy-MM-dd HH:mm" ) );
}

//! the first line of a text that is not empty
QString
get_first_line( const QString & text )
{
    for ( const QString & line : text.split( QLatin1Char( '\n' ) ) )
    {
        if ( ! line.trimmed().isEmpty() )
        {
            return line.trimmed();
        }
    }
    return QString();
}

void
set_bold( QTreeWidgetItem * item )
{
    QFont font = item->font( TIME_COLUMN );
    font.setBold( true );
    for ( int i = 0; i < item->columnCount(); ++i )
    {
        item->setFont( i, font );
    }
}

//! a row of push buttons
QHBoxLayout *
new_button_layout()
{
    QHBoxLayout * layout = new QHBoxLayout();
    layout->setContentsMargins( 0, 0, 0, 0 );
    layout->setSpacing( 2 );
    return layout;
}

QPushButton *
new_button( const QString & text,
            const char * object_name,
            const QString & tip )
{
    QPushButton * button = new QPushButton( text );
    button->setObjectName( QLatin1String( object_name ) );
    button->setToolTip( tip );
    button->setAutoDefault( false );
    return button;
}

}

/*-------------------------------------------------------------------*/
FormationRevisionView::FormationRevisionView( QWidget * parent )
    : QWidget( parent )
{
    this->setObjectName( QStringLiteral( "formation_revision_view" ) );

    QVBoxLayout * layout = new QVBoxLayout( this );
    layout->setContentsMargins( 2, 2, 2, 2 );
    layout->setSpacing( 2 );

    // the file, and Refresh
    {
        QHBoxLayout * row = new_button_layout();
        M_file_label = new QLabel();
        M_file_label->setObjectName( QStringLiteral( "formation_revision_file" ) );
        M_file_label->setWordWrap( true );
        M_file_label->setTextFormat( Qt::PlainText );
        row->addWidget( M_file_label, 1 );

        M_refresh_button = new_button( tr( "Refresh" ),
                                       "formation_revision_refresh",
                                       tr( "Read the history and the old backup files again,"
                                           " e.g. after the history was changed by Git." ) );
        connect( M_refresh_button, SIGNAL( clicked() ), this, SLOT( refresh() ) );
        row->addWidget( M_refresh_button, 0, Qt::AlignTop );
        layout->addLayout( row );
    }

    // the list above, the details below (D15)
    QSplitter * splitter = new QSplitter( Qt::Vertical );
    splitter->setChildrenCollapsible( false );
    layout->addWidget( splitter, 1 );

    //
    // the list of the changes and the revisions
    //
    {
        QWidget * panel = new QWidget();
        QVBoxLayout * panel_layout = new QVBoxLayout( panel );
        panel_layout->setContentsMargins( 0, 0, 0, 0 );
        panel_layout->setSpacing( 2 );

        M_tree = new QTreeWidget();
        M_tree->setObjectName( QStringLiteral( "formation_revision_tree" ) );
        M_tree->setColumnCount( 3 );
        M_tree->setHeaderLabels( QStringList() << tr( "Time" ) << tr( "Memo" ) << tr( "Summary" ) );
        M_tree->setSelectionMode( QAbstractItemView::SingleSelection );
        M_tree->setUniformRowHeights( true );
        M_tree->setAllColumnsShowFocus( true );
        M_tree->header()->setStretchLastSection( true );
        M_tree->header()->setSectionResizeMode( TIME_COLUMN, QHeaderView::ResizeToContents );
        M_tree->header()->resizeSection( MEMO_COLUMN, 170 );
        connect( M_tree, SIGNAL( currentItemChanged( QTreeWidgetItem *, QTreeWidgetItem * ) ),
                 this, SLOT( showSelected() ) );
        panel_layout->addWidget( M_tree, 1 );

        M_problems_label = new QLabel();
        M_problems_label->setObjectName( QStringLiteral( "formation_revision_problems" ) );
        M_problems_label->setTextFormat( Qt::PlainText );
        M_problems_label->setVisible( false );
        panel_layout->addWidget( M_problems_label );

        panel_layout->addWidget( createListButtons() );

        // the old backups to import (S19), shown only if there are
        M_backups_panel = new QWidget();
        QHBoxLayout * row = new_button_layout();
        M_backups_panel->setLayout( row );
        M_backups_label = new QLabel();
        M_backups_label->setObjectName( QStringLiteral( "formation_revision_backups" ) );
        M_backups_label->setWordWrap( true );
        row->addWidget( M_backups_label, 1 );
        M_import_button = new_button( tr( "Import Backups..." ),
                                      "formation_revision_import",
                                      tr( "Import the old backup files (FILE_YYYYmmdd-HHMMSS) into the history." ) );
        connect( M_import_button, SIGNAL( clicked() ), this, SLOT( importBackups() ) );
        row->addWidget( M_import_button );
        M_backups_panel->setVisible( false );
        panel_layout->addWidget( M_backups_panel );

        splitter->addWidget( panel );
    }

    //
    // the details, the memo, and the notes
    //
    {
        QWidget * panel = new QWidget();
        QVBoxLayout * panel_layout = new QVBoxLayout( panel );
        panel_layout->setContentsMargins( 0, 0, 0, 0 );
        panel_layout->setSpacing( 2 );

        M_details = new QLabel();
        M_details->setObjectName( QStringLiteral( "formation_revision_details" ) );
        M_details->setWordWrap( true );
        M_details->setTextFormat( Qt::PlainText );
        M_details->setTextInteractionFlags( Qt::TextSelectableByMouse );
        M_details->setAlignment( Qt::AlignLeft | Qt::AlignTop );
        panel_layout->addWidget( M_details );

        M_memo_label = new QLabel( tr( "Memo:" ) );
        panel_layout->addWidget( M_memo_label );
        M_memo = new QPlainTextEdit();
        M_memo->setObjectName( QStringLiteral( "formation_revision_memo" ) );
        M_memo->setTabChangesFocus( true );
        connect( M_memo, SIGNAL( textChanged() ),
                 this, SLOT( updateMemoButton() ) );
        panel_layout->addWidget( M_memo, 1 );
        panel_layout->addWidget( createMemoButtons() );

        panel_layout->addWidget( new QLabel( tr( "Notes:" ) ) );
        M_notes = new QTreeWidget();
        M_notes->setObjectName( QStringLiteral( "formation_revision_notes" ) );
        M_notes->setColumnCount( 3 );
        M_notes->setHeaderLabels( QStringList() << tr( "Time" ) << tr( "Author" ) << tr( "Note" ) );
        M_notes->setRootIsDecorated( false );
        M_notes->setUniformRowHeights( true );
        M_notes->setAllColumnsShowFocus( true );
        M_notes->header()->setStretchLastSection( true );
        M_notes->header()->setSectionResizeMode( 0, QHeaderView::ResizeToContents );
        M_notes->header()->setSectionResizeMode( 1, QHeaderView::ResizeToContents );
        connect( M_notes, SIGNAL( currentItemChanged( QTreeWidgetItem *, QTreeWidgetItem * ) ),
                 this, SLOT( updateNoteButtons() ) );
        connect( M_notes, SIGNAL( itemDoubleClicked( QTreeWidgetItem *, int ) ),
                 this, SLOT( editNote() ) );
        panel_layout->addWidget( M_notes, 1 );
        panel_layout->addWidget( createNoteButtons() );

        splitter->addWidget( panel );
    }

    splitter->setStretchFactor( 0, 1 );
    splitter->setStretchFactor( 1, 1 );

    setFile( QString(), QString() );
}

/*-------------------------------------------------------------------*/
QSize
FormationRevisionView::sizeHint() const
{
    // the width to show the three columns of the list (D16)
    return QSize( 460, 520 );
}

/*-------------------------------------------------------------------*/
QWidget *
FormationRevisionView::createListButtons()
{
    QWidget * panel = new QWidget();
    QVBoxLayout * layout = new QVBoxLayout( panel );
    layout->setContentsMargins( 0, 0, 0, 0 );
    layout->setSpacing( 2 );

    // on the revision selected, or the last revision of the change selected (S28)
    {
        QHBoxLayout * row = new_button_layout();
        M_compare_button = new_button( tr( "Compare" ),
                                       "formation_revision_compare",
                                       tr( "Show the revision selected as the background formation on the field."
                                           " Click again to remove it." ) );
        M_compare_button->setCheckable( true );
        connect( M_compare_button, SIGNAL( clicked() ), this, SLOT( compareSelected() ) );
        row->addWidget( M_compare_button );

        M_restore_button = new_button( tr( "Restore" ),
                                       "formation_revision_restore",
                                       tr( "Restore the training data and the roles of the revision selected"
                                           " in the editor. Undo cancels it. The file is changed when it is saved." ) );
        connect( M_restore_button, SIGNAL( clicked() ), this, SLOT( restoreSelected() ) );
        row->addWidget( M_restore_button );
        row->addStretch( 1 );

        M_export_button = new_button( tr( "Export..." ),
                                      "formation_revision_export",
                                      tr( "Save the formation file of the revision selected"
                                          " (the last revision of a change) to another file." ) );
        connect( M_export_button, SIGNAL( clicked() ), this, SLOT( exportSelected() ) );
        row->addWidget( M_export_button );
        layout->addLayout( row );
    }

    // regrouping the changes (S29), and deleting
    {
        QHBoxLayout * row = new_button_layout();
        M_merge_button = new_button( tr( "Merge with Previous" ),
                                     "formation_revision_merge",
                                     tr( "Group the change selected with the change of its parent revision." ) );
        connect( M_merge_button, SIGNAL( clicked() ), this, SLOT( mergeWithPrevious() ) );
        row->addWidget( M_merge_button );

        M_split_button = new_button( tr( "Split Here" ),
                                     "formation_revision_split",
                                     tr( "Start a new change at the revision selected." ) );
        connect( M_split_button, SIGNAL( clicked() ), this, SLOT( splitHere() ) );
        row->addWidget( M_split_button );
        row->addStretch( 1 );

        M_delete_button = new_button( tr( "Delete" ),
                                      "formation_revision_delete",
                                      tr( "Delete the revision selected, or all the revisions of the change selected." ) );
        connect( M_delete_button, SIGNAL( clicked() ), this, SLOT( deleteSelected() ) );
        row->addWidget( M_delete_button );
        layout->addLayout( row );
    }

    return panel;
}

/*-------------------------------------------------------------------*/
QWidget *
FormationRevisionView::createMemoButtons()
{
    QWidget * panel = new QWidget();
    QHBoxLayout * row = new_button_layout();
    panel->setLayout( row );

    row->addStretch( 1 );
    M_save_memo_button = new_button( tr( "Save Memo" ),
                                     "formation_revision_save_memo",
                                     tr( "Save the memo of the revision selected." ) );
    connect( M_save_memo_button, SIGNAL( clicked() ), this, SLOT( saveMemo() ) );
    row->addWidget( M_save_memo_button );

    return panel;
}

/*-------------------------------------------------------------------*/
QWidget *
FormationRevisionView::createNoteButtons()
{
    QWidget * panel = new QWidget();
    QHBoxLayout * row = new_button_layout();
    panel->setLayout( row );

    M_add_note_button = new_button( tr( "Add Note..." ),
                                    "formation_revision_add_note",
                                    tr( "Add a note to the revision selected (the last revision of a change),"
                                        " e.g. the effect found by games." ) );
    connect( M_add_note_button, SIGNAL( clicked() ), this, SLOT( addNote() ) );
    row->addWidget( M_add_note_button );

    M_edit_note_button = new_button( tr( "Edit..." ),
                                     "formation_revision_edit_note",
                                     tr( "Edit the note selected." ) );
    connect( M_edit_note_button, SIGNAL( clicked() ), this, SLOT( editNote() ) );
    row->addWidget( M_edit_note_button );

    M_remove_note_button = new_button( tr( "Remove" ),
                                       "formation_revision_remove_note",
                                       tr( "Remove the note selected." ) );
    connect( M_remove_note_button, SIGNAL( clicked() ), this, SLOT( removeNote() ) );
    row->addWidget( M_remove_note_button );
    row->addStretch( 1 );

    return panel;
}

/*-------------------------------------------------------------------*/
void
FormationRevisionView::setFile( const QString & conf_path,
                                const QString & base_id )
{
    const QString path = ( conf_path.isEmpty()
                           ? QString()
                           : QFileInfo( conf_path ).absoluteFilePath() );
    const bool same_file = ( path == M_conf_path );

    M_conf_path = path;
    M_history_dir = ( path.isEmpty()
                      ? QString()
                      : FormationRevisionStore::make_default_root( path ) );
    M_base_id = base_id;

    if ( same_file )
    {
        // e.g. after a save: the row selected is kept
        reload();
    }
    else
    {
        M_compared_id.clear();
        examineBackups();
        readHistory();
        showSelected();
    }
}

/*-------------------------------------------------------------------*/
void
FormationRevisionView::setComparedRevision( const QString & id )
{
    M_compared_id = id;
    markComparedRevision();

    const int revision_index = targetRevision();
    M_compare_button->setChecked( revision_index >= 0
                                  && ! M_compared_id.isEmpty()
                                  && M_revisions[revision_index].id_ == M_compared_id );
}

/*-------------------------------------------------------------------*/
void
FormationRevisionView::markComparedRevision()
{
    const int compared = findRevision( M_compared_id );
    const QIcon icon = ( compared >= 0 ? make_background_icon() : QIcon() );
    const QString tip = tr( "Shown as the background formation (Compare)" );

    for ( int i = 0; i < M_tree->topLevelItemCount(); ++i )
    {
        QTreeWidgetItem * item = M_tree->topLevelItem( i );
        const FormationRevisionStore::Change & change = M_changes[item->data( TIME_COLUMN, CHANGE_ROLE ).toInt()];
        const bool has_compared = ( compared >= 0
                                    && std::find( change.revisions_.begin(), change.revisions_.end(),
                                                  static_cast< std::size_t >( compared ) ) != change.revisions_.end() );
        item->setIcon( TIME_COLUMN, has_compared ? icon : QIcon() );
        item->setToolTip( TIME_COLUMN, has_compared ? tip : QString() );

        for ( int j = 0; j < item->childCount(); ++j )
        {
            QTreeWidgetItem * child = item->child( j );
            const bool is_compared = ( child->data( TIME_COLUMN, REVISION_ROLE ).toInt() == compared );
            child->setIcon( TIME_COLUMN, is_compared ? icon : QIcon() );
            child->setToolTip( TIME_COLUMN, is_compared ? tip : QString() );
        }
    }
}

/*-------------------------------------------------------------------*/
void
FormationRevisionView::refresh()
{
    examineBackups();
    reload();
}

/*-------------------------------------------------------------------*/
void
FormationRevisionView::examineBackups()
{
    // the backup files are read only if there are (S19)
    int count = 0;
    if ( ! M_conf_path.isEmpty()
         && ! FormationRevisionTracker::find_backups( M_conf_path ).empty() )
    {
        count = FormationRevisionTracker::examine_backups( M_conf_path ).imported_.size();
    }

    M_backups_label->setText( count == 1
                              ? tr( "1 old backup file can be imported into the history." )
                              : tr( "%1 old backup files can be imported into the history." ).arg( count ) );
    M_backups_panel->setVisible( count > 0 );
}

/*-------------------------------------------------------------------*/
void
FormationRevisionView::reload()
{
    // the row selected is selected again by the ID of its revision: the
    // revision a change starts at for the row of a change
    QString id;
    const bool change_row = isChangeRowSelected();
    const int change_index = selectedChange();
    const int revision_index = selectedRevision();
    if ( change_row
         && change_index >= 0 )
    {
        id = M_revisions[M_changes[change_index].start_].id_;
    }
    else if ( revision_index >= 0 )
    {
        id = M_revisions[revision_index].id_;
    }

    reloadAndSelect( id, change_row );
}

/*-------------------------------------------------------------------*/
void
FormationRevisionView::reloadAndSelect( const QString & id,
                                        const bool change_row )
{
    // the changes expanded, by the IDs of the revisions they start at
    std::set< QString > expanded;
    for ( int i = 0; i < M_tree->topLevelItemCount(); ++i )
    {
        const QTreeWidgetItem * item = M_tree->topLevelItem( i );
        const int change_index = item->data( TIME_COLUMN, CHANGE_ROLE ).toInt();
        if ( item->isExpanded()
             && 0 <= change_index
             && change_index < static_cast< int >( M_changes.size() ) )
        {
            expanded.insert( M_revisions[M_changes[change_index].start_].id_ );
        }
    }

    readHistory();

    for ( int i = 0; i < M_tree->topLevelItemCount(); ++i )
    {
        QTreeWidgetItem * item = M_tree->topLevelItem( i );
        const int change_index = item->data( TIME_COLUMN, CHANGE_ROLE ).toInt();
        if ( expanded.count( M_revisions[M_changes[change_index].start_].id_ ) )
        {
            item->setExpanded( true );
        }
    }

    if ( ! id.isEmpty() )
    {
        // shown once below: the summary of a change reads the formation files
        const bool blocked = M_tree->blockSignals( true );
        selectRevision( id, change_row );
        M_tree->blockSignals( blocked );
    }
    showSelected();
}

/*-------------------------------------------------------------------*/
void
FormationRevisionView::readHistory()
{
    // the signals of the selection are blocked while the rows are made
    const bool blocked = M_tree->blockSignals( true );
    M_tree->clear();
    M_revisions.clear();
    M_changes.clear();
    M_problems_label->setVisible( false );
    M_problems_label->setToolTip( QString() );
    M_file_label->setToolTip( QString() );

    if ( M_conf_path.isEmpty() )
    {
        M_file_label->setText( tr( "No formation file. The history starts when the formation is saved to a file." ) );
        M_tree->blockSignals( blocked );
        return;
    }

    const FormationRevisionStore store( M_history_dir );
    std::vector< FormationRevisionStore::Problem > problems;
    M_revisions = store.list( &problems );
    M_changes = FormationRevisionStore::make_changes( M_revisions );

    const QString file_name = QFileInfo( M_conf_path ).fileName();
    if ( M_revisions.empty() )
    {
        M_file_label->setText( tr( "%1: no revisions yet. The history starts at the next save." ).arg( file_name ) );
    }
    else
    {
        M_file_label->setText( tr( "%1: %2 revisions in %3 changes" )
                               .arg( file_name )
                               .arg( M_revisions.size() )
                               .arg( M_changes.size() ) );
    }
    M_file_label->setToolTip( tr( "History: %1" ).arg( QDir::toNativeSeparators( M_history_dir ) ) );

    // the files that could not be used (S6)
    if ( ! problems.empty() )
    {
        QStringList lines;
        for ( const FormationRevisionStore::Problem & problem : problems )
        {
            lines << problem.file_ + QStringLiteral( ": " ) + problem.reason_;
        }
        M_problems_label->setText( problems.size() == 1
                                   ? tr( "1 file in the history could not be read." )
                                   : tr( "%1 files in the history could not be read." ).arg( problems.size() ) );
        M_problems_label->setToolTip( lines.join( QLatin1Char( '\n' ) ) );
        M_problems_label->setVisible( true );
    }

    // the newest change first (S14)
    for ( std::size_t i = M_changes.size(); i > 0; --i )
    {
        M_tree->addTopLevelItem( createChangeItem( i - 1 ) );
    }
    markComparedRevision();

    M_tree->blockSignals( blocked );
}

/*-------------------------------------------------------------------*/
QTreeWidgetItem *
FormationRevisionView::createChangeItem( const std::size_t change_index )
{
    const FormationRevisionStore::Change & change = M_changes[change_index];
    if ( change.revisions_.size() == 1 )
    {
        return createRevisionItem( change_index, change.revisions_.front() );
    }

    const FormationRevision & first = M_revisions[change.revisions_.front()];
    const FormationRevision & last = M_revisions[change.revisions_.back()];

    QTreeWidgetItem * item = new QTreeWidgetItem();
    item->setData( TIME_COLUMN, CHANGE_ROLE, static_cast< int >( change_index ) );
    item->setData( TIME_COLUMN, REVISION_ROLE, -1 );

    // the time of the first and the last revisions, the memo of the change,
    // and the number of the revisions (S26, S28)
    QStringList memos;
    for ( const std::size_t i : change.revisions_ )
    {
        if ( ! M_revisions[i].memo_.isEmpty() )
        {
            memos << M_revisions[i].memo_;
        }
    }
    const QString memo = memos.join( QStringLiteral( "\n\n" ) );

    item->setText( TIME_COLUMN, make_time_range_text( first.created_at_, last.created_at_ ) );
    item->setText( MEMO_COLUMN, get_first_line( memo ) );
    item->setToolTip( MEMO_COLUMN, memo );
    item->setText( SUMMARY_COLUMN, tr( "%1 revisions" ).arg( change.revisions_.size() ) );

    // the newest revision first
    bool has_base = false;
    for ( std::size_t i = change.revisions_.size(); i > 0; --i )
    {
        const std::size_t revision_index = change.revisions_[i - 1];
        item->addChild( createRevisionItem( change_index, revision_index ) );
        has_base = has_base || ( M_revisions[revision_index].id_ == M_base_id );
    }

    if ( has_base )
    {
        set_bold( item );
    }

    return item;
}

/*-------------------------------------------------------------------*/
QTreeWidgetItem *
FormationRevisionView::createRevisionItem( const std::size_t change_index,
                                           const std::size_t revision_index )
{
    const FormationRevision & rev = M_revisions[revision_index];

    QTreeWidgetItem * item = new QTreeWidgetItem();
    item->setData( TIME_COLUMN, CHANGE_ROLE, static_cast< int >( change_index ) );
    item->setData( TIME_COLUMN, REVISION_ROLE, static_cast< int >( revision_index ) );

    item->setText( TIME_COLUMN, make_short_time_text( rev.created_at_ ) );

    const QString memo = get_first_line( rev.memo_ );
    if ( memo.isEmpty()
         && rev.kind_ != QLatin1String( "save" ) )
    {
        // a revision without a memo: the kind (external, imported)
        item->setText( MEMO_COLUMN, QStringLiteral( "(" ) + rev.kind_ + QStringLiteral( ")" ) );
        QFont font = item->font( MEMO_COLUMN );
        font.setItalic( true );
        item->setFont( MEMO_COLUMN, font );
    }
    else
    {
        item->setText( MEMO_COLUMN, memo );
    }
    item->setToolTip( MEMO_COLUMN, rev.memo_ );

    item->setText( SUMMARY_COLUMN, get_first_line( rev.summary_ ) );
    item->setToolTip( SUMMARY_COLUMN, rev.summary_ );

    if ( rev.id_ == M_base_id )
    {
        set_bold( item );
    }

    return item;
}

/*-------------------------------------------------------------------*/
int
FormationRevisionView::selectedChange() const
{
    const QTreeWidgetItem * item = M_tree->currentItem();
    if ( ! item )
    {
        return -1;
    }

    const int index = item->data( TIME_COLUMN, CHANGE_ROLE ).toInt();
    return ( 0 <= index && index < static_cast< int >( M_changes.size() )
             ? index
             : -1 );
}

/*-------------------------------------------------------------------*/
int
FormationRevisionView::selectedRevision() const
{
    const QTreeWidgetItem * item = M_tree->currentItem();
    if ( ! item )
    {
        return -1;
    }

    const int index = item->data( TIME_COLUMN, REVISION_ROLE ).toInt();
    return ( 0 <= index && index < static_cast< int >( M_revisions.size() )
             ? index
             : -1 );
}

/*-------------------------------------------------------------------*/
bool
FormationRevisionView::isChangeRowSelected() const
{
    const QTreeWidgetItem * item = M_tree->currentItem();
    return ( item
             && ! item->parent() );
}

/*-------------------------------------------------------------------*/
void
FormationRevisionView::selectRevision( const QString & id,
                                       const bool change_row )
{
    const int revision_index = findRevision( id );
    if ( revision_index < 0 )
    {
        return;
    }

    for ( int i = 0; i < M_tree->topLevelItemCount(); ++i )
    {
        QTreeWidgetItem * item = M_tree->topLevelItem( i );
        const FormationRevisionStore::Change & change = M_changes[item->data( TIME_COLUMN, CHANGE_ROLE ).toInt()];
        if ( std::find( change.revisions_.begin(), change.revisions_.end(),
                        static_cast< std::size_t >( revision_index ) ) == change.revisions_.end() )
        {
            continue;
        }

        if ( change_row
             || item->childCount() == 0 )
        {
            M_tree->setCurrentItem( item );
            return;
        }

        item->setExpanded( true );
        for ( int j = 0; j < item->childCount(); ++j )
        {
            if ( item->child( j )->data( TIME_COLUMN, REVISION_ROLE ).toInt() == revision_index )
            {
                M_tree->setCurrentItem( item->child( j ) );
                return;
            }
        }
    }
}

/*-------------------------------------------------------------------*/
int
FormationRevisionView::findRevision( const QString & id ) const
{
    if ( id.isEmpty() )
    {
        return -1;
    }

    for ( std::size_t i = 0; i < M_revisions.size(); ++i )
    {
        if ( M_revisions[i].id_ == id )
        {
            return static_cast< int >( i );
        }
    }
    return -1;
}

/*-------------------------------------------------------------------*/
int
FormationRevisionView::targetRevision() const
{
    const int revision_index = selectedRevision();
    if ( revision_index >= 0 )
    {
        return revision_index;
    }

    // the last revision of the change (S28)
    const int change_index = selectedChange();
    if ( change_index >= 0 )
    {
        return static_cast< int >( M_changes[change_index].revisions_.back() );
    }

    return -1;
}

/*-------------------------------------------------------------------*/
void
FormationRevisionView::showSelected()
{
    const int change_index = selectedChange();
    const int revision_index = selectedRevision();

    if ( revision_index >= 0 )
    {
        showRevision( revision_index );
    }
    else if ( change_index >= 0 )
    {
        showChange( change_index );
    }
    else
    {
        showNothing( M_revisions.empty()
                     ? QString()
                     : tr( "Select a change or a revision." ) );
    }

    // Merge with Previous: the row of a change whose first revision has a
    // parent in the list. Split Here: a revision in a change, not the first
    // one (S29)
    const bool change_row = isChangeRowSelected();
    M_merge_button->setEnabled( change_row
                                && change_index >= 0
                                && findRevision( M_revisions[M_changes[change_index].start_].parent_ ) >= 0 );
    M_split_button->setEnabled( ! change_row
                                && revision_index >= 0
                                && change_index >= 0
                                && static_cast< std::size_t >( revision_index ) != M_changes[change_index].start_ );
    M_compare_button->setEnabled( targetRevision() >= 0 );
    M_restore_button->setEnabled( targetRevision() >= 0 );
    M_export_button->setEnabled( targetRevision() >= 0 );
    M_delete_button->setEnabled( change_index >= 0 );
    M_refresh_button->setEnabled( ! M_conf_path.isEmpty() );
    setComparedRevision( M_compared_id );
}

/*-------------------------------------------------------------------*/
void
FormationRevisionView::showNothing( const QString & text )
{
    M_details->setText( text );
    M_memo_label->setText( tr( "Memo:" ) );
    M_memo->setReadOnly( true );
    M_memo->setPlainText( QString() );
    showNotes( std::vector< std::size_t >() );
}

/*-------------------------------------------------------------------*/
void
FormationRevisionView::showRevision( const std::size_t revision_index )
{
    const FormationRevision & rev = M_revisions[revision_index];

    QString parent;
    if ( rev.parent_.isEmpty() )
    {
        parent = tr( "none" );
    }
    else if ( findRevision( rev.parent_ ) < 0 )
    {
        // the parent is not rewritten when it is removed (S17)
        parent = tr( "%1 (removed)" ).arg( rev.parent_ );
    }
    else
    {
        parent = rev.parent_;
    }

    QStringList lines;
    lines << tr( "Time: %1" ).arg( make_time_text( rev.created_at_ ) )
          << tr( "Kind: %1" ).arg( rev.kind_ )
          << tr( "Author: %1" ).arg( rev.author_ )
          << tr( "Version: %1" ).arg( rev.conf_version_ )
          << tr( "Method: %1" ).arg( rev.method_ )
          << tr( "ID: %1" ).arg( rev.id_ )
          << tr( "Parent: %1" ).arg( parent );
    if ( ! rev.origin_file_.isEmpty() )
    {
        lines << tr( "Origin: %1 (revision %2)" ).arg( QDir::toNativeSeparators( rev.origin_file_ ),
                                                      rev.origin_revision_.isEmpty()
                                                      ? tr( "none" )
                                                      : rev.origin_revision_ );
    }
    if ( ! rev.restored_from_.isEmpty() )
    {
        lines << tr( "Restored from: %1" ).arg( rev.restored_from_ );
    }
    if ( ! rev.source_.isEmpty() )
    {
        lines << tr( "Source: %1" ).arg( rev.source_ );
    }
    if ( rev.memo_updated_at_.isValid() )
    {
        lines << tr( "Memo changed: %1" ).arg( make_time_text( rev.memo_updated_at_ ) );
    }
    lines << tr( "Changes: %1" ).arg( rev.summary_ );
    M_details->setText( lines.join( QLatin1Char( '\n' ) ) );

    M_memo_label->setText( tr( "Memo:" ) );
    M_memo->setReadOnly( false );
    M_memo->setPlainText( rev.memo_ );

    showNotes( std::vector< std::size_t >( 1, revision_index ) );
}

/*-------------------------------------------------------------------*/
void
FormationRevisionView::showChange( const std::size_t change_index )
{
    const FormationRevisionStore::Change & change = M_changes[change_index];
    const FormationRevision & first = M_revisions[change.revisions_.front()];
    const FormationRevision & last = M_revisions[change.revisions_.back()];

    QStringList authors;
    QStringList memos;
    for ( const std::size_t i : change.revisions_ )
    {
        if ( ! authors.contains( M_revisions[i].author_ ) )
        {
            authors << M_revisions[i].author_;
        }
        if ( ! M_revisions[i].memo_.isEmpty() )
        {
            memos << M_revisions[i].memo_;
        }
    }

    // the summary of the whole change is made from the formation files
    // when the change is selected (S28)
    const FormationRevisionStore store( M_history_dir );

    QStringList lines;
    lines << tr( "Change of %1 revisions" ).arg( change.revisions_.size() )
          << tr( "Time: %1" ).arg( make_time_range_text( first.created_at_, last.created_at_ ) )
          << tr( "Authors: %1" ).arg( authors.join( QStringLiteral( ", " ) ) )
          << tr( "Changes of the whole change: %1" ).arg( store.makeChangeSummary( M_revisions, change ) );
    M_details->setText( lines.join( QLatin1Char( '\n' ) ) );

    // the memos are changed on each revision (S26)
    M_memo_label->setText( tr( "Memos of the change (edit them on each revision):" ) );
    M_memo->setReadOnly( true );
    M_memo->setPlainText( memos.join( QStringLiteral( "\n\n" ) ) );

    showNotes( change.revisions_ );
}

/*-------------------------------------------------------------------*/
void
FormationRevisionView::showNotes( const std::vector< std::size_t > & revision_indices )
{
    M_notes->clear();

    if ( ! M_history_dir.isEmpty() )
    {
        const FormationRevisionStore store( M_history_dir );
        std::vector< FormationRevisionNote > notes;
        for ( const std::size_t i : revision_indices )
        {
            const std::vector< FormationRevisionNote > notes_of_revision = store.notes( M_revisions[i].id_ );
            notes.insert( notes.end(), notes_of_revision.begin(), notes_of_revision.end() );
        }

        std::stable_sort( notes.begin(), notes.end(),
                          []( const FormationRevisionNote & lhs,
                              const FormationRevisionNote & rhs )
                            {
                                return lhs.created_at_ < rhs.created_at_;
                            } );

        for ( const FormationRevisionNote & note : notes )
        {
            QTreeWidgetItem * item = new QTreeWidgetItem();
            item->setText( 0, make_time_text( note.created_at_ ) );
            item->setText( 1, note.author_ );
            item->setText( 2, get_first_line( note.text_ ) );
            item->setToolTip( 2, note.text_ );
            item->setData( 0, NOTE_REVISION_ROLE, note.revision_ );
            item->setData( 0, NOTE_ID_ROLE, note.id_ );
            item->setData( 0, NOTE_TEXT_ROLE, note.text_ );
            M_notes->addTopLevelItem( item );
        }
    }

    updateNoteButtons();
}

/*-------------------------------------------------------------------*/
void
FormationRevisionView::showNotesOfSelected()
{
    const int change_index = selectedChange();
    const int revision_index = selectedRevision();

    if ( revision_index >= 0 )
    {
        showNotes( std::vector< std::size_t >( 1, revision_index ) );
    }
    else if ( change_index >= 0 )
    {
        showNotes( M_changes[change_index].revisions_ );
    }
    else
    {
        showNotes( std::vector< std::size_t >() );
    }
}

/*-------------------------------------------------------------------*/
void
FormationRevisionView::mergeWithPrevious()
{
    const int change_index = selectedChange();
    if ( ! isChangeRowSelected()
         || change_index < 0 )
    {
        return;
    }

    const FormationRevision & start = M_revisions[M_changes[change_index].start_];
    if ( findRevision( start.parent_ ) < 0 )
    {
        return;
    }

    // the first revision of the change continues the change of its parent
    const QString id = start.id_;
    QString error;
    if ( ! FormationRevisionStore( M_history_dir ).updateContinues( id, true, &error ) )
    {
        showError( error );
        return;
    }

    reloadAndSelect( id, true );
}

/*-------------------------------------------------------------------*/
void
FormationRevisionView::splitHere()
{
    const int change_index = selectedChange();
    const int revision_index = selectedRevision();
    if ( isChangeRowSelected()
         || change_index < 0
         || revision_index < 0
         || static_cast< std::size_t >( revision_index ) == M_changes[change_index].start_ )
    {
        return;
    }

    // a new change starts at the revision
    const QString id = M_revisions[revision_index].id_;
    QString error;
    if ( ! FormationRevisionStore( M_history_dir ).updateContinues( id, false, &error ) )
    {
        showError( error );
        return;
    }

    reloadAndSelect( id, true );
}

/*-------------------------------------------------------------------*/
void
FormationRevisionView::compareSelected()
{
    const int revision_index = targetRevision();
    if ( revision_index < 0 )
    {
        return;
    }

    // the window shows it, or removes it if it is shown, and sets the
    // revision compared (setComparedRevision())
    emit compareRequested( M_revisions[revision_index].id_ );
}

/*-------------------------------------------------------------------*/
void
FormationRevisionView::restoreSelected()
{
    const int revision_index = targetRevision();
    if ( revision_index < 0 )
    {
        return;
    }

    emit restoreRequested( M_revisions[revision_index].id_ );
}

/*-------------------------------------------------------------------*/
void
FormationRevisionView::importBackups()
{
    if ( M_conf_path.isEmpty() )
    {
        return;
    }

    const FormationRevisionTracker::BackupImport examined = FormationRevisionTracker::examine_backups( M_conf_path );
    if ( examined.imported_.isEmpty() )
    {
        QMessageBox::information( this,
                                  tr( "Import Backups" ),
                                  tr( "No old backup file to import." ) );
        refresh();
        return;
    }

    // (S19)
    if ( QMessageBox::question( this,
                                tr( "Import Backups" ),
                                tr( "Import %1 old backup files (%2_YYYYmmdd-HHMMSS) into the history?\n"
                                    "They are recorded as \"imported\" revisions in the order of their times."
                                    " The backup files are not removed." )
                                .arg( examined.imported_.size() )
                                .arg( QFileInfo( M_conf_path ).fileName() ),
                                QMessageBox::Yes | QMessageBox::No,
                                QMessageBox::No ) != QMessageBox::Yes )
    {
        return;
    }

    const FormationRevisionTracker::BackupImport result = FormationRevisionTracker::import_backups( M_conf_path );

    QString text = tr( "Imported %1 old backup files." ).arg( result.imported_.size() );
    if ( ! result.skipped_.isEmpty() )
    {
        text += QLatin1Char( '\n' )
            + tr( "Skipped %1 files: imported before, or the same contents as the previous revision." )
            .arg( result.skipped_.size() );
    }
    if ( ! result.problems_.isEmpty() )
    {
        text += QLatin1Char( '\n' )
            + tr( "Could not import:\n%1" ).arg( result.problems_.join( QLatin1Char( '\n' ) ) );
    }
    QMessageBox::information( this,
                              tr( "Import Backups" ),
                              text );

    refresh();

    if ( ! result.imported_.isEmpty() )
    {
        emit backupsImported();
    }
}

/*-------------------------------------------------------------------*/
void
FormationRevisionView::exportSelected()
{
    const int revision_index = targetRevision();
    if ( revision_index < 0 )
    {
        return;
    }

    const QString id = M_revisions[revision_index].id_;

    // not FILE_TIME, the name of the old backups that are imported (S19)
    const QFileInfo conf( M_conf_path );
    const QString default_path = conf.absoluteDir().filePath( conf.completeBaseName()
                                                              + QLatin1Char( '-' ) + id
                                                              + QStringLiteral( ".conf" ) );
    const QString path = QFileDialog::getSaveFileName( this,
                                                       tr( "Export Revision" ),
                                                       default_path,
                                                       tr( "Formation file (*.conf);;All files (*)" ) );
    if ( path.isEmpty() )
    {
        return;
    }

    QString error;
    if ( ! FormationRevisionStore( M_history_dir ).exportConf( id, path, &error ) )
    {
        showError( error );
    }
}

/*-------------------------------------------------------------------*/
void
FormationRevisionView::deleteSelected()
{
    const int change_index = selectedChange();
    if ( change_index < 0 )
    {
        return;
    }

    // the row of a change: all its revisions (S17)
    std::vector< std::size_t > targets;
    QString question;
    if ( isChangeRowSelected()
         && M_changes[change_index].revisions_.size() > 1 )
    {
        const FormationRevisionStore::Change & change = M_changes[change_index];
        targets = change.revisions_;
        question = tr( "Delete the change of %1 revisions (%2)?\n"
                       "Their formation files, memos and notes are deleted."
                       " The other revisions are not changed." )
            .arg( change.revisions_.size() )
            .arg( make_time_range_text( M_revisions[change.revisions_.front()].created_at_,
                                        M_revisions[change.revisions_.back()].created_at_ ) );
    }
    else
    {
        const int revision_index = selectedRevision();
        if ( revision_index < 0 )
        {
            return;
        }
        targets.push_back( revision_index );
        question = tr( "Delete the revision of %1?\n"
                       "Its formation file, memo and notes are deleted."
                       " The other revisions are not changed." )
            .arg( make_time_text( M_revisions[revision_index].created_at_ ) );
    }

    if ( QMessageBox::question( this,
                                tr( "Delete Revision" ),
                                question,
                                QMessageBox::Yes | QMessageBox::No,
                                QMessageBox::No ) != QMessageBox::Yes )
    {
        return;
    }

    QStringList ids;
    for ( const std::size_t i : targets )
    {
        ids << M_revisions[i].id_;
    }

    FormationRevisionStore store( M_history_dir );
    QStringList removed;
    for ( const QString & id : ids )
    {
        QString error;
        if ( ! store.remove( id, &error ) )
        {
            showError( error );
            break;
        }
        removed << id;
    }

    reload();

    if ( ! removed.isEmpty() )
    {
        emit revisionsRemoved( removed );
    }
}

/*-------------------------------------------------------------------*/
void
FormationRevisionView::saveMemo()
{
    const int revision_index = selectedRevision();
    if ( revision_index < 0
         || M_memo->isReadOnly() )
    {
        return;
    }

    QString error;
    if ( ! FormationRevisionStore( M_history_dir ).updateMemo( M_revisions[revision_index].id_,
                                                               M_memo->toPlainText(),
                                                               QDateTime::currentDateTimeUtc(),
                                                               &error ) )
    {
        showError( error );
        return;
    }

    reload();
}

/*-------------------------------------------------------------------*/
void
FormationRevisionView::updateMemoButton()
{
    const int revision_index = selectedRevision();
    M_save_memo_button->setEnabled( revision_index >= 0
                                    && ! M_memo->isReadOnly()
                                    && M_memo->toPlainText() != M_revisions[revision_index].memo_ );
}

/*-------------------------------------------------------------------*/
void
FormationRevisionView::addNote()
{
    const int revision_index = targetRevision();
    if ( revision_index < 0 )
    {
        return;
    }

    const FormationRevision & rev = M_revisions[revision_index];

    bool ok = false;
    const QString text = QInputDialog::getMultiLineText( this,
                                                         tr( "Add Note" ),
                                                         tr( "Note on the revision of %1, e.g. the effect found by games:" )
                                                         .arg( make_time_text( rev.created_at_ ) ),
                                                         QString(),
                                                         &ok );
    if ( ! ok
         || text.trimmed().isEmpty() )
    {
        return;
    }

    FormationRevisionNote note;
    note.revision_ = rev.id_;
    note.author_ = FormationRevisionTracker::get_current_author();
    note.created_at_ = QDateTime::currentDateTimeUtc();
    note.text_ = text;

    QString error;
    if ( ! FormationRevisionStore( M_history_dir ).addNote( &note, &error ) )
    {
        showError( error );
        return;
    }

    showNotesOfSelected();
}

/*-------------------------------------------------------------------*/
void
FormationRevisionView::editNote()
{
    const QTreeWidgetItem * item = M_notes->currentItem();
    if ( ! item )
    {
        return;
    }

    const QString revision_id = item->data( 0, NOTE_REVISION_ROLE ).toString();
    const QString note_id = item->data( 0, NOTE_ID_ROLE ).toString();
    const QString old_text = item->data( 0, NOTE_TEXT_ROLE ).toString();

    bool ok = false;
    const QString text = QInputDialog::getMultiLineText( this,
                                                         tr( "Edit Note" ),
                                                         tr( "Note:" ),
                                                         old_text,
                                                         &ok );
    if ( ! ok
         || text.trimmed().isEmpty()
         || text == old_text )
    {
        return;
    }

    QString error;
    if ( ! FormationRevisionStore( M_history_dir ).updateNote( revision_id,
                                                               note_id,
                                                               text,
                                                               QDateTime::currentDateTimeUtc(),
                                                               &error ) )
    {
        showError( error );
        return;
    }

    showNotesOfSelected();
}

/*-------------------------------------------------------------------*/
void
FormationRevisionView::removeNote()
{
    const QTreeWidgetItem * item = M_notes->currentItem();
    if ( ! item )
    {
        return;
    }

    const QString revision_id = item->data( 0, NOTE_REVISION_ROLE ).toString();
    const QString note_id = item->data( 0, NOTE_ID_ROLE ).toString();

    if ( QMessageBox::question( this,
                                tr( "Remove Note" ),
                                tr( "Remove the note?\n\n%1" ).arg( item->data( 0, NOTE_TEXT_ROLE ).toString() ),
                                QMessageBox::Yes | QMessageBox::No,
                                QMessageBox::No ) != QMessageBox::Yes )
    {
        return;
    }

    QString error;
    if ( ! FormationRevisionStore( M_history_dir ).removeNote( revision_id, note_id, &error ) )
    {
        showError( error );
        return;
    }

    showNotesOfSelected();
}

/*-------------------------------------------------------------------*/
void
FormationRevisionView::updateNoteButtons()
{
    const bool note_selected = ( M_notes->currentItem() != nullptr );
    M_add_note_button->setEnabled( targetRevision() >= 0 );
    M_edit_note_button->setEnabled( note_selected );
    M_remove_note_button->setEnabled( note_selected );
}

/*-------------------------------------------------------------------*/
void
FormationRevisionView::showError( const QString & message )
{
    QMessageBox::warning( this,
                          tr( "Revision History" ),
                          message );
}
