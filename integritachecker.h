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
#ifndef INTEGRITACHECKER_H
#define INTEGRITACHECKER_H

#include <QString>
#include <QSet>
#include <QList>
#include "gestdbase.h"

// IntegrityChecker cerca record "orfani": righe che referenziano (tramite un
// campo Codice/Codice_padre/Codice_madre/... ) un Codice che non esiste piu'
// nella tabella anagrafica. Tipicamente causati da cancellazioni manuali del
// database, importazioni parziali, o vecchie versioni con bug di
// cancellazione.
//
// Copre due categorie di riferimenti:
// 1) anagrafica e matrimoni: riferimenti "relazionali" (genitori, coniugi,
//    albero collaterale, partner) - piu' di uno per riga possibile.
// 2) documenti, foto, lavoro, residenza: tabelle "satellite" che hanno un
//    solo campo Codice, e devono sempre puntare a una persona esistente.
//
// Solo lettura: non modifica mai il database. Serve a produrre un elenco
// diagnostico completo dei dati grezzi coinvolti, per decidere caso per
// caso come intervenire (a mano, o con una futura funzione di riparazione).
class IntegrityChecker
{
public:
    explicit IntegrityChecker(const QString &connectionName);

    // Scansiona anagrafica, matrimoni, documenti, foto, lavoro e residenza,
    // e ritorna tutti i riferimenti rotti trovati. Un singolo record puo'
    // comparire piu' volte se ha piu' di un campo rotto (es. sia
    // Codice_padre che Codice_madre inesistenti).
    QList<RecordOrfano> trovaRecordOrfani();

private:
    QString m_connectionName;

    QSet<int> caricaCodiciEsistenti();
    void controllaAnagrafica(const QSet<int> &codiciEsistenti, QList<RecordOrfano> &risultati);
    void controllaMatrimoni(const QSet<int> &codiciEsistenti, QList<RecordOrfano> &risultati);

    // Helper generico per le tabelle satellite (documenti, foto, lavoro,
    // residenza): tutte hanno una colonna "Codice" che deve puntare a
    // un'anagrafica esistente. Evita di ripetere la stessa query 4 volte.
    void controllaTabellaSatellite(const QString &nomeTabella, const QSet<int> &codiciEsistenti,
                                   QList<RecordOrfano> &risultati);
};

#endif // INTEGRITACHECKER_H
