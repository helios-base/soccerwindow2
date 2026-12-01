// -*-c++-*-

/*!
  \file formation_memo_dialog.cpp
  \brief the dialog to write the memo of a save of a formation Source File.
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

#include "formation_memo_dialog.h"

#include <QCheckBox>
#include <QDialogButtonBox>
#include <QLabel>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QVBoxLayout>

namespace {

//! a label of a text that can be selected and wrapped
QLabel *
new_text_label( const char * object_name )
{
    QLabel * label = new QLabel();
    label->setObjectName( QLatin1String( object_name ) );
    label->setWordWrap( true );
    label->setTextFormat( Qt::PlainText );
    label->setTextInteractionFlags( Qt::TextSelectableByMouse );
    return label;
}

}

/*-------------------------------------------------------------------*/
FormationMemoDialog::FormationMemoDialog( QWidget * parent )
    : QDialog( parent ),
      M_has_change_memo( false )
{
    this->setObjectName( QStringLiteral( "formation_memo_dialog" ) );
    this->setWindowTitle( tr( "Save Formation" ) );

    QVBoxLayout * layout = new QVBoxLayout( this );

    M_file_name = new_text_label( "formation_memo_file" );
    layout->addWidget( M_file_name );

    M_note = new_text_label( "formation_memo_note" );
    M_note->setVisible( false );
    layout->addWidget( M_note );

    layout->addWidget( new QLabel( tr( "Changes of this save:" ) ) );
    M_summary = new_text_label( "formation_memo_summary" );
    M_summary->setIndent( 12 );
    layout->addWidget( M_summary );

    M_continue = new QCheckBox( tr( "Continue the change of the previous revision" ) );
    M_continue->setObjectName( QStringLiteral( "formation_memo_continue" ) );
    M_continue->setToolTip( tr( "Group this save with the previous revision as one change. "
                                "The revisions are kept, and the memo is added to the change." ) );
    M_continue->setEnabled( false );
    connect( M_continue, SIGNAL( toggled( bool ) ),
             this, SLOT( updateChangeWidgets() ) );
    layout->addWidget( M_continue );

    M_change_summary_label = new QLabel( tr( "Changes of the whole change:" ) );
    layout->addWidget( M_change_summary_label );
    M_change_summary = new_text_label( "formation_memo_change_summary" );
    M_change_summary->setIndent( 12 );
    layout->addWidget( M_change_summary );

    M_change_memo_label = new QLabel( tr( "Memo of the change so far:" ) );
    layout->addWidget( M_change_memo_label );
    M_change_memo = new QPlainTextEdit();
    M_change_memo->setObjectName( QStringLiteral( "formation_memo_change_memo" ) );
    M_change_memo->setReadOnly( true );
    M_change_memo->setMaximumHeight( M_change_memo->fontMetrics().lineSpacing() * 5 );
    layout->addWidget( M_change_memo );

    M_memo_label = new QLabel();
    layout->addWidget( M_memo_label );
    M_memo = new QPlainTextEdit();
    M_memo->setObjectName( QStringLiteral( "formation_memo_text" ) );
    M_memo->setTabChangesFocus( true );
    layout->addWidget( M_memo, 1 );

    QDialogButtonBox * buttons = new QDialogButtonBox( QDialogButtonBox::Save
                                                       | QDialogButtonBox::Cancel );
    buttons->setObjectName( QStringLiteral( "formation_memo_buttons" ) );
    connect( buttons, SIGNAL( accepted() ), this, SLOT( accept() ) );
    connect( buttons, SIGNAL( rejected() ), this, SLOT( reject() ) );
    layout->addWidget( buttons );

    M_memo->setFocus();
    this->resize( 520, 420 );

    updateChangeWidgets();
}

/*-------------------------------------------------------------------*/
void
FormationMemoDialog::setFileName( const QString & name )
{
    M_file_name->setText( tr( "File: %1" ).arg( name ) );
}

/*-------------------------------------------------------------------*/
void
FormationMemoDialog::setNote( const QString & text )
{
    M_note->setText( text );
    M_note->setVisible( ! text.isEmpty() );
}

/*-------------------------------------------------------------------*/
void
FormationMemoDialog::setSummary( const QString & summary )
{
    M_summary->setText( summary );
}

/*-------------------------------------------------------------------*/
void
FormationMemoDialog::setChange( const bool can_continue,
                                const bool continue_by_default,
                                const QString & change_summary,
                                const QStringList & memos )
{
    M_continue->setEnabled( can_continue );
    M_continue->setChecked( can_continue && continue_by_default );
    M_change_summary->setText( change_summary );
    M_change_memo->setPlainText( memos.join( QStringLiteral( "\n\n" ) ) );
    M_has_change_memo = ! memos.isEmpty();

    updateChangeWidgets();
}

/*-------------------------------------------------------------------*/
void
FormationMemoDialog::setMemo( const QString & memo )
{
    M_memo->setPlainText( memo );
}

/*-------------------------------------------------------------------*/
QString
FormationMemoDialog::memo() const
{
    return M_memo->toPlainText();
}

/*-------------------------------------------------------------------*/
bool
FormationMemoDialog::isContinuingChange() const
{
    return M_continue->isEnabled()
        && M_continue->isChecked();
}

/*-------------------------------------------------------------------*/
void
FormationMemoDialog::updateChangeWidgets()
{
    const bool continues = isContinuingChange();

    M_change_summary_label->setVisible( continues );
    M_change_summary->setVisible( continues );
    M_change_memo_label->setVisible( continues && M_has_change_memo );
    M_change_memo->setVisible( continues && M_has_change_memo );

    M_memo_label->setText( continues
                           ? tr( "Memo of this save, added to the change (can be empty):" )
                           : tr( "Memo of the intent of this change (can be empty):" ) );
}
