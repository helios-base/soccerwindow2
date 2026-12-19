// -*-c++-*-

/*!
  \file test_action_sequence_selector.cpp
  \brief unit test of ActionSequenceSelector: "Save CLICK Rank" with the
  option "1:nRandom".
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

#include <QtWidgets>
#include <QtTest>

#include "action_sequence_description.h"
#include "action_sequence_log_parser.h"
#include "action_sequence_option_window.h"
#include "action_sequence_selector.h"
#include "action_sequence_tree_view.h"
#include "main_data.h"
#include "options.h"

#include "test_environment.h"

#include <rcsc/game_time.h>

#include <set>
#include <sstream>
#include <string>

/*
  docs/plan/2026-12-18-00_cxx20-migration.md 4.3: with the option
  "1:nRandom", ActionSequenceSelector::saveCurrentClickRank() writes, for
  each clicked item, the given number of the not clicked items drawn at
  random. The clicked items drawn are skipped, so that more indices than
  that number can be needed. The indices are drawn again when all of them
  are used, instead of reading beyond the array.
*/

namespace {

//! the qid of the ranking data. the output file is <debug log dir>/<qid>.rank
const char * QID = "20161201";

//! the number of the action sequences in the log
constexpr int N_SEQUENCES = 10;

/*-------------------------------------------------------------------*/
/*!
  \brief the action sequence log of N_SEQUENCES sequences. The sequence i
  has the evaluation i and the ranking data that ends with "#id=i".
*/
std::string
make_log()
{
    std::ostringstream os;
    for ( int i = 0; i < N_SEQUENCES; ++i )
    {
        os << "(rank) 0 qid:" << QID << " 1:" << i << " #id=" << i << '\n'
           << i << ": evaluation=" << i << '\n'
           << "__ 0: " << i << " hold (hold) t=1 from[1](0 0), safe=1 value=" << i << '\n';
    }
    return os.str();
}

/*-------------------------------------------------------------------*/
/*!
  \brief the option window of the selector. It has no parent widget.
*/
ActionSequenceOptionWindow *
find_option_window()
{
    for ( QWidget * w : QApplication::topLevelWidgets() )
    {
        if ( ActionSequenceOptionWindow * win = qobject_cast< ActionSequenceOptionWindow * >( w ) )
        {
            return win;
        }
    }
    return nullptr;
}

/*-------------------------------------------------------------------*/
/*!
  \brief the button with the text in the widget
*/
template < typename Button >
Button *
find_button( const QWidget & parent,
             const QString & text )
{
    for ( Button * b : parent.findChildren< Button * >() )
    {
        if ( b->text() == text )
        {
            return b;
        }
    }
    return nullptr;
}

/*-------------------------------------------------------------------*/
/*!
  \brief the id of the sequence written at the end of a line ("#id=i")
  \return -1 if the line has no id
*/
int
read_id( const QString & line )
{
    static const QRegularExpression id_re( QStringLiteral( "#id=(\\d+)$" ) );
    const QRegularExpressionMatch m = id_re.match( line );
    return m.hasMatch() ? m.captured( 1 ).toInt() : -1;
}

}

/*-------------------------------------------------------------------*/
/*!
  \class TestActionSequenceSelector
*/
class TestActionSequenceSelector
    : public QObject {

    Q_OBJECT

private slots:

    void cleanup();

    void saveClickRankRandom_data();
    void saveClickRankRandom();
};

/*-------------------------------------------------------------------*/
//! delete the option window, which the selector does not delete
void
TestActionSequenceSelector::cleanup()
{
    for ( QWidget * w : QApplication::topLevelWidgets() )
    {
        if ( qobject_cast< ActionSequenceOptionWindow * >( w ) )
        {
            delete w;
        }
    }
}

/*-------------------------------------------------------------------*/
void
TestActionSequenceSelector::saveClickRankRandom_data()
{
    QTest::addColumn< int >( "n_clicked" );
    QTest::addColumn< int >( "n_noclick" );

    QTest::newRow( "1 clicked, 9 not clicked each" ) << 1 << 9;
    QTest::newRow( "5 clicked, 5 not clicked each" ) << 5 << 5;
    // almost all the indices drawn are of the clicked items
    QTest::newRow( "9 clicked, 3 not clicked each" ) << 9 << 3;
}

/*-------------------------------------------------------------------*/
//! "Save CLICK Rank" with "1:nRandom" writes only the not clicked items
void
TestActionSequenceSelector::saveClickRankRandom()
{
    QFETCH( int, n_clicked );
    QFETCH( int, n_noclick );

    QTemporaryDir tmp;
    QVERIFY( tmp.isValid() );
    Options::instance().setDebugLogDir( QFile::encodeName( tmp.path() ).toStdString() );

    std::istringstream in( make_log() );
    const ActionSequenceHolder::Ptr holder = ActionSequenceLogParser::parse( in );
    QVERIFY( holder );
    QCOMPARE( static_cast< int >( holder->data().size() ), N_SEQUENCES );

    MainData main_data;
    main_data.setActionSequenceHolder( rcsc::GameTime( 1, 0 ), holder );

    ActionSequenceSelector selector( nullptr, main_data );

    // the items of the list with the columns that updateListView() sets.
    // updateListView() reads the sequences again from the debug log of the
    // selected player, so that it is not used here.
    // the items of the ids 0, 1, ..., n_clicked - 1 are clicked.
    QTreeWidget * tree = selector.findChild< QTreeWidget * >();
    QVERIFY( tree );
    std::set< int > clicked;
    for ( const auto & [ id, seq ] : holder->data() )
    {
        const bool click = ( id < n_clicked );
        QTreeWidgetItem * item = new QTreeWidgetItem();
        item->setData( ActionSequenceTreeView::CLICK_COLUMN, Qt::CheckStateRole,
                       click ? Qt::Checked : Qt::Unchecked );
        item->setData( ActionSequenceTreeView::NO_CLICK_COLUMN, Qt::CheckStateRole, Qt::Unchecked );
        item->setData( ActionSequenceTreeView::ID_COLUMN, Qt::DisplayRole, id );
        item->setData( ActionSequenceTreeView::VALUE_COLUMN, Qt::DisplayRole, seq->value() );
        tree->addTopLevelItem( item );
        if ( click )
        {
            clicked.insert( id );
        }
    }
    QCOMPARE( tree->topLevelItemCount(), N_SEQUENCES );
    QCOMPARE( static_cast< int >( clicked.size() ), n_clicked );

    ActionSequenceOptionWindow * option_window = find_option_window();
    QVERIFY( option_window );
    QSpinBox * max_spin = option_window->findChild< QSpinBox * >();
    QVERIFY( max_spin );
    max_spin->setValue( n_noclick );
    QRadioButton * random_radio = find_button< QRadioButton >( *option_window, QStringLiteral( "1:nRandom" ) );
    QVERIFY( random_radio );
    random_radio->click();
    QCOMPARE( option_window->optionNum(), 2 );
    QCOMPARE( option_window->optionMaxNoClick(), n_noclick );

    QPushButton * save_btn = find_button< QPushButton >( selector, QStringLiteral( "Save CLICK Rank" ) );
    QVERIFY( save_btn );
    save_btn->click();

    QFile file( tmp.filePath( QString::fromLatin1( QID ) + QStringLiteral( ".rank" ) ) );
    QVERIFY2( file.open( QIODevice::ReadOnly | QIODevice::Text ), qPrintable( file.fileName() ) );
    const QStringList lines = QString::fromUtf8( file.readAll() ).split( QLatin1Char( '\n' ),
                                                                        Qt::SkipEmptyParts );

    // for each clicked item, its line and n_noclick lines of the not clicked items
    QCOMPARE( lines.size(), n_clicked * ( 1 + n_noclick ) );
    for ( int c = 0; c < n_clicked; ++c )
    {
        const int top = c * ( 1 + n_noclick );
        const QString & click_line = lines[top];
        QVERIFY2( click_line.startsWith( QLatin1String( "1 " ) ), qPrintable( click_line ) );
        QVERIFY2( clicked.contains( read_id( click_line ) ), qPrintable( click_line ) );

        for ( int k = 1; k <= n_noclick; ++k )
        {
            const QString & line = lines[top + k];
            const int id = read_id( line );
            QVERIFY2( line.startsWith( QLatin1String( "0 " ) ), qPrintable( line ) );
            QVERIFY2( 0 <= id && id < N_SEQUENCES, qPrintable( line ) );
            QVERIFY2( ! clicked.contains( id ), qPrintable( line ) );
        }
    }
}

SOCCERWINDOW2_GUI_TEST_MAIN( TestActionSequenceSelector )
#include "test_action_sequence_selector.moc"
