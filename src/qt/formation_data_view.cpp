// -*-c++-*-

/*!
  \file formation_data_view.cpp
  \brief formation data view class Source File.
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

#ifdef HAVE_CONFIG_H
#include <config.h>
#endif

#include <QtGlobal>

#include <QtWidgets>

#include "formation_data_view.h"

#include "coordinate_delegate.h"
#include "formation_edit_data.h"
#include "main_data.h"

#include <algorithm>
#include <iostream>

namespace {

//! the width of the index column
int
index_column_width( const QFontMetrics & fm )
{
    return fm.horizontalAdvance( QStringLiteral( "1234567890" ) ) + 64;
}

//! the width of the X and Y columns that shows their values without cutting them
int
coordinate_column_width( const QFontMetrics & fm )
{
    return fm.horizontalAdvance( QStringLiteral( "-12.3456" ) ) + 32;
}

}

/*-------------------------------------------------------------------*/
FormationDataView::FormationDataView( const MainData & main_data,
                                      QWidget * parent )
    : QTreeWidget( parent ),
      M_main_data( main_data )
{
    this->setSelectionBehavior( QAbstractItemView::SelectRows );
    this->setSelectionMode( QAbstractItemView::SingleSelection );
    //this->setEditTriggers( QAbstractItemView::NoEditTriggers );
    this->setEditTriggers( QAbstractItemView::DoubleClicked );
    this->setAlternatingRowColors( true );
    this->setAutoScroll( true );
    this->setExpandsOnDoubleClick( true );

    //this->setDragDropMode( QAbstractItemView::DragOnly );
    this->setDragDropMode( QAbstractItemView::DragDrop );
    //this->setDragDropMode( QAbstractItemView::InternalMove );
    this->setDragDropOverwriteMode( false );
    this->setDropIndicatorShown( true );

    QStringList header_labels;
    //header_labels << tr( "Index" ) << tr( "Value" );
    header_labels << tr( "Index" ) << tr( "X" ) << tr( "Y" );
    this->setHeaderLabels( header_labels );
    //this->setHeaderHidden( true );

    this->setColumnWidth( 0, index_column_width( this->fontMetrics() ) );
    this->setColumnWidth( 1, coordinate_column_width( this->fontMetrics() ) );
    this->setColumnWidth( 2, coordinate_column_width( this->fontMetrics() ) );

    //     M_constraints = new QTreeWidgetItem( this );
    //     M_constraints->setText( 0, tr( "Constraints" ) );
    //     M_constraints->setExpanded( true );
    //     M_constraints->setFlags( Qt::ItemIsEnabled
    //                              | Qt::ItemIsDropEnabled );

    connect( this, SIGNAL( currentItemChanged( QTreeWidgetItem *,  QTreeWidgetItem * ) ),
             this, SLOT( setCurrentData( QTreeWidgetItem * ) ) );
    //     connect( this, SIGNAL( itemDoubleClicked( QTreeWidgetItem *, int ) ),
    //              this, SLOT( doubleClickItem( QTreeWidgetItem *, int ) ) );

    CoordinateDelegate * x_delegate = new CoordinateDelegate( -52.5 - 2.0, 52.5 + 2.0, this );
    CoordinateDelegate * y_delegate = new CoordinateDelegate( -34.0 - 2.0, 34.0 + 2.0, this );

    this->setItemDelegateForColumn( 1, x_delegate );
    this->setItemDelegateForColumn( 2, y_delegate );

    connect( x_delegate, SIGNAL( valueChanged( const QModelIndex &, double ) ),
             this, SLOT( changeCoordinateValue( const QModelIndex &, double ) ) );
    connect( y_delegate, SIGNAL( valueChanged( const QModelIndex &, double ) ),
             this, SLOT( changeCoordinateValue( const QModelIndex &, double ) ) );
}

/*-------------------------------------------------------------------*/
FormationDataView::~FormationDataView()
{
    //std::cerr << "delete FormationDataView" << std::endl;
}

/*-------------------------------------------------------------------*/
void
FormationDataView::updateData()
{
    std::shared_ptr< const FormationEditData > ptr = M_main_data.formationEditData();
    if ( ! ptr
         || ! ptr->formationData() )
    {
        return;
    }

    //
    // update samples
    //

    const int data_count = ptr->formationData()->dataCont().size();

    while ( this->topLevelItemCount() > data_count )
    {
        this->takeTopLevelItem( this->topLevelItemCount() - 1 );
    }

    int idx = -1;
    for ( const rcsc::FormationData::Data & d : ptr->formationData()->dataCont() )
    {
        ++idx;
        QTreeWidgetItem * item = this->topLevelItem( idx );
        if ( ! item )
        {
            item = new QTreeWidgetItem();
            item->setFlags( Qt::ItemIsSelectable
                            | Qt::ItemIsEditable
                            | Qt::ItemIsDragEnabled
                            //| Qt::ItemIsDropEnabled
                            | Qt::ItemIsUserCheckable
                            | Qt::ItemIsEnabled
                            );
            this->insertTopLevelItem( idx, item );

            for ( size_t i = 0; i < d.players_.size(); ++i )
            {
                QTreeWidgetItem * p = new QTreeWidgetItem();
                p->setText( 0, tr( "p%1" ).arg( i + 1 ) );
                //p->setData( 0, Qt::DisplayRole, tr( "p%1" ).arg( i + 1 ) );
                p->setFlags( //Qt::ItemIsSelectable
                            Qt::ItemIsEditable
                            //| Qt::ItemIsDragEnabled
                            //| Qt::ItemIsUserCheckable
                            | Qt::ItemIsEnabled
                             );

                item->addChild( p );
            }
        }

        item->setText( 0, QString::number( idx ) ); // visual index
        item->setText( 1, QString::number( d.ball_.x, 'f', 2 ) );
        item->setText( 2, QString::number( d.ball_.y, 'f', 2 ) );
        //item->setData( 0, Qt::DisplayRole, idx + 1 ); // visual index
        //item->setData( 1, Qt::EditRole, d.ball_.x );
        //item->setData( 2, Qt::EditRole, d.ball_.y );

        for ( size_t i = 0; i < d.players_.size(); ++i )
        {
            QTreeWidgetItem * p = item->child( i );
            if ( ! p )
            {
                std::cerr << "(FormationDataView::updateData) index=" << idx
                          << " player " << i + 1 << " not found"
                          << std::endl;
                //p = new QTreeWidgetItem();
                //p->setText( 0, QString::number( i + 1 ) );
                //item->insertChild( i, p );
                continue;
            }

            p->setText( 1, QString::number( d.players_[i].x, 'f', 2 ) );
            p->setText( 2, QString::number( d.players_[i].y, 'f', 2 ) );
            //p->setData( 1, Qt::EditRole, it->players_[i].x );
            //p->setData( 2, Qt::EditRole, it->players_[i].y );
        }
    }
}

/*-------------------------------------------------------------------*/
void
FormationDataView::selectData( int idx )
{
    //std::cerr << "FormationDataView::selectDataIndex " << idx << std::endl;

    QTreeWidgetItem * item = this->topLevelItem( idx );
    if ( item )
    {
        //         this->clearSelection();
        //         item->setSelected( true );
        //         this->scrollToItem( item );
        this->setCurrentItem( item );
    }
    else
    {
        this->setCurrentItem( static_cast< QTreeWidgetItem * >( 0 ) );
    }
}

/*-------------------------------------------------------------------*/
void
FormationDataView::unselectData()
{
    //std::cerr << "FormationDataView::unselectDataIndex" << std::endl;

    //this->clearSelection();
    this->setCurrentItem( static_cast< QTreeWidgetItem * >( 0 ) );
}

/*-------------------------------------------------------------------*/
// Qt::DropActions
// FormationDataView::supportedDropActions() const
// {
//     return Qt::MoveAction;
// }

/*-------------------------------------------------------------------*/
QSize
FormationDataView::sizeHint() const
{
    QSize size = QTreeWidget::sizeHint();
    const int width = index_column_width( this->fontMetrics() )
        + 2 * coordinate_column_width( this->fontMetrics() )
        + this->verticalScrollBar()->sizeHint().width()
        + 2 * this->frameWidth();
    size.setWidth( std::max( size.width(), width ) );
    return size;
}

/*-------------------------------------------------------------------*/
void
FormationDataView::showEvent( QShowEvent * event )
{
    QTreeWidget::showEvent( event );

    updateColumnWidths();
}

/*-------------------------------------------------------------------*/
void
FormationDataView::resizeEvent( QResizeEvent * event )
{
    QTreeWidget::resizeEvent( event );

    // the widths were set only when shown: X was cut when the window was
    // small then, and only Y was widened with the window
    updateColumnWidths();
}

/*-------------------------------------------------------------------*/
void
FormationDataView::updateColumnWidths()
{
    const int xy_width = std::max( coordinate_column_width( this->fontMetrics() ),
                                   ( this->viewport()->width() - this->columnWidth( 0 ) ) / 2 );

    this->setColumnWidth( 1, xy_width );
    this->setColumnWidth( 2, xy_width );
}

/*-------------------------------------------------------------------*/
bool
FormationDataView::edit( const QModelIndex & index,
                         EditTrigger trigger,
                         QEvent * event )
{
    if ( index.column() == 0 )
    {
        return false;
    }

    return QTreeWidget::edit( index, trigger, event );
}

/*-------------------------------------------------------------------*/
void
FormationDataView::contextMenuEvent( QContextMenuEvent * event )
{
    QTreeWidgetItem * item = this->itemAt( event->pos() );

    if ( ! item )
    {
        return;
    }

    if ( item->parent() )
    {
        std::cerr << "contextMenuEvent clicked item has parent." << std::endl;
        return;
    }

    if ( ! item->isSelected() )
    {
        //         this->clearSelection();
        //         item->setSelected( true );
        this->setCurrentItem( item );
    }

    std::cerr << "(FormationDataView::contextMenuEvent) "
              << event->pos().x() << ',' << event->pos().y()
              << "  item: idx=" << item->text( 0 ).toStdString()
              << "  value=" << item->text( 1 ).toStdString()
              << std::endl;

    QMenu menu( this );
    menu.addAction( tr( "Change Index" ), this, SLOT( menuChangeDataIndex() ) );
    menu.addAction( tr( "Delete" ), this, SLOT( menuDeleteData() ) );

    menu.exec( event->globalPos() );
}

/*-------------------------------------------------------------------*/
int
FormationDataView::droppedIndex( const int moving_index,
                                 const int dest_index,
                                 const bool above )
{
    // the data dropped goes after this one (-1: at the top)
    const int after = ( above ? dest_index - 1 : dest_index );

    // the data after the dragged one move up by one when it is taken out
    return ( moving_index <= after
             ? after
             : after + 1 );
}

/*-------------------------------------------------------------------*/
void
FormationDataView::dropEvent( QDropEvent * event )
{
    // the data are moved by indexChangeRequested(), not by QTreeWidget
    event->ignore();

    // only the data (the top level items) are moved, among them
    QTreeWidgetItem * moving = this->currentItem();
    if ( ! moving
         || moving->parent() )
    {
        return;
    }

#if (QT_VERSION >= QT_VERSION_CHECK(6, 0, 0))
    const QPoint drop_pos = event->position().toPoint();
#else
    const QPoint drop_pos = event->pos();
#endif
    QTreeWidgetItem * dest = this->itemAt( drop_pos );
    if ( ! dest
         || dest->parent() )
    {
        return;
    }

    // where the drop indicator shows. A data dragged up went one row above
    // it (docs/plan/2026-11-28-01_formation-editor-undo.md 4.3, S16).
    const int moving_index = this->indexOfTopLevelItem( moving );
    const int new_index = droppedIndex( moving_index,
                                        this->indexOfTopLevelItem( dest ),
                                        this->dropIndicatorPosition() == QAbstractItemView::AboveItem );
    if ( new_index == moving_index )
    {
        return;
    }

    emit indexChangeRequested( moving_index + 1, new_index + 1 );
}


/*-------------------------------------------------------------------*/
// bool
// FormationDataView::dropMimeData( QTreeWidgetItem * parent,
//                         int index,
//                         const QMimeData * data,
//                         Qt::DropAction action )
// {
//     std::cerr << "drpMimeData parent=" << parent->text( 0 ).toStdString()
//               << " index=" << index
//               << " mimeData=" << data->text().toStdString()
//               << " action=" << action
//               << std::endl;

//     return QTreeWidget::dropMimeData( parent, index, data, action );
// }

/*-------------------------------------------------------------------*/
void
FormationDataView::setCurrentData( QTreeWidgetItem * current )
{
    int idx = this->indexOfTopLevelItem( current );
    if ( 0 <= idx )
    {
        emit dataSelected( idx );
    }
}

/*-------------------------------------------------------------------*/
void
FormationDataView::menuChangeDataIndex()
{
    std::shared_ptr< const FormationEditData > ptr = M_main_data.formationEditData();
    if ( ! ptr
         || ! ptr->formationData() )
    {
        return;
    }

    QTreeWidgetItem * item = this->currentItem();
    if ( ! item )
    {
        return;
    }

    int idx = this->indexOfTopLevelItem( item );
    if ( 0 <= idx )
    {
        const int data_size = ptr->formationData()->dataCont().size();
        if ( data_size == 0 )
        {
            return;
        }

        int visual_idx = idx + 1;
        bool ok = false;
        int new_visual_idx = QInputDialog::getInt( this,
                                                   tr( "Select New Index" ),
                                                   tr( "New Index" ),
                                                   visual_idx, // default
                                                   1, // min
                                                   data_size, // max
                                                   1, // step
                                                   &ok );
        if ( ok )
        {
            if ( visual_idx == new_visual_idx )
            {
                return;
            }

            emit indexChangeRequested( visual_idx, new_visual_idx );
        }
    }
}

/*-------------------------------------------------------------------*/
/*!

 */
void
FormationDataView::menuDeleteData()
{
    QTreeWidgetItem * item = this->currentItem();
    if ( item )
    {
        int idx = this->indexOfTopLevelItem( item );
        if ( 0 <= idx )
        {
            emit deleteRequested( idx );
        }
    }
}

/*-------------------------------------------------------------------*/
/*!

 */
// void
// FormationDataView::doubleClickItem( QTreeWidgetItem * item,
//                            int column )
// {
//     if ( column != 1 )
//     {
//         return;
//     }

//     if ( ! item->parent() )
//     {
//         //std::cerr << "FormationDataView::doubleClickItem topLevelItem" << std::endl;
//         return;
//     }

//     std::cerr << "FormationDataView::doubleClickItem " << item->text( 0 ).toStdString()
//               << " , " << item->text( 1 ).toStdString()
//               << std::endl;

//     editItem( item, 1 );
//     //openPersistentEditor( item, 1 );
// }


/*-------------------------------------------------------------------*/
void
FormationDataView::changeCoordinateValue( const QModelIndex & index,
                                      double value )
{
    std::cerr << "(FormationDataView::changeCoordinates) "
              << " index=" << index.row() << ',' << index.column()
              << " value=" << value
              << std::endl;
    QTreeWidgetItem * item = this->itemFromIndex( index );

    if ( item )
    {
        if ( ! item->parent() ) // no parent == root item
        {
            // ball
            int idx = this->indexOfTopLevelItem( item );
            if ( 0 <= idx )
            {
                double x = 0.0, y = 0.0;
                if ( index.column() == 1 )
                {
                    x = value;
                    y = item->text( 2 ).toDouble();
                }
                else if ( index.column() == 2 )
                {
                    x = item->text( 1 ).toDouble();
                    y = value;
                }
                else
                {
                    std::cerr << __FILE__ << ':' << __LINE__ << ':'
                              << " Illegal column count"
                              << std::endl;
                    return;
                }

                emit ballReplaced( idx, x, y );
            }
        }
        else if ( item->parent()
                  && ! item->parent()->parent() )
        {
            // players
            int idx = this->indexOfTopLevelItem( item->parent() );
            if ( 0 <= idx )
            {
                int unum = item->text( 0 ).mid( 1 ).toInt();

                double x = 0.0, y = 0.0;
                if ( index.column() == 1 )
                {
                    x = value;
                    y = item->text( 2 ).toDouble();
                }
                else if ( index.column() == 2 )
                {
                    x = item->text( 1 ).toDouble();
                    y = value;
                }
                else
                {
                    std::cerr << __FILE__ << ':' << __LINE__ << ':'
                              << " Illegal column count"
                              << std::endl;
                    return;
                }

                emit playerReplaced( idx, unum, x, y );
            }
        }
    }

}
