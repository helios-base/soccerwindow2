// -*-c++-*-

/*!
  \file formation_memo_dialog.h
  \brief the dialog to write the memo of a save of a formation Header File.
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

#ifndef SOCCERWINDOW2_QT_FORMATION_MEMO_DIALOG_H
#define SOCCERWINDOW2_QT_FORMATION_MEMO_DIALOG_H

#include <QDialog>
#include <QStringList>

class QCheckBox;
class QLabel;
class QPlainTextEdit;

/*!
  \class FormationMemoDialog
  \brief the dialog shown at a save of a formation that records a revision
  (docs/plan/2026-11-30-00_formation-revision-history.md D4, D5, S12, S27):
  the summary of the changes, whether the save continues the change of the
  previous revision, and the memo. The memo can be empty. Cancel cancels
  the save.
*/
class FormationMemoDialog
    : public QDialog {

    Q_OBJECT

private:

    QLabel * M_file_name;
    QLabel * M_note;
    QLabel * M_summary;

    QCheckBox * M_continue;
    QLabel * M_change_summary_label;
    QLabel * M_change_summary;
    QLabel * M_change_memo_label;
    QPlainTextEdit * M_change_memo;

    QLabel * M_memo_label;
    QPlainTextEdit * M_memo;

    bool M_has_change_memo; //!< true if the change has a memo so far

public:

    explicit
    FormationMemoDialog( QWidget * parent = nullptr );

    //! set the name of the file saved
    void setFileName( const QString & name );

    /*!
      \brief set the note shown above the summary, e.g. the file was changed
      outside the editor. It is hidden if the text is empty.
    */
    void setNote( const QString & text );

    //! set the summary of the changes of the save (S13)
    void setSummary( const QString & summary );

    /*!
      \brief set the change of the previous revision (S27)
      \param can_continue true if the save can continue the change
      \param continue_by_default true if it continues the change at first (D10)
      \param change_summary the summary of the whole change if it continues
      \param memos the memos of the change so far
    */
    void setChange( const bool can_continue,
                    const bool continue_by_default,
                    const QString & change_summary,
                    const QStringList & memos );

    //! set the memo at first
    void setMemo( const QString & memo );

    //! the memo written
    QString memo() const;

    //! true if the save continues the change of the previous revision
    bool isContinuingChange() const;

private slots:

    //! show the widgets of the change if the save continues it
    void updateChangeWidgets();
};

#endif
