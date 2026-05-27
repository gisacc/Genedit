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
#include <QTableWidgetItem>
#include <QMessageBox>
#include <QFileDialog>
#include "scegli_albero_gen.h"
#include "ui_scegli_albero_gen.h"

scegli_albero_gen::scegli_albero_gen(QWidget *parent,QStringList a,QStringList b) :
    QDialog(parent)
    , a_ui(new Ui::scegli_albero_gen)
{
for (int i=0;i<a.size();i++)
    {
    nomi.append(a[i]);
    path.append(b[i]);
    // ///////////////////////////////////////////////
    // "scegli_albero_gen: lettura parametri di scegli_albero_gen" << nomi[i] << path[i];
    // ///////////////////////////////////////////////
    }
a_ui->setupUi(this);
a_ui->tableWidget->setColumnWidth(0,200);
a_ui->tableWidget->setColumnWidth(1,500);
//connect(a_ui->buttonBox,SIGNAL(accepted()),this,SLOT(OKbtn_clicked()));

riempi_tabella();
}

scegli_albero_gen::~scegli_albero_gen()
{
delete a_ui;
}

void scegli_albero_gen::riempi_tabella()
{
a_ui->tableWidget->setRowCount(0);

for(int i = 0; i < nomi.size(); ++i)
    {
    a_ui->tableWidget->setRowCount(i+1);
    QTableWidgetItem *iitt=new QTableWidgetItem(nomi[i]);
    a_ui->tableWidget->setItem(i,0,iitt);
    QTableWidgetItem *iitt2=new QTableWidgetItem(path[i]);
    a_ui->tableWidget->setItem(i,1,iitt2);

    // ///////////////////////////////////////////////
    // "scegli_albero_gen: scriviamo gli alberi genealogici in tablewidget" << nomi[i] << path[i];
    // ///////////////////////////////////////////////
    }
a_ui->tableWidget->setCurrentIndex(a_ui->tableWidget->model()->index(0, 0));
}

