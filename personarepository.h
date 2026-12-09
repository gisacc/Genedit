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
#ifndef PERSONAREPOSITORY_H
#define PERSONAREPOSITORY_H

#include <QString>
#include <QStringList>
#include <QList>
#include <QMap>
#include "gestdbase.h"

// PersonaRepository e' il repository principale: CRUD sull'anagrafica di una
// persona (dati anagrafici, residenza, lavoro, foto), oltre a ricerche e
// alla ricostruzione degli antenati.
//
// Estratta da GestDbase (Fase 4 del refactoring, ultimo dei tre repository):
// ex get_anagrafica, search_code, delete_item, get_list_items,
// get_list_data_empty, check_code_coll, getListAncestors, getPartner,
// set_coll, find_items, get_persone, get_persona, salva_tutto_persona,
// get_persona_by_collaterale, getAnagraficaNomeCompleto, get_generic_datas,
// save_generic_infos.
//
// Con questa estrazione, getListAncestors() e getPartner() (rimaste in
// GestDbase dalla Fase 1 perche' dipendevano da get_anagrafica, anch'essa
// ancora in GestDbase) vivono finalmente nella stessa classe: non serve
// piu' nessun puntatore-ponte verso GestDbase.
class PersonaRepository
{
public:
    explicit PersonaRepository(const QString &connectionName);

    // Dati anagrafici grezzi di Codice. modo=0: tutte le colonne; modo=1:
    // sottoinsieme (Codice,Cognome,Nome,Nascita_data,Nascita_luogo,
    // Morte_Data,Morte_Luogo,Sesso).
    QStringList get_anagrafica(QString Codice, int modo);

    // Prossimo codice libero: table=0 cerca sotto 10000 (albero principale),
    // table=1 cerca da 10000 in su (rami secondari).
    QString search_code(int table);

    // Elimina la persona Codice e tutti i suoi dati collegati (matrimoni,
    // documenti, lavoro, residenza) in un'unica transazione.
    void delete_item(QString Codice);

    // Elenco "Codice - Cognome Nome - DataNascita" di tutta l'anagrafica.
    QStringList get_list_items();

    // Riepilogo per la finestra "dati mancanti": una riga per persona con
    // luogo/data del primo e secondo matrimonio (o "X" se mancanti).
    QStringList get_list_data_empty();

    // Codice della persona "collaterale" (radice del ramo) associata a
    // codice_ana, oppure "0" se non esiste.
    QString check_code_coll(QString codice);

    // Ricostruisce la catena di antenati (discendente/partner alternati)
    // a partire da Codice, risalendo fino ai capostipiti.
    QList<Antenato> getListAncestors(QString Codice, QString codice_Ana);

    // Segna Codice come radice di un albero collaterale (Collaterale=Codice).
    void set_coll(QString Codice);

    // Ricerca anagrafica per cognome/nome/anno (tutti opzionali, LIKE).
    QStringList find_items(QString cognomeCerca, QString nomeCerca, QString annoCerca);

    // Elenco persone di un dato sesso, per le combo di scelta partner.
    QStringList get_persone(QString sessoPartner2);

    // Dati strutturati (GestDbase::Persona) della persona Codice.
    GestDbase::Persona get_persona(QString codice);

    // Salva (insert o update) tutti i dati di una persona in un'unica
    // transazione: anagrafica, residenza, lavoro, foto, documenti, matrimoni.
    bool salva_tutto_persona(const QString &codice,
                            const QMap<QString, QString> &datiAnag,
                            const QList<QStringList> &dati_matrimoni,
                            const QList<QStringList> &listaDoc,
                            const QString &lavoro,
                            const QString &residenza,
                            const QString &foto);

    // Trova la persona la cui Collaterale == codiceCollaterale: ritorna
    // [Codice, "Codice - Cognome Nome", Codice_ana], o lista vuota.
    QStringList get_persona_by_collaterale(int codiceCollaterale);

    // "Cognome Nome" di Codice, o stringa vuota se Codice e' "0"/vuoto.
    QString getAnagraficaNomeCompleto(const QString &codice);

    // Lettura/scrittura generica di una singola colonna per Codice, su
    // tabelle a chiave singola (es. lavoro, residenza, foto).
    QString get_generic_datas(const QString &tabella, const QString &colonna, const QString &codice);
    void save_generic_infos(const QString &tabella, const QString &colonna, const QString &codice, const QString &valore);

private:
    QString m_connectionName;

    // Codice del coniuge di Codice nell'albero codice_Ana (usata solo da
    // getListAncestors).
    QStringList getPartner(QString Codice, QString codice_Ana);

    // Helper privati di salva_tutto_persona, eseguiti in sequenza nella
    // stessa transazione: se uno fallisce, i successivi non vengono
    // eseguiti e il chiamante fa il rollback.
    bool salvaAnagrafica(const QString &codice, const QMap<QString, QString> &datiAnag,
                        const QString &lavoro, const QString &residenza, const QString &foto);
    bool salvaDocumenti(const QString &codice, const QList<QStringList> &listaDoc);
    bool salvaMatrimoni(const QString &codice, const QList<QStringList> &dati_matrimoni);
};

#endif // PERSONAREPOSITORY_H
