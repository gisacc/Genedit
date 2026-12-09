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
#include "scegli_persona.h"
#include "ui_scegli_persona.h"
#include <QSqlQuery>

Scegli_persona::Scegli_persona(QWidget *parent, QStringList a) :
    QDialog(parent),
    d_ui(new Ui::Scegli_persona)
{
d_ui->setupUi(this);
//sesso=sesso2;
d_ui->tableWidget->setColumnCount(1);
d_ui->tableWidget->setColumnWidth(0,d_ui->tableWidget->width());
d_ui->tableWidget->verticalHeader()->hide();
QStringList titolo;
titolo << tr("Selezionare la persona");
d_ui->tableWidget->setHorizontalHeaderLabels(titolo);
d_ui->tableWidget->setSelectionMode(QAbstractItemView::SingleSelection);
d_ui->tableWidget->setSelectionBehavior(QAbstractItemView::SelectRows);
d_ui->tableWidget->setAlternatingRowColors(true);
riempi_tabella(a);
}

Scegli_persona::~Scegli_persona()
{
delete d_ui;
}

void Scegli_persona::riempi_tabella(QStringList a)
{
for (int i=0;i<a.length();i++)
    {
    d_ui->tableWidget->setRowCount(i+1);
    QTableWidgetItem *iitt=new QTableWidgetItem(a[i]);
    d_ui->tableWidget->setItem(i,0,iitt);
    }
}



/*
Scegli_persona::Scegli_persona(QWidget *parent, QString nome_tabella2) :
    QDialog(parent),
    d_ui(new Ui::Scegli_persona)
{
d_ui->setupUi(this);
nome_tabella=nome_tabella2;
//sesso=sesso2;
d_ui->tableWidget->setColumnCount(5);
QStringList titoli;
titoli << "Cod." << "Cognome" << "Nome" << "Data Nasc." << "Luogo Nasc.";
d_ui->tableWidget->setHorizontalHeaderLabels(titoli);
d_ui->tableWidget->setColumnWidth(0,40);d_ui->tableWidget->setColumnWidth(1,80);d_ui->tableWidget->setColumnWidth(2,120);
d_ui->tableWidget->setColumnWidth(3,70);d_ui->tableWidget->setColumnWidth(4,100);
d_ui->tableWidget->verticalHeader()->hide();
d_ui->tableWidget->setSelectionMode(QAbstractItemView::SingleSelection);
d_ui->tableWidget->setSelectionBehavior(QAbstractItemView::SelectRows);
d_ui->tableWidget->setAlternatingRowColors(true);
riempi_tabella();
}

Scegli_persona::~Scegli_persona()
{
delete d_ui;
}

void Scegli_persona::riempi_tabella()
{
QSqlQuery query(db);
query.exec("SELECT Codice,Cognome,Nome,Nascita_Data,Nascita_Luogo FROM "+nome_tabella+" order by Cognome,Nome,Nascita_Data");
int i=0;
while (query.next())
    {
    d_ui->tableWidget->setRowCount(i+1);
    QTableWidgetItem *iitt=new QTableWidgetItem(query.value(0).toString());
    d_ui->tableWidget->setItem(i,0,iitt);
    QTableWidgetItem *iitt2=new QTableWidgetItem(query.value(1).toString());
    d_ui->tableWidget->setItem(i,1,iitt2);
    QTableWidgetItem *iitt3=new QTableWidgetItem(query.value(2).toString());
    d_ui->tableWidget->setItem(i,2,iitt3);
    QTableWidgetItem *iitt4=new QTableWidgetItem(query.value(3).toString());
    d_ui->tableWidget->setItem(i,3,iitt4);
    QTableWidgetItem *iitt5=new QTableWidgetItem(query.value(4).toString());
    d_ui->tableWidget->setItem(i,4,iitt5);
    i++;
    }
}
*/
