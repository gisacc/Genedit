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
#include "alberolayoutengine.h"
#include "constants.h"
#include <QtSql/QSqlDatabase>
#include <QtSql/QSqlError>

AlberoLayoutEngine::AlberoLayoutEngine(const QString &connectionName)
    : m_connectionName(connectionName)
{
}

QList<GestDbase::Persona> AlberoLayoutEngine::retrieveElement1(const QString &codice_Ana)
{
    m_personeHash.clear();
    m_personeArray.clear();
    m_relazioniArray.clear();
    // ////////////////////////////////////////////////////////
    int colonnaIniziale = 0;                             // siamo al primo precursore, che si trova alla colonna iniziale 0
    int colonnaFinale = colonnaIniziale + WIDTH_ELEMENT;  // ed alla colonna finale 140
    int riga;
    // ///////////////////////////////////////////////////////
    QSqlQuery query(QSqlDatabase::database(m_connectionName));
    if (codice_Ana == "0")
        query.prepare("SELECT Codice, Cognome, Nome, Sesso, Nascita_Luogo, Nascita_Data, Morte_Luogo, Morte_Data, Codice_padre, Codice_madre, Codice_ana, Collaterale, Partner FROM anagrafica WHERE (Partner='0' AND Codice_ana='0' AND Codice_padre='0' AND Codice_madre='0') ORDER BY substr(Nascita_data,7,4)");
    else
    {
        query.prepare("SELECT Codice, Cognome, Nome, Sesso, Nascita_Luogo, Nascita_Data, Morte_Luogo, Morte_Data, Codice_padre, Codice_madre, Codice_ana, Collaterale, Partner FROM anagrafica WHERE ((Collaterale=:codiceana1 AND Codice_padre='0' AND Codice_madre='0') OR (Partner='0' AND Codice_ana=:codiceana2 AND Codice_padre='0' AND Codice_madre='0')) ORDER BY substr(Nascita_data,7,4)");
        query.bindValue(":codiceana1", codice_Ana);
        query.bindValue(":codiceana2", codice_Ana);
    }
    query.exec();
    if (!query.isActive())
    {
        dialog_chiedi2(QObject::tr("Non funziona la query sui progenitori - Errore"), query.lastError().text());
        return m_personeArray;
    }
    // ///////////////////////////////////////////////////////
    while (query.next())
    {
        riga = 0;
        GestDbase::Persona p;
        mappaPersonaDaQuery(p, query);
        QString codice = query.value("Codice").toString();
        p.m_isGhost = false;
        p.m_codice = codice;
        p.m_idscena = codice.toInt();
        retrieveElement2(codice, riga, colonnaIniziale, colonnaFinale, codice_Ana); // >> cerca partner
        p.m_riga = riga * (HEIGHT_ELEMENT + SPACE_ROWS);
        p.m_colonna = colonnaIniziale;    // la colonna e' uguale alla colonna iniziale; questo significa che di ritorno dalla funzione
                                           // retrieveElement2 deve sempre tornare la colonna del precursore !!!
        m_personeArray.append(p);
        colonnaIniziale = colonnaFinale + SPACE_OTHERS;   // la retrieveElement2 deve tornare la colonna finale, la colonna piu' a dx utilizzata,
                                                           // da cui si comincera' per il precursore successivo
        colonnaFinale = colonnaIniziale + WIDTH_ELEMENT;  // la colonna finale
        m_personeHash.insert(p.m_codice.toInt(), p);
    }
    query.clear();
    return m_personeArray;
}

void AlberoLayoutEngine::retrieveElement2(QString CodiceDiscendente, int &riga, int &colonnaIniziale,
                                          int &colonnaFinale, QString codice_Ana)
{
    bool primoPartner = true;
    int colonnaMoglie;
    QSqlQuery query(QSqlDatabase::database(m_connectionName));
    query.prepare("SELECT a.*, m.is_ghost AS valore_ghost, m.CodiceMarito, m.CodiceMoglie "
                  "FROM anagrafica a "
                  "JOIN matrimoni m ON ((a.Codice = m.CodiceMoglie AND m.CodiceMarito = :id) "
                  "                  OR (a.Codice = m.CodiceMarito AND m.CodiceMoglie = :id)) "
                  "WHERE (a.Codice_ana = :ana " // Caso 1: appartiene allo stesso albero
                  "   OR m.is_ghost > 0) "      // Caso 2: il partner e' ghost
                  "ORDER BY substr(m.DataMatrimonio, 7, 4)");
    query.bindValue(":id", CodiceDiscendente);
    query.bindValue(":ana", codice_Ana);
    query.exec();
    if (!query.isActive())
    {
        dialog_chiedi2(QObject::tr("Non funziona la query sui partner - Errore"), query.lastError().text());
        return;
    }
    while (query.next())
    {
        GestDbase::Persona p;
        QString CodicePartner = query.value("Codice").toString();

        int idPartner = CodicePartner.toInt();
        int tipoGhost = query.value("valore_ghost").toInt();
        bool visualizzaComeGhost = false;
        bool bloccaFigliQui = false;
        if (tipoGhost > 0)
        {
            visualizzaComeGhost = true;
            // Recuperiamo i codici reali di Marito e Moglie dal record del matrimonio
            QString idMaritoTabella = query.value("CodiceMarito").toString();
            QString idMoglieTabella = query.value("CodiceMoglie").toString();
            if (tipoGhost == 1 && CodiceDiscendente == idMaritoTabella) // i figli vanno visualizzati sotto la moglie
                bloccaFigliQui = true;
            else if (tipoGhost == 2 && CodiceDiscendente == idMoglieTabella) // i figli vanno visualizzati sotto il marito
                bloccaFigliQui = true;     // Se Partner1 e' il marito (ed e' ghost), blocca
        }
        if (primoPartner)
        {
            colonnaMoglie = colonnaFinale + SPACE_PARTNERS;             // la colonna del primo partner e' uguale alla width + 20 dell'antenato
            colonnaFinale = colonnaMoglie + WIDTH_ELEMENT;              // la colonna finale e' uguale alla colonna iniziale piu' la width
            mappaPersonaDaQuery(p, query);
            p.m_codice = query.value("Codice").toString();
            if (visualizzaComeGhost)
            {
                p.m_isGhost = true;
                p.m_idscena = idPartner + 1000000;
            }
            else
            {
                p.m_isGhost = false;
                p.m_idscena = idPartner;
            }
            m_relazioniArray.append({CodiceDiscendente.toInt(), p.m_idscena, 0});
            p.m_riga = riga * (HEIGHT_ELEMENT + SPACE_ROWS);
            int temp = p.m_idscena;
            if (!bloccaFigliQui)
                retrieveElement3(CodiceDiscendente, CodicePartner, riga, colonnaIniziale, colonnaFinale, codice_Ana, temp);

            if (colonnaFinale <= colonnaMoglie + WIDTH_ELEMENT)         // se c'e' un solo figlio non sposato, quindi la colonna finale e' inferiore a
            {                                                          // quella dell'antenato piu' il partner
                p.m_colonna = colonnaMoglie;                           // la colonna e' uguale alla colonnaMoglie
                colonnaFinale = colonnaMoglie + WIDTH_ELEMENT;         // la colonna finale e' uguale alla colonna iniziale + width
            }
            else                                                       // se invece le colonne si sono allargate
            {
                p.m_colonna = (colonnaIniziale + (colonnaFinale - colonnaIniziale) / 2 + (SPACE_PARTNERS / 2)); // la colonna iniziale del partner e' uguale
                colonnaIniziale = p.m_colonna - WIDTH_ELEMENT - SPACE_PARTNERS;
            }
            primoPartner = false;
        }
        else
        {
            colonnaMoglie = colonnaFinale + SPACE_PARTNERS;
            colonnaFinale = colonnaMoglie + WIDTH_ELEMENT;
            mappaPersonaDaQuery(p, query);
            p.m_codice = query.value("Codice").toString();
            if (visualizzaComeGhost)
            {
                p.m_isGhost = true;
                p.m_idscena = idPartner + 1000000;
            }
            else
            {
                p.m_isGhost = false;
                p.m_idscena = idPartner;
            }
            m_relazioniArray.append({CodiceDiscendente.toInt(), p.m_idscena, 0});
            p.m_riga = riga * (HEIGHT_ELEMENT + SPACE_ROWS);
            int temp = p.m_idscena;
            if (!bloccaFigliQui)
                retrieveElement3(CodiceDiscendente, CodicePartner, riga, colonnaMoglie, colonnaFinale, codice_Ana, temp);
            if (colonnaFinale <= colonnaMoglie + WIDTH_ELEMENT)
            {
                p.m_colonna = colonnaMoglie;
                colonnaFinale = colonnaMoglie + WIDTH_ELEMENT;
            }
            else
            {
                p.m_colonna = colonnaMoglie + (colonnaFinale - colonnaMoglie) / 2 - 70;
            }
        }
        m_personeArray.append(p);
        m_personeHash.insert(p.m_codice.toInt(), p);
    }
    query.clear();
    return;
}

void AlberoLayoutEngine::retrieveElement3(QString CodicePartner1, QString CodicePartner2, int &riga,
                                          int &colonnaIniziale, int &colonnaFinale, QString codiceana, int temp)
{
    riga++;
    bool primoFiglio = true;
    int colonnaFiglio;
    QSqlQuery query(QSqlDatabase::database(m_connectionName));
    query.prepare("SELECT * FROM anagrafica WHERE ((Codice_padre = :p1 AND Codice_madre = :p2) OR (Codice_padre = :p2 AND Codice_madre = :p1)) AND (Codice_ana = :ana OR Collaterale = :ana) ORDER BY substr(Nascita_data, 7, 4)");
    query.bindValue(":p1", CodicePartner1.toInt());
    query.bindValue(":p2", CodicePartner2.toInt());
    query.bindValue(":ana", codiceana.toInt());
    query.exec();
    if (!query.isActive())
    {
        dialog_chiedi2(QObject::tr("Non funziona la query sui figli - Errore"), query.lastError().text());
        return;
    }
    while (query.next())
    {
        int idFiglio = query.value("Codice").toInt();
        if (primoFiglio)
        {
            primoFiglio = false;
            colonnaFiglio = colonnaIniziale;
            colonnaFinale = colonnaFiglio + WIDTH_ELEMENT;
        }
        else
        {
            colonnaFiglio = colonnaFinale + SPACE_SIBLINGS;
            colonnaFinale = colonnaFiglio + WIDTH_ELEMENT;
        }
        GestDbase::Persona p;
        QString CodiceFiglio = query.value("Codice").toString();
        p.m_codice = CodiceFiglio;
        p.m_idscena = idFiglio;
        p.m_isGhost = false;
        mappaPersonaDaQuery(p, query);
        m_relazioniArray.append({CodicePartner1.toInt(), temp, idFiglio});
        p.m_riga = riga * (HEIGHT_ELEMENT + SPACE_ROWS);
        retrieveElement2(CodiceFiglio, riga, colonnaFiglio, colonnaFinale, codiceana);
        p.m_colonna = colonnaFiglio;
        m_personeArray.append(p);
        m_personeHash.insert(p.m_codice.toInt(), p);
    }
    query.clear();
    riga--;
    return;
}

void AlberoLayoutEngine::mappaPersonaDaQuery(GestDbase::Persona &p, const QSqlQuery &query)
{
    // Campi anagrafici base
    p.m_cognome = query.value("Cognome").toString();
    p.m_nome = query.value("Nome").toString();
    p.m_sesso = query.value("Sesso").toString();
    // Gestione dei campi vuoti (Luogo)
    p.m_luogodinascita = query.value("Nascita_Luogo").toString().isEmpty() ? "-" : query.value("Nascita_Luogo").toString();
    p.m_luogodimorte = query.value("Morte_Luogo").toString().isEmpty() ? "-" : query.value("Morte_Luogo").toString();
    // Date e Codici
    p.m_datadinascita = query.value("Nascita_Data").toString();
    p.m_datadimorte = query.value("Morte_Data").toString();
    p.m_codicepadre = query.value("Codice_padre").toInt();
    p.m_codicemadre = query.value("Codice_madre").toInt();
    p.m_codiceana = query.value("Codice_ana").toInt();
    p.m_collaterale = query.value("Collaterale").toInt();
    p.m_partner = query.value("Partner").toInt();
}

QStringList AlberoLayoutEngine::retrieveTableParents(const QString &codice_Ana, const QString &codiceFiglio)
{
    QStringList coniuge = {};
    QSqlQuery query(QSqlDatabase::database(m_connectionName));

    query.prepare("SELECT m.CodiceMarito, a_marito.Cognome AS CognomeMarito, a_marito.Nome AS NomeMarito,"
                " a_marito.Nascita_data AS NascitaMarito, m.CodiceMoglie, a_moglie.Cognome AS CognomeMoglie,"
                " a_moglie.Nome AS NomeMoglie, a_moglie.Nascita_data AS NascitaMoglie FROM matrimoni m "
                "LEFT JOIN anagrafica a_marito ON m.CodiceMarito = a_marito.Codice "
                "LEFT JOIN anagrafica a_moglie ON m.CodiceMoglie = a_moglie.Codice "
                "WHERE (a_marito.Codice_ana=:codiceana OR a_moglie.Codice_ana=:codiceana) "
                "AND m.CodiceMarito != :codice AND m.CodiceMoglie != :codice "
                "ORDER BY a_marito.Cognome,a_marito.Nome");
    query.bindValue(":codiceana", codice_Ana);
    query.bindValue(":codice", codiceFiglio);
    query.exec();
    if (!query.isActive())
    {
        dialog_chiedi2(QObject::tr("Non riesco a leggere le anagrafiche dei mariti"), query.lastError().text());
        return coniuge;
    }
    while (query.next())
    {
        coniuge << query.value(0).toString() + " " + query.value(1).toString() + " " + query.value(2).toString() + " " + query.value(3).toString();
        coniuge << query.value(4).toString() + " " + query.value(5).toString() + " " + query.value(6).toString() + " " + query.value(7).toString();
    }
    query.clear();
    return coniuge;
}
