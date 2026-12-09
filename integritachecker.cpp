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
#include "integritachecker.h"
#include <QtSql/QSqlDatabase>
#include <QtSql/QSqlQuery>
#include <QtSql/QSqlRecord>

IntegrityChecker::IntegrityChecker(const QString &connectionName)
    : m_connectionName(connectionName)
{
}

QSet<int> IntegrityChecker::caricaCodiciEsistenti()
{
    // Un'unica query per tutti i codici esistenti, cosi' il controllo dei
    // riferimenti diventa un semplice QSet::contains() invece di una query
    // per ogni riga (evitiamo un pattern N+1 su tabelle potenzialmente grandi).
    QSet<int> codici;
    QSqlQuery query(QSqlDatabase::database(m_connectionName));
    query.exec("SELECT Codice FROM anagrafica");
    while (query.next())
        codici.insert(query.value(0).toInt());
    return codici;
}

void IntegrityChecker::controllaAnagrafica(const QSet<int> &codiciEsistenti, QList<RecordOrfano> &risultati)
{
    QSqlQuery query(QSqlDatabase::database(m_connectionName));
    query.exec("SELECT * FROM anagrafica");

    QSqlRecord rec = query.record();
    int idxCodice      = rec.indexOf("Codice");
    int idxCodicePadre = rec.indexOf("Codice_padre");
    int idxCodiceMadre = rec.indexOf("Codice_madre");
    int idxCodiceAna   = rec.indexOf("Codice_ana");
    int idxCollaterale = rec.indexOf("Collaterale");
    int idxPartner     = rec.indexOf("Partner");

    struct CampoDaControllare { int indice; QString nome; };
    const QList<CampoDaControllare> campi = {
        { idxCodicePadre, "Codice_padre" },
        { idxCodiceMadre, "Codice_madre" },
        { idxCodiceAna,   "Codice_ana"   },
        { idxCollaterale, "Collaterale"  },
        { idxPartner,     "Partner"      }
    };

    while (query.next())
    {
        // Dati grezzi dell'intera riga, colonna per colonna, cosi' come sono
        // realmente nel database: servono per capire come sistemare il record.
        QStringList datiGrezzi;
        for (int i = 0; i < rec.count(); ++i)
            datiGrezzi << query.value(i).toString();

        QString codiceRiga = query.value(idxCodice).toString();

        for (const auto &campo : campi)
        {
            if (campo.indice < 0)
                continue; // colonna non presente, per sicurezza

            int valore = query.value(campo.indice).toInt();
            if (valore != 0 && !codiciEsistenti.contains(valore))
            {
                RecordOrfano r;
                r.tabella = "anagrafica";
                r.chiaveRecord = codiceRiga;
                r.campo = campo.nome;
                r.valoreOrfano = QString::number(valore);
                r.datiGrezzi = datiGrezzi;
                risultati.append(r);
            }
        }
    }
}

void IntegrityChecker::controllaMatrimoni(const QSet<int> &codiciEsistenti, QList<RecordOrfano> &risultati)
{
    QSqlQuery query(QSqlDatabase::database(m_connectionName));
    query.exec("SELECT * FROM matrimoni");

    QSqlRecord rec = query.record();
    int idxMarito  = rec.indexOf("CodiceMarito");
    int idxMoglie  = rec.indexOf("CodiceMoglie");

    while (query.next())
    {
        QStringList datiGrezzi;
        for (int i = 0; i < rec.count(); ++i)
            datiGrezzi << query.value(i).toString();

        int marito = query.value(idxMarito).toInt();
        int moglie = query.value(idxMoglie).toInt();
        QString chiave = QString("Marito=%1 / Moglie=%2").arg(marito).arg(moglie);

        if (marito != 0 && !codiciEsistenti.contains(marito))
        {
            RecordOrfano r;
            r.tabella = "matrimoni";
            r.chiaveRecord = chiave;
            r.campo = "CodiceMarito";
            r.valoreOrfano = QString::number(marito);
            r.datiGrezzi = datiGrezzi;
            risultati.append(r);
        }
        if (moglie != 0 && !codiciEsistenti.contains(moglie))
        {
            RecordOrfano r;
            r.tabella = "matrimoni";
            r.chiaveRecord = chiave;
            r.campo = "CodiceMoglie";
            r.valoreOrfano = QString::number(moglie);
            r.datiGrezzi = datiGrezzi;
            risultati.append(r);
        }
    }
}

void IntegrityChecker::controllaTabellaSatellite(const QString &nomeTabella, const QSet<int> &codiciEsistenti,
                                                 QList<RecordOrfano> &risultati)
{
    QSqlQuery query(QSqlDatabase::database(m_connectionName));
    query.exec("SELECT * FROM " + nomeTabella);

    QSqlRecord rec = query.record();
    int idxCodice = rec.indexOf("Codice");
    if (idxCodice < 0)
        return; // sicurezza: se lo schema cambia, non esplodiamo

    while (query.next())
    {
        QStringList datiGrezzi;
        for (int i = 0; i < rec.count(); ++i)
            datiGrezzi << query.value(i).toString();

        int codice = query.value(idxCodice).toInt();

        // Qui, a differenza dei campi opzionali di anagrafica, Codice=0 non
        // ha un significato legittimo ("nessun riferimento"): ogni riga di
        // queste tabelle esiste solo in funzione di una persona precisa.
        // Quindi controlliamo sempre, senza escludere lo 0.
        if (!codiciEsistenti.contains(codice))
        {
            RecordOrfano r;
            r.tabella = nomeTabella;
            r.chiaveRecord = QString::number(codice);
            r.campo = "Codice";
            r.valoreOrfano = QString::number(codice);
            r.datiGrezzi = datiGrezzi;
            risultati.append(r);
        }
    }
}

QList<RecordOrfano> IntegrityChecker::trovaRecordOrfani()
{
    QList<RecordOrfano> risultati;
    QSet<int> codiciEsistenti = caricaCodiciEsistenti();

    controllaAnagrafica(codiciEsistenti, risultati);
    controllaMatrimoni(codiciEsistenti, risultati);

    controllaTabellaSatellite("documenti", codiciEsistenti, risultati);
    controllaTabellaSatellite("foto", codiciEsistenti, risultati);
    controllaTabellaSatellite("lavoro", codiciEsistenti, risultati);
    controllaTabellaSatellite("residenza", codiciEsistenti, risultati);

    return risultati;
}
