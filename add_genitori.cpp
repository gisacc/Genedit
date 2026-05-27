/*
 * genedit - applicazione per la gestione di alberi genealogici
 * Copyright (C) 2026 Gisac
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU Lesser General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU Lesser General Public License for more details.
 *
 * You should have received a copy of the GNU Lesser General Public License
 * along with this program.  If not, see <https://www.gnu.org/licenses/>.
 */

#include "add_genitori.h"
#include "ui_add_genitori.h"
#include "constants.h"
//#include <QSqlDatabase>
//#include <QSqlQuery>
//#include <QSqlError>
//#include <QMessageBox>
#include <QDebug>
//#include "gestdbase.h"

add_genitori::add_genitori(QWidget *parent,const QString &codiceAn,const QString &codiceF,GestDbase* database) :
    QDialog(parent),
    g_ui(new Ui::add_genitori)
{
    imp_dbase = database;
    codiceAna=codiceAn;
    codiceFiglio=codiceF;
    g_ui->setupUi(this);
    g_ui->tableWidget->setColumnCount(2);
    QStringList titoli;
    titoli << "Padre" << "Madre";
    g_ui->tableWidget->setHorizontalHeaderLabels(titoli);
    g_ui->tableWidget->verticalHeader()->hide();
    g_ui->tableWidget->setColumnWidth(0,300);
    g_ui->tableWidget->setColumnWidth(1,300);
    g_ui->tableWidget->setSelectionBehavior(QAbstractItemView::SelectRows);
    riempi_tabella();
}

add_genitori::~add_genitori()
{
    delete g_ui;
}

void add_genitori::riempi_tabella(void)
{
    if (!imp_dbase)
    {
        dialog_chiedi2("ERRORE CRITICO","Il puntatore imp_dbase è NULL in add_genitori::riempi_tabella!");
        return;
    }
    QStringList coniuge=imp_dbase->retrieveTableParents(codiceAna,codiceFiglio);
    int lunghezza=coniuge.count();
    int numeroRighe=lunghezza/2;
    g_ui->tableWidget->setRowCount(numeroRighe);
    int riga=0;
    for(int i = 0; i < (lunghezza); i+=2)
    {
        QTableWidgetItem *itemPadre=new QTableWidgetItem(coniuge[i]);
        g_ui->tableWidget->setItem(riga,0,itemPadre);
        if (i + 1 < lunghezza)
        {
            QTableWidgetItem *itemMadre=new QTableWidgetItem(coniuge[i+1]);
            g_ui->tableWidget->setItem(riga,1,itemMadre);
        }
        else
        {
            dialog_chiedi2("ATTENZIONE","Trovato un elemento senza corrispondenza (lista dispari)");
        }
        riga++;
    }
}

void add_genitori::accept()
{
    // Recuperiamo gli elementi selezionati in modo sicuro
    QList<QTableWidgetItem *> lista = g_ui->tableWidget->selectedItems();

    // Controlliamo che l'utente abbia effettivamente selezionato una riga (quindi 2 celle)
    if (lista.count() >= 2)
    {
        m_codicePadre = lista[0]->text().section(' ', 0, 0);
        m_codiceMadre = lista[1]->text().section(' ', 0, 0);
        QDialog::accept(); // Chiude la dialog con il codice QDialog::Accepted
    }
    else
    {
        // Se non ha selezionato nulla, puoi mostrare un avviso o semplicemente non chiudere
        dialog_chiedi2("ATTENZIONE","Seleziona una riga prima di confermare.");
    }
}

QString add_genitori::getCodicePadre() const { return m_codicePadre; }

QString add_genitori::getCodiceMadre() const { return m_codiceMadre; }
