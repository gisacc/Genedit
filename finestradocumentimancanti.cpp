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
#include "constants.h"
//#include "ui_mainwindow.h"
//#include "mainwindow.h"
//#include <QTabWidget>
#include <QFileDialog>
#include <QFile>
#include <QTextStream>
#include <QPrinter>
#include <QPrintDialog>
#include <QFileDialog>

FinestraDocumentiMancanti::FinestraDocumentiMancanti(QWidget *parent, int indice, const QString &Path_corrente, GestDbase* database)
    : QWidget(parent)
    , zui(new Ui::FinestraDocumentiMancanti)
    , imp_dbase(database)
    , m_indice(indice)
    , m_pathCorrente(Path_corrente)
{
    zui->setupUi(this);
    this->setAttribute(Qt::WA_DeleteOnClose);
    connect(zui->ButtonEsci, &QPushButton::clicked, this, &FinestraDocumentiMancanti::Esci);
    connect(zui->ButtonCSV, &QPushButton::clicked, this, &FinestraDocumentiMancanti::Salva_CSV);
    connect(zui->ButtonStampa, &QPushButton::clicked, this, &FinestraDocumentiMancanti::Stampa);

    inizializzaTabella();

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
    QPrinter printer;
    printer.setPrinterName("stampante");
    QPrintDialog dialog(&printer, this);
    dialog.setWindowTitle(tr("Stampa Print Document"));

    if (dialog.exec() == QDialog::Accepted)
    {
        // Logica di stampa futura
    }

}

void FinestraDocumentiMancanti::Esci()
{
/*    emit tabCloseRequested(indice2);
//    delete zui;
    this->close();
    return;*/
/*    MainWindow *mainwindow = qobject_cast<MainWindow *>(window());
    if (mainwindow)
    {
        int currentTab = mainwindow->ui->tabWidget->indexOf(this);
        if (currentTab != -1)
        {
            mainwindow->ui->tabWidget->removeTab(currentTab);
            this->deleteLater(); // Segnala a Qt di eliminare l'oggetto in sicurezza
        }
    }*/
    this->close();
}

void FinestraDocumentiMancanti::Salva_CSV()
{
    // Finestra di salvataggio statica e nativa
    QString fileName = QFileDialog::getSaveFileName(this, "Crea il nuovo file CSV", m_pathCorrente, "CSV (*.csv)");
    if (fileName.isEmpty())
        return;

    // Prevenzione bug doppia estensione .csv.csv
    if (!fileName.endsWith(".csv", Qt::CaseInsensitive))
        fileName += ".csv";

    QFile file(fileName);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text))
    {
        dialog_chiedi2("ERRORE", "Impossibile creare il file selezionato!");
        return;
    }

    QTextStream out(&file);
    out.setEncoding(QStringConverter::Utf8); // Supporto corretto per lettere accentate

    // Scrittura Intestazione
    out << "Codice;Cognome;Nome;Nasc.;Morte;Atto di nascita;Atto di matrimonio;Atto di morte;Processetto matrimoniale;Altro\n";

    // Scrittura Righe
    int rows = zui->tableWidget->rowCount();
    for (int i = 0; i < rows; ++i)
    {
        QStringList rowData;
        for (int j = 0; j < 10; ++j) {
            QTableWidgetItem* item = zui->tableWidget->item(i, j);
            rowData << (item ? item->text() : "");
        }
        out << rowData.join(";") << "\n";
    }

    file.close();
    dialog_chiedi2("Esportazione completata", "File CSV salvato con successo!");
}

void FinestraDocumentiMancanti::inizializzaTabella()
{
    if (!imp_dbase)
        return;

    // Impostiamo colonne e titoli (10 colonne)
    zui->tableWidget->setColumnCount(10);
    zui->tableWidget->verticalHeader()->hide();

    QStringList titoli;
    titoli << "Codice" << "Cognome" << "Nome" << "Nasc." << "Morte"
           << "Atto di nascita" << "Atto di matrimonio" << "Atto di morte"
           << "Processetto matrimoniale" << "Altro";
    zui->tableWidget->setHorizontalHeaderLabels(titoli);

    // Recuperiamo l'elenco dei documenti
    QStringList documenti_mancanti = imp_dbase->get_list_documents();
    int lunghezza = documenti_mancanti.length();
    // Allocazione immediata di tutte le righe (ottimizzazione delle prestazioni)
    zui->tableWidget->setRowCount(lunghezza);

    for (int i = 0; i < lunghezza; ++i)
    {
        QStringList list = documenti_mancanti[i].split(';');
        if (list.count() < 10)
            continue;
        for (int j = 0; j < 10; ++j) {
            zui->tableWidget->setItem(i, j, new QTableWidgetItem(list[j]));
        }
    }

    // Applichiamo le larghezze fisse originali che avevi definito
 /*   zui->tableWidget->setColumnWidth(0, 50);
    zui->tableWidget->setColumnWidth(1, 120);
    zui->tableWidget->setColumnWidth(2, 200);
    zui->tableWidget->setColumnWidth(3, 80);
    zui->tableWidget->setColumnWidth(4, 80);
    zui->tableWidget->setColumnWidth(5, 100);
    zui->tableWidget->setColumnWidth(6, 120);
    zui->tableWidget->setColumnWidth(7, 80);
    zui->tableWidget->setColumnWidth(8, 160);
    zui->tableWidget->setColumnWidth(9, 50);*/

    zui->tableWidget->resizeColumnsToContents();
}
