// -*-c++-*-

/*!
  \file formation_data_view.h
  \brief formation data view class Header File.
*/

/*
 *Copyright:

 Copyright (C) Hidehisa AKIYAMA

 This code is free software; you can redistribute it and/or modify
 it under the terms of the GNU General Public License as published by
 the Free Software Foundation; either version 2, or (at your option)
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

#ifndef FORMAITON_DATA_VIEW_H
#define FORMAITON_DATA_VIEW_H

#include <QTreeWidget>

#include <memory>

class MainData;

class FormationDataView
    : public QTreeWidget {

    Q_OBJECT

private:


    const MainData & M_main_data;


    FormationDataView() = delete;
public:

    explicit
    FormationDataView( const MainData & main_data,
                       QWidget * parent = nullptr );
    ~FormationDataView();

    void updateData();

    void selectData( int idx );
    void unselectData();

    /*!
      \brief check if a value of the list is being edited. Undo and redo are
      not done while it is edited (docs/plan/2026-11-28-01_formation-editor-undo.md S11).
    */
    bool isEditing() const
      {
          return this->state() == QAbstractItemView::EditingState;
      }

    /*!
      \brief the size that shows the index and the coordinates without
      cutting them (docs/plan/2026-11-28-01_formation-editor-undo.md 4.3, S16)
    */
    QSize sizeHint() const override;

    /*!
      \brief the position where a data dropped in the list goes
      \param moving_index the 0-based index of the data dragged
      \param dest_index the 0-based index of the data at the drop position
      \param above true if the drop indicator is above the data at the drop
      position (it is below or on it otherwise)
      \return the new 0-based index of the data dragged. It is moving_index
      if the data does not move.
    */
    static int droppedIndex( const int moving_index,
                             const int dest_index,
                             const bool above );

protected:

    void showEvent( QShowEvent * event ) override;
    void resizeEvent( QResizeEvent * event ) override;

    void contextMenuEvent( QContextMenuEvent * event ) override;
    void dropEvent( QDropEvent * event ) override;

    /*!
      \brief the index column is not edited: a double click on it expands
      the data, and the player numbers are not changed
    */
    bool edit( const QModelIndex & index,
               EditTrigger trigger,
               QEvent * event ) override;

private:

    //! the X and Y columns share the rest of the view, but are not narrower than their values
    void updateColumnWidths();

private slots:

    void setCurrentData( QTreeWidgetItem * current );
    void menuChangeDataIndex();
    void menuDeleteData();
    void changeCoordinateValue( const QModelIndex & index,
                                double value );

signals:

    void dataSelected( int idx );
    void indexChangeRequested( int old_shown_index,
                               int new_shown_index );
    void deleteRequested( int idx );

    void ballReplaced( int idx, double x, double y );
    void playerReplaced( int idx, int unum, double x, double y );

};

#endif
