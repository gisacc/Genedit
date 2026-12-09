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
#include "finestragrafica.h"						
//#include "ui_mainwindow.h"
//#include "mainwindow.h"
#include <QTabWidget>
#include <QTimer>				 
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
    connect(zui->ButtonAggiorna, &QPushButton::clicked, this, &FinestraDocumentiMancanti::Aggiorna);

    // inizializzaTabella() imposta gia' colonne, titoli e tutte le righe
    // (con una sola lettura di get_list_documents()). Il blocco che era qui
    // prima rieseguiva una SECONDA query identica e ricreava da capo tutti
    // i QTableWidgetItem, sovrascrivendo inutilmente quelli appena creati:
    // rimosso, restano solo le larghezze di colonna (che inizializzaTabella
    // non imposta esplicitamente, affidandosi a resizeColumnsToContents()).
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
    // Tabella di sola consultazione: il doppio click serve per saltare
    // all'albero della persona, non per modificare il contenuto della
    // cella (che qui e' comunque un riepilogo di sola lettura).
    zui->tableWidget->setEditTriggers(QAbstractItemView::NoEditTriggers);
    zui->tableWidget->setSelectionBehavior(QAbstractItemView::SelectRows);
    zui->tableWidget->setToolTip(tr("Doppio click su una riga per visualizzare la persona nel suo albero"));
    connect(zui->tableWidget, &QTableWidget::cellDoubleClicked, this, &FinestraDocumentiMancanti::VaiAlAlbero);																	  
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
    dialog.setWindowTitle(tr("Stampa elenco"));

    if (dialog.exec() == QDialog::Accepted)
    {
        // Logica di stampa futura
    }

}

void FinestraDocumentiMancanti::Esci()
{
    this->close();
}

void FinestraDocumentiMancanti::Salva_CSV()
{
    // Finestra di salvataggio statica e nativa
    QString fileName = QFileDialog::getSaveFileName(this, tr("Crea il nuovo file CSV"), m_pathCorrente, "CSV (*.csv)");
    if (fileName.isEmpty())
        return;

    // Prevenzione bug doppia estensione .csv.csv
    if (!fileName.endsWith(".csv", Qt::CaseInsensitive))
        fileName += ".csv";

    QFile file(fileName);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text))
    {
        dialog_chiedi2(tr("ERRORE"), tr("Impossibile creare il file selezionato!"));
        return;
    }

    QTextStream out(&file);
    out.setEncoding(QStringConverter::Utf8); // Supporto corretto per lettere accentate

    // Scrittura Intestazione
    out << "tr(Codice;Cognome;Nome;Nasc.;Morte;Atto di nascita;Atto di matrimonio;Atto di morte;Processetto matrimoniale;Altro\n)";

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
    dialog_chiedi2(tr("Esportazione completata"), tr("File CSV salvato con successo!"));
}

void FinestraDocumentiMancanti::inizializzaTabella()
{
    if (!imp_dbase)
        return;

    // Impostiamo colonne e titoli (10 colonne)
    zui->tableWidget->setColumnCount(10);
    zui->tableWidget->verticalHeader()->hide();

    QStringList titoli;
    titoli << tr("Codice") << tr("Cognome") << tr("Nome") << tr("Nasc.") << tr("Morte")
           << tr("Atto di nascita") << tr("Atto di matrimonio") << tr("Atto di morte")
           << tr("Processetto matrimoniale") << tr("Altro");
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

    zui->tableWidget->resizeColumnsToContents();
}

void FinestraDocumentiMancanti::VaiAlAlbero(int riga, int /*colonna*/)
{
    if (!imp_dbase)
        return;

    QTableWidgetItem *itemCodice = zui->tableWidget->item(riga, 0);
    if (!itemCodice)
        return;
    QString codice = itemCodice->text();
    if (codice.isEmpty())
        return;

    // Recuperiamo la persona per sapere a quale albero (codice_Ana)
    // appartiene: e' quello che decide in quale scheda cercarla/aprirla,
    // non il Codice della persona stessa.
    GestDbase::Persona persona = imp_dbase->get_persona(codice);
    if (persona.m_codice.isEmpty())
    {
        dialog_chiedi2(tr("Attenzione"), tr("Impossibile recuperare i dati di questa persona."));
        return;
    }
    QString codiceAnaTrovato = QString::number(persona.m_codiceana);
    int codiceUnivocoTrovato = codice.toInt();

    // Stesso schema di FinestraGrafica::Find_item_out: risaliamo al
    // QTabWidget di MainWindow dalla gerarchia dei widget (questa finestra
    // e' essa stessa una scheda al suo interno).
    QTabWidget* tabWidget = nullptr;
    QWidget *topLevel = this->topLevelWidget();
    if (topLevel)
        tabWidget = topLevel->findChild<QTabWidget*>();

    if (!tabWidget)
    {
        dialog_chiedi2(tr("Errore"), tr("Impossibile trovare il contenitore delle schede."));
        return;
    }

    FinestraGrafica* finestraTarget = nullptr;

    // Verifica se il Tab con quel codiceAna e' gia' aperto nel TabWidget
    for (int i = 0; i < tabWidget->count(); ++i)
    {
        FinestraGrafica *f = qobject_cast<FinestraGrafica*>(tabWidget->widget(i));
        if (f && f->codiceAna() == codiceAnaTrovato)
        {
            finestraTarget = f;
            tabWidget->setCurrentIndex(i); // Sposta il focus sul tab esistente
            break;
        }
    }

    // Se il Tab non e' aperto, lo creiamo dinamicamente
    if (!finestraTarget)
    {
        QStringList nomi = imp_dbase->get_anagrafica(codiceAnaTrovato, 0);
        QString titoloTab = tr("Albero collaterale: ") + nomi.value(2) + " " + nomi.value(1);

        if (nomi.isEmpty() || (nomi.value(1).isEmpty() && nomi.value(2).isEmpty())) {
            titoloTab = tr("Albero Collaterale N. ") + codiceAnaTrovato;
        }

        // Usiamo tabWidget come parent per la corretta gestione memoria di Qt
        finestraTarget = new FinestraGrafica(tabWidget, codiceAnaTrovato, m_pathCorrente, imp_dbase);
        finestraTarget->setAttribute(Qt::WA_DeleteOnClose);

        tabWidget->addTab(finestraTarget, titoloTab);
        tabWidget->setCurrentWidget(finestraTarget);
    }

    // Salto asincrono per dare il tempo alla vista di completare il
    // caricamento geometrico dei nodi (stesso motivo/stesso ritardo di
    // Find_item_out).
    QTimer::singleShot(250, finestraTarget, [finestraTarget, codiceUnivocoTrovato]()
    {
        finestraTarget->vaiAlReale(codiceUnivocoTrovato);
    });
}

void FinestraDocumentiMancanti::Aggiorna()
{
    int riga=zui->tableWidget->currentRow();
    zui->tableWidget->setRowCount(0);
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
    // 4. Ripristina la riga, solo se è ancora valida
    if (riga >= 0 && riga < zui->tableWidget->rowCount())
        zui->tableWidget->setCurrentCell(riga, 0);
}