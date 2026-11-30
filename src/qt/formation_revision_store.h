// -*-c++-*-

/*!
  \file formation_revision_store.h
  \brief the store of the revisions of a formation file Header File.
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

#ifndef SOCCERWINDOW2_QT_FORMATION_REVISION_STORE_H
#define SOCCERWINDOW2_QT_FORMATION_REVISION_STORE_H

#include <QByteArray>
#include <QDateTime>
#include <QJsonObject>
#include <QString>
#include <QtGlobal>

#include <optional>
#include <vector>

struct FormationContents;

/*!
  \struct FormationRevision
  \brief the metadata of a revision of a formation file
  (docs/plan/2026-11-30-00_formation-revision-history.md S3)
*/
struct FormationRevision {
    QString id; //!< the revision ID (S2)
    QString kind; //!< "save", "external" or "imported"
    QDateTime created; //!< the time recorded, in UTC
    QString author; //!< the login name of the user (S23)
    QString file; //!< the file name of the formation (no directory)
    QString confVersion; //!< the "version" written in the formation file
    QString method; //!< the method name of the formation
    QString contentsHash; //!< FormationRevisionStore::contentsHash() or rawHash() (S5)
    QString parent; //!< the ID of the parent revision, or empty (S8)
    QString memo; //!< the memo of the intent, written at the save (D4)
    QDateTime memoUpdated; //!< the time the memo was changed after the save, or invalid
    QString summary; //!< the text of the summary of the changes (S13)
    QString summaryAgainst; //!< the ID of the revision the summary was made against, or empty
    bool continues = false; //!< true if it belongs to the change of the parent (S25)
    QString restoredFrom; //!< the ID of the revision restored before the save, or empty (S15)
    QString originFile; //!< the file saved as this file, relative to this history, or empty (S10)
    QString originRevision; //!< the revision of the origin file, or empty (S10)
    QString source; //!< the name of the imported backup file, or empty (S19)

    /*!
      the keys of the metadata that are not known (e.g. those of a newer
      format), and the format if it is newer. They are written back when the
      metadata is rewritten. (S3)
    */
    QJsonObject unknown;
};

/*!
  \struct FormationRevisionNote
  \brief a note added to a revision after it was recorded, e.g. the effect
  found by games (S4)
*/
struct FormationRevisionNote {
    QString id; //!< the note ID (the same form as the revision ID)
    QString revision; //!< the ID of the revision
    QString author; //!< the login name of the user
    QDateTime created; //!< the time added, in UTC
    QDateTime updated; //!< the time changed, or invalid
    QString text; //!< the text of the note
    QJsonObject unknown; //!< the keys that are not known, and a newer format
};

/*!
  \struct FormationRevisionProblem
  \brief a file in the store that could not be used (S6)
*/
struct FormationRevisionProblem {
    QString file; //!< the file name
    QString reason; //!< why it could not be used
};

/*!
  \class FormationRevisionStore
  \brief the revisions of a formation file in a directory (S1-S6). A
  revision is a pair of files: ID.conf (the formation file as it was saved)
  and ID.json (the metadata). A note is a file ID.note-NOTEID.json. There is
  no index file: the revisions are listed by reading the directory, so that
  the files of two histories can be merged (e.g. by Git) without conflicts.
*/
class FormationRevisionStore {
public:

    //! the format of the metadata and the notes written by this program
    static const int FORMAT;

    /*!
      \brief get the name of the history directory made next to a formation
      file: ".formation-history"
    */
    static QString historyDirName();

    /*!
      \brief get the directory of the history of a formation file (S1):
      DIR/.formation-history/FILENAME for DIR/FILENAME
      \param conf_path the path of the formation file
      \return the absolute path of the directory
    */
    static QString defaultRoot( const QString & conf_path );

    /*!
      \brief make a revision ID (S2): the time in UTC to the second and 8
      hexadecimal digits, e.g. 20261130T033456Z-3f9a2c7e
    */
    static QString makeId( const QDateTime & time,
                           const quint32 random );

    /*!
      \brief make a revision ID with a random number
    */
    static QString newId( const QDateTime & time );

    /*!
      \brief check if the string has the form of a revision ID
    */
    static bool isValidId( const QString & id );

    /*!
      \brief get the hash of the contents: "c1:" and the SHA-256 of the
      canonical text (formation_contents_text()) in hexadecimal (S5)
    */
    static QString contentsHash( const FormationContents & contents );

    /*!
      \brief get the hash of a file that could not be read as a formation:
      "raw:" and the SHA-256 of the bytes in hexadecimal (S5)
    */
    static QString rawHash( const QByteArray & bytes );

private:

    QString M_root; //!< the directory of the history

public:

    /*!
      \brief create a store of a directory. Nothing is made until a revision
      is added.
      \param root the directory, e.g. defaultRoot( conf_path ) (D2)
    */
    explicit
    FormationRevisionStore( const QString & root );

    const QString & root() const
      {
          return M_root;
      }

    //! check if the directory exists
    bool exists() const;

    //! the path of the formation file of a revision
    QString confPath( const QString & id ) const;

    //! the path of the metadata of a revision
    QString metaPath( const QString & id ) const;

    //! the path of a note of a revision
    QString notePath( const QString & revision_id,
                      const QString & note_id ) const;

    /*!
      \brief list the revisions, in the order of the time recorded (and of
      the IDs for the same time). The files that could not be used are
      reported (S6); unknown files are ignored.
      \param problems the files that could not be used, if not null
      \return the revisions
    */
    std::vector< FormationRevision > list( std::vector< FormationRevisionProblem > * problems = nullptr ) const;

    /*!
      \brief read a revision
      \return the revision, or nullopt if it is not found or could not be read
    */
    std::optional< FormationRevision > find( const QString & id ) const;

    /*!
      \brief add a revision. The formation file is written first and the
      metadata last, so that a revision is listed only when it is complete
      (S6). The directory is made if needed.
      \param revision the metadata. If its ID is empty, a new ID is made from
      the time recorded (the current time if it is invalid) and set to it. If
      its ID is given, it must not be used yet.
      \param conf the bytes of the formation file
      \param error the reason of a failure, if not null
      \return true if added
    */
    bool add( FormationRevision * revision,
              const QByteArray & conf,
              QString * error = nullptr );

    /*!
      \brief change the memo of a revision. The unknown keys are kept.
      \param id the revision ID
      \param memo the new memo
      \param time the time of the change
      \param error the reason of a failure, if not null
      \return true if changed
    */
    bool updateMemo( const QString & id,
                     const QString & memo,
                     const QDateTime & time = QDateTime::currentDateTimeUtc(),
                     QString * error = nullptr );

    /*!
      \brief remove a revision: its metadata, its notes and its formation
      file, in this order (S6, S17). The other revisions are not changed.
      \return true if removed
    */
    bool remove( const QString & id,
                 QString * error = nullptr );

    /*!
      \brief copy the formation file of a revision as it is (S18)
      \param id the revision ID
      \param target the path to write
      \param error the reason of a failure, if not null
      \return true if copied
    */
    bool exportConf( const QString & id,
                     const QString & target,
                     QString * error = nullptr ) const;

    /*!
      \brief list the notes of a revision, in the order of the time added
      \param revision_id the revision ID
      \param problems the note files that could not be read, if not null
      \return the notes
    */
    std::vector< FormationRevisionNote > notes( const QString & revision_id,
                                                std::vector< FormationRevisionProblem > * problems = nullptr ) const;

    /*!
      \brief add a note to a revision (S4)
      \param note the note. Its revision must exist. If its ID is empty, a
      new ID is made from the time added (the current time if it is invalid)
      and set to it.
      \param error the reason of a failure, if not null
      \return true if added
    */
    bool addNote( FormationRevisionNote * note,
                  QString * error = nullptr );

    /*!
      \brief change the text of a note. The unknown keys are kept.
      \return true if changed
    */
    bool updateNote( const QString & revision_id,
                     const QString & note_id,
                     const QString & text,
                     const QDateTime & time = QDateTime::currentDateTimeUtc(),
                     QString * error = nullptr );

    /*!
      \brief remove a note
      \return true if removed
    */
    bool removeNote( const QString & revision_id,
                     const QString & note_id,
                     QString * error = nullptr );
};

#endif
