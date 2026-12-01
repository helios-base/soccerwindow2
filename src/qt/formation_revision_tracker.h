// -*-c++-*-

/*!
  \file formation_revision_tracker.h
  \brief the revision of a formation file opened in the formation editor,
  and the revisions to record at a save Header File.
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

#ifndef SOCCERWINDOW2_QT_FORMATION_REVISION_TRACKER_H
#define SOCCERWINDOW2_QT_FORMATION_REVISION_TRACKER_H

#include "formation_contents.h"

#include <QByteArray>
#include <QDateTime>
#include <QString>
#include <QStringList>

#include <optional>
#include <vector>

/*!
  \class FormationRevisionTracker
  \brief the revision of the formation file opened in the formation editor
  (the base revision), and the revisions recorded at a save
  (docs/plan/2026-11-30-00_formation-revision-history.md S7-S11, S27). The
  formation editor window has it, because the edit data is made again when
  a file is opened.

  A save is recorded in this order:
  -# decideRevisions(): what the save records is decided and kept in the
     tracker. The preview for the memo dialog is returned.
  -# the memo dialog, if SavePreview::needs_recording_ is true
  -# recordBeforeSave(): before the file is written
  -# the file is written
  -# recordAfterSave(): after the file is written, with the memo
*/
class FormationRevisionTracker {
public:

    /*!
      \struct FormationRevisionTracker::OpenResult
      \brief the result of opening a formation file with its history (S7)
    */
    struct OpenResult {
        bool recorded_ = false; //!< true if the contents opened were recorded as an external revision
        QString base_id_; //!< the revision of the contents opened, or empty
        QString error_; //!< the reason why the external revision could not be recorded, or empty
    };

    /*!
      \struct FormationRevisionTracker::SavePreview
      \brief what a save records, returned by decideRevisions() to show the
      memo dialog (S12, S27)
    */
    struct SavePreview {
        /*!
          true if the save needs recording: the revision of the save (and the
          external revision, if needed) is recorded, and the memo is asked.
          false if the contents are the same as the file on the disk (S9)
        */
        bool needs_recording_ = false;

        QString file_name_; //!< the name of the file to save
        QString history_dir_; //!< the history directory of the file
        bool history_is_new_ = false; //!< true if the history has no revision yet

        /*!
          true if the file on the disk was changed outside the editor: its
          contents are kept in the history before they are overwritten (S8)
        */
        bool changed_outside_ = false;

        QString summary_; //!< the summary of the changes of the save (S13)
        bool can_continue_ = false; //!< true if the save can continue the change of the parent (S27)
        bool continue_by_default_ = false; //!< true if the save continues the change by default (D10)
        QString change_summary_; //!< the summary of the whole change if the save continues it
        QStringList change_memos_; //!< the memos of the change so far, in the order of the revisions
    };

    /*!
      \brief get the name of the user written in the revisions: the login
      name (USER or USERNAME), or "unknown" (S23)
    */
    static QString get_current_author();

    /*!
      \brief get the "version" of a formation file in the JSON format
      \return the version, or empty if it is not found
    */
    static QString read_version( const QByteArray & bytes );

    /*!
      \struct FormationRevisionTracker::Backup
      \brief an old backup file of a formation file, made by the automatic
      backup before the revision history: FILE_YYYYmmdd-HHMMSS next to the
      file, named by the local time (S19)
    */
    struct Backup {
        QString path_; //!< the absolute path of the backup file
        QString name_; //!< the file name, written as "source" of the revision imported
        QDateTime time_; //!< the time of the name, in UTC
    };

    /*!
      \struct FormationRevisionTracker::BackupImport
      \brief the result of importing the backups, or of examining them (S19)
    */
    struct BackupImport {
        QStringList imported_; //!< the backups imported (or to be imported), in the order of the time
        QStringList skipped_; //!< the backups imported before, or of the same contents as the previous revision
        QStringList problems_; //!< "NAME: reason" of the backups that could not be imported
    };

    /*!
      \brief find the old backup files of a formation file (S19)
      \param conf_path the path of the formation file
      \return the backups, in the order of the time
    */
    static std::vector< Backup > find_backups( const QString & conf_path );

    /*!
      \brief examine which backups import_backups() would import, without
      writing anything. The backup files are read.
      \param conf_path the path of the formation file
      \return the backups to be imported, to be skipped, and those that
      could not be read
    */
    static BackupImport examine_backups( const QString & conf_path );

    /*!
      \brief import the old backup files into the history as "imported"
      revisions (S19): in the order of the time, with the time of the name
      as created_at, the file name as "source", and the previous revision in
      the time as the parent. The backups imported before (the same
      "source"), and those of the same contents as the previous revision,
      are skipped. The backup files and the other revisions are not changed.
      \param conf_path the path of the formation file
      \return the backups imported, skipped, and those that could not be
      imported
    */
    static BackupImport import_backups( const QString & conf_path );

private:

    /*!
      the common steps of examine_backups() and import_backups(): the
      revisions are added only if write is true
    */
    static BackupImport process_backups( const QString & conf_path,
                                         const bool write );

    /*!
      \struct FormationRevisionTracker::PendingSave
      \brief what a save records, decided by decideRevisions() and used by
      recordBeforeSave() and recordAfterSave() (S8-S10, S27)
    */
    struct PendingSave {
        SavePreview preview_; //!< what the memo dialog shows

        QString save_path_; //!< the absolute path of the file to save
        QString method_; //!< the method of the contents to save
        QString new_hash_; //!< the hash of the contents to save

        //
        // the file on the disk before the save (S8)
        //
        bool disk_exists_ = false; //!< true if the file exists

        /*!
          true if the contents on the disk are not in the history: changed
          outside the editor, or the history is new. They are recorded as an
          external revision before the save, if the save is recorded.
        */
        bool disk_unknown_ = false;
        QByteArray disk_bytes_; //!< the bytes on the disk
        QString disk_hash_; //!< the hash of the contents on the disk
        std::optional< FormationContents > disk_contents_; //!< the contents on the disk, if they could be read
        QString external_parent_; //!< the parent of the external revision

        /*!
          the parent of the save: a revision on the disk, or the external
          revision after recordBeforeSave(), or empty for a new file
        */
        QString parent_;
        QString summary_against_; //!< the revision the summary was made against, or empty

        /*!
          the summary of the save as the first revision, if the contents on
          the disk are not in the history: used instead of the summary of the
          preview if they could not be recorded as the external revision,
          because the save has no parent then
        */
        QString summary_without_parent_;

        QString origin_file_; //!< for Save As, the file saved as the file to save, relative to the history directory (S10)
        QString origin_revision_; //!< for Save As, the revision of the origin file (S10)
        QString restored_from_; //!< the revision restored before the save, or empty (S15, S35)
    };

    QString M_conf_path; //!< the absolute path of the formation file, or empty for a new formation
    QString M_base_id; //!< the revision of the contents opened or last saved, or empty
    QString M_base_hash; //!< the hash of the base revision
    QString M_last_saved_id; //!< the revision recorded by the last save of this editor, or empty (S27)

    //! the save decided by decideRevisions(), until recordAfterSave()
    std::optional< PendingSave > M_pending_save;

public:

    FormationRevisionTracker();

    //! the absolute path of the formation file, or empty
    const QString & confPath() const
      {
          return M_conf_path;
      }

    //! the revision of the contents opened or last saved, or empty
    const QString & baseId() const
      {
          return M_base_id;
      }

    /*!
      \brief forget the file: a new formation, or no formation
    */
    void reset();

    /*!
      \brief forget the revisions removed from the history (S17): if the base
      revision is removed, there is no base revision, and the next save does
      not continue the change of the last save by default if that revision
      is removed
      \param ids the IDs of the revisions removed
    */
    void forgetRevisions( const QStringList & ids );

    /*!
      \brief find the base revision again after revisions were added to the
      history (the old backups imported. S19): if there is no base revision,
      the newest revision of the same contents as the file becomes the base
      revision. Nothing is written, unlike open().
      \param contents the contents of the file, last opened or saved
      \return true if there is a base revision
    */
    bool findBaseRevision( const FormationContents & contents );

    /*!
      \brief set the file opened. If the file has a history, the revision of
      the same contents becomes the base revision; if no revision has the
      same contents, they are recorded as an external revision. Nothing is
      written if the file has no history. (S7)
      \param conf_path the path of the formation file
      \param contents the contents opened
      \return the result
    */
    OpenResult open( const QString & conf_path,
                     const FormationContents & contents );

    /*!
      \brief decide the revisions to record at a save of the contents to the
      file (S8-S10, S27): the file to be overwritten and the history are
      examined, and whether the save is recorded, its parent, the external
      revision of the contents on the disk, the summaries of the changes, and
      the change to continue are decided. The decision is kept in the tracker
      for recordBeforeSave() and recordAfterSave(). Nothing is written.
      \param save_path the path of the file to save
      \param contents the contents to save
      \param saved_contents the contents last opened or saved, for the
      summary of Save As to a new file
      \return what the save records, for the memo dialog
    */
    SavePreview decideRevisions( const QString & save_path,
                                 const FormationContents & contents,
                                 const std::optional< FormationContents > & saved_contents );

    /*!
      \brief record what is needed before the file is written: if the save is
      recorded and the contents on the disk are not in the history (changed
      outside the editor, or the history is new), they are kept as an
      external revision, which becomes the parent of the save (S8).
      Otherwise nothing is done.
      \param error the reason of a failure, if not null
      \return true if nothing had to be recorded, or the external revision
      was recorded. false also if decideRevisions() was not called.
    */
    bool recordBeforeSave( QString * error = nullptr );

    /*!
      \brief record what is needed after the file is written, and end the
      save decided: if the save is recorded, the file written is read and
      recorded as the revision of the save, with the memo, and it becomes
      the base revision (baseId() is its ID). Otherwise the revision on the
      disk becomes the base revision (S9). If the revision could not be
      recorded, there is no base revision.
      \param memo the memo of the save (D4)
      \param continues true if the save continues the change of the parent.
      Ignored if it cannot (S27)
      \param error the reason of a failure, if not null
      \return true if nothing had to be recorded, or the revision was
      recorded. false also if decideRevisions() was not called.
    */
    bool recordAfterSave( const QString & memo,
                          const bool continues,
                          QString * error = nullptr );

private:

    //! decide what a save records (decideRevisions()). Nothing is changed
    PendingSave makePendingSave( const QString & save_path,
                                 const FormationContents & contents,
                                 const std::optional< FormationContents > & saved_contents ) const;

    //! record the contents on the disk as an external revision (S8)
    bool recordExternal( PendingSave * pending,
                         QString * error );

    //! record the bytes of the file written as the revision of the save
    bool recordSave( const PendingSave & pending,
                     const QByteArray & bytes,
                     const QString & memo,
                     const bool continues,
                     QString * error );

    /*!
      set the file saved without a revision: the revision on the disk
      becomes the base revision if the save was not to be recorded (S9),
      and there is no base revision if it could not be recorded
    */
    void setSavedWithoutRevision( const PendingSave & pending );
};

#endif
