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
#ifndef DUPLICATEFINDER_H
#define DUPLICATEFINDER_H

#include <QString>
#include <QList>
#include "gestdbase.h"

// DuplicateFinder individua possibili record duplicati nell'anagrafica
// (stessa persona inserita due volte, con piccoli errori di battitura).
//
// Estratta da GestDbase (Fase 2 del refactoring): ex esisteDuplicato,
// calcolaLevenshtein, controllaTuttiIDuplicati.
//
// Nota: controllaTuttiIDuplicati() chiama GestDbase::get_anagrafica(), che e'
// ancora accesso-dati puro non spostato. Per questo la classe riceve un
// puntatore a GestDbase nel costruttore, come soluzione ponte: verra' rimosso
// quando get_anagrafica() confluira' in PersonaRepository (Fase 4).
class DuplicateFinder
{
public:
    DuplicateFinder(const QString &connectionName, GestDbase *database);

    // True se esiste gia' in anagrafica una persona con stesso cognome, nome
    // e data di nascita (case-insensitive), diversa da codiceEscluso.
    // Usata per bloccare l'inserimento di un doppione durante la modifica/creazione.
    bool esisteDuplicato(const QString &cognome, const QString &nome,
                        const QString &dataNascita, const QString &codiceEscluso);

    // Scansiona l'intera anagrafica cercando coppie di persone con la stessa
    // data di nascita e cognome/nome molto simili (tolleranza Levenshtein).
    QList<GestDbase::CoppiaDuplicato> controllaTuttiIDuplicati();

private:
    QString m_connectionName;
    GestDbase *m_database; // soluzione ponte, vedi nota sopra

    int calcolaLevenshtein(const QString &s1, const QString &s2);
};

#endif // DUPLICATEFINDER_H
