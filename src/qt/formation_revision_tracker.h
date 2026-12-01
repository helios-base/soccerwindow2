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
#include <QString>
#include <QStringList>

#include <optional>

/*!
  \class FormationRevisionTracker
  \brief the revision of the formation file opened in the formation editor
  (the base revision), and decides the revisions to record at a save
  (S7-S11, S27). The formation editor window has it, because the edit data
  is made again when a file is opened.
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
      \struct FormationRevisionTracker::SaveDecision
      \brief the revisions to record at a save, decided by decideRevisions()
      (docs/plan/2026-11-30-00_formation-revision-history.md S8-S10, S27).
      The caller reads the first group to show the memo dialog, writes the
      answer of the dialog in the second group, and passes the decision to
      recordBeforeSave() and recordAfterSave(). The last group is used only
      by the tracker.
    */
    struct SaveDecision {
        //
        // read by the caller: what the save records, for the memo dialog
        //
        QString save_path_; //!< the absolute path of the file to save
        QString history_dir_; //!< the history directory of the file
        bool history_is_new_ = false; //!< true if the history has no revision yet

        /*!
          true if a revision of the save is recorded: the memo is asked.
          false if the contents are the same as the file on the disk (S9)
        */
        bool record_ = false;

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

        //
        // written by the caller: the answer of the memo dialog
        //
        QString memo_; //!< the memo of the save (D4)
        bool continues_ = false; //!< true if the save continues the change of the parent. Ignored if it cannot (S27)

        //
        // used by the tracker only
        //
        QString method_; //!< the method of the contents to save
        QString new_hash_; //!< the hash of the contents to save
        bool disk_exists_ = false; //!< true if the file exists before the save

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
        QString origin_file_; //!< for Save As, the file saved as the file of save_path_, relative to the history directory (S10)
        QString origin_revision_; //!< for Save As, the revision of the origin file (S10)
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

private:

    QString M_conf_path; //!< the absolute path of the formation file, or empty for a new formation
    QString M_base_id; //!< the revision of the contents opened or last saved, or empty
    QString M_base_hash; //!< the hash of the base revision
    QString M_last_saved_id; //!< the revision recorded by the last save of this editor, or empty (S27)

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
      the change to continue are decided. Nothing is written.
      \param save_path the path of the file to save
      \param contents the contents to save
      \param saved_contents the contents last opened or saved, for the
      summary of Save As to a new file
      \return the decision
    */
    SaveDecision decideRevisions( const QString & save_path,
                                  const FormationContents & contents,
                                  const std::optional< FormationContents > & saved_contents ) const;

    /*!
      \brief record what is needed before the file is written: if the save is
      recorded and the contents on the disk are not in the history (changed
      outside the editor, or the history is new), they are kept as an
      external revision, which becomes the parent of the save (S8).
      Otherwise nothing is done. Call it after decideRevisions() and the memo
      dialog, and before the file is written.
      \param decision the decision. Its parent is set.
      \param error the reason of a failure, if not null
      \return true if nothing had to be recorded, or the external revision
      was recorded
    */
    bool recordBeforeSave( SaveDecision * decision,
                           QString * error = nullptr );

    /*!
      \brief record what is needed after the file is written: if the save is
      recorded, the file written is read and recorded as the revision of the
      save, with the memo of the decision, and it becomes the base revision
      (baseId() is its ID). Otherwise the revision on the disk becomes the
      base revision (S9). If the revision could not be recorded, there is no
      base revision.
      \param decision the decision, with the answer of the memo dialog
      \param error the reason of a failure, if not null
      \return true if nothing had to be recorded, or the revision was
      recorded
    */
    bool recordAfterSave( const SaveDecision & decision,
                          QString * error = nullptr );

private:

    //! record the contents on the disk as an external revision (S8)
    bool recordExternal( SaveDecision * decision,
                         QString * error );

    //! record the bytes of the file written as the revision of the save
    bool recordSave( const SaveDecision & decision,
                     const QByteArray & bytes,
                     QString * error );

    /*!
      set the file saved without a revision: the revision on the disk
      becomes the base revision if the save was not to be recorded (S9),
      and there is no base revision if it could not be recorded
    */
    void setSavedWithoutRevision( const SaveDecision & decision );
};

#endif
