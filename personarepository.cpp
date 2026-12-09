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
#include "personarepository.h"
#include "constants.h"
#include <QtSql/QSqlDatabase>
#include <QtSql/QSqlQuery>
#include <QtSql/QSqlError>
#include <QtSql/QSqlRecord>
#include <QMessageBox>

PersonaRepository::PersonaRepository(const QString &connectionName)
    : m_connectionName(connectionName)
{
}

QStringList PersonaRepository::get_anagrafica(QString Codice, int modo)
{
    QStringList dati_anagrafici;
    QSqlQuery query(QSqlDatabase::database(m_connectionName));
    if (modo==0)
        query.prepare("SELECT * FROM anagrafica WHERE Codice=:codice");
    else if (modo==1)
        query.prepare("SELECT Codice,Cognome,Nome,Nascita_data,Nascita_luogo,Morte_Data,Morte_Luogo,Sesso FROM anagrafica where Codice=:codice");
    query.bindValue(":codice",Codice);
    query.exec();
    QSqlRecord rec=query.record();
    if (!query.isActive())
    {
        dialog_chiedi2(QObject::tr("Errore nella lettura dell'anagrafica"), query.lastError().text());
        return(dati_anagrafici);
    }
    if (modo==0)
    {
        // Fase 10 refactoring: risolviamo ogni colonna per NOME (non per
        // posizione fisica in tabella), nell'ordine fisso descritto
        // dall'enum AnagCol (gestdbase.h). Prima si scorreva semplicemente
        // rec.count() nell'ordine in cui "SELECT *" le restituiva, cioe'
        // l'ordine del CREATE TABLE: i chiamanti (aggiungi_persona.cpp,
        // getListAncestors qui sotto, relazione2.cpp, finestragrafica.cpp)
        // leggevano quegli indici a memoria (dati[15], dati[19], ...) senza
        // alcuna garanzia che restassero corretti se lo schema fisico della
        // tabella fosse cambiato. Con la risoluzione per nome, gli indici
        // AnagCol_* restano validi indipendentemente dall'ordine fisico
        // delle colonne in "anagrafica".
        static const char * const colonneInOrdine[] = {
            "Codice", "Cognome", "Nome", "Sesso", "Note",
            "Nascita_Data", "Nascita_Luogo", "Nascita_Provincia", "Nascita_Nazione", "Nascita_Note",
            "Morte_Data", "Morte_Luogo", "Morte_Provincia", "Morte_Nazione", "Morte_Note",
            "Codice_padre", "Codice_madre", "Codice_ana", "Collaterale", "Partner"
        };
        while (query.next())
        {
            for (const char *nomeColonna : colonneInOrdine)
            {
                int idx = rec.indexOf(nomeColonna);
                // idx<0 non dovrebbe mai capitare (colonne dello schema
                // corrente): per sicurezza, campo vuoto invece di un crash
                // o di un disallineamento silenzioso degli indici successivi.
                dati_anagrafici << (idx >= 0 ? query.value(idx).toString() : QString());
            }
        }
    }
    else
    {
        while (query.next())
        {
            for (int i=0;i<rec.count();i++)
                dati_anagrafici << query.value(i).toString();
        }
    }
    query.clear();
    return(dati_anagrafici);
}

QString PersonaRepository::search_code(int table)
{
    QSqlQuery query(QSqlDatabase::database(m_connectionName));
    int codice;
    if (table==0)   // cerca il codice piu' alto < 10000
        query.exec("SELECT COUNT(codice),MAX(codice) FROM anagrafica WHERE codice<'10000'");
    else if (table==1)  // cerca il codice piu' alto >=10000
        query.exec("SELECT COUNT(codice),MAX(codice) FROM anagrafica WHERE codice>='10000'");
    if (!query.isActive())
    {
        dialog_chiedi2(QObject::tr("Non riesco a leggere l'id pi\u00F9 alto della tabella anagrafica"),query.lastError().text());
        // ATTENZIONE: deve essere la STRINGA "0", non l'intero 0. Un intero 0
        // passato al costruttore implicito di QString produce una QString
        // VUOTA (""), non "0": i chiamanti (es. Aggiungi_persona) controllano
        // l'errore con "if (Codice==\"0\") return;", quindi con il vecchio
        // "return 0;" quel controllo non scattava MAI in caso di fallimento
        // della query, e si proseguiva con un codice vuoto.
        return "0";
    }
    query.next();
    if (table==0)   // il codice deve essere inferiore a 10000
    {
        if (query.value(0).toInt()==0)
            codice =1;
        else
            codice=query.value(1).toInt()+1;
    }
    else        // il codice e' superiore o uguale a 10000
    {
        if (query.value(0).toInt()==0)
            codice =10001;
        else
            codice=query.value(1).toInt()+1;
    }
    query.clear();
    return QString::number(codice);
}

void PersonaRepository::delete_item(QString Codice)
{
    QSqlDatabase db = QSqlDatabase::database(m_connectionName);
    db.transaction(); // Usa una transazione per eliminazioni multiple
    QSqlQuery query(db);

    // Uso di bindValue per prevenire SQL Injection
    query.prepare("DELETE FROM anagrafica WHERE Codice = :cod");
    query.bindValue(":cod", Codice);
    query.exec();
    query.clear();

    query.prepare("DELETE FROM matrimoni WHERE (CodiceMarito = :cod OR CodiceMoglie = :cod)");
    query.bindValue(":cod", Codice);
    query.exec();
    query.clear();

    query.prepare("DELETE FROM documenti WHERE Codice = :cod");
    query.bindValue(":cod", Codice);
    query.exec();
    query.clear();

    query.prepare("DELETE FROM lavoro WHERE Codice = :cod");
    query.bindValue(":cod", Codice);
    query.exec();
    query.clear();

    query.prepare("DELETE FROM residenza WHERE Codice= :cod");
    query.bindValue(":cod", Codice);
    query.exec();
    query.clear();

    db.commit();
    return;
}

QStringList PersonaRepository::get_list_items()
{
    QSqlQuery query(QSqlDatabase::database(m_connectionName));
    QStringList elementi;
    query.exec("SELECT Codice,Cognome,Nome,Nascita_data FROM anagrafica ORDER BY Cognome,Nome,Nascita_data");
    if (!query.isActive())
    {
        dialog_chiedi2(QObject::tr("Non riesco a leggere i dati delle anagrafiche"),query.lastError().text());
        elementi.append("");
        return elementi;
    }
    while (query.next())
        elementi.append(query.value(0).toString()+" - "+query.value(1).toString()+" "+query.value(2).toString()+" - "+query.value(3).toString());
    query.clear();
    return elementi;
}

QStringList PersonaRepository::get_list_data_empty()
{
    QSqlQuery query(QSqlDatabase::database(m_connectionName));
    QStringList elementi;
    QString queryString = R"(WITH MatrimoniNumerati AS
    (
    SELECT
        a.Codice AS PersonaID,
        m.DataMatrimonio,
        m.LuogoMatrimonio,
        ROW_NUMBER() OVER (
            PARTITION BY a.Codice
            ORDER BY m.DataMatrimonio ASC
        ) as Posizione
    FROM anagrafica a
    INNER JOIN matrimoni m ON (a.Codice = m.CodiceMarito OR a.Codice = m.CodiceMoglie)
    WHERE m.is_ghost = 0
    )
    SELECT
    a.Codice,
    a.Cognome,
    a.Nome,
    a.Nascita_Data,
    a.Nascita_Luogo,
    a.Morte_Data,
    a.Morte_Luogo,

    -- Logica per il Primo Matrimonio
    CASE
        WHEN m1.PersonaID IS NOT NULL AND (m1.LuogoMatrimonio IS NULL OR m1.LuogoMatrimonio = '') THEN 'X'
        ELSE m1.LuogoMatrimonio
    END AS Luogo_Primo_Matrimonio,
    CASE
        WHEN m1.PersonaID IS NOT NULL AND (m1.DataMatrimonio IS NULL OR m1.DataMatrimonio = '' OR m1.DataMatrimonio = '//') THEN 'X'
        ELSE m1.DataMatrimonio
    END AS Data_Matr1,

    -- Logica per il Secondo Matrimonio
    CASE
        WHEN m2.PersonaID IS NOT NULL AND (m2.LuogoMatrimonio IS NULL OR m2.LuogoMatrimonio = '') THEN 'X'
        ELSE m2.LuogoMatrimonio
    END AS Luogo_Secondo_Matrimonio,
    CASE
        WHEN m2.PersonaID IS NOT NULL AND (m2.DataMatrimonio IS NULL OR m2.DataMatrimonio = ''  OR m2.DataMatrimonio = '//') THEN 'X'
        ELSE m2.DataMatrimonio
    END AS Data_Matr2
    FROM anagrafica a
    LEFT JOIN MatrimoniNumerati m1 ON a.Codice = m1.PersonaID AND m1.Posizione = 1
    LEFT JOIN MatrimoniNumerati m2 ON a.Codice = m2.PersonaID AND m2.Posizione = 2
    ORDER BY a.Cognome, a.Nome, a.Nascita_Data;)";
    query.exec(queryString);
    if (!query.isActive())
    {
        dialog_chiedi2(QObject::tr("Non riesco a leggere i dati mancanti"),query.lastError().text());
        elementi.append("");
        return elementi;
    }
    while (query.next())
        elementi.append(query.value(0).toString()+";"+query.value(1).toString()+";"+query.value(2).toString()+";"+query.value(3).toString()+";"+query.value(4).toString()+";"+query.value(5).toString()+";"+query.value(6).toString()+";"+query.value(7).toString()+";"+query.value(8).toString()+";"+query.value(9).toString()+";"+query.value(10).toString());
    query.clear();
    return elementi;
}

QString PersonaRepository::check_code_coll(QString codice)
{
    // La query originale interrogava una tabella "collaterali" che non
    // esiste in nessuna versione dello schema (vedi GestDbase::create_db():
    // le uniche tabelle create sono anagrafica, matrimoni, residenza,
    // lavoro, documenti, foto). La query falliva quindi SEMPRE e
    // silenziosamente (query.isActive()==false), e la funzione tornava
    // sempre "0", anche quando esisteva davvero un albero collaterale.
    //
    // Il dato "chi e' la persona ponte/radice dell'albero collaterale
    // codice_ana" e' in realta' gia' nella tabella anagrafica: e' la
    // persona il cui campo Collaterale == codice_ana (impostato da
    // set_coll()). Stessa condizione gia' usata in
    // get_persona_by_collaterale(), qui con un semplice bind parametrico al
    // posto della concatenazione di stringhe.
    QSqlQuery query(QSqlDatabase::database(m_connectionName));
    query.prepare("SELECT Codice FROM anagrafica WHERE Collaterale = :codice");
    query.bindValue(":codice", codice);

    if (!query.exec() || !query.next())
        return "0";

    return query.value(0).toString();
}

QList<Antenato> PersonaRepository::getListAncestors(QString Codice,QString codice_Ana)
{
    QString codicePadre, codiceMadre;
    QStringList datiPersona1, datiPersona2;
    QList<Antenato> ancestors;
    datiPersona1=get_anagrafica(Codice,0);
    int i = 1;
    QString tipo;
    if (datiPersona1[AnagCol_Partner] == "0")
    {
        // Persona 1 e' il discendente (D)
        ancestors.append({datiPersona1[AnagCol_Cognome] + " " + datiPersona1[AnagCol_Nome] + " - " + datiPersona1[AnagCol_NascitaData], i, "D"});
        codicePadre = datiPersona1[AnagCol_CodicePadre];
        codiceMadre = datiPersona1[AnagCol_CodiceMadre];
    }
    else
    {
        // Se non corrisponde alla condizione, lo trattiamo come Partner (P)
        ancestors.append({datiPersona1[AnagCol_Cognome] + " " + datiPersona1[AnagCol_Nome] + " - " + datiPersona1[AnagCol_NascitaData], i, "P"});
        QStringList localPartners = getPartner(Codice, codice_Ana);
        if (!localPartners.isEmpty())
        {
            datiPersona1 = get_anagrafica(localPartners[0], 0);
            ancestors.append({datiPersona1[AnagCol_Cognome] + " " + datiPersona1[AnagCol_Nome] + " - " + datiPersona1[AnagCol_NascitaData], i, "D"});
            codicePadre = datiPersona1[AnagCol_CodicePadre];
            codiceMadre = datiPersona1[AnagCol_CodiceMadre];
        }
    }
    while (true)
    {
        // Se entrambi i codici sono "0" o vuoti, ci fermiamo SUBITO prima di interrogare il database
        if ((codicePadre == "0" || codicePadre.isEmpty()) && (codiceMadre == "0" || codiceMadre.isEmpty()))
            break;
        i++;
        datiPersona1=get_anagrafica(codicePadre,0);
        datiPersona2=get_anagrafica(codiceMadre,0);
        if (datiPersona1[AnagCol_Partner]=="0")
        {
            ancestors.append({datiPersona1[AnagCol_Cognome] + " " + datiPersona1[AnagCol_Nome] + " - " + datiPersona1[AnagCol_NascitaData], i, "D"});
            ancestors.append({datiPersona2[AnagCol_Cognome] + " " + datiPersona2[AnagCol_Nome] + " - " + datiPersona2[AnagCol_NascitaData], i, "P"});
            codicePadre = datiPersona1[AnagCol_CodicePadre];
            codiceMadre = datiPersona1[AnagCol_CodiceMadre];
        }
        else if (datiPersona2[AnagCol_Partner]=="0")
        {
            ancestors.append({datiPersona2[AnagCol_Cognome] + " " + datiPersona2[AnagCol_Nome] + " - " + datiPersona2[AnagCol_NascitaData], i, "D"});
            ancestors.append({datiPersona1[AnagCol_Cognome] + " " + datiPersona1[AnagCol_Nome] + " - " + datiPersona1[AnagCol_NascitaData], i, "P"});
            codicePadre = datiPersona2[AnagCol_CodicePadre];
            codiceMadre = datiPersona2[AnagCol_CodiceMadre];
        }
    }
    return ancestors;
}

QStringList PersonaRepository::getPartner(QString Codice, QString codice_Ana)
{
    QStringList risultati;
    QSqlQuery query(QSqlDatabase::database(m_connectionName));
    query.prepare("SELECT "
                  "  CASE "
                  "    WHEN m.CodiceMarito = :codice THEN m.CodiceMoglie "
                  "    ELSE m.CodiceMarito "
                  "  END AS CodiceConiuge "
                  "FROM matrimoni m "
                  "LEFT JOIN anagrafica a_marito ON m.CodiceMarito = a_marito.Codice "
                  "LEFT JOIN anagrafica a_moglie ON m.CodiceMoglie = a_moglie.Codice "
                  "WHERE (a_marito.Codice_ana = :codiceana OR a_moglie.Codice_ana = :codiceana) "
                  "  AND (m.CodiceMarito = :codice OR m.CodiceMoglie = :codice)");
    query.bindValue(":codiceana",codice_Ana);
    query.bindValue(":codice",Codice);
    query.exec();
    if (!query.isActive())
    {
        dialog_chiedi2(QObject::tr("Non riesco ad aggiornare i dati dei genitori!"),query.lastError().text());
        query.clear();
        return risultati;
    }
    query.next();
    risultati << query.value(0).toString() << query.value(1).toString() << query.value(2).toString() << query.value(3).toString() << query.value(4).toString() << query.value(5).toString() << query.value(6).toString()+" "+query.value(7).toString();
    query.clear();
    return risultati;
}

void PersonaRepository::set_coll(QString Codice)
{
    QSqlQuery query(QSqlDatabase::database(m_connectionName));
    query.prepare("UPDATE anagrafica SET Collaterale=:codice WHERE Codice=:codice");
    query.bindValue(":codice",Codice);
    query.exec();
    if (!query.isActive())
    {
        dialog_chiedi2(QObject::tr("Non riesco ad aggiornare i dati dei genitori!"),query.lastError().text());
        query.clear();
        return;
    }
    query.clear();
}

QStringList PersonaRepository::find_items(QString cognomeCerca, QString nomeCerca, QString annoCerca)
{
    QStringList risultati;
    QSqlQuery query(QSqlDatabase::database(m_connectionName));
    // 1. Base della query
    QString sql = "SELECT Codice, Cognome, Nome, Nascita_Data, Codice_ana FROM anagrafica WHERE 1=1";
    // 2. Aggiunta dinamica delle clausole se i parametri non sono vuoti
    if (!cognomeCerca.isEmpty()) {
        sql += " AND Cognome LIKE :cognome";
    }
    if (!nomeCerca.isEmpty()) {
        sql += " AND Nome LIKE :nome";
    }
    if (!annoCerca.isEmpty()) {
        // Cerca l'anno all'interno della stringa della data (es. "1980")
        sql += " AND Nascita_Data LIKE :anno";
    }
    // 3. Ordinamento
    sql += " ORDER BY Cognome, Nome, SUBSTR(Nascita_Data, -4)";
    query.prepare(sql);
    // 4. Binding dei valori (solo se sono stati aggiunti alla query)
    if (!cognomeCerca.isEmpty())
    {
        query.bindValue(":cognome", "%" + cognomeCerca + "%");
    }
    if (!nomeCerca.isEmpty())
    {
        query.bindValue(":nome", "%" + nomeCerca + "%");
    }
    if (!annoCerca.isEmpty())
    {
        query.bindValue(":anno", "%" + annoCerca + "%");
    }
    if (!query.exec())
    {
        dialog_chiedi2(QObject::tr("Non riesco ad effettuare la query per la ricerca!"),query.lastError().text());
        return risultati;
    }
    while (query.next())
    {
        risultati.append(query.value(0).toString()+" - "+query.value(1).toString()+" "+query.value(2).toString()+" - "+query.value(3).toString()+" - "+query.value(4).toString());
    }
    query.clear();
    return risultati;
}

QStringList PersonaRepository::get_persone(QString sessoPartner2)
{
    QStringList risultati;
    QSqlQuery query(QSqlDatabase::database(m_connectionName));
    query.prepare("SELECT Codice, Cognome, Nome, Nascita_Data FROM anagrafica WHERE Sesso=:sex ORDER by Cognome, Nome, SUBSTR(Nascita_Data,-4)");
    query.bindValue(":sex", sessoPartner2);
    query.exec();
    if (!query.isActive())
    {
        dialog_chiedi2("Non riesco ad effettuare la query per la ricerca!",query.lastError().text());
        query.clear();
        return risultati;
    }
    while (query.next())
    {
        risultati.append(query.value(0).toString()+" - "+query.value(1).toString()+" - "+query.value(2).toString()+" - "+query.value(3).toString());
    }
    query.clear();
    return risultati;
}

GestDbase::Persona PersonaRepository::get_persona(QString codice)
{
    GestDbase::Persona p;
    QSqlDatabase db = QSqlDatabase::database(m_connectionName);
    QSqlQuery query(db);

    query.prepare("SELECT Codice, Nome, Cognome, Sesso, Nascita_Data, Nascita_Luogo, Morte_Luogo, Morte_Data, Codice_padre, Codice_madre, "
                  "Codice_ana, Collaterale, Partner "
                  "FROM anagrafica WHERE Codice = :cod");
    query.bindValue(":cod", codice);

    if (query.exec() && query.next()) {
        p.m_codice = query.value("Codice").toString();
        p.m_nome = query.value("Nome").toString();
        p.m_cognome = query.value("Cognome").toString();
        p.m_sesso = query.value("Sesso").toString();
        p.m_datadinascita = query.value("Nascita_Data").toString();
        p.m_luogodinascita = query.value("Nascita_Luogo").toString();
        p.m_luogodimorte = query.value("Morte_Luogo").toString();
        p.m_datadimorte = query.value("Morte_Data").toString();
        p.m_codicepadre = query.value("Codice_padre").toInt();
        p.m_codicemadre = query.value("Codice_madre").toInt();
        p.m_codiceana = query.value("Codice_ana").toInt();
        p.m_collaterale = query.value("Collaterale").toInt();
        p.m_partner = query.value("Partner").toInt();
    }

    return p;
}

bool PersonaRepository::salvaAnagrafica(const QString &codice, const QMap<QString, QString> &datiAnag,
                                        const QString &lavoro, const QString &residenza, const QString &foto)
{
    QSqlQuery query(QSqlDatabase::database(m_connectionName));

    // 1. Salvataggio Anagrafica (usando la logica esistente o una query UPDATE)
    query.prepare("SELECT Codice FROM anagrafica WHERE Codice = :cod");
    query.bindValue(":cod", codice);
    query.exec();

    if (query.next())
    {
        // Esiste -> UPDATE
        query.prepare("UPDATE anagrafica SET Nome=:nom, Cognome=:cog, Sesso=:sex, Note=:not, "
                      "Nascita_Data=:dn, Nascita_Luogo=:ln, Nascita_Provincia=:pn, Nascita_Nazione=:nn, Nascita_Note=:nnot, "
                      "Morte_Data=:dm, Morte_Luogo=:lm, Morte_Provincia=:pm, Morte_Nazione=:nm, Morte_Note=:mnot, "
                      "Codice_padre=:cpad, Codice_madre=:cmad, Codice_ana=:cana, Collaterale=:coll, Partner=:part "
                      " WHERE Codice=:cod");
    }
    else
    {
        // Non esiste -> INSERT
        query.prepare("INSERT INTO anagrafica (Codice, Nome, Cognome, Sesso, Note, "
                      "Nascita_Data, Nascita_Luogo, Nascita_Provincia, Nascita_Nazione, Nascita_Note, "
                      "Morte_Data, Morte_Luogo, Morte_Provincia, Morte_Nazione, Morte_Note, "
                      "Codice_padre, Codice_madre, Codice_ana, Collaterale, Partner) "
                      "VALUES (:cod, :nom, :cog, :sex, :not, :dn, :ln, :pn, :nn, :nnot, :dm, :lm, :pm, :nm, "
                      ":mnot, :cpad, :cmad, :cana, :coll, :part)");
    }
    // 2. Binding dei valori (uguale per entrambi i casi)
    query.bindValue(":cod",  codice);
    query.bindValue(":nom",  datiAnag["nome"]);
    query.bindValue(":cog",  datiAnag["cognome"]);
    query.bindValue(":sex",  datiAnag["sesso"]);
    query.bindValue(":not",  datiAnag["note"]);
    query.bindValue(":dn",   datiAnag["dnasc"]);
    query.bindValue(":ln",   datiAnag["lnasc"]);
    query.bindValue(":pn",   datiAnag["pnasc"]);
    query.bindValue(":nn",   datiAnag["nnasc"]);
    query.bindValue(":nnot", datiAnag["notenasc"]);
    query.bindValue(":dm",   datiAnag["dmort"]);
    query.bindValue(":lm",   datiAnag["lmort"]);
    query.bindValue(":pm",   datiAnag["pmort"]);
    query.bindValue(":nm",   datiAnag["nmort"]);
    query.bindValue(":mnot", datiAnag["notemort"]);
    query.bindValue(":coll", datiAnag["collat"]);
    query.bindValue(":cpad", datiAnag["cpadre"]);
    query.bindValue(":cmad", datiAnag["cmadre"]);
    query.bindValue(":cana", datiAnag["cana"]);
    query.bindValue(":part", datiAnag["partner"]);
    bool ok=query.exec();

    // 2. Salvataggio Residenza (senza controllare se e' cambiata)
    if (!residenza.isEmpty())
    {
        if (ok)
        {
            query.prepare("INSERT OR REPLACE INTO residenza (Codice, Residenza) VALUES (:cod, :val)");
            query.bindValue(":cod", codice);
            query.bindValue(":val", residenza);
            ok = query.exec();
        }
    }
    // 3. Salvataggio Lavoro
    if (!lavoro.isEmpty())
    {
        if (ok)
        {
            query.prepare("INSERT OR REPLACE INTO lavoro (Codice, Lavoro) VALUES (:cod, :val)");
            query.bindValue(":cod", codice);
            query.bindValue(":val", lavoro);
            ok = query.exec();
        }
    }
    // 4. Salvataggio Foto
    if (!foto.isEmpty())
    {
        if (ok)
        {
            query.prepare("INSERT OR REPLACE INTO foto (Codice, Nome_file) VALUES (:cod, :val)");
            query.bindValue(":cod", codice);
            query.bindValue(":val", foto);
            ok = query.exec();
        }
    }
    return ok;
}

bool PersonaRepository::salvaDocumenti(const QString &codice, const QList<QStringList> &listaDoc)
{
    if (listaDoc.isEmpty())
        return true; // niente da fare, non e' un errore

    QSqlQuery query(QSqlDatabase::database(m_connectionName));
    query.prepare("DELETE FROM documenti WHERE Codice = ?");
    query.addBindValue(codice);
    bool ok = query.exec();
    if (ok)
    {
        for (const QStringList &doc : listaDoc)
        {
            query.prepare("INSERT INTO documenti (Codice, Tipo_documento, Nome_file, URL) VALUES (?, ?, ?, ?)");
            query.addBindValue(codice);
            query.addBindValue(doc.at(0)); // Tipo
            query.addBindValue(doc.at(1)); // Nome File
            query.addBindValue(doc.at(2)); // URL
            if (!query.exec())
            {
                ok = false;
                break;
            }
        }
    }
    return ok;
}

bool PersonaRepository::salvaMatrimoni(const QString &codice, const QList<QStringList> &dati_matrimoni)
{
    if (dati_matrimoni.isEmpty())
        return true; // niente da fare, non e' un errore

    QSqlQuery query(QSqlDatabase::database(m_connectionName));
    query.prepare("DELETE FROM matrimoni WHERE CodiceMarito = :id OR CodiceMoglie = :id");
    query.bindValue(":id", codice);
    bool ok = query.exec();

    if (ok)
    {
        for (const QStringList &mat : dati_matrimoni)
        {
            query.prepare("INSERT INTO matrimoni (CodiceMarito, CodiceMoglie,DataMatrimonio, LuogoMatrimonio, Provincia, Nazione, Note, is_ghost) "
                          "VALUES (?, ?, ?, ?, ?, ?, ?, ?)");
            query.addBindValue(mat.at(0));
            query.addBindValue(mat.at(1));
            query.addBindValue(mat.at(2));
            query.addBindValue(mat.at(3));
            query.addBindValue(mat.at(4));
            query.addBindValue(mat.at(5));
            query.addBindValue(mat.at(6));
            query.addBindValue(mat.at(7));
            if (!query.exec())
            {
                ok = false;
                break;
            }
        }
    }
    return ok;
}

bool PersonaRepository::salva_tutto_persona(const QString & codice,
                         const QMap<QString, QString>& datiAnag,
                         const QList<QStringList>& dati_matrimoni,
                         const QList<QStringList>& listaDoc,
                         const QString& lavoro,
                         const QString& residenza,
                         const QString& foto)
{
    QSqlDatabase db = QSqlDatabase::database(m_connectionName);
    if (!db.transaction())
        return false;

    // Stesso ordine e stessa logica "if (ok)" a cascata dell'originale:
    // ogni passo gira solo se il precedente e' andato a buon fine, e
    // salvaDocumenti/salvaMatrimoni restituiscono true (nessun errore) se
    // la rispettiva lista e' vuota, esattamente come il vecchio
    // "if (!lista.isEmpty()) { if (ok) {...} }".
    bool ok = salvaAnagrafica(codice, datiAnag, lavoro, residenza, foto);
    if (ok)
        ok = salvaDocumenti(codice, listaDoc);
    if (ok)
        ok = salvaMatrimoni(codice, dati_matrimoni);

    if (ok && db.commit())
        return true;
    else
    {
        db.rollback();
        return false;
    }
}

QStringList PersonaRepository::get_persona_by_collaterale(int codiceCollaterale)
{
    QStringList risultato; // Conterra': [0]=Codice, [1]=Anagrafica, [2]=Codiceana

    QSqlQuery query(QSqlDatabase::database(m_connectionName));

    query.prepare("SELECT Codice, Cognome, Nome, Codice_ana FROM anagrafica WHERE Collaterale = ?");
    query.addBindValue(codiceCollaterale);

    if (query.exec())
    {
        if (query.next())
        {
            QString codice = query.value(0).toString();
            QString cognome = query.value(1).toString();
            QString nome = query.value(2).toString();
            QString codiceana = query.value(3).toString();

            // Ricomponiamo l'anagrafica nel formato standard "ID - Cognome Nome"
            QString anagraficaCompleta = codice + " - " + cognome + " " + nome;

            risultato << codice << anagraficaCompleta << codiceana;
        }
    } else
    {
        dialog_chiedi2(QObject::tr("Errore query collaterale"), query.lastError().text());
    }

    return risultato;
}

QString PersonaRepository::getAnagraficaNomeCompleto(const QString &codice)
{
    if (codice.isEmpty() || codice == "0")
        return QString();

    QSqlQuery query(QSqlDatabase::database(m_connectionName));
    query.prepare("SELECT Cognome, Nome FROM anagrafica WHERE Codice = :cod");
    query.bindValue(":cod", codice);

    if (query.exec() && query.next()) {
        QString cognome = query.value("Cognome").toString();
        QString nome = query.value("Nome").toString();
        return QString("%1 %2").arg(cognome, nome).trimmed();
    }
    return QString();
}

QString PersonaRepository::get_generic_datas(const QString &tabella, const QString &colonna, const QString &codice)
{
    QSqlQuery query(QSqlDatabase::database(m_connectionName));
    // Usiamo i segnaposti (:cod) per la massima sicurezza contro SQL Injection
    QString sql = QString("SELECT %1 FROM %2 WHERE Codice = :cod").arg(colonna, tabella);
    query.prepare(sql);
    query.bindValue(":cod", codice);
    if (query.exec() && query.next())
    {
        return query.value(0).toString();
    }
    return ""; // Restituisce stringa vuota se non trova nulla o c'e' un errore
}

void PersonaRepository::save_generic_infos(const QString &tabella, const QString &colonna, const QString &codice, const QString &valore)
{
    QSqlQuery query(QSqlDatabase::database(m_connectionName));
    // Grazie alla PRIMARY KEY, usiamo INSERT OR REPLACE
    QString sql = QString("INSERT OR REPLACE INTO %1 (Codice, %2) VALUES (:cod, :val)").arg(tabella, colonna);

    query.prepare(sql);
    query.bindValue(":cod", codice);
    query.bindValue(":val", valore);

    if (!query.exec()) {
        dialog_chiedi2(QObject::tr("Errore salvataggio ") + tabella, query.lastError().text());
    }
}
