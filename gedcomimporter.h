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
#ifndef GEDCOMIMPORTER_H
#define GEDCOMIMPORTER_H

#include <QString>
#include <QList>
#include <QVariantMap>
#include "gestdbase.h"

// GedcomImporter si occupa della parte non-UI dell'importazione di un file
// GEDCOM (.ged): parsing del file, ricerca di corrispondenze gia' presenti
// nel database, inserimento/aggiornamento del record.
//
// Estratta da MainWindow (ex importaFileGed "FASE 1", convertiDataGedcom,
// estraiCittaGedcom) e da GestDbase (ex cercaCoincidenzaAnagrafica,
// unisciOInserisciPersona) - Fase 3 del refactoring.
//
// NON fa parte di questa classe il ciclo di conferma con l'utente (mostrare
// il dialog ChiediConfermaDuplicato per ogni persona ambigua): quella e'
// orchestrazione dell'interfaccia e resta in MainWindow::importaFileGed, che
// usa questa classe per le tre operazioni pure (parse / cerca / salva).
//
// Nota: unisciOInserisciPersona() chiama GestDbase::search_code(), gia'
// pubblico: per questo la classe riceve un puntatore a GestDbase nel
// costruttore, come soluzione ponte in attesa di PersonaRepository (Fase 4).
class GedcomImporter
{
public:
    GedcomImporter(const QString &connectionName, GestDbase *database);

    // Legge il file .ged indicato e lo trasforma in un elenco di persone
    // grezze (non ancora confrontate col database). ok viene impostato a
    // false se il file non e' apribile.
    QList<GestDbase::PersonaGedcom> parseFile(const QString &percorsoFile, bool &ok);

    // Cerca in anagrafica una persona compatibile con p (per cognome, nome
    // e data/anno di nascita). Se trovata, popola datiDb e ritorna true.
    bool cercaCoincidenzaAnagrafica(const GestDbase::PersonaGedcom &p, QVariantMap &datiDb);

    // Inserisce una nuova persona, oppure aggiorna quella indicata da datiDb
    // (se non vuota e forzaNuovoRecord e' false) con i soli campi mancanti.
    // Ritorna: 0 = invariato, 1 = inserito, 2 = aggiornato.
    int unisciOInserisciPersona(const GestDbase::PersonaGedcom &p, const QVariantMap &datiDb,
                               bool forzaNuovoRecord);

private:
    QString m_connectionName;
    GestDbase *m_database; // soluzione ponte, vedi nota sopra

    QString convertiDataGedcom(const QString &dataGed);
    QString estraiCittaGedcom(const QString &luogoGed);
};

#endif // GEDCOMIMPORTER_H
