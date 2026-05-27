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
#include "finestradatimancanti.h"
#include "ui_finestradatimancanti.h"
#include "ui_mainwindow.h"
#include "mainwindow.h"
//#include <QTabWidget>
#include <QPrinter>
#include <QPrintDialog>
#include <QFileDialog>
//#include <QMainWindow>

FinestraDatiMancanti::FinestraDatiMancanti(QWidget *parent,int indice,QString Path_corrente,GestDbase* database)
    : QWidget(parent)
    , wui(new Ui::FinestraDatiMancanti)
{
    imp_dbase = database;
    wui->setupUi(this);
    //    connect(wui->ButtonEsci, SIGNAL(clicked()), this, SLOT(Esci()));
    connect(wui->ButtonStampa, SIGNAL(clicked()), this, SLOT(Stampa()));
    connect(wui->ButtonEsci, SIGNAL(clicked()), this, SLOT(Esci()));
    connect(wui->ButtonCSV, SIGNAL(clicked()), this, SLOT(Salva_CSV()));
    pathcorrente=Path_corrente;
    indice2=indice;
    QStringList dati_mancanti=imp_dbase->get_list_data_empty();
    QStringList titoli;
    titoli << "Codice" << "Cognome" << "Nome" << "Data Nasc." << "Luogo Nasc." << "Data Morte" << "Luogo Morte" << "Data Matr. 1" << "Luogo Matr. 1" << "Data Matr. 2" << "Luogo Matr. 2" ;
    wui->tableWidget->setColumnCount(11);
    wui->tableWidget->setHorizontalHeaderLabels(titoli);
    wui->tableWidget->setColumnWidth(0,50);
    wui->tableWidget->setColumnWidth(1,120);
    wui->tableWidget->setColumnWidth(2,200);
    wui->tableWidget->setColumnWidth(3,80);
    wui->tableWidget->setColumnWidth(4,150);
    wui->tableWidget->setColumnWidth(5,80);
    wui->tableWidget->setColumnWidth(6,150);
    wui->tableWidget->setColumnWidth(7,80);
    wui->tableWidget->setColumnWidth(8,150);
    wui->tableWidget->setColumnWidth(9,80);
    wui->tableWidget->setColumnWidth(10,150);
    wui->tableWidget->verticalHeader()->hide();
    int lunghezza=dati_mancanti.length();
    int contatore=0;
    while (contatore<lunghezza)
    {
        QStringList list = dati_mancanti[contatore].split(';');
        wui->tableWidget->setRowCount(contatore+1);
        QTableWidgetItem *iitt=new QTableWidgetItem(list[0]);
        wui->tableWidget->setItem(contatore,0,iitt);
        QTableWidgetItem *iitt2=new QTableWidgetItem(list[1]);
        wui->tableWidget->setItem(contatore,1,iitt2);
        QTableWidgetItem *iitt3=new QTableWidgetItem(list[2]);
        wui->tableWidget->setItem(contatore,2,iitt3);
        QTableWidgetItem *iitt4=new QTableWidgetItem(list[3]);
        wui->tableWidget->setItem(contatore,3,iitt4);
        QTableWidgetItem *iitt5=new QTableWidgetItem(list[4]);
        wui->tableWidget->setItem(contatore,4,iitt5);
        QTableWidgetItem *iitt6=new QTableWidgetItem(list[5]);
        wui->tableWidget->setItem(contatore,5,iitt6);
        QTableWidgetItem *iitt7=new QTableWidgetItem(list[6]);
        wui->tableWidget->setItem(contatore,6,iitt7);
        QTableWidgetItem *iitt8=new QTableWidgetItem(list[7]);
        wui->tableWidget->setItem(contatore,7,iitt8);
        QTableWidgetItem *iitt9=new QTableWidgetItem(list[8]);
        wui->tableWidget->setItem(contatore,8,iitt9);
        QTableWidgetItem *iitt10=new QTableWidgetItem(list[9]);
        wui->tableWidget->setItem(contatore,9,iitt10);
        QTableWidgetItem *iitt11=new QTableWidgetItem(list[10]);
        wui->tableWidget->setItem(contatore,10,iitt11);
        contatore++;
    }
}

FinestraDatiMancanti::~FinestraDatiMancanti()
{
    delete wui;
}

void FinestraDatiMancanti::Stampa()
{
    QPrinter printer;
    printer.setPrinterName("stampante");
    QPrintDialog dialog(&printer, this);
    dialog.setWindowTitle(tr("Stampa Print Document"));
    if (dialog.exec() == QDialog::Rejected)
        return;
    else if (dialog.exec() == QDialog::Accepted)
    {

    }
}

void FinestraDatiMancanti::Salva_CSV()
{
    QFileDialog dialog;
    dialog.setFileMode(QFileDialog::AnyFile);
    QString fileName = dialog.getSaveFileName(NULL, "Crea il nuovo file CSV",pathcorrente,"CSV (*.csv)");
    QFile file(fileName+".csv");
    file.open(QIODevice::WriteOnly);
    QTextStream out(&file);
    out << "Codice" << ";" << "Cognome" << ";" << "Nome" << ";" << "Data di nascita" << ";" << "Luogo di nascita" << ";" << "Data di morte" << ";" << "Luogo di Morte";
    for (int i=0; i<wui->tableWidget->rowCount(); i++)
    {
        out << wui->tableWidget->item(i,0)->text()+";"+wui->tableWidget->item(i,1)->text()+";"+wui->tableWidget->item(i,2)->text()+";"+wui->tableWidget->item(i,3)->text() +";"+wui->tableWidget->item(i,4)->text()+";"+wui->tableWidget->item(i,5)->text()+";"+wui->tableWidget->item(i,6)->text()+"\n";
    }
    file.close();
}

void FinestraDatiMancanti::Esci()
{
/*    emit tabCloseRequested(indice2);
    delete wui;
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
