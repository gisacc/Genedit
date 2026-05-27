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
#include "gestdbase.h"
#include "constants.h"
#include <QMessageBox>
#include <QAbstractButton>
#include <QPushButton>
#include <QTreeWidget>
#include <QtSql/QSqlQuery>
#include <QtSql/QSqlError>
#include <QtSql/QSqlRecord>
#include <QFile>
#include <QSet>
#include "constants.h"

GestDbase::GestDbase(QString a)
{
    dbPath=a;
    nome_database=dbPath+"/Genealogia.sql";
}

// Destructor definition
GestDbase::~GestDbase()
{
    close_db();
}

bool GestDbase::check_open_db()
{
    if (! QFile::exists(nome_database))
    {
        QMessageBox mbox;
        mbox.setWindowTitle("database non trovato");
        mbox.setText("Il database Genealogia.sql non \u00E8 stato trovato");
        QAbstractButton* pButtonCreate = mbox.addButton("Crea nuovo database", QMessageBox::YesRole);
        QAbstractButton* pButtonExit=mbox.addButton("Esci da Genedit", QMessageBox::RejectRole);
        mbox.exec();
        if (mbox.clickedButton()==pButtonCreate)    // Stiamo creando un nuovo database
            return create_db();
        else if (mbox.clickedButton()==pButtonExit)
            return false;
        else
            return false;
    }
    else
        return open_db();
    return true;
}

bool GestDbase::open_db()
{
    QSqlDatabase db;
    if (QSqlDatabase::contains(CONNECTION_NAME))
    {
        db=QSqlDatabase::database("CONNECTION_NAME");
    }
    else
    {
        db = QSqlDatabase::addDatabase("QSQLITE", CONNECTION_NAME);
        db.setDatabaseName(nome_database);
    }
    if (! db.open())
    {
        dialog_chiedi2("Errore apertura database!", db.lastError().text());
        return false;
    }
    else
    {
        return true;
    }
}

bool GestDbase::create_db()
{
    QSqlDatabase db;
    if (QSqlDatabase::contains(CONNECTION_NAME))
    {
        db = QSqlDatabase::database(CONNECTION_NAME);
    }
    else
    {
        db = QSqlDatabase::addDatabase("QSQLITE", CONNECTION_NAME);
        db.setDatabaseName(nome_database);
    }
    if (!db.open())
    {
        dialog_chiedi2("Errore", "Impossibile creare il file del database.");
        return false;
    }

    QSqlQuery query(db);

    // 3. Avviamo la transazione per garantire l'integrità
    if (!db.transaction())
    {
        dialog_chiedi2("Errore", "Impossibile avviare la transazione: " + db.lastError().text());
        return false;
    }

    // Usiamo una variabile di controllo per fermarci al primo errore
    bool success = true;

    // --- CREAZIONE TABELLE ---

    if (success)
        success = query.exec("CREATE TABLE IF NOT EXISTS anagrafica (Codice INTEGER PRIMARY KEY, Cognome VARCHAR(40), Nome Varchar(40), "
            "Sesso Varchar(1), Note Varchar(200), Nascita_Data VARCHAR(10), Nascita_Luogo Varchar(40), Nascita_Provincia Varchar(2), "
            "Nascita_Nazione Varchar(10), Nascita_Note Varchar(200),Morte_Data VARCHAR(10), Morte_Luogo Varchar(40), "
            "Morte_Provincia Varchar(2), Morte_Nazione Varchar(10), Morte_Note Varchar(200),Codice_padre INTEGER,Codice_madre INTEGER, "
            "Codice_ana INTEGER, Collaterale INTEGER, Partner INTEGER)");

    if (success)
        success = query.exec("CREATE TABLE IF NOT EXISTS matrimoni (CodiceMarito INTEGER,CodiceMoglie INTEGER,DataMatrimonio Varchar(10),"
            "LuogoMatrimonio Varchar(100), Provincia Varchar(2),Nazione Varchar(10), Note Varchar(200), is_ghost INTEGER DEFAULT 0, "
            "PRIMARY KEY (CodiceMarito, CodiceMoglie))");

    if (success)
        success = query.exec("CREATE TABLE IF NOT EXISTS residenza (Codice INTEGER PRIMARY KEY, Residenza Varchar(10000))");

    if (success)
        success = query.exec("CREATE TABLE IF NOT EXISTS lavoro (Codice INTEGER PRIMARY KEY, Lavoro Varchar(10000))");

    if (success)
        success = query.exec("CREATE TABLE IF NOT EXISTS documenti (Codice INTEGER, ID INTEGER PRIMARY KEY AUTOINCREMENT, "
                " Tipo_documento Varchar(30), Nome_file Varchar(255), URL Varchar(255))");

    if (success)
        success = query.exec("CREATE TABLE IF NOT EXISTS foto (Codice INTEGER PRIMARY KEY, Nome_file VARCHAR(50))");

    if (success)
    {
        if (db.commit())
        {
            return true;
        }
        else
        {
            dialog_chiedi2("Errore", "Errore durante il commit: " + db.lastError().text());
            db.rollback();
            return false;
        }
    }
    else
    {
        // Se siamo qui, almeno una query è fallita
        QString lastError = query.lastError().text();
        db.rollback();
        dialog_chiedi2("Errore Creazione", "Una tabella non \u00E9 stata creata. Rollback eseguito.\nErrore: " + lastError);
        return false;
    }
}

void GestDbase::close_db()
{
    QSqlDatabase::removeDatabase(CONNECTION_NAME);
}

QStringList GestDbase::get_anagrafica(QString Codice,int modo)
{
    QStringList dati_anagrafici;
    QSqlQuery query(QSqlDatabase::database(CONNECTION_NAME));
    if (modo==0)
        query.prepare("SELECT * FROM anagrafica WHERE Codice=:codice");
    else if (modo==1)
        query.prepare("SELECT Codice,Cognome,Nome,Nascita_data,Nascita_luogo,Morte_Data,Morte_Luogo,Sesso FROM anagrafica where Codice=:codice");
    query.bindValue(":codice",Codice);
    query.exec();
    QSqlRecord rec=query.record();
    if (!query.isActive())
    {
        dialog_chiedi2("Errore nella lettura dell'anagrafica", query.lastError().text());
        return(dati_anagrafici);
    }
    while (query.next())
    {
        for (int i=0;i<rec.count();i++)
            dati_anagrafici << query.value(i).toString();
    }
    query.clear();
    return(dati_anagrafici);
}

QString GestDbase::search_code(int table)      // FATTO
{
    QSqlQuery query(QSqlDatabase::database(CONNECTION_NAME));
    int codice;
    if (table==0)   // cerca il codice più alto < 10000
        query.exec("SELECT COUNT(codice),MAX(codice) FROM anagrafica WHERE codice<'10000'");
    else if (table==1)  // cerca il codice più alto >=10000
        query.exec("SELECT COUNT(codice),MAX(codice) FROM anagrafica WHERE codice>='10000'");
    if (!query.isActive())
    {
        dialog_chiedi2("Non riesco a leggere l'id pi\u00F9 alto della tabella anagrafica",query.lastError().text());
        return 0;
    }
    query.next();
    if (table==0)   // il codice deve essere inferiore a 10000
    {
        if (query.value(0).toInt()==0)
            codice =1;
        else
            codice=query.value(1).toInt()+1;
    }
    else        // il codice è superiore o uguale a 10000
    {
        if (query.value(0).toInt()==0)
            codice =10001;
        else
            codice=query.value(1).toInt()+1;
    }
    query.clear();
    return QString::number(codice);
}

void GestDbase::add_parents(QString codice_figlio,QString codice_padre,QString codice_madre) // FATTO
{
    QSqlQuery query(QSqlDatabase::database(CONNECTION_NAME));
//    query.prepare("UPDATE anagrafica SET Codice_padre=:CodicePadre,Codice_madre=:CodiceMadre WHERE Codice=:CodiceFiglio AND Codice_ana=:CodiceAna");
    query.prepare("UPDATE anagrafica SET Codice_padre=:CodicePadre,Codice_madre=:CodiceMadre WHERE Codice=:CodiceFiglio");
//    query.bindValue(":CodiceAna",codiceAna);
    query.bindValue(":CodicePadre",codice_padre);
    query.bindValue(":CodiceMadre",codice_madre);
    query.bindValue(":CodiceFiglio",codice_figlio);
    query.exec();
    if (!query.isActive())
    {
        dialog_chiedi2("Non riesco ad aggiornare i dati dei genitori!",query.lastError().text());
        return;
    }
}

QStringList GestDbase::get_marriage_datas(QString Codice, int tipo, QString codiceAna)
{
    QStringList dati_matrimonio={};
    QSqlQuery query(QSqlDatabase::database(CONNECTION_NAME));
    if (tipo==1)
    {
        query.prepare("SELECT DISTINCT * FROM matrimoni where CodiceMarito=:codice1 OR CodiceMoglie=:codice2");
        query.bindValue(":codice1",Codice);
        query.bindValue(":codice2",Codice);
    }
    else if (tipo==2)
    {
//        query.prepare("SELECT DISTINCT matrimoni.* FROM matrimoni LEFT JOIN anagrafica ON matrimoni.CodiceMarito=anagrafica.Codice OR matrimoni.CodiceMoglie=anagrafica.Codice where Codice_ana=:codiceana AND (CodiceMarito=:codice1 OR CodiceMoglie=:codice2)");
        query.prepare("SELECT DISTINCT m.*, anag_m.Cognome AS CognomeMarito, anag_m.Nome AS NomeMarito, anag_m.Nascita_Data AS DataNascitaMarito, "
                    "anag_f.Cognome AS CognomeMoglie, anag_f.Nome AS NomeMoglie, anag_f.Nascita_Data AS DataNascitaMoglie FROM matrimoni m"
                    " LEFT JOIN anagrafica anag_m ON m.CodiceMarito = anag_m.Codice "
                    " LEFT JOIN anagrafica anag_f ON m.CodiceMoglie = anag_f.Codice "
                    " WHERE (anag_m.Codice_ana = :codiceana OR anag_f.Codice_ana = :codiceana) "
                    " AND (m.CodiceMarito = :codice1 OR m.CodiceMoglie = :codice2)");
        query.bindValue(":codice1",Codice);
        query.bindValue(":codice2",Codice);
        query.bindValue(":codiceana",codiceAna);
    }
    else if (tipo==3)
    {
        //        query.prepare("SELECT DISTINCT matrimoni.* FROM matrimoni LEFT JOIN anagrafica ON matrimoni.CodiceMarito=anagrafica.Codice OR matrimoni.CodiceMoglie=anagrafica.Codice where Codice_ana=:codiceana AND (CodiceMarito=:codice1 OR CodiceMoglie=:codice2)");
        query.prepare("SELECT DISTINCT m.* FROM matrimoni m "
                      "INNER JOIN anagrafica a1 ON m.CodiceMarito = a1.Codice "
                      "INNER JOIN anagrafica a2 ON m.CodiceMoglie = a2.Codice "
                      "WHERE (m.CodiceMarito = :codice1 OR m.CodiceMoglie = :codice2) "
                      "AND (a1.Codice_ana = :codiceana OR a1.Collaterale = :codiceana) "
                      "AND (a2.Codice_ana = :codiceana OR a2.Collaterale = :codiceana)");
        query.bindValue(":codice1",Codice);
        query.bindValue(":codice2",Codice);
        query.bindValue(":codiceana",codiceAna);
    }
    query.exec();
    if (!query.isActive())
    {
        dialog_chiedi2("Non riesco a recuperare i dati dei matrimoni!",query.lastError().text());
        return dati_matrimonio;
    }
    while (query.next())
    {
        if (tipo==1 || tipo==3)
        {
        //0 CodiceMarito, 1 CodiceMoglie, 2 DataMatrimonio, 3 LuogoMatrimonio, 4 Provincia, 5 Nazione, 6 Note
            dati_matrimonio << query.value("CodiceMarito").toString() << query.value("CodiceMoglie").toString() << query.value("DataMatrimonio").toString() << query.value("LuogoMatrimonio").toString() << query.value("Provincia").toString() << query.value("Nazione").toString() << query.value("Note").toString();
        }
        else
        {
            dati_matrimonio << query.value("CodiceMarito").toString() << query.value("CodiceMoglie").toString() << query.value("DataMatrimonio").toString() << query.value("LuogoMatrimonio").toString() << query.value("Provincia").toString() << query.value("Nazione").toString() << query.value("Note").toString()  << query.value("CognomeMarito").toString() << query.value("NomeMarito").toString() << query.value("DataNascitaMarito").toString() << query.value("CognomeMoglie").toString() << query.value("NomeMoglie").toString() << query.value("DataNascitaMoglie").toString();
        }
    }
    return dati_matrimonio;
}

QStringList GestDbase::get_sons_datas(QString CodiceP,QString CodiceM)
{
    QStringList dati_figli;
    QSqlQuery query(QSqlDatabase::database(CONNECTION_NAME));
    query.prepare("SELECT Codice,Cognome,Nome,Nascita_Data,Nascita_Luogo,Morte_Data,Morte_Luogo,Sesso FROM anagrafica where Codice_padre=:codicepadre AND Codice_madre=:codicemadre");
    query.bindValue(":codicepadre",CodiceP);
    query.bindValue(":codicemadre",CodiceM);
    query.exec();
    if (!query.isActive())
    {
        return dati_figli;
    }
    while (query.next())
    {
        dati_figli << query.value(1).toString()+" "+query.value(2).toString()+" ; "+query.value(4).toString()+" "+query.value(3).toString()+" ; "+query.value(6).toString()+" "+query.value(5).toString()+" "+query.value(7).toString();
    }
    query.clear();
    return dati_figli;
}

QStringList GestDbase::get_parents_codes(QString Codice)
{
    QStringList parents;
    QSqlQuery query(QSqlDatabase::database(CONNECTION_NAME));
    query.prepare("SELECT Codice_padre,Codice_madre FROM anagrafica where Codice=:codice");
    query.bindValue(":codice",Codice);
    query.exec();
    if (!query.isActive())
    {
        dialog_chiedi2("Non riesco a caricare i dati dei genitori!",query.lastError().text());
        return parents;
    }
    while (query.next())
    {
        parents << query.value(0).toString();
        parents << query.value(1).toString();
    }
    query.clear();
    return parents;
}

QStringList GestDbase::get_siblings_datas(QStringList parents, QString Codice)   // FATTO
{
    QStringList siblings;
    QString codiceP=parents[0];
    QString codiceM=parents[1];
    QSqlQuery query(QSqlDatabase::database(CONNECTION_NAME));
    query.prepare("SELECT Codice,Cognome,Nome,Nascita_Data,Nascita_Luogo,Morte_Data,Morte_Luogo,Sesso FROM anagrafica WHERE Codice_padre=:codicep AND Codice_madre=:codicem");
    query.bindValue(":codicep",codiceP);
    query.bindValue(":codicem",codiceM);
    query.exec();
    if (!query.isActive())
    {
        dialog_chiedi2("Non riesco a caricare i dati relativi ai fratelli dalla tabella anagrafica",query.lastError().text());
        return siblings;
    }
    while (query.next())
    {
        if (Codice!=query.value(0).toString())
            siblings << query.value(1).toString()+" "+query.value(2).toString()+" ; "+query.value(4).toString()+" "+query.value(3).toString()+" ; "+query.value(6).toString()+" "+query.value(5).toString()+" ; "+query.value(7).toString();
    }
    query.clear();
    return siblings;
}

QString GestDbase::get_generic_datas(const QString &tabella, const QString &colonna, const QString &codice)
{
    QSqlQuery query(QSqlDatabase::database(CONNECTION_NAME));
    // Usiamo i segnaposti (:cod) per la massima sicurezza contro SQL Injection
    QString sql = QString("SELECT %1 FROM %2 WHERE Codice = :cod").arg(colonna, tabella);
    query.prepare(sql);
    query.bindValue(":cod", codice);
    if (query.exec() && query.next())
    {
        return query.value(0).toString();
    }
    return ""; // Restituisce stringa vuota se non trova nulla o c'è un errore
}

void GestDbase::save_generic_infos(const QString &tabella, const QString &colonna, const QString &codice, const QString &valore)
{
    QSqlQuery query(QSqlDatabase::database(CONNECTION_NAME));
    // Grazie alla PRIMARY KEY, usiamo INSERT OR REPLACE
    QString sql = QString("INSERT OR REPLACE INTO %1 (Codice, %2) VALUES (:cod, :val)").arg(tabella, colonna);

    query.prepare(sql);
    query.bindValue(":cod", codice);
    query.bindValue(":val", valore);

    if (!query.exec()) {
        dialog_chiedi2("Errore salvataggio " + tabella, query.lastError().text());
    }
}

bool GestDbase::check_presence_sons(QString Codice)   // FATTO
{
    QSqlQuery query(QSqlDatabase::database(CONNECTION_NAME));
    query.prepare("SELECT Codice,Codice_padre,Codice_madre from anagrafica WHERE (Codice_padre=:codice OR Codice_madre=:codice) AND Codice_ana=:codiceana");
    query.bindValue(":codiceana",codiceAna);
    query.bindValue(":codice",Codice);
    query.exec();
    if (query.next())
    {
        query.clear();
        return true;
    }
    else
    {
        query.clear();
        return false;
    }
}

bool GestDbase::check_presence_partner(QString Codice)  // FATTO
{
    QSqlQuery query(QSqlDatabase::database(CONNECTION_NAME));
    query.prepare("SELECT CodiceMarito,CodiceMoglie from matrimoni where (CodiceMarito=:codice OR CodiceMoglie=:codice) AND Codice_ana=:codiceana");
    query.bindValue(":codiceana",codiceAna);
    query.bindValue(":codice",Codice);
    query.exec();
    if (query.next())
    {
        query.clear();
        return true;
    }
    else
    {
        query.clear();
        return false;
    }
}

bool GestDbase::check_presence_parents(QString Codice)
{
    QSqlQuery query(QSqlDatabase::database(CONNECTION_NAME));
    query.prepare("SELECT Codice_padre,Codice_madre from anagrafica where (Codice=:codice)");
    query.bindValue(":codice",Codice);
    query.exec();
    if (query.next())
    {
        if (query.value(0)==0 && query.value(1)==0)
            return false;
        else
            return true;
        query.clear();

    }
    else
    {
        query.clear();
        return false;
    }
}

void GestDbase::delete_item(QString Codice, QString codiceAna)
{
    QSqlDatabase db = QSqlDatabase::database(CONNECTION_NAME);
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

void GestDbase::save_documents(QStringList tipodocumento,QStringList nomedocumento,QStringList url,QString Codice)
{
    QSqlQuery query(QSqlDatabase::database(CONNECTION_NAME));
    query.exec("DELETE FROM documenti WHERE Codice='"+Codice+"'");
    query.next();
    query.clear();
    for (int i=0;i<tipodocumento.length();i++)
    {
        query.prepare("INSERT INTO documenti (Codice,Tipo_documento,Nome_file,URL) VALUES (:Codice,:Tipo_documento,:Nome_file,:URL)");
        query.bindValue(":Codice",Codice);
        query.bindValue(":Tipo_documento",tipodocumento[i]);
        query.bindValue(":Nome_file",nomedocumento[i]);
        query.bindValue(":URL",url[i]);
        query.exec();
        if (!query.isActive())
        {
            dialog_chiedi2("ATTENZIONE","Non riesco a scrivere i dati dei documenti");
            return;
//            msgBox.setText("Non riesco a scrivere i dati dei documenti");
//            msgBox.setInformativeText(query.lastError().text());
//            msgBox.setStandardButtons(QMessageBox::Ok);
//            msgBox.exec();
//            return;
        }
    }
    query.clear();
}

QStringList GestDbase::get_documents(QString Codice)
{
    QStringList ritorno={};
    QSqlQuery query(QSqlDatabase::database(CONNECTION_NAME));
    query.exec("SELECT * FROM documenti where Codice='"+Codice+"'");
    if (!query.isActive())
    {
        return ritorno;
    }
    while (query.next())
    {
        ritorno.append(query.value(2).toString());
        ritorno.append(query.value(3).toString());
        ritorno.append(query.value(4).toString());
    }
    query.clear();
    return ritorno;
}

void GestDbase::delete_document(QString Codice,QString Tipo,QString Nome,QString Url)
{
    QSqlQuery query(QSqlDatabase::database(CONNECTION_NAME));
    query.exec("DELETE FROM documenti WHERE Codice='"+Codice+"' AND Tipo_documento='"+Tipo+"' AND Nome_file='"+Nome+"' AND URL='"+Url+"'");
    query.clear();
}

QStringList GestDbase::get_list_items()
{
    QSqlQuery query(QSqlDatabase::database(CONNECTION_NAME));
    QStringList elementi;
    query.exec("SELECT Codice,Cognome,Nome,Nascita_data FROM anagrafica ORDER BY Cognome,Nome,Nascita_data");
    if (!query.isActive())
    {
        dialog_chiedi2("Non riesco a leggere i dati delle anagrafiche",query.lastError().text());
        elementi.append("");
        return elementi;
    }
    while (query.next())
        elementi.append(query.value(0).toString()+" - "+query.value(1).toString()+" "+query.value(2).toString()+" - "+query.value(3).toString());
    query.clear();
    return elementi;
}

QStringList GestDbase::get_list_data_empty()
{
    QSqlQuery query(QSqlDatabase::database(CONNECTION_NAME));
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
        dialog_chiedi2("Non riesco a leggere i dati mancanti",query.lastError().text());
        elementi.append("");
        return elementi;
    }
    while (query.next())
        elementi.append(query.value(0).toString()+";"+query.value(1).toString()+";"+query.value(2).toString()+";"+query.value(3).toString()+";"+query.value(4).toString()+";"+query.value(5).toString()+";"+query.value(6).toString()+";"+query.value(7).toString()+";"+query.value(8).toString()+";"+query.value(9).toString()+";"+query.value(10).toString());
    query.clear();
    return elementi;
}

QStringList GestDbase::get_list_documents()
{
    QString Codice,Cognome,Nome,Nnn,Mmm;
    QSqlQuery query(QSqlDatabase::database(CONNECTION_NAME));
    QSqlQuery query2(QSqlDatabase::database(CONNECTION_NAME));
    QStringList elementi;
    QString nasc,matr,morte,process,altro;

    query.exec("SELECT Codice,Cognome,Nome,Nascita_Data,Morte_Data FROM anagrafica order by Cognome, Nome, Nascita_Data");
    if (!query.isActive())
    {
        dialog_chiedi2("Non riesco a leggere i dati anagrafici documenti",query.lastError().text());
        elementi.append("");
        return elementi;
    }
    while (query.next())
    {
        Codice=query.value(0).toString();
        Cognome=query.value(1).toString();
        Nome=query.value(2).toString();
        Nnn=query.value(3).toString();
        Mmm=query.value(4).toString();
        query2.exec("SELECT Tipo_documento FROM documenti WHERE Codice='"+Codice+"'");
        nasc=" ";matr=" ";morte=" ";process=" ";altro=" ";
        while (query2.next())
        {
            QString doc=query2.value(0).toString();
            if (doc=="Atto di nascita")
                nasc="X";
            else if (doc=="Atto di matrimonio")
                matr="X";
            else if (doc=="Atto di morte")
                morte="X";
            else if (doc=="Processetto matrimoniale")
                process="X";
            else if (doc=="Altro")
                altro="X";
        }
        elementi.append(Codice+";"+Cognome+";"+Nome+";"+Nnn+";"+Mmm+";"+nasc+";"+matr+";"+morte+";"+process+";"+altro);
    }
    query.clear();
    return elementi;
}

QList<GestDbase::Persona> GestDbase::retrieveElement1(QString codice_Ana)
{
    personeHash.clear();
//    elencoCodiciSet.clear();
    personeArray.clear();
    relazioniArray.clear();
    // ////////////////////////////////////////////////////////
    int colonnaIniziale=0;                                  // siamo al primo precursore, che si trova alla colonna iniziale 0
    int colonnaFinale=colonnaIniziale+WIDTH_ELEMENT;        // ed alla colonna finale 140
    int riga;
    // ///////////////////////////////////////////////////////
    QSqlQuery query(QSqlDatabase::database(CONNECTION_NAME));
    if (codice_Ana=="0")
        query.prepare("SELECT Codice, Cognome, Nome, Sesso, Nascita_Luogo, Nascita_Data, Morte_Luogo, Morte_Data, Codice_padre, Codice_madre, Codice_ana, Collaterale, Partner FROM anagrafica WHERE (Partner='0' AND Codice_ana='0' AND Codice_padre='0' AND Codice_madre='0') ORDER BY substr(Nascita_data,7,4)");
    else
        {
        query.prepare("SELECT Codice, Cognome, Nome, Sesso, Nascita_Luogo, Nascita_Data, Morte_Luogo, Morte_Data, Codice_padre, Codice_madre, Codice_ana, Collaterale, Partner FROM anagrafica WHERE ((Collaterale=:codiceana1 AND Codice_padre='0' AND Codice_madre='0') OR (Partner='0' AND Codice_ana=:codiceana2 AND Codice_padre='0' AND Codice_madre='0')) ORDER BY substr(Nascita_data,7,4)");
        query.bindValue(":codiceana1",codice_Ana);
        query.bindValue(":codiceana2",codice_Ana);
        }
    query.exec();
    if (!query.isActive())
    {
        dialog_chiedi2("Non funziona la query sui progenitori - Errore",query.lastError().text());
        return personeArray;
    }
    // ///////////////////////////////////////////////////////
    while (query.next())
    {
        riga=0;
        Persona p;
        mappaPersonaDaQuery(p, query);
        QString codice=query.value("Codice").toString();
//        elencoCodiciSet.insert(query.value("Codice").toInt());
        p.m_isGhost=false;
        p.m_codice=codice;
        p.m_idscena=codice.toInt();
        retrieveElement2(codice,riga,colonnaIniziale,colonnaFinale,codice_Ana); // >> cerca partner
        p.m_riga=riga*(HEIGHT_ELEMENT+SPACE_ROWS);
        p.m_colonna=colonnaIniziale;      // la colonna è uguale alla colonna iniziale; questo significa che di ritorno dalla funzione
                                        // retrieveElement2 deve sempre tornare la colonna del precursore !!!
        personeArray.append(p);
        colonnaIniziale=colonnaFinale+SPACE_OTHERS;      // la retrieveElement2 deve tornare la colonna finale, la colonna più a dx utilizzata,
                                                         // da cui si comincerà per il precursore successivo
        colonnaFinale=colonnaIniziale+WIDTH_ELEMENT;     // la colonna finale
        personeHash.insert(p.m_codice.toInt(), p);
    }
    query.clear();
    return personeArray;
}

void GestDbase::retrieveElement2(QString CodiceDiscendente,int &riga,int &colonnaIniziale, int &colonnaFinale, QString codice_Ana)
{
    bool primoPartner=true;
    int colonnaMoglie;
    QSqlQuery query(QSqlDatabase::database(CONNECTION_NAME));
    //    query.prepare( "SELECT a.* FROM anagrafica a JOIN matrimoni m ON ((a.Codice = m.CodiceMoglie AND m.CodiceMarito = :id) OR (a.Codice = m.CodiceMarito AND m.CodiceMoglie = :id)) WHERE a.Codice_ana = :ana ORDER BY substr(m.DataMatrimonio, 7, 4)");
    query.prepare("SELECT a.*, m.is_ghost AS valore_ghost, m.CodiceMarito, m.CodiceMoglie "
                  "FROM anagrafica a "
                  "JOIN matrimoni m ON ((a.Codice = m.CodiceMoglie AND m.CodiceMarito = :id) "
                  "                  OR (a.Codice = m.CodiceMarito AND m.CodiceMoglie = :id)) "
                  "WHERE (a.Codice_ana = :ana " // Caso 1: appartiene allo stesso albero
                  "   OR m.is_ghost > 0) "      // Caso 2: il partner è ghost
                  "ORDER BY substr(m.DataMatrimonio, 7, 4)");
    query.bindValue(":id", CodiceDiscendente);
    query.bindValue(":ana", codice_Ana);
    query.exec();
    if (!query.isActive())
    {
        dialog_chiedi2("Non funziona la query sui partner - Errore",query.lastError().text());
        return;
    }
    while (query.next())
    {
        Persona p;
        QString CodicePartner = query.value("Codice").toString();
        int idPartner = CodicePartner.toInt();
        int tipoGhost = query.value("valore_ghost").toInt();
        bool visualizzaComeGhost=false;
        bool bloccaFigliQui = false;
        if (tipoGhost>0)
        {
            visualizzaComeGhost=true;
            // Recuperiamo i codici reali di Marito e Moglie dal record del matrimonio
            QString idMaritoTabella = query.value("CodiceMarito").toString();
            QString idMoglieTabella = query.value("CodiceMoglie").toString();
            if (tipoGhost == 1 && CodiceDiscendente == idMaritoTabella) // i figli vanno visualizzati sotto la moglie
                bloccaFigliQui = true;
            else if (tipoGhost == 2 && CodiceDiscendente == idMoglieTabella) // i figli vanno visualizzati sotto il marito
                bloccaFigliQui = true;     // Se Partner1 è il marito (ed è ghost), blocca
        }
        if (primoPartner)
        {
            colonnaMoglie=colonnaFinale+SPACE_PARTNERS;                 // la colonna del primo partner è uguale alla width + 20 dell'antenato
            colonnaFinale=colonnaMoglie+WIDTH_ELEMENT;                  // la colonna finale è uguale alla colonna iniziale più la width
            mappaPersonaDaQuery(p, query);
            p.m_codice=query.value("Codice").toString();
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
            relazioniArray.append({CodiceDiscendente.toInt(), p.m_idscena, 0});
            //            elencoCodiciSet.insert(CodicePartner2.toInt());
            p.m_riga=riga*(HEIGHT_ELEMENT+SPACE_ROWS);
            int temp=p.m_idscena;
            if (!bloccaFigliQui)
                retrieveElement3(CodiceDiscendente,CodicePartner,riga,colonnaIniziale,colonnaFinale,codice_Ana,temp);

            if (colonnaFinale<=colonnaMoglie+WIDTH_ELEMENT)             // se c'è un solo figlio non sposato, quindi la colonna finale è inferiore a
            {                                                           // quella dell'antenato più il partner
                p.m_colonna=colonnaMoglie;                                // la colonna è uguale alla colonnaMoglie
                //                colonnaIniziale=colonnaMoglie-160;                    // la colonna Iniziale non viene toccata perchè non si tocca
                colonnaFinale=colonnaMoglie+WIDTH_ELEMENT;              // la colonna finale è uguale alla colonna iniziale + width
            }
            else                                                        // se invece le colonne si sono allargate
            {
                //                p.m_colonna=((colonnaFinale-(colonnaMoglie-160))/2+10);   // la colonna iniziale del partner è uguale
                p.m_colonna=(colonnaIniziale+(colonnaFinale-colonnaIniziale)/2+(SPACE_PARTNERS/2));   // la colonna iniziale del partner è uguale
                colonnaIniziale=p.m_colonna-WIDTH_ELEMENT-SPACE_PARTNERS;
            }
            primoPartner=false;
        }
        else
        {
            colonnaMoglie=colonnaFinale+SPACE_PARTNERS;
            colonnaFinale=colonnaMoglie+WIDTH_ELEMENT;
//            QString CodicePartner=query.value("Codice").toString();
            mappaPersonaDaQuery(p, query);
            p.m_codice=query.value("Codice").toString();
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
            //            elencoCodiciSet.insert(CodicePartner2.toInt());
            relazioniArray.append({CodiceDiscendente.toInt(), p.m_idscena, 0});
            p.m_riga=riga*(HEIGHT_ELEMENT+SPACE_ROWS);
            int temp=p.m_idscena;
            if (!bloccaFigliQui)
                retrieveElement3(CodiceDiscendente,CodicePartner,riga,colonnaMoglie,colonnaFinale,codice_Ana,temp);
            if (colonnaFinale<=colonnaMoglie+WIDTH_ELEMENT)
            {
                p.m_colonna=colonnaMoglie;
                colonnaFinale=colonnaMoglie+WIDTH_ELEMENT;
            }
            else
            {
                p.m_colonna=colonnaMoglie+(colonnaFinale-colonnaMoglie)/2-70;
                //                colonnaIniziale=(colonnaFinale-colonnaIniziale)/2-70;
            }
        }
        personeArray.append(p);
        personeHash.insert(p.m_codice.toInt(), p);
    }
    query.clear();
    return;
}

void GestDbase::retrieveElement3(QString CodicePartner1,QString CodicePartner2,int &riga,int &colonnaIniziale,int &colonnaFinale,QString codiceana,int temp )
{
    riga++;
    bool primoFiglio=true;
    int colonnaFiglio;
    QSqlQuery query(QSqlDatabase::database(CONNECTION_NAME));
    query.prepare("SELECT * FROM anagrafica WHERE ((Codice_padre = :p1 AND Codice_madre = :p2) OR (Codice_padre = :p2 AND Codice_madre = :p1)) AND (Codice_ana = :ana OR Collaterale = :ana) ORDER BY substr(Nascita_data, 7, 4)");
    query.bindValue(":p1", CodicePartner1.toInt());
    query.bindValue(":p2", CodicePartner2.toInt());
    query.bindValue(":ana", codiceana.toInt());
    query.exec();
    if (!query.isActive())
    {
        dialog_chiedi2("Non funziona la query sui figli - Errore",query.lastError().text());
        return;
    }
    while (query.next())
    {
        int idFiglio = query.value("Codice").toInt();
//        correggiPartnerInGhost(idFiglio);

        if (primoFiglio)
        {
            primoFiglio=false;
            colonnaFiglio=colonnaIniziale;
            colonnaFinale=colonnaFiglio+WIDTH_ELEMENT;
        }
        else
        {
            colonnaFiglio=colonnaFinale+SPACE_SIBLINGS;
            colonnaFinale=colonnaFiglio+WIDTH_ELEMENT;
        }
        Persona p;
        QString CodiceFiglio=query.value("Codice").toString();
        p.m_codice=CodiceFiglio;
//        p.m_idscena=query.value("Codice").toInt();
        p.m_idscena=idFiglio;
        p.m_isGhost=false;
        mappaPersonaDaQuery(p, query);
//        elencoCodiciSet.insert(CodiceFiglio.toInt());
        relazioniArray.append({CodicePartner1.toInt(), temp, idFiglio});
        p.m_riga=riga*(HEIGHT_ELEMENT+SPACE_ROWS);
//        retrieveElement2(codice,riga,colonnaIniziale,colonnaFinale,codice_Ana);
//        bool temp=p.m_isGhost;
        retrieveElement2(CodiceFiglio,riga,colonnaFiglio,colonnaFinale,codiceana);
        p.m_colonna=colonnaFiglio;
        personeArray.append(p);
        personeHash.insert(p.m_codice.toInt(), p);
    }
    query.clear();
    riga--;
    return;
}

void GestDbase::mappaPersonaDaQuery(Persona &p, const QSqlQuery &query)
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

QString GestDbase::check_code_coll(QString codice)
{
    QString ritorno="";
    QSqlQuery query(QSqlDatabase::database(CONNECTION_NAME));
    query.exec("SELECT Codice FROM collaterali where Codice_ana='"+codice+"'");
    if (!query.isActive())
    {
        return "0";
    }
    if (query.next())
    {
        return query.value(0).toString();
        query.clear();
    }
    else
    {
        return "0";
        query.clear();
    }
}

QStringList GestDbase::get_tbl_names(void)
{
    QStringList tableNames;
    QSqlQuery query(QSqlDatabase::database(CONNECTION_NAME));
    query.exec("SELECT name FROM sqlite_master WHERE type='table'");
    if (!query.isActive())
    {
        dialog_chiedi2("Non funziona la query sulle tabelle - Errore",query.lastError().text());
//        msgBox.setText("Non funziona la query sulle tabelle - Errore: "+query.lastError().text());
//        msgBox.exec();
        return tableNames;
    }
    while (query.next())
    {
        tableNames << query.value(0).toString();
    }
    return tableNames;
}

QStringList GestDbase::get_col_names(QString table)
{
    QStringList colNames;
    QSqlQuery query(QSqlDatabase::database(CONNECTION_NAME));
    query.exec("SELECT * FROM '"+table+"'");
    if (!query.isActive())
    {
        dialog_chiedi2("Non funziona la query sulle tabelle 2 - Errore",query.lastError().text());
        return colNames;
    }
    query.next();
    QSqlRecord record = query.record();
    for (int i = 0; i < record.count(); i++)
    {
        colNames << record.fieldName(i);
    }
    return colNames;
}

QStringList GestDbase::get_elements(QString table)
{
    QStringList elements;
    QSqlQuery query(QSqlDatabase::database(CONNECTION_NAME));
    query.exec("SELECT * FROM '"+table+"'");
    if (!query.isActive())
    {
        dialog_chiedi2("Non funziona la query sui tabelle 3 - Errore",query.lastError().text());
//        return;
//        msgBox.setText("Non funziona la query sulle tabelle 3 - Errore: "+query.lastError().text());
//        msgBox.exec();
        return elements;
    }
    int columnCount = query.record().count();
    while(query.next())
        for(int i = 0; i < columnCount; i++)
        {
            elements << query.value(i).toString();
        }
    return elements;
}

QStringList GestDbase::retrieveTableParents(QString codice_Ana,QString codiceFiglio)
{
    QStringList coniuge={};
    QStringList child={};
    QSqlQuery query(QSqlDatabase::database(CONNECTION_NAME));

    query.prepare("SELECT m.CodiceMarito, a_marito.Cognome AS CognomeMarito, a_marito.Nome AS NomeMarito,"
                " a_marito.Nascita_data AS NascitaMarito, m.CodiceMoglie, a_moglie.Cognome AS CognomeMoglie,"
                " a_moglie.Nome AS NomeMoglie, a_moglie.Nascita_data AS NascitaMoglie FROM matrimoni m "
                "LEFT JOIN anagrafica a_marito ON m.CodiceMarito = a_marito.Codice "
                "LEFT JOIN anagrafica a_moglie ON m.CodiceMoglie = a_moglie.Codice "
                "WHERE (a_marito.Codice_ana=:codiceana OR a_moglie.Codice_ana=:codiceana) "
                "AND m.CodiceMarito != :codice AND m.CodiceMoglie != :codice "
                "ORDER BY a_marito.Cognome,a_marito.Nome");
    query.bindValue(":codiceana",codice_Ana);
    query.bindValue(":codice",codiceFiglio);
    query.exec();
    if (!query.isActive())
    {
        dialog_chiedi2("Non riesco a leggere le anagrafiche dei mariti",query.lastError().text());
        return coniuge;
    }
    while (query.next())
    {
        coniuge << query.value(0).toString()+" "+query.value(1).toString()+" "+query.value(2).toString()+" "+query.value(3).toString();
        coniuge << query.value(4).toString()+" "+query.value(5).toString()+" "+query.value(6).toString()+" "+query.value(7).toString();
    }


/*        query.prepare("select matrimoni.CodiceMarito,anagrafica.Cognome,anagrafica.nome,anagrafica.Nascita_data from matrimoni left join anagrafica on matrimoni.CodiceMarito=anagrafica.Codice WHERE anagrafica.Codice_ana=:codiceana");
        query.bindValue(":codiceana",codiceAna);
        query.exec();
//    }
    if (!query.isActive())
    {
        dialog_chiedi2("Non riesco a leggere le anagrafiche dei mariti",query.lastError().text());
        return coniuge;
    }
    while (query.next())
    {
        coniuge << query.value(0).toString()+" "+query.value(1).toString()+" "+query.value(2).toString()+" "+query.value(3).toString();
    }
    query.clear();

//    if (codiceAna=="0")
//        query.exec("select matrimoni.CodiceMoglie,anagrafica.Cognome,anagrafica.nome,anagrafica.Nascita_data from matrimoni left join anagrafica on matrimoni.CodiceMoglie=anagrafica.Codice");
//    else
//    {
        query.prepare("select matrimoni.CodiceMoglie,anagrafica.Cognome,anagrafica.nome,anagrafica.Nascita_data from matrimoni left join anagrafica on matrimoni.CodiceMoglie=anagrafica.Codice WHERE anagrafica.Codice_ana=:codiceana");
        query.bindValue(":codiceana",codiceAna);
        query.exec();
//    }
    if (!query.isActive())
    {
        dialog_chiedi2("Non riesco a leggere le anagrafiche delle mogli",query.lastError().text());
        return coniuge;
    }
    while (query.next())
    {
        coniuge << query.value(0).toString()+" "+query.value(1).toString()+" "+query.value(2).toString()+" "+query.value(3).toString();
    }*/
    query.clear();
    return coniuge;
}

QList<Antenato> GestDbase::getListAncestors(QString Codice,QString codice_Ana)
{
    QString codicePadre, codiceMadre;
    QStringList datiPersona1, datiPersona2;
    QList<Antenato> ancestors;
//    QStringList Partners;
//    QSqlQuery query(QSqlDatabase::database(CONNECTION_NAME));
    datiPersona1=get_anagrafica(Codice,0);
    int i = 1;
    QString tipo;
    if (datiPersona1[19] == "0")
    {
        // Persona 1 è il discendente (D)
        ancestors.append({datiPersona1[1] + " " + datiPersona1[2] + " - " + datiPersona1[5], i, "D"});
        codicePadre = datiPersona1[15];
        codiceMadre = datiPersona1[16];
    }
    else
    {
        // Se non corrisponde alla condizione, lo trattiamo come Partner (P)
        ancestors.append({datiPersona1[1] + " " + datiPersona1[2] + " - " + datiPersona1[5], i, "P"});
        QStringList localPartners = getPartner(Codice, codice_Ana);
        if (!localPartners.isEmpty())
        {
            datiPersona1 = get_anagrafica(localPartners[0], 0);
            ancestors.append({datiPersona1[1] + " " + datiPersona1[2] + " - " + datiPersona1[5], i, "D"});
            codicePadre = datiPersona1[15];
            codiceMadre = datiPersona1[16];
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
        if (datiPersona1[19]=="0")
        {
            ancestors.append({datiPersona1[1] + " " + datiPersona1[2] + " - " + datiPersona1[5], i, "D"});
            ancestors.append({datiPersona2[1] + " " + datiPersona2[2] + " - " + datiPersona2[5], i, "P"});
            codicePadre = datiPersona1[15];
            codiceMadre = datiPersona1[16];
        }
        else if (datiPersona2[19]=="0")
        {
            ancestors.append({datiPersona2[1] + " " + datiPersona2[2] + " - " + datiPersona2[5], i, "D"});
            ancestors.append({datiPersona1[1] + " " + datiPersona1[2] + " - " + datiPersona1[5], i, "P"});
            codicePadre = datiPersona2[15];
            codiceMadre = datiPersona2[16];
        }
    }
    return ancestors;
}

QStringList GestDbase::getPartner(QString Codice, QString codice_Ana)
{
    QStringList risultati;
    QSqlQuery query(QSqlDatabase::database(CONNECTION_NAME));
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
        dialog_chiedi2("Non riesco ad aggiornare i dati dei genitori!",query.lastError().text());
        query.clear();
        return risultati;
    }
    query.next();
    risultati << query.value(0).toString() << query.value(1).toString() << query.value(2).toString() << query.value(3).toString() << query.value(4).toString() << query.value(5).toString() << query.value(6).toString()+" "+query.value(7).toString();
    query.clear();
    return risultati;
}

void GestDbase::set_coll(QString Codice)
{
    QSqlQuery query(QSqlDatabase::database(CONNECTION_NAME));
    query.prepare("UPDATE anagrafica SET Collaterale=:codice WHERE Codice=:codice");
    query.bindValue(":codice",Codice);
    query.exec();
    if (!query.isActive())
    {
        dialog_chiedi2("Non riesco ad aggiornare i dati dei genitori!",query.lastError().text());
        query.clear();
        return;
    }
    query.clear();
}

QStringList GestDbase::find_items(QString cognomeCerca, QString nomeCerca, QString annoCerca)
{
    QStringList risultati;
    QSqlQuery query(QSqlDatabase::database(CONNECTION_NAME));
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
        dialog_chiedi2("Non riesco ad effettuare la query per la ricerca!", query.lastError().text());
        return risultati;
    }
    while (query.next())
    {
        risultati.append(query.value(0).toString()+" - "+query.value(1).toString()+" "+query.value(2).toString()+" - "+query.value(3).toString()+" - "+query.value(4).toString());
    }
    query.clear();
    return risultati;
}

QStringList GestDbase::get_persone(QString sessoPartner2)
{
    QStringList risultati;
    QSqlQuery query(QSqlDatabase::database(CONNECTION_NAME));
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

void GestDbase::edit_marr (QString codicePartner1 , QString codicePartner2 , QString codicePartner3, QString sessoPartner1)
{
    QSqlDatabase db = QSqlDatabase::database(CONNECTION_NAME);
    QSqlQuery query(db);
    if (!db.transaction())
    {
        dialog_chiedi2("Errore nella transazione!",db.lastError().text());
        query.clear();
        return;
    }
    // applichiamo le modifiche alla tabella matrimoni
    query.prepare("UPDATE matrimoni SET "
                  "CodiceMarito = CASE WHEN CodiceMarito = :p2 THEN :p3 ELSE CodiceMarito END, "
                  "CodiceMoglie = CASE WHEN CodiceMoglie = :p2 THEN :p3 ELSE CodiceMoglie END "
                  "WHERE (CodiceMarito = :p1 AND CodiceMoglie = :p2) "
                  "   OR (codiceMarito = :p2 AND CodiceMoglie = :p1)");

    query.bindValue(":p1", codicePartner1);
    query.bindValue(":p2", codicePartner2);
    query.bindValue(":p3", codicePartner3);
    if (!query.exec())
    {
        dialog_chiedi2("Errore nell'update della tabella matrimoni!",query.lastError().text());
        db.rollback();
        query.clear();
        return;
    }
}

GestDbase::Persona GestDbase::get_persona(QString codice)
{
    Persona p;
    QSqlDatabase db = QSqlDatabase::database(CONNECTION_NAME);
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

bool GestDbase::salva_tutto_persona(const QString & codice,
                         const QMap<QString, QString>& datiAnag,
                         const QList<QStringList>& dati_matrimoni,
                         const QList<QStringList>& listaDoc,
                         const QString& lavoro,
                         const QString& residenza,
                         const QString& foto)
{
    QSqlDatabase db = QSqlDatabase::database(CONNECTION_NAME);
    if (!db.transaction())
        return false;
    QSqlQuery query(db);
    bool ok = true;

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
    ok=query.exec();

    // 2. Salvataggio Residenza (senza controllare se è cambiata)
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
    // 5. Salvataggio documenti
    if (!listaDoc.isEmpty())
    {
        if (ok)
        {
            query.prepare("DELETE FROM documenti WHERE Codice = ?");
            query.addBindValue(codice);
            ok = query.exec();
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
        }
    }
    // 6. Salvataggio matrimoni
    if (!dati_matrimoni.isEmpty())
    {
        if (ok)
        {
            query.prepare("DELETE FROM matrimoni WHERE CodiceMarito = :id OR CodiceMoglie = :id");
            query.bindValue(":id", codice);
            ok = query.exec();

            if (ok)
            {
                for (const QStringList &mat : dati_matrimoni)
                {
                    query.prepare("INSERT INTO matrimoni (CodiceMarito, CodiceMoglie,DataMatrimonio, LuogoMatrimonio, Provincia, Nazione, Note) "
                                  "VALUES (?, ?, ?, ?, ?, ?, ?)");
                    query.addBindValue(mat.at(0));
                    query.addBindValue(mat.at(1));
                    query.addBindValue(mat.at(2));
                    query.addBindValue(mat.at(3));
                    query.addBindValue(mat.at(4));
                    query.addBindValue(mat.at(5));
                    query.addBindValue(mat.at(6));
                    if (!query.exec())
                    {
                        ok = false;
                        break;
                    }
                }
            }
        }
    }

    if (ok && db.commit())
        return true;
    else
    {
        db.rollback();
        return false;
    }
}

void GestDbase::create_marriage(QString partner1,QString partner2,int ghost)
{
    QSqlDatabase db = QSqlDatabase::database(CONNECTION_NAME);
    QSqlQuery query(db);
    query.prepare("INSERT INTO matrimoni (CodiceMarito, CodiceMoglie, is_ghost) VALUES (?, ?, ?)");
    query.addBindValue(partner1);
    query.addBindValue(partner2);
    query.addBindValue(ghost);
    query.exec();
    if (! query.isActive())
        dialog_chiedi2("Errore nella creazione del matrimonio", query.lastError().text());
    query.clear();
    return;
}

bool GestDbase::haLegamiNellAlbero(const QString& codicePersona)
{
    // Una persona ha legami se ha genitori OR ha partner OR ha figli
    return (check_presence_parents(codicePersona) ||
            check_presence_partner(codicePersona) ||
            check_presence_sons(codicePersona));
}

void GestDbase::assorbiPartnerLibero(const QString& codicePartner1, const QString& codicePartner2, const int& nuovoCodiceAna)
{
    QSqlQuery query(QSqlDatabase::database(CONNECTION_NAME));

    // Unifichiamo i due aggiornamenti in un'unica query atomica
    query.prepare("UPDATE anagrafica SET Codice_ana = :ana, Partner = :partner WHERE Codice = :id");
    query.bindValue(":ana", nuovoCodiceAna);
    query.bindValue(":partner", codicePartner2);
    query.bindValue(":id", codicePartner1);
    query.exec();
}

QStringList GestDbase::get_persona_by_collaterale(int codiceCollaterale)
{
    QStringList risultato; // Conterrà: [0]=Codice, [1]=Anagrafica, [2]=Codiceana

    QSqlDatabase db = QSqlDatabase::database(CONNECTION_NAME);
    QSqlQuery query(db);

    query.prepare("SELECT Codice, Cognome, Nome, Codice_ana FROM anagrafica WHERE Collaterale = ?");
    query.addBindValue(codiceCollaterale);

    if (query.exec()) {
        if (query.next()) {
            QString codice = query.value(0).toString();
            QString cognome = query.value(1).toString();
            QString nome = query.value(2).toString();
            QString codiceana = query.value(3).toString();

            // Ricomponiamo l'anagrafica nel formato standard "ID - Cognome Nome" o quello che usi nelle combo
            QString anagraficaCompleta = codice + " - " + cognome + " " + nome;

            risultato << codice << anagraficaCompleta << codiceana;
        }
    } else {
        dialog_chiedi2("Errore query collaterale", query.lastError().text());
    }

    return risultato;
}
