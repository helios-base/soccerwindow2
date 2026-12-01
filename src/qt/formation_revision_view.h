// -*-c++-*-

/*!
  \file formation_revision_view.h
  \brief the list of the revisions of a formation file in the formation
  editor Header File.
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

#ifndef SOCCERWINDOW2_QT_FORMATION_REVISION_VIEW_H
#define SOCCERWINDOW2_QT_FORMATION_REVISION_VIEW_H

#include "formation_revision_store.h"

#include <QSize>
#include <QString>
#include <QStringList>
#include <QWidget>

#include <vector>

class QLabel;
class QPlainTextEdit;
class QPushButton;
class QTreeWidget;
class QTreeWidgetItem;

/*!
  \class FormationRevisionView
  \brief the list of the revisions of a formation file, put in the dock of
  the formation editor (docs/plan/2026-11-30-00_formation-revision-history.md
  S14, D15, D16): the changes (S25) in a tree, the details of the revision or
  the change selected, its memo and its notes, and the buttons to regroup
  the changes (S29), to export (S18) and to delete (S17) the revisions. The
  revisions are compared (S16) and restored (S15) by the formation editor
  window, through the signals, and the old backups are imported (S19).
*/
class FormationRevisionView
    : public QWidget {

    Q_OBJECT

private:

    QString M_conf_path; //!< the absolute path of the formation file, or empty
    QString M_history_dir; //!< the history directory of the formation file, or empty
    QString M_base_id; //!< the base revision of the editor, shown in bold, or empty
    QString M_compared_id; //!< the revision shown as the background formation (Compare), or empty

    std::vector< FormationRevision > M_revisions; //!< the revisions listed, in the order of the time
    std::vector< FormationRevisionStore::Change > M_changes; //!< the changes of the revisions (S25)

    QLabel * M_file_label; //!< the file and the number of the revisions
    QPushButton * M_refresh_button;
    QTreeWidget * M_tree; //!< the changes and their revisions, newest first
    QLabel * M_problems_label; //!< the number of the files that could not be read

    QPushButton * M_compare_button;
    QPushButton * M_restore_button;
    QPushButton * M_export_button;
    QPushButton * M_merge_button;
    QPushButton * M_split_button;
    QPushButton * M_delete_button;

    //! the old backups to import (S19): examined when the file is set, by Refresh, and after the import
    QWidget * M_backups_panel;
    QLabel * M_backups_label;
    QPushButton * M_import_button;

    QLabel * M_details; //!< the details of the revision or the change selected
    QLabel * M_memo_label;
    QPlainTextEdit * M_memo; //!< the memo of the revision, or the memos of the change (read only)
    QPushButton * M_save_memo_button;

    QTreeWidget * M_notes; //!< the notes of the revision or of the revisions of the change
    QPushButton * M_add_note_button;
    QPushButton * M_edit_note_button;
    QPushButton * M_remove_note_button;

public:

    explicit
    FormationRevisionView( QWidget * parent = nullptr );

    //! the size to show the columns of the list, the first width of the dock
    QSize sizeHint() const override;

    /*!
      \brief show the history of a formation file. The history is read
      again.
      \param conf_path the formation file, or empty if there is none (a new
      formation, or no formation)
      \param base_id the base revision of the editor, shown in bold, or empty
    */
    void setFile( const QString & conf_path,
                  const QString & base_id );

    /*!
      \brief set the revision shown as the background formation (Compare. S16)
      \param id the revision, or empty if none is compared
    */
    void setComparedRevision( const QString & id );

signals:

    /*!
      \brief the revisions were removed by Delete (S17)
      \param ids the IDs of the revisions removed
    */
    void revisionsRemoved( const QStringList & ids );

    /*!
      \brief Compare was clicked (S16): the revision is to be shown as the
      background formation, or not shown if it is already shown
      \param id the revision
    */
    void compareRequested( const QString & id );

    /*!
      \brief Restore was clicked (S15): the contents of the revision are to
      be restored in the editor
      \param id the revision
    */
    void restoreRequested( const QString & id );

    //! old backups were imported into the history (S19)
    void backupsImported();

public slots:

    //! read the history again (Refresh), keeping the row selected
    void reload();

private slots:

    void showSelected();

    //! read the history and examine the old backups again (the Refresh button)
    void refresh();

    void compareSelected();
    void restoreSelected();
    void importBackups();

    void mergeWithPrevious();
    void splitHere();
    void exportSelected();
    void deleteSelected();

    void saveMemo();
    void updateMemoButton();

    void addNote();
    void editNote();
    void removeNote();
    void updateNoteButtons();

private:

    QWidget * createListButtons();
    QWidget * createMemoButtons();
    QWidget * createNoteButtons();

    //! read the history and make the rows of the tree
    void readHistory();

    /*!
      examine the old backups of the file to show the number of those to
      import (FormationRevisionTracker::examine_backups(). The files are read)
    */
    void examineBackups();

    /*!
      read the history again, keep the changes expanded, and select the row
      of a revision (selectRevision())
    */
    void reloadAndSelect( const QString & id,
                          const bool change_row );

    /*!
      make the row of a change and the rows of its revisions. A change of
      one revision is shown as the row of the revision.
    */
    QTreeWidgetItem * createChangeItem( const std::size_t change_index );

    //! make the row of a revision
    QTreeWidgetItem * createRevisionItem( const std::size_t change_index,
                                          const std::size_t revision_index );

    //! the index of the change of the row selected, or -1
    int selectedChange() const;

    /*!
      the index of the revision of the row selected, or -1. -1 also for the
      row of a change of two or more revisions
    */
    int selectedRevision() const;

    //! true if the row selected is the row of a change (a top level row)
    bool isChangeRowSelected() const;

    /*!
      select the row of a revision. If change_row is true, or the change of
      the revision has only the revision, the row of its change is selected.
    */
    void selectRevision( const QString & id,
                         const bool change_row );

    //! the index of the revision of the ID, or -1
    int findRevision( const QString & id ) const;

    //! the revision the operations on the row selected apply to, or -1
    int targetRevision() const;

    /*!
      mark the row of the revision compared, and the row of its change, by
      the icon of the color of the background formation (D18)
    */
    void markComparedRevision();

    void showNothing( const QString & text );
    void showRevision( const std::size_t revision_index );
    void showChange( const std::size_t change_index );

    //! show the notes of the revisions
    void showNotes( const std::vector< std::size_t > & revision_indices );

    //! the notes shown again, after a note is changed
    void showNotesOfSelected();

    void showError( const QString & message );
};

#endif
