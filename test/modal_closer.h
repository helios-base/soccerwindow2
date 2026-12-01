// -*-c++-*-

/*!
  \file modal_closer.h
  \brief closes the modal dialogs shown in a GUI test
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

#ifndef SOCCERWINDOW2_TEST_MODAL_CLOSER_H
#define SOCCERWINDOW2_TEST_MODAL_CLOSER_H

#include <QtWidgets>

#include <functional>
#include <map>

/*!
  \class ModalCloser
  \brief closes the modal dialogs shown while it lives, and records their
  classes and the texts of the message boxes
  (docs/plan/2026-11-30-00_formation-revision-history.md S22).

  A dialog with a handler (by its objectName, or by its class name) is
  answered by the handler, which must close it. Without a handler, an input
  dialog (New formation) is accepted, a message box is answered by the given
  button if any, and the others are rejected. A test fails, instead of
  waiting forever, if an unexpected dialog is shown.
*/
class ModalCloser
    : public QObject {
public:
    //! a function to answer a dialog. It must close the dialog.
    typedef std::function< void( QWidget * ) > Handler;

private:
    QTimer M_timer;
    QStringList M_closed;
    QStringList M_messages;
    QMessageBox::StandardButton M_message_answer;
    std::map< QString, Handler > M_handlers;

public:
    explicit
    ModalCloser( const QMessageBox::StandardButton message_answer = QMessageBox::NoButton )
        : M_message_answer( message_answer )
      {
          connect( &M_timer, &QTimer::timeout,
                   [this]()
                     {
                         closeModal();
                     } );
          M_timer.start( 20 );
      }

    /*!
      \brief answer the dialogs of the objectName or the class name by the
      function
    */
    void setHandler( const QString & name,
                     const Handler & handler )
      {
          M_handlers[name] = handler;
      }

    //! the class names of the dialogs closed, in the order shown
    const QStringList & closed() const
      {
          return M_closed;
      }

    //! the texts of the message boxes closed
    const QStringList & messages() const
      {
          return M_messages;
      }

private:

    void closeModal()
      {
          QWidget * w = QApplication::activeModalWidget();
          if ( ! w )
          {
              return;
          }

          const QString class_name = QString::fromLatin1( w->metaObject()->className() );
          M_closed << class_name;

          QMessageBox * box = qobject_cast< QMessageBox * >( w );
          if ( box )
          {
              M_messages << box->text();
          }

          std::map< QString, Handler >::const_iterator it = M_handlers.find( w->objectName() );
          if ( w->objectName().isEmpty()
               || it == M_handlers.end() )
          {
              it = M_handlers.find( class_name );
          }

          if ( it != M_handlers.end() )
          {
              it->second( w );
          }
          else if ( QInputDialog * input = qobject_cast< QInputDialog * >( w ) )
          {
              input->accept();
          }
          else if ( box
                    && M_message_answer != QMessageBox::NoButton
                    && box->button( M_message_answer ) )
          {
              box->button( M_message_answer )->click();
          }
          else if ( QDialog * dialog = qobject_cast< QDialog * >( w ) )
          {
              dialog->reject();
          }
          else
          {
              w->close();
          }
      }
};

#endif
