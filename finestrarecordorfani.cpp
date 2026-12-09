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
#include "finestrarecordorfani.h"
#include "constants.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QTableWidget>
#include <QHeaderView>
#include <QPushButton>
#include <QLabel>
#include <QFileDialog>
#include <QFile>
#include <QTextStream>
#include <QStringConverter>

FinestraRecordOrfani::FinestraRecordOrfani(QWidget *parent, const QString &pathCorrente, GestDbase* database)
    : QWidget(parent)
    , imp_dbase(database)
    , m_pathCorrente(pathCorrente)
{
    this->setAttribute(Qt::WA_DeleteOnClose);

    m_tabella = new QTableWidget(this);
    m_tabella->setColumnCount(5);
    QStringList titoli;
    titoli << tr("Tabella") << tr("Chiave record") << tr("Campo problema")
           << tr("Valore mancante") << tr("Dati grezzi (riga completa)");
    m_tabella->setHorizontalHeaderLabels(titoli);
    m_tabella->verticalHeader()->hide();
    m_tabella->setColumnWidth(0, 80);
    m_tabella->setColumnWidth(1, 150);
    m_tabella->setColumnWidth(2, 120);
    m_tabella->setColumnWidth(3, 110);
    m_tabella->setColumnWidth(4, 600);
    m_tabella->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_tabella->setEditTriggers(QAbstractItemView::NoEditTriggers);

    QLabel *info = new QLabel(tr("Ogni riga e' un riferimento rotto: un codice referenziato che non esiste piu' in anagrafica. "
                                  "La colonna \"Dati grezzi\" mostra l'intera riga originale (separata da ';'), utile per capire come correggerla."), this);
    info->setWordWrap(true);

    QPushButton *btnCSV = new QPushButton(tr("Salva CSV"), this);
    QPushButton *btnEsci = new QPushButton(tr("Chiudi"), this);
    connect(btnCSV, &QPushButton::clicked, this, &FinestraRecordOrfani::Salva_CSV);
    connect(btnEsci, &QPushButton::clicked, this, &FinestraRecordOrfani::Esci);

    QHBoxLayout *bottoni = new QHBoxLayout();
    bottoni->addStretch();
    bottoni->addWidget(btnCSV);
    bottoni->addWidget(btnEsci);

    QVBoxLayout *layout = new QVBoxLayout(this);
    layout->addWidget(info);
    layout->addWidget(m_tabella);
    layout->addLayout(bottoni);

    inizializzaTabella();
}

FinestraRecordOrfani::~FinestraRecordOrfani()
{
}

void FinestraRecordOrfani::inizializzaTabella()
{
    if (!imp_dbase)
        return;

    QList<RecordOrfano> orfani = imp_dbase->trovaRecordOrfani();
    m_tabella->setRowCount(orfani.count());

    for (int i = 0; i < orfani.count(); ++i)
    {
        const RecordOrfano &r = orfani[i];
        m_tabella->setItem(i, 0, new QTableWidgetItem(r.tabella));
        m_tabella->setItem(i, 1, new QTableWidgetItem(r.chiaveRecord));
        m_tabella->setItem(i, 2, new QTableWidgetItem(r.campo));
        m_tabella->setItem(i, 3, new QTableWidgetItem(r.valoreOrfano));
        m_tabella->setItem(i, 4, new QTableWidgetItem(r.datiGrezzi.join(";")));
    }

    if (orfani.isEmpty())
        dialog_chiedi2(tr("Controllo integrita'"), tr("Nessun record orfano trovato: tutti i riferimenti sono validi."), this);
}

void FinestraRecordOrfani::Salva_CSV()
{
    QString fileName = QFileDialog::getSaveFileName(this, tr("Crea il nuovo file CSV"), m_pathCorrente, "CSV (*.csv)");
    if (fileName.isEmpty())
        return;
    if (!fileName.endsWith(".csv", Qt::CaseInsensitive))
        fileName += ".csv";

    QFile file(fileName);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text))
    {
        dialog_chiedi2(tr("ERRORE"), tr("Impossibile creare il file selezionato!"), this);
        return;
    }

    QTextStream out(&file);
    out.setEncoding(QStringConverter::Utf8);
    out << tr("Tabella") << ";" << tr("Chiave record") << ";" << tr("Campo problema") << ";"
        << tr("Valore mancante") << ";" << tr("Dati grezzi") << "\n";

    int rows = m_tabella->rowCount();
    for (int i = 0; i < rows; ++i)
    {
        QStringList rowData;
        for (int j = 0; j < 5; ++j)
        {
            QTableWidgetItem* item = m_tabella->item(i, j);
            rowData << (item ? item->text() : "");
        }
        out << rowData.join(";") << "\n";
    }

    file.close();
    dialog_chiedi2(tr("Esportazione completata"), tr("File CSV salvato con successo!"), this);
}

void FinestraRecordOrfani::Esci()
{
    this->close();
}
