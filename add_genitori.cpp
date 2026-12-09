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
#include <QDebug>

add_genitori::add_genitori(QWidget *parent,const QString &codiceAn,const QString &codiceF,GestDbase* database) :
    QDialog(parent),            // Inizializza la classe base QDialog passando il widget padre
    g_ui(new Ui::add_genitori)  // Alloca la memoria per l'interfaccia grafica
{
    // Assegnazione delle variabili passate come argomento ai membri privati della classe
    imp_dbase = database;       // Salva il puntatore al gestore del database
    codiceAna=codiceAn;         // Salva il codice dell'albero genealogico
    codiceFiglio=codiceF;       // Salva il codice del figlio

    g_ui->setupUi(this);        // Inizializza e dispone i widget grafici sulla finestra

    // Configurazione della tabella (QTableWidget) per mostrare i potenziali genitori
    g_ui->tableWidget->setColumnCount(2);   // Imposta la tabella a 2 colonne
    QStringList titoli;
    titoli << "Padre" << "Madre";   // Crea le etichette per le colonne
    g_ui->tableWidget->setHorizontalHeaderLabels(titoli);   // Applica i titoli alla tabella
    g_ui->tableWidget->verticalHeader()->hide();    // Nasconde la colonna dei numeri di riga a sinistra
    // Imposta la larghezza fissa a 300 pixel per entrambe le colonne
    g_ui->tableWidget->setColumnWidth(0,300);
    g_ui->tableWidget->setColumnWidth(1,300);
    // Configura la tabella in modo che cliccando su una cella venga selezionata l'intera riga
    g_ui->tableWidget->setSelectionBehavior(QAbstractItemView::SelectRows);
    // Chiama la funzione interna per popolare la tabella con i dati presi dal database
    riempi_tabella();
}

add_genitori::~add_genitori()
{
    delete g_ui;    // Libera la memoria allocata per l'interfaccia grafica quando la dialog viene chiusa
}

void add_genitori::riempi_tabella(void)     // FUNZIONE per popolare la tabella con le coppie di genitori
{
    // Controllo di sicurezza: se il puntatore al database è nullo, evita il crash dell'applicazione
    if (!imp_dbase)
    {
        // Mostra un messaggio di errore
        dialog_chiedi2(tr("ERRORE CRITICO"),tr("Il puntatore imp_dbase \u00E8 NULL in add_genitori::riempi_tabella!"));
        return;         // Interrompe la funzione prematuramente
    }

    // Recupera la lista di potenziali coniugi/genitori dal database.
    // Restituisce una lista piatta di stringhe strutturata come: [Padre1, Madre1, Padre2, Madre2, ...]
    QStringList coniuge=imp_dbase->retrieveTableParents(codiceAna,codiceFiglio);

    int lunghezza=coniuge.count();      // Conta quanti elementi ci sono nella lista
    int numeroRighe=lunghezza/2;        // Poiché sono coppie (Padre/Madre), il numero di righe è la metà degli elementi
    g_ui->tableWidget->setRowCount(numeroRighe);    // Ridimensiona la tabella con il numero corretto di righe
    int riga=0;                         // Inizializza il contatore per le righe della tabella

    // Cicla la lista a passi di 2 per estrarre le coppie (i = padre, i+1 = madre)
    for(int i = 0; i < (lunghezza); i+=2)
    {
        // Crea un elemento grafico per la cella del Padre e lo inserisce nella colonna 0
        QTableWidgetItem *itemPadre=new QTableWidgetItem(coniuge[i]);
        g_ui->tableWidget->setItem(riga,0,itemPadre);
        // Controllo di sicurezza: verifica che esista effettivamente l'elemento successivo (la Madre)
        if (i + 1 < lunghezza)
        {
            // Crea l'elemento grafico per la cella della Madre e lo inserisce nella colonna 1
            QTableWidgetItem *itemMadre=new QTableWidgetItem(coniuge[i+1]);
            g_ui->tableWidget->setItem(riga,1,itemMadre);
        }
        else
        {
            // Gestione anomalia: se la lista ha un numero dispari di elementi, avvisa l'utente/sviluppatore
            dialog_chiedi2(tr("ATTENZIONE"),tr("Trovato un elemento senza corrispondenza (lista dispari)"));
        }
        riga++;     // Passa alla riga successiva della tabella
    }
}

void add_genitori::accept()
{
    // Recupera la lista degli elementi (celle) correntemente selezionati dall'utente
    QList<QTableWidgetItem *> lista = g_ui->tableWidget->selectedItems();

    // Avendo impostato SelectRows, se una riga è selezionata dobbiamo avere almeno 2 celle (Padre e Madre)
    if (lista.count() >= 2)
    {
        // Estrae il codice identificativo dal testo della cella.
        // Esempio: se il testo è "123 Rossi Mario", .section(' ', 0, 0) prende la prima stringa prima dello spazio, ovvero "123".
        m_codicePadre = lista[0]->text().section(' ', 0, 0);
        m_codiceMadre = lista[1]->text().section(' ', 0, 0);
        QDialog::accept(); // Chiama il metodo base di Qt per chiudere la dialog restituendo il codice QDialog::Accepted
    }
    else
    {
        // Se non ha selezionato nulla, puoi mostrare un avviso o semplicemente non chiudere// Se l'utente non ha selezionato nessuna riga, mostra un avviso e NON chiude la finestra
        dialog_chiedi2(tr("ATTENZIONE"),tr("Seleziona una riga prima di confermare."));
    }
}

// METODI GETTER (permettono alle altre classi che hanno aperto questa dialog di recuperare i codici scelti)
QString add_genitori::getCodicePadre() const { return m_codicePadre; }
QString add_genitori::getCodiceMadre() const { return m_codiceMadre; }
