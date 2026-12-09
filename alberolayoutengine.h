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
#ifndef ALBEROLAYOUTENGINE_H
#define ALBEROLAYOUTENGINE_H

#include <QString>
#include <QStringList>
#include <QList>
#include <QHash>
#include <QtSql/QSqlQuery>
#include "gestdbase.h"

// AlberoLayoutEngine calcola la disposizione grafica (riga/colonna) delle
// persone e delle relazioni da mostrare sulla scena di FinestraGrafica.
//
// Estratta da GestDbase (Fase 1 del refactoring): la responsabilita' di
// questa classe e' SOLO calcolare il layout a partire dai dati letti dal
// database. Non contiene logica di business su anagrafica/matrimoni/documenti,
// che resta (per ora) in GestDbase e verra' spostata in repository dedicati
// nelle fasi successive.
//
// Nota: getListAncestors() NON e' stata spostata qui perche' dipende da
// GestDbase::get_anagrafica() e GestDbase::getPartner() (accesso dati puro):
// verra' spostata insieme a quei metodi quando si estrarra' PersonaRepository.
class AlberoLayoutEngine
{
public:
    explicit AlberoLayoutEngine(const QString &connectionName);

    // Ricalcola l'intero layout a partire dal/dai progenitore/i dell'albero
    // identificato da codice_Ana ("0" = albero principale).
    // Effetto collaterale: azzera e ripopola gli array interni; il risultato
    // e' consultabile anche dopo la chiamata tramite relazioni() e personeHash().
    QList<GestDbase::Persona> retrieveElement1(const QString &codice_Ana);

    const QList<GestDbase::Relazione> &relazioni() const { return m_relazioniArray; }
    const QHash<int, GestDbase::Persona> &personeHash() const { return m_personeHash; }

    // Elenco (stringhe "Codice Cognome Nome DataNascita") dei coniugi
    // collegati all'albero codice_Ana, esclusa la persona codiceFiglio.
    QStringList retrieveTableParents(const QString &codice_Ana, const QString &codiceFiglio);

private:
    QString m_connectionName;

    QList<GestDbase::Persona> m_personeArray;
    QList<GestDbase::Relazione> m_relazioniArray;
    QHash<int, GestDbase::Persona> m_personeHash;

    void retrieveElement2(QString CodiceDiscendente, int &riga, int &colonnaIniziale,
                          int &colonnaFinale, QString codice_Ana);
    void retrieveElement3(QString CodicePartner1, QString CodicePartner2, int &riga,
                          int &colonnaIniziale, int &colonnaFinale, QString codiceana, int temp);
    void mappaPersonaDaQuery(GestDbase::Persona &p, const QSqlQuery &query);
};

#endif // ALBEROLAYOUTENGINE_H
