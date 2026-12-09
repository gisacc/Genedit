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
#ifndef RELAZIONIREPOSITORY_H
#define RELAZIONIREPOSITORY_H

#include <QString>
#include <QStringList>

// RelazioniRepository gestisce i legami tra persone: matrimoni, genitori,
// figli, fratelli.
//
// Estratta da GestDbase (Fase 4 del refactoring, secondo dei tre repository):
// ex add_parents, get_marriage_datas, get_sons_datas, get_parents_codes,
// get_siblings_datas, check_presence_sons, check_presence_partner,
// check_presence_parents, edit_marr, create_marriage, haLegamiNellAlbero,
// assorbiPartnerLibero.
//
// Nota (bug corretto durante l'estrazione, non presente nella versione
// attuale): nel codice originale, check_presence_sons/check_presence_partner
// filtravano anche per "Codice_ana = :codiceana", valore letto dal campo
// membro privato GestDbase::codiceAna - MAI assegnato in nessun punto del
// programma, quindi sempre stringa vuota. Il filtro equivaleva percio'
// sempre a "Codice_ana = 0": queste due funzioni non individuavano figli o
// partner presenti in un albero collaterale, permettendo per errore la
// cancellazione di persone con legami ancora esistenti fuori dall'albero
// principale (i messaggi di avviso, generici, confermano che il controllo
// deve valere per QUALSIASI albero). Il filtro e' stato rimosso.
class RelazioniRepository
{
public:
    explicit RelazioniRepository(const QString &connectionName);

    // Imposta Codice_padre/Codice_madre della persona codice_figlio.
    void add_parents(QString codice_figlio, QString codice_padre, QString codice_madre);

    // Dati dei matrimoni collegati a Codice. tipo seleziona il formato del
    // risultato: 1 = solo dati matrimonio, 2/3 = con dati anagrafici dei
    // coniugi filtrati per codiceAna (uso storico, vedi i chiamanti).
    QStringList get_marriage_datas(QString Codice, int tipo, QString codiceAna);

    // Elenco (stringhe concatenate) dei figli di CodiceP/CodiceM.
    QStringList get_sons_datas(QString CodiceP, QString CodiceM);

    // [Codice_padre, Codice_madre] della persona Codice.
    QStringList get_parents_codes(QString Codice);

    // Fratelli/sorelle di Codice, dati i codici dei genitori (parents[0],
    // parents[1]), esclusa Codice stessa.
    QStringList get_siblings_datas(QStringList parents, QString Codice);

    // True se Codice ha almeno un figlio, in QUALSIASI albero (anche
    // collaterale). Usata prima di eliminare una persona: un figlio in un
    // albero collaterale deve comunque bloccare la cancellazione.
    bool check_presence_sons(QString Codice);

    // True se Codice ha almeno un partner (matrimonio), in QUALSIASI albero.
    bool check_presence_partner(QString Codice);

    // True se Codice ha almeno un genitore diverso da 0.
    bool check_presence_parents(QString Codice);

    // True se Codice ha genitori, o un partner, o dei figli, in QUALSIASI
    // albero. Usata prima di eliminare una persona.
    bool haLegamiNellAlbero(const QString &codicePersona);

    // Sposta il matrimonio codicePartner1-codicePartner2 su codicePartner3
    // (usata per unire/rimpiazzare un partner "ghost" col reale).
    void edit_marr(QString codicePartner1, QString codicePartner2, QString codicePartner3);

    // Crea un nuovo matrimonio partner1-partner2 (ghost = 0/1/2).
    void create_marriage(QString partner1, QString partner2, int ghost);

    // Assegna a codicePartner1 il nuovo Codice_ana e il partner
    // codicePartner2 (unione di un partner "libero" nell'albero).
    void assorbiPartnerLibero(const QString &codicePartner1, const QString &codicePartner2,
                              const int &nuovoCodiceAna);

    // Corregge un partner agganciato per errore (tipicamente un omonimo
    // sbagliato scelto per errore in "Aggiungi come partner una persona
    // presente nel DB"): sostituisce codicePartnerErrato con
    // codicePartnerCorretto SOLO nel matrimonio con codiceAncora (la
    // persona dell'albero con cui l'omonimo era stato erroneamente
    // sposato), e sposta su codicePartnerCorretto anche i Codice_padre/
    // Codice_madre degli eventuali figli nati da QUELLA coppia. Non tocca
    // altri eventuali matrimoni/figli che codicePartnerErrato avesse con
    // persone diverse da codiceAncora. Aggiorna anche, con cautela, il
    // campo Partner di anagrafica per entrambe le persone coinvolte (vedi
    // commenti nell'implementazione). Tutto in un'unica transazione.
    // Ritorna false (con rollback) se una delle query fallisce.
    bool sostituisciPartnerErrato(const QString &codiceAncora, const QString &codicePartnerErrato,
                                  const QString &codicePartnerCorretto);

private:
    QString m_connectionName;
};

#endif // RELAZIONIREPOSITORY_H
