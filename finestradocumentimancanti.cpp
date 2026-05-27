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
#include "finestradocumentimancanti.h"
#include "ui_finestradocumentimancanti.h"
#include "ui_mainwindow.h"
#include "mainwindow.h"
//#include <QTabWidget>
#include <QFileDialog>

FinestraDocumentiMancanti::FinestraDocumentiMancanti(QWidget *parent,int indice,QString Path_corrente,GestDbase* database)
    : QWidget(parent)
    , zui(new Ui::FinestraDocumentiMancanti)
{
    imp_dbase = database;
    zui->setupUi(this);
    pathcorrente=Path_corrente;
    connect(zui->ButtonEsci, SIGNAL(clicked()), this, SLOT(Esci()));
    connect(zui->ButtonCSV, SIGNAL(clicked()), this, SLOT(Salva_CSV()));
    connect(zui->ButtonStampa, SIGNAL(clicked()), this, SLOT(Stampa()));
    indice2=indice;
    QStringList titoli;
    titoli << "Codice" << "Cognome" << "Nome" << "Nasc." << "Morte" << "Atto di nascita" << "Atto di matrimonio" << "Atto di morte" << "Processetto matrimoniale" << "Altro";
    zui->tableWidget->setColumnCount(10);
    zui->tableWidget->setHorizontalHeaderLabels(titoli);
    zui->tableWidget->setColumnWidth(0,50);
    zui->tableWidget->setColumnWidth(1,120);
    zui->tableWidget->setColumnWidth(2,200);
    zui->tableWidget->setColumnWidth(3,80);
    zui->tableWidget->setColumnWidth(4,80);
    zui->tableWidget->setColumnWidth(5,100);
    zui->tableWidget->setColumnWidth(6,120);
    zui->tableWidget->setColumnWidth(7,80);
    zui->tableWidget->setColumnWidth(8,160);
    zui->tableWidget->setColumnWidth(9,50);
    zui->tableWidget->verticalHeader()->hide();
    QStringList documenti_mancanti=imp_dbase->get_list_documents();
    int lunghezza=documenti_mancanti.length();
    int contatore=0;
    while (contatore<lunghezza)
        {
        QStringList list = documenti_mancanti[contatore].split(';');
        zui->tableWidget->setRowCount(contatore+1);
        QTableWidgetItem *iitt=new QTableWidgetItem(list[0]);
        zui->tableWidget->setItem(contatore,0,iitt);
        QTableWidgetItem *iitt2=new QTableWidgetItem(list[1]);
        zui->tableWidget->setItem(contatore,1,iitt2);
        QTableWidgetItem *iitt3=new QTableWidgetItem(list[2]);
        zui->tableWidget->setItem(contatore,2,iitt3);
        QTableWidgetItem *iitt4=new QTableWidgetItem(list[3]);
        zui->tableWidget->setItem(contatore,3,iitt4);
        QTableWidgetItem *iitt5=new QTableWidgetItem(list[4]);
        zui->tableWidget->setItem(contatore,4,iitt5);
        QTableWidgetItem *iitt6=new QTableWidgetItem(list[5]);
        zui->tableWidget->setItem(contatore,5,iitt6);
        QTableWidgetItem *iitt7=new QTableWidgetItem(list[6]);
        zui->tableWidget->setItem(contatore,6,iitt7);
        QTableWidgetItem *iitt8=new QTableWidgetItem(list[7]);
        zui->tableWidget->setItem(contatore,7,iitt8);
        QTableWidgetItem *iitt9=new QTableWidgetItem(list[8]);
        zui->tableWidget->setItem(contatore,8,iitt9);
        QTableWidgetItem *iitt10=new QTableWidgetItem(list[9]);
        zui->tableWidget->setItem(contatore,9,iitt10);
        contatore++;
        }
}

FinestraDocumentiMancanti::~FinestraDocumentiMancanti()
{
    delete zui;
}

void FinestraDocumentiMancanti::Stampa()
{


}

void FinestraDocumentiMancanti::Esci()
{
/*    emit tabCloseRequested(indice2);
//    delete zui;
    this->close();
    return;*/
    MainWindow *mainwindow = qobject_cast<MainWindow *>(window());
    if (mainwindow)
    {
        int currentTab = mainwindow->ui->tabWidget->indexOf(this);
        if (currentTab != -1)
        {
            mainwindow->ui->tabWidget->removeTab(currentTab);
            this->deleteLater(); // Segnala a Qt di eliminare l'oggetto in sicurezza
        }
    }
}

void FinestraDocumentiMancanti::Salva_CSV()
{
    QFileDialog dialog;
    dialog.setFileMode(QFileDialog::AnyFile);
    QString fileName = dialog.getSaveFileName(NULL, "Crea il nuovo file CSV",pathcorrente,"CSV (*.csv)");
    QFile file(fileName+".csv");
    file.open(QIODevice::WriteOnly);
    QTextStream out(&file);
    out << "Codice" << ";" << "Cognome" << ";" << "Nome" << ";" << "Nasc." << ";" << "Morte" << ";" << "Atto di nascita" << ";" << "Atto di matrimonio" << ";" << "Atto di morte" << ";" << "Processetto matrimoniale" << ";" << "Altro" << "\n";
    for (int i=0; i<zui->tableWidget->rowCount(); i++)
    {
        out << zui->tableWidget->item(i,0)->text()+";"+zui->tableWidget->item(i,1)->text()+";"+zui->tableWidget->item(i,2)->text()+";"+zui->tableWidget->item(i,3)->text() +";"+zui->tableWidget->item(i,4)->text()+";"+zui->tableWidget->item(i,5)->text()+";"+zui->tableWidget->item(i,6)->text()+";"+zui->tableWidget->item(i,7)->text()+";"+zui->tableWidget->item(i,8)->text()+";"+zui->tableWidget->item(i,9)->text()+"\n";
    }
    file.close();
}
