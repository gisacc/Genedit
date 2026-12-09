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
#include "finestradocumentianno.h"
#include "ui_finestradocumentianno.h"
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

FinestraDocumentiAnno::FinestraDocumentiAnno(QWidget *parent, int indice, const QString &Path_corrente, GestDbase* database)
    : QWidget(parent)
    , zui(new Ui::FinestraDocumentiAnno)
    , imp_dbase(database)
    , m_indice(indice)
    , m_pathCorrente(Path_corrente)
{
    zui->setupUi(this);
    this->setAttribute(Qt::WA_DeleteOnClose);
    connect(zui->ButtonEsci, &QPushButton::clicked, this, &FinestraDocumentiAnno::Esci);
    connect(zui->ButtonAggiorna, &QPushButton::clicked, this, &FinestraDocumentiAnno::Aggiorna);
    connect(zui->pushButton, &QPushButton::clicked, this, &FinestraDocumentiAnno::Vai);

    // inizializzaTabella() imposta gia' colonne, titoli e tutte le righe
    // (con una sola lettura di get_list_documents()). Il blocco che era qui
    // prima rieseguiva una SECONDA query identica e ricreava da capo tutti
    // i QTableWidgetItem, sovrascrivendo inutilmente quelli appena creati:
    // rimosso, restano solo le larghezze di colonna (che inizializzaTabella
    // non imposta esplicitamente, affidandosi a resizeColumnsToContents()).
    inizializzaTabella();

//    zui->tableWidget->setColumnWidth(0,50);     // Codice
//    zui->tableWidget->setColumnWidth(1,120);    // Cognome
//    zui->tableWidget->setColumnWidth(2,200);    // Nome
//    zui->tableWidget->setColumnWidth(2,200);    // Luogo
//    zui->tableWidget->setColumnWidth(4,80);     // data
//    zui->tableWidget->setColumnWidth(5,120);    // atto
    // Tabella di sola consultazione: il doppio click serve per saltare
    // all'albero della persona, non per modificare il contenuto della
    // cella (che qui e' comunque un riepilogo di sola lettura).
    zui->tableWidget->setEditTriggers(QAbstractItemView::NoEditTriggers);
    zui->tableWidget->setSelectionBehavior(QAbstractItemView::SelectRows);
    zui->tableWidget->setToolTip(tr("Doppio click su una riga per visualizzare la persona nel suo albero"));
    connect(zui->tableWidget, &QTableWidget::cellDoubleClicked, this, &FinestraDocumentiAnno::VaiAlAlbero);
    QStringList elenco={"  ","Nascita","Matrimonio","Morte"};
    zui->comboBox->addItems(elenco);
    QTimer::singleShot(0, zui->lineEdit, [this]() {
        zui->lineEdit->setFocus();
        zui->lineEdit->setCursorPosition(0);
    });
}

FinestraDocumentiAnno::~FinestraDocumentiAnno()
{
    delete zui;
}

void FinestraDocumentiAnno::Esci()
{
    this->close();
}

void FinestraDocumentiAnno::inizializzaTabella()
{
    if (!imp_dbase)
        return;

    // Impostiamo colonne e titoli (10 colonne)
    zui->tableWidget->setColumnCount(7);
    zui->tableWidget->verticalHeader()->hide();

    QStringList titoli;
    titoli << tr("Codice") << tr("Cognome") << tr("Nome") << tr("Data") << tr("Luogo") << tr("Evento") << tr("Atto");
    zui->tableWidget->setHorizontalHeaderLabels(titoli);
    zui->tableWidget->resizeColumnsToContents();
}

void FinestraDocumentiAnno::VaiAlAlbero(int riga, int /*colonna*/)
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

void FinestraDocumentiAnno::Aggiorna()
{
    // Ricarica i dati con i criteri dell'ultima ricerca, senza leggere la maschera
    eseguiRicerca(false);
}

void FinestraDocumentiAnno::Vai()
{
    int scelta = zui->comboBox->currentIndex();
    QString anno = zui->lineEdit->text().trimmed();
    if (scelta == 0 || anno.isEmpty() || !zui->lineEdit->hasAcceptableInput())
        return;
    if (!imp_dbase)
        return;

    // Indici del combo: 1 = Nascita, 2 = Matrimonio, 3 = Morte
    switch (scelta)
    {
    case 1:  m_tipoRicerca = TipoEvento::Nascita;    break;
    case 2:  m_tipoRicerca = TipoEvento::Matrimonio; break;
    case 3:  m_tipoRicerca = TipoEvento::Morte;      break;
    default: return;
    }
    m_annoRicerca = anno.toInt();
    m_ricercaEffettuata = true;

    eseguiRicerca(true);
    impostaTitoloTab(scelta, anno);
}

void FinestraDocumentiAnno::riempiTabella(const QList<EventoAnno> &eventi, TipoEvento tipo)
{
    QTableWidget *t = zui->tableWidget;
    t->setRowCount(0);
    t->setRowCount(eventi.size());

    QString etichetta;
    switch (tipo)
    {
    case TipoEvento::Nascita:    etichetta = tr("Nascita");    break;
    case TipoEvento::Matrimonio: etichetta = tr("Matrimonio"); break;
    case TipoEvento::Morte:      etichetta = tr("Morte");      break;
    }

    const QBrush sfondoSenzaAtto(QColor(255, 220, 220));  // rosso chiaro: manca l'atto
    const QBrush testoScuro(Qt::black);                   // testo leggibile sullo sfondo chiaro

    for (int r = 0; r < eventi.size(); ++r)
    {
        const EventoAnno &e = eventi[r];

        QString evento = etichetta;
        if (tipo == TipoEvento::Matrimonio && !e.coniuge.isEmpty())
            evento += tr(" con ") + e.coniuge;

        const QStringList valori = {
            e.codice,
            e.cognome,
            e.nome,
            e.data,
            e.luogo,
            evento,
            e.hasDocumento ? tr("Presente") : tr("Assente")
        };

        for (int c = 0; c < valori.size(); ++c)
        {
            QTableWidgetItem *item = new QTableWidgetItem(valori[c]);
            if (!e.hasDocumento)
            {
                item->setBackground(sfondoSenzaAtto);
                item->setForeground(testoScuro);
            }
            t->setItem(r, c, item);
        }
    }
    t->resizeColumnsToContents();
}


void FinestraDocumentiAnno::impostaTitoloTab(int scelta, const QString &anno)
{
    QString titolo;
    switch (scelta)
    {
    case 1: titolo = tr("Persone nate nel %1").arg(anno);   break;
    case 2: titolo = tr("Persone sposate nel %1").arg(anno); break;
    case 3: titolo = tr("Persone morte nel %1").arg(anno);   break;
    default: return;
    }

    // La finestra e' una scheda: risaliamo la gerarchia dei genitori fino al
    // QTabWidget che la contiene (stesso criterio di VaiAlAlbero, ma senza
    // dipendere dal topLevelWidget).
    QTabWidget *tab = nullptr;
    for (QWidget *w = parentWidget(); w && !tab; w = w->parentWidget())
        tab = qobject_cast<QTabWidget*>(w);
    if (!tab)
        return;

    int indice = tab->indexOf(this);
    if (indice >= 0)
        tab->setTabText(indice, titolo);
}

void FinestraDocumentiAnno::eseguiRicerca(bool primaRicerca)
{
    if (!imp_dbase || !m_ricercaEffettuata)
        return;

    // riempiTabella svuota la tabella: ricordiamo la riga selezionata
    const int rigaPrecedente = zui->tableWidget->currentRow();

    QList<EventoAnno> eventi = imp_dbase->cercaEventiAnno(m_tipoRicerca, m_annoRicerca);

    // Il messaggio di "nessun risultato" compare solo alla prima ricerca,
    // non a ogni aggiornamento
    if (eventi.isEmpty() && primaRicerca)
        dialog_chiedi2(tr("Ricerca"), tr("Nessuna persona trovata per l'anno %1.").arg(m_annoRicerca));

    riempiTabella(eventi, m_tipoRicerca);

    if (rigaPrecedente >= 0 && rigaPrecedente < zui->tableWidget->rowCount())
        zui->tableWidget->setCurrentCell(rigaPrecedente, 0);
}