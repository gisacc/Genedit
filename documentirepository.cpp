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
#include "documentirepository.h"
#include "constants.h"
#include <QtSql/QSqlDatabase>
#include <QtSql/QSqlQuery>
#include <QMessageBox>
#include <QHash>
#include <QSet>
#include <QList>

namespace {
// Ordine di visualizzazione dei documenti di una persona. Ogni voce elenca
// le varianti con cui il tipo puo' trovarsi nel DB: il testo italiano e la
// traduzione inglese (scegli_documento.cpp salva currentText() tradotto con
// tr(), quindi con l'interfaccia inglese nel DB finisce la traduzione).
// Un tipo non riconosciuto va in fondo. E' l'unica definizione dell'ordine:
// la usano get_documents() (ORDER BY) e rangoTipoDocumento() (UI).
const QList<QStringList> kOrdineTipiDocumento = {
    {"Atto di nascita",           "Birth certificate"},
    {"Atto di matrimonio",        "Marriage certificate"},
    {"Processetto matrimoniale",  "Attachments to the marriage certificate"},
    {"Atto di morte",             "Death certificate"},
    {"Altro",                     "Other"}
};
}

DocumentiRepository::DocumentiRepository(const QString &connectionName)
    : m_connectionName(connectionName)
{
}

int DocumentiRepository::rangoTipoDocumento(const QString &tipo)
{
    for (int rango = 0; rango < kOrdineTipiDocumento.size(); ++rango)
        for (const QString &variante : kOrdineTipiDocumento[rango])
            if (tipo.compare(variante, Qt::CaseInsensitive) == 0)
                return rango;
    return kOrdineTipiDocumento.size();
}

void DocumentiRepository::save_documents(QStringList tipodocumento, QStringList nomedocumento,
                                         QStringList url, QString Codice)
{
    QSqlQuery query(QSqlDatabase::database(m_connectionName));
    // Parametrizzata (era concatenazione di stringhe): un Codice non
    // strettamente numerico, o contenente un apostrofo, avrebbe rotto la
    // sintassi SQL o aperto a injection, come gia' successo storicamente
    // in delete_document() prima della relativa correzione.
    query.prepare("DELETE FROM documenti WHERE Codice=:cod");
    query.bindValue(":cod", Codice);
    query.exec();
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
            dialog_chiedi2(QObject::tr("ATTENZIONE"),QObject::tr("Non riesco a scrivere i dati dei documenti"));
            return;
        }
    }
    query.clear();
}

QStringList DocumentiRepository::get_documents(QString Codice)
{
    QStringList ritorno={};
    QSqlQuery query(QSqlDatabase::database(m_connectionName));
    // Parametrizzata (era concatenazione di stringhe).
    // I documenti escono nell'ordine di kOrdineTipiDocumento (nascita,
    // matrimonio, processetto, morte, altro); a parita' di tipo vale l'ordine
    // di inserimento (ID autoincrement). Il CASE e' costruito con segnaposto
    // nominati, quindi i testi dei tipi non sono mai concatenati nella query.
    // Colonne richieste per nome: niente piu' indici fissi su SELECT *.
    QString ordine = "CASE";
    QStringList valori;
    for (int rango = 0; rango < kOrdineTipiDocumento.size(); ++rango)
    {
        for (const QString &variante : kOrdineTipiDocumento[rango])
        {
            const QString segnaposto = ":t" + QString::number(valori.size());
            ordine += " WHEN Tipo_documento = " + segnaposto + " COLLATE NOCASE THEN " + QString::number(rango);
            valori << variante;
        }
    }
    ordine += " ELSE " + QString::number(kOrdineTipiDocumento.size()) + " END";

    query.prepare("SELECT Tipo_documento, Nome_file, URL FROM documenti WHERE Codice=:cod ORDER BY " + ordine + ", ID");
    query.bindValue(":cod", Codice);
    for (int i = 0; i < valori.size(); ++i)
        query.bindValue(":t" + QString::number(i), valori[i]);
    query.exec();
    if (!query.isActive())
    {
        return ritorno;
    }
    while (query.next())
    {
        ritorno.append(query.value(0).toString());
        ritorno.append(query.value(1).toString());
        ritorno.append(query.value(2).toString());
    }
    query.clear();
    return ritorno;
}

void DocumentiRepository::delete_document(QString Codice, QString Tipo, QString Nome, QString Url)
{
    // Nota: la versione originale costruiva la query per concatenazione di
    // stringhe ("...Nome_file='"+Nome+"'..."). Se Nome (percorso completo
    // del file) o uno degli altri campi contenevano un apostrofo (es.
    // cartelle/cognomi come "D'Angelo"), la sintassi SQL si rompeva e la
    // DELETE falliva silenziosamente, perche' l'esito non veniva controllato.
    // Corretto usando bind parametrici, come gia' fatto in save_documents.
    QSqlQuery query(QSqlDatabase::database(m_connectionName));
    query.prepare("DELETE FROM documenti WHERE Codice=:cod AND Tipo_documento=:tipo "
                  "AND Nome_file=:nome AND URL=:url");
    query.bindValue(":cod", Codice);
    query.bindValue(":tipo", Tipo);
    query.bindValue(":nome", Nome);
    query.bindValue(":url", Url);
    if (!query.exec())
    {
        dialog_chiedi2(QObject::tr("ATTENZIONE"), QObject::tr("Non riesco a cancellare il documento: ") + query.lastError().text());
    }
    query.clear();
}

QStringList DocumentiRepository::get_list_documents()
{
    QString Codice,Cognome,Nome,Nnn,Mmm;
    QSqlQuery query(QSqlDatabase::database(m_connectionName));
    QStringList elementi;
    QString nasc,matr,morte,process,altro;

    // Correzione pattern N+1: la versione precedente eseguiva una query
    // "SELECT ... FROM documenti WHERE Codice=..." per OGNI persona letta
    // da anagrafica (oltre a concatenare Codice direttamente nella query).
    // Su un albero con migliaia di persone significava migliaia di query
    // separate. Qui leggiamo l'intera tabella documenti UNA SOLA VOLTA e la
    // raggruppiamo in una QHash<Codice, QSet<TipoDocumento>>, cosi' il
    // ciclo principale su anagrafica fa solo lookup in memoria.
    QHash<QString, QSet<QString>> documentiPerCodice;
    QSqlQuery queryDocumenti(QSqlDatabase::database(m_connectionName));
    queryDocumenti.exec("SELECT Codice, Tipo_documento FROM documenti");
    while (queryDocumenti.next())
    {
        documentiPerCodice[queryDocumenti.value(0).toString()].insert(queryDocumenti.value(1).toString());
    }
    queryDocumenti.clear();

    query.exec("SELECT Codice,Cognome,Nome,Nascita_Data,Morte_Data FROM anagrafica order by Cognome, Nome, Nascita_Data");
    if (!query.isActive())
    {
        dialog_chiedi2(QObject::tr("Non riesco a leggere i dati anagrafici documenti"),query.lastError().text());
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
        const QSet<QString> &tipiDocumento = documentiPerCodice.value(Codice);
        nasc = tipiDocumento.contains("Atto di nascita") ? "X" : " ";
        matr = tipiDocumento.contains("Atto di matrimonio") ? "X" : " ";
        morte = tipiDocumento.contains("Atto di morte") ? "X" : " ";
        process = tipiDocumento.contains("Processetto matrimoniale") ? "X" : " ";
        altro = tipiDocumento.contains("Altro") ? "X" : " ";
        elementi.append(Codice+";"+Cognome+";"+Nome+";"+Nnn+";"+Mmm+";"+nasc+";"+matr+";"+morte+";"+process+";"+altro);
    }
    query.clear();
    return elementi;
}
