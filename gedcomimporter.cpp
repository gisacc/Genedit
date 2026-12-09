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
#include "gedcomimporter.h"
#include <QFile>
#include <QTextStream>
#include <QStringConverter>
#include <QMap>
#include <QMapIterator>
#include <QtSql/QSqlDatabase>
#include <QtSql/QSqlQuery>

GedcomImporter::GedcomImporter(const QString &connectionName, GestDbase *database)
    : m_connectionName(connectionName), m_database(database)
{
}

QList<GestDbase::PersonaGedcom> GedcomImporter::parseFile(const QString &percorsoFile, bool &ok)
{
    QList<GestDbase::PersonaGedcom> personeLette;

    QFile file(percorsoFile);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text))
    {
        ok = false;
        return personeLette;
    }
    ok = true;

    QTextStream in(&file);
    in.setEncoding(QStringConverter::Utf8);

    GestDbase::PersonaGedcom corrente;
    bool inPersona = false;
    QString ultimoTagContesto = "";

    while (!in.atEnd())
    {
        QString linea = in.readLine().trimmed();

        if (linea.isEmpty())
            continue;

        QStringList parti = linea.split(" ");
        if (parti.size() < 2)
            continue;

        int livello = parti[0].toInt();
        QString tag = parti[1];

        if (livello == 0)
        {
            if (inPersona)
            {
                personeLette.append(corrente);
                inPersona = false;
            }
            if (parti.size() >= 3 && parti[2] == "INDI")
            {
                inPersona = true;
                corrente = GestDbase::PersonaGedcom();
                corrente.idGedcom = tag;
            }
        }
        else if (inPersona)
        {
            QString valore = linea.mid(linea.indexOf(tag) + tag.length()).trimmed();

            if (livello == 1)
            {
                ultimoTagContesto = tag;
                if (tag == "NAME")
                {
                    if (valore.contains("/")) {
                        QStringList partiNome = valore.split("/");
                        if (partiNome.size() >= 2) {
                            if (corrente.nome.isEmpty()) corrente.nome = partiNome[0].trimmed();
                            if (corrente.cognome.isEmpty()) corrente.cognome = partiNome[1].trimmed();
                        }
                    } else if (corrente.nome.isEmpty()) {
                        corrente.nome = valore;
                    }
                }
                else if (tag == "SEX") {
                    corrente.sesso = valore;
                }
            }
            else if (livello == 2)
            {
                if (ultimoTagContesto == "NAME") {
                    if (tag == "GIVN") corrente.nome = valore;
                    else if (tag == "SURN") corrente.cognome = valore;
                }
                else if (ultimoTagContesto == "BIRT") {
                    // Convertiamo subito la data nel formato gg/mm/aaaa
                    if (tag == "DATE") corrente.dataNascita = convertiDataGedcom(valore);
                    else if (tag == "PLAC") corrente.luogoNascita = estraiCittaGedcom(valore); // <-- Estraggo solo la citta'
                }
                else if (ultimoTagContesto == "DEAT") {
                    if (tag == "DATE") corrente.dataMorte = convertiDataGedcom(valore);
                    else if (tag == "PLAC") corrente.luogoMorte = estraiCittaGedcom(valore); // <-- Estraggo solo la citta'
                }
            }
        }
    }
    if (inPersona) {
        personeLette.append(corrente);
    }
    file.close();

    return personeLette;
}

QString GedcomImporter::convertiDataGedcom(const QString &dataGed)
{
    if (dataGed.trimmed().isEmpty())
        return "";

    QString str = dataGed.trimmed().toUpper();

    // Gestione di prefissi GEDCOM comuni (ABT = circa, EST = stimato, BEF = prima, AFT = dopo)
    // Se presenti, li rimuoviamo per estrarre la data pulita
    QStringList prefissi = {"ABT ", "EST ", "BEF ", "AFT ", "CAL "};
    for (const QString &p : prefissi) {
        if (str.startsWith(p)) {
            str = str.mid(p.length()).trimmed();
            break;
        }
    }

    // Prova a interpretare il formato "GG MMM AAAA" (es. "01 JAN 1980" o "1 JAN 1980")
    static const QMap<QString, QString> mesi = {
        {"JAN", "01"}, {"FEB", "02"}, {"MAR", "03"}, {"APR", "04"},
        {"MAY", "05"}, {"JUN", "06"}, {"JUL", "07"}, {"AUG", "08"},
        {"SEP", "09"}, {"OCT", "10"}, {"NOV", "11"}, {"DEC", "12"}
    };

    QStringList parti = str.split(' ', Qt::SkipEmptyParts);

    if (parti.size() == 3) {
        QString gg = parti[0].rightJustified(2, '0'); // Rende "1" -> "01"
        QString mm = mesi.value(parti[1], "");
        QString aaaa = parti[2];

        if (!mm.isEmpty() && aaaa.length() == 4) {
            return QString("%1/%2/%3").arg(gg, mm, aaaa);
        }
    }
    else if (parti.size() == 2) {
        // Caso solo Mese Anno (es. "JAN 1980")
        QString mm = mesi.value(parti[0], "");
        QString aaaa = parti[1];
        if (!mm.isEmpty() && aaaa.length() == 4) {
            return QString("01/%1/%2").arg(mm, aaaa);
        }
    }
    else if (parti.size() == 1 && parti[0].length() == 4) {
        // Caso solo Anno (es. "1980")
        return QString("01/01/%1").arg(parti[0]);
    }

    // Se la data e' gia' in formato diverso o non riconosciuta, la restituisce ripulita
    return dataGed;
}

QString GedcomImporter::estraiCittaGedcom(const QString &luogoGed)
{
    if (luogoGed.trimmed().isEmpty())
        return "";

    // Separa la stringa utilizzando la virgola come delimitatore
    QStringList parti = luogoGed.split(',', Qt::SkipEmptyParts);

    // Prende il primo elemento e rimuove eventuali spazi vuoti iniziali/finali
    if (!parti.isEmpty()) {
        return parti[0].trimmed();
    }

    return luogoGed.trimmed();
}

bool GedcomImporter::cercaCoincidenzaAnagrafica(const GestDbase::PersonaGedcom &p, QVariantMap &datiDb)
{
    QString cognome = p.cognome.trimmed();
    QString nome = p.nome.trimmed();
    QString dataNascita = p.dataNascita.trimmed();
    QString annoNascita = p.dataNascita.right(4);

    if (cognome.isEmpty() || nome.isEmpty()) return false;

    // Estraiamo il primo nome per la ricerca flessibile
    QString primoNome = nome.split(" ").first();

    // -------------------------------------------------------------------
    // TENTATIVO 1: Coincidenza Esatta (Cognome + Nome + Data/Anno Nascita)
    // -------------------------------------------------------------------
    QSqlQuery queryEsatta(QSqlDatabase::database(m_connectionName));
    QString sqlEsatta = "SELECT * FROM anagrafica WHERE TRIM(LOWER(Cognome)) = LOWER(:cognome) "
                        "AND TRIM(LOWER(Nome)) = LOWER(:nome)";

    if (!dataNascita.isEmpty()) {
        sqlEsatta += " AND Nascita_Data = :dataNascita";
    } else if (!annoNascita.isEmpty()) {
        // Non esiste una colonna Nascita_Anno in tabella: l'anno si estrae
        // da Nascita_Data (formato gg/mm/aaaa), stessa convenzione usata
        // altrove nel codice (es. "ORDER BY substr(Nascita_data,7,4)").
        sqlEsatta += " AND SUBSTR(Nascita_Data, 7, 4) = :annoNascita";
    }

    queryEsatta.prepare(sqlEsatta);
    queryEsatta.bindValue(":cognome", cognome);
    queryEsatta.bindValue(":nome", nome);
    if (!dataNascita.isEmpty()) queryEsatta.bindValue(":dataNascita", dataNascita);
    else if (!annoNascita.isEmpty()) queryEsatta.bindValue(":annoNascita", annoNascita);

    if (queryEsatta.exec() && queryEsatta.next()) {
        // Trovato match esatto!
        datiDb["Codice"] = queryEsatta.value("Codice");
        datiDb["Cognome"] = queryEsatta.value("Cognome");
        datiDb["Nome"] = queryEsatta.value("Nome");
        datiDb["Nascita_Data"] = queryEsatta.value("Nascita_Data");
        datiDb["Sesso"] = queryEsatta.value("Sesso");
        datiDb["Nascita_Luogo"] = queryEsatta.value("Nascita_Luogo");
        datiDb["Morte_Data"] = queryEsatta.value("Morte_Data");
        datiDb["Morte_Luogo"] = queryEsatta.value("Morte_Luogo");
        datiDb["Codice_padre"] = queryEsatta.value("Codice_padre");
        datiDb["Codice_madre"] = queryEsatta.value("Codice_madre");
        return true;
    }

    // -------------------------------------------------------------------
    // TENTATIVO 2: Match per Nome/Cognome MA filtrato o ordinato per Anno
    // -------------------------------------------------------------------
    // Se abbiamo l'anno di nascita dell'import, cerchiamo persone con un anno
    // molto vicino (es. entro 5 anni) oppure ordiniamo per differenza d'anno.
    QSqlQuery queryFlessibile(QSqlDatabase::database(m_connectionName));

    if (!annoNascita.isEmpty()) {
        int anno = annoNascita.toInt();
        // Cerca omonimi e ordinali ordinando per la persona con l'anno di nascita piu' vicino
        QString sqlFlessibile =
            "SELECT *, ABS(CAST(SUBSTR(Nascita_Data, 7, 4) AS INT) - :anno) AS diff_anno "
            "FROM anagrafica "
            "WHERE TRIM(LOWER(Cognome)) = LOWER(:cognome) "
            "  AND (TRIM(LOWER(Nome)) LIKE LOWER(:primoNome) OR LOWER(:nome) LIKE LOWER(TRIM(Nome)) || '%') "
            "  AND Nascita_Data IS NOT NULL AND Nascita_Data != '' "
            "  AND ABS(CAST(SUBSTR(Nascita_Data, 7, 4) AS INT) - :anno) <= 10 " // tolleranza max 10 anni
            "ORDER BY diff_anno ASC";

        queryFlessibile.prepare(sqlFlessibile);
        queryFlessibile.bindValue(":cognome", cognome);
        queryFlessibile.bindValue(":primoNome", primoNome + "%");
        queryFlessibile.bindValue(":nome", nome);
        queryFlessibile.bindValue(":anno", anno);

        if (queryFlessibile.exec() && queryFlessibile.next()) {
            datiDb["Codice"] = queryFlessibile.value("Codice");
            datiDb["Cognome"] = queryFlessibile.value("Cognome");
            datiDb["Nome"] = queryFlessibile.value("Nome");
            datiDb["Nascita_Data"] = queryFlessibile.value("Nascita_Data");
            datiDb["Sesso"] = queryFlessibile.value("Sesso");
            datiDb["Nascita_Luogo"] = queryFlessibile.value("Nascita_Luogo");
            datiDb["Morte_Data"] = queryFlessibile.value("Morte_Data");
            datiDb["Morte_Luogo"] = queryFlessibile.value("Morte_Luogo");
            datiDb["Codice_padre"] = queryFlessibile.value("Codice_padre");
            datiDb["Codice_madre"] = queryFlessibile.value("Codice_madre");
            return true;
        }
    }

    return false; // Nessuna corrispondenza plausibile trovata
}

int GedcomImporter::unisciOInserisciPersona(const GestDbase::PersonaGedcom &p, const QVariantMap &datiDb,
                                            bool forzaNuovoRecord)
{
    // CASE A: Aggiornamento record esistente
    if (!datiDb.isEmpty() && !forzaNuovoRecord)
    {
        QString codiceTarget = datiDb["Codice"].toString();
        QStringList campiDaAggiornare;
        QVariantMap valoriNuovi;

        if (datiDb["Nascita_Data"].toString().isEmpty() && !p.dataNascita.isEmpty()) {
            campiDaAggiornare << "Nascita_Data = :dn";
            valoriNuovi[":dn"] = p.dataNascita;
        }
        if (datiDb["Nascita_Luogo"].toString().isEmpty() && !p.luogoNascita.isEmpty()) {
            campiDaAggiornare << "Nascita_Luogo = :ln";
            valoriNuovi[":ln"] = p.luogoNascita;
        }
        if (datiDb["Morte_Data"].toString().isEmpty() && !p.dataMorte.isEmpty()) {
            campiDaAggiornare << "Morte_Data = :dm";
            valoriNuovi[":dm"] = p.dataMorte;
        }
        if (datiDb["Morte_Luogo"].toString().isEmpty() && !p.luogoMorte.isEmpty()) {
            campiDaAggiornare << "Morte_Luogo = :lm";
            valoriNuovi[":lm"] = p.luogoMorte;
        }
        if (datiDb["Sesso"].toString().isEmpty() && !p.sesso.isEmpty()) {
            campiDaAggiornare << "Sesso = :sex";
            valoriNuovi[":sex"] = p.sesso;
        }

        // Se non ci sono campi nuovi da aggiungere, il record rimane INVARIATO
        if (campiDaAggiornare.isEmpty())
            return 0; // 0 = Invariato

        QSqlQuery updateQuery(QSqlDatabase::database(m_connectionName));
        QString sqlUpdate = QString("UPDATE anagrafica SET %1 WHERE Codice = :cod")
                                .arg(campiDaAggiornare.join(", "));
        updateQuery.prepare(sqlUpdate);
        updateQuery.bindValue(":cod", codiceTarget);

        QMapIterator<QString, QVariant> it(valoriNuovi);
        while (it.hasNext()) {
            it.next();
            updateQuery.bindValue(it.key(), it.value());
        }

        return updateQuery.exec() ? 2 : 0; // 2 = Aggiornato
    }
    // CASE B: Inserimento nuova persona
    else
    {
        QString nuovoCodice = m_database->search_code(0);

        QSqlQuery insertQuery(QSqlDatabase::database(m_connectionName));
        insertQuery.prepare("INSERT INTO anagrafica (Codice, Cognome, Nome, Sesso, "
                            "Nascita_Data, Nascita_Luogo, Morte_Data, Morte_Luogo, "
                            "Codice_padre, Codice_madre, Codice_ana, Collaterale, Partner) "
                            "VALUES (:cod, :cognome, :nome, :sesso, :dn, :ln, :dm, :lm, 0, 0, 0, 0, 0)");

        insertQuery.bindValue(":cod", nuovoCodice);
        insertQuery.bindValue(":cognome", p.cognome);
        insertQuery.bindValue(":nome", p.nome);
        insertQuery.bindValue(":sesso", p.sesso);
        insertQuery.bindValue(":dn", p.dataNascita);
        insertQuery.bindValue(":ln", p.luogoNascita);
        insertQuery.bindValue(":dm", p.dataMorte);
        insertQuery.bindValue(":lm", p.luogoMorte);

        return insertQuery.exec() ? 1 : 0; // 1 = Inserito nuovo
    }
}
