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
#include "gestdbase.h"
#include "constants.h"
#include "finestragrafica.h"
#include <QTimer>
#include <QPrinter>
#include <QPrintDialog>
#include <QFileDialog>
#include <QFile>
#include <QTextStream>
//#include <QMainWindow>

FinestraDatiMancanti::FinestraDatiMancanti(QWidget *parent,int indice,const QString &Path_corrente,GestDbase* database)
    : QWidget(parent)
    , wui(new Ui::FinestraDatiMancanti)
{
    imp_dbase = database;
    wui->setupUi(this);
    this->setAttribute(Qt::WA_DeleteOnClose);
    connect(wui->ButtonStampa, SIGNAL(clicked()), this, SLOT(Stampa()));
    connect(wui->ButtonEsci, SIGNAL(clicked()), this, SLOT(Esci()));
    connect(wui->ButtonCSV, SIGNAL(clicked()), this, SLOT(Salva_CSV()));
    connect(wui->ButtonAggiorna, SIGNAL(clicked()), this, SLOT(Aggiorna()));
    pathcorrente=Path_corrente;
    indice2=indice;
    inizializzaTabella();
/*    wui->tableWidget->setHorizontalHeaderLabels(titoli);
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
    wui->tableWidget->verticalHeader()->hide();*/
    connect(wui->tableWidget, &QTableWidget::cellDoubleClicked,this, &FinestraDatiMancanti::VaiAlAlbero);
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
    dialog.setWindowTitle(tr("Stampa elenco"));
    if (dialog.exec() == QDialog::Rejected)
        return;
    else if (dialog.exec() == QDialog::Accepted)
    {

    }
}

void FinestraDatiMancanti::Salva_CSV()
{
    QString fileName = QFileDialog::getSaveFileName(this, tr("Crea il nuovo file CSV"), pathcorrente, "CSV (*.csv)");
    if (fileName.isEmpty())
        return; // L'utente ha annullato l'operazione
    if (!fileName.endsWith(".csv", Qt::CaseInsensitive))
        fileName += ".csv";
    QFile file(fileName);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text))
    {
        dialog_chiedi2(tr("ERRORE"),tr("Impossibile creare il file selezionato!"));
        return;
    }
    QTextStream out(&file);
    // Standard CSV usa UTF-8 per compatibilità universale
    out.setEncoding(QStringConverter::Utf8);
    out << "Codice" << ";" << "Cognome" << ";" << "Nome" << ";" << "Data di nascita" << ";" << "Luogo di nascita" << ";" << "Data di morte" << ";" << "Luogo di Morte";
    int rows = wui->tableWidget->rowCount();
    for (int i = 0; i < rows; ++i)
    {
        QStringList rowData;
        for (int j = 0; j < 7; ++j) {
            QTableWidgetItem* item = wui->tableWidget->item(i, j);
            rowData << (item ? item->text() : "");
        }
        out << rowData.join(";") << "\n";
    }
    file.close();
    dialog_chiedi2(tr("Esportazione completata"), tr("File CSV salvato con successo!"));
}

void FinestraDatiMancanti::Esci()
{
/*    emit tabCloseRequested(indice2);
    delete wui;
    this->close();
    return;
    MainWindow *mainwindow = qobject_cast<MainWindow *>(window());
    if (mainwindow)
    {
        int currentTab = mainwindow->ui->tabWidget->indexOf(this);
        if (currentTab != -1)
        {
            mainwindow->ui->tabWidget->removeTab(currentTab);
            this->deleteLater(); // Segnala a Qt di eliminare l'oggetto in sicurezza
        }
    }*/
//    dialog_chiedi2("Debug", "Il pulsante Esci è stato premuto correttamente!");
    this->close();
}

void FinestraDatiMancanti::inizializzaTabella()
{
    if (!imp_dbase)
        return;

    QStringList dati_mancanti=imp_dbase->get_list_data_empty();
    QStringList titoli;
    titoli << tr("Codice") << tr("Cognome") << tr("Nome") << tr("Data Nasc.") << tr("Luogo Nasc.") << tr("Data Morte") << tr("Luogo Morte") << tr("Data Matr. 1") << tr("Luogo Matr. 1") << tr("Data Matr. 2") << tr("Luogo Matr. 2") ;
    wui->tableWidget->setColumnCount(11);
    wui->tableWidget->setHorizontalHeaderLabels(titoli);
    wui->tableWidget->verticalHeader()->hide();
    wui->tableWidget->setRowCount(dati_mancanti.count());

    for (int i = 0; i < dati_mancanti.count(); ++i)
    {
        QStringList lista = dati_mancanti[i].split(';');
        wui->tableWidget->setItem(i, 0, new QTableWidgetItem(lista[0]));
        wui->tableWidget->setItem(i, 1, new QTableWidgetItem(lista[1]));
        wui->tableWidget->setItem(i, 2, new QTableWidgetItem(lista[2]));
        wui->tableWidget->setItem(i, 3, new QTableWidgetItem(lista[3]));
        wui->tableWidget->setItem(i, 4, new QTableWidgetItem(lista[4]));
        wui->tableWidget->setItem(i, 5, new QTableWidgetItem(lista[5]));
        wui->tableWidget->setItem(i, 6, new QTableWidgetItem(lista[6]));
        wui->tableWidget->setItem(i, 7, new QTableWidgetItem(lista[7]));
        wui->tableWidget->setItem(i, 8, new QTableWidgetItem(lista[8]));
        wui->tableWidget->setItem(i, 9, new QTableWidgetItem(lista[9]));
        wui->tableWidget->setItem(i, 10, new QTableWidgetItem(lista[10]));
    }
    wui->tableWidget->resizeColumnsToContents();
}

void FinestraDatiMancanti::VaiAlAlbero(int riga, int /*colonna*/)
{
    if (!imp_dbase)
        return;

    // La colonna 0 contiene il Codice della persona
    QTableWidgetItem *itemCodice = wui->tableWidget->item(riga, 0);
    if (!itemCodice)
        return;
    QString codice = itemCodice->text();
    if (codice.isEmpty())
        return;

    // Serve la persona per sapere a quale albero appartiene (codice_Ana),
    // che decide in quale scheda cercarla o aprirla
    GestDbase::Persona persona = imp_dbase->get_persona(codice);
    if (persona.m_codice.isEmpty())
    {
        dialog_chiedi2(tr("Attenzione"), tr("Impossibile recuperare i dati di questa persona."));
        return;
    }
    QString codiceAnaTrovato = QString::number(persona.m_codiceana);
    int codiceUnivocoTrovato = codice.toInt();

    // Risaliamo al QTabWidget di MainWindow dalla gerarchia dei widget
    QTabWidget *tabWidget = nullptr;
    QWidget *topLevel = this->topLevelWidget();
    if (topLevel)
        tabWidget = topLevel->findChild<QTabWidget*>();

    if (!tabWidget)
    {
        dialog_chiedi2(tr("Errore"), tr("Impossibile trovare il contenitore delle schede."));
        return;
    }

    FinestraGrafica *finestraTarget = nullptr;

    // Se la scheda dell'albero è già aperta, la selezioniamo
    for (int i = 0; i < tabWidget->count(); ++i)
    {
        FinestraGrafica *f = qobject_cast<FinestraGrafica*>(tabWidget->widget(i));
        if (f && f->codiceAna() == codiceAnaTrovato)
        {
            finestraTarget = f;
            tabWidget->setCurrentIndex(i);
            break;
        }
    }

    // Altrimenti la creiamo
    if (!finestraTarget)
    {
        QStringList nomi = imp_dbase->get_anagrafica(codiceAnaTrovato, 0);
        QString titoloTab = tr("Albero collaterale: ") + nomi.value(2) + " " + nomi.value(1);
        if (nomi.isEmpty() || (nomi.value(1).isEmpty() && nomi.value(2).isEmpty()))
            titoloTab = tr("Albero Collaterale N. ") + codiceAnaTrovato;

        finestraTarget = new FinestraGrafica(tabWidget, codiceAnaTrovato, pathcorrente, imp_dbase);
        finestraTarget->setAttribute(Qt::WA_DeleteOnClose);

        tabWidget->addTab(finestraTarget, titoloTab);
        tabWidget->setCurrentWidget(finestraTarget);
    }

    // Salto con ritardo, perché la vista deve completare il layout dei nodi
    QTimer::singleShot(250, finestraTarget, [finestraTarget, codiceUnivocoTrovato]()
                       {
                           finestraTarget->vaiAlReale(codiceUnivocoTrovato);
                       });
}

void FinestraDatiMancanti::Aggiorna()
{
    int riga=wui->tableWidget->currentRow();
    wui->tableWidget->setRowCount(0);
    // Recuperiamo l'elenco dei documenti
    QStringList documenti_mancanti = imp_dbase->get_list_documents();
    int lunghezza = documenti_mancanti.length();
    // Allocazione immediata di tutte le righe (ottimizzazione delle prestazioni)
    wui->tableWidget->setRowCount(lunghezza);

    for (int i = 0; i < lunghezza; ++i)
    {
        QStringList list = documenti_mancanti[i].split(';');
        if (list.count() < 10)
            continue;
        for (int j = 0; j < 10; ++j) {
            wui->tableWidget->setItem(i, j, new QTableWidgetItem(list[j]));
        }
    }
    // 4. Ripristina la riga, solo se è ancora valida
    if (riga >= 0 && riga < wui->tableWidget->rowCount())
        wui->tableWidget->setCurrentCell(riga, 0);
}