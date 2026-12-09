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
#include "duplicatefinder.h"
#include <QtSql/QSqlDatabase>
#include <QtSql/QSqlQuery>
#include <QVector>
#include <QMultiMap>

DuplicateFinder::DuplicateFinder(const QString &connectionName, GestDbase *database)
    : m_connectionName(connectionName), m_database(database)
{
}

bool DuplicateFinder::esisteDuplicato(const QString &cognome, const QString &nome,
                                      const QString &dataNascita, const QString &codiceEscluso)
{
    // Se i campi minimi sono vuoti, evitiamo falsi positivi
    if (cognome.trimmed().isEmpty() || nome.trimmed().isEmpty())
        return false;

    QSqlQuery query(QSqlDatabase::database(m_connectionName));

    // Cerchiamo corrispondenze escludendo il codice attuale (fondamentale in caso di modifica/UPDATE)
    query.prepare("SELECT COUNT(*) FROM anagrafica "
                  "WHERE LOWER(Cognome) = LOWER(:cog) "
                  "AND LOWER(Nome) = LOWER(:nom) "
                  "AND Nascita_Data = :data "
                  "AND Codice != :codEscluso");

    query.bindValue(":cog", cognome.trimmed());
    query.bindValue(":nom", nome.trimmed());
    query.bindValue(":data", dataNascita.trimmed());
    query.bindValue(":codEscluso", codiceEscluso);

    if (query.exec() && query.next())
    {
        return query.value(0).toInt() > 0;
    }
    return false;
}

int DuplicateFinder::calcolaLevenshtein(const QString &s1, const QString &s2)
{
    int len1 = s1.length();
    int len2 = s2.length();
    QVector<QVector<int>> matrix(len1 + 1, QVector<int>(len2 + 1));

    for (int i = 0; i <= len1; ++i) matrix[i][0] = i;
    for (int j = 0; j <= len2; ++j) matrix[0][j] = j;

    for (int i = 1; i <= len1; ++i) {
        for (int j = 1; j <= len2; ++j) {
            int cost = (s1[i - 1] == s2[j - 1]) ? 0 : 1;
            matrix[i][j] = qMin(qMin(matrix[i - 1][j] + 1, matrix[i][j - 1] + 1), matrix[i - 1][j - 1] + cost);
        }
    }
    return matrix[len1][len2];
}

QList<GestDbase::CoppiaDuplicato> DuplicateFinder::controllaTuttiIDuplicati()
{
    QList<GestDbase::CoppiaDuplicato> duplicatiTrovati;
    QSqlQuery query(QSqlDatabase::database(m_connectionName));

    // Struttura temporanea per mappare le persone caricate
    struct InfoPersona {
        QString codice;
        QString cognome;
        QString nome;
        QString dataNascita;
    };

    // Correzione prestazioni: la versione precedente caricava tutte le
    // persone in un'unica QList e le confrontava a coppie con un doppio
    // ciclo su TUTTO l'elenco (filtrando la data di nascita solo DENTRO al
    // ciclo interno): il numero di confronti restava quindi O(N^2) sul
    // totale delle persone, indipendentemente da quante condividessero
    // davvero la stessa data. Qui le raggruppiamo per data di nascita in
    // una QMultiMap PRIMA di confrontarle: il doppio ciclo (comunque
    // necessario per il confronto Levenshtein a coppie) scorre poi solo le
    // persone del singolo gruppo, non piu' l'intero albero.
    QMultiMap<QString, InfoPersona> personePerData;

    // Selezioniamo tutte le persone che hanno una data di nascita inserita e valida
    query.exec("SELECT Codice, Cognome, Nome, Nascita_Data FROM anagrafica "
               "WHERE Nascita_Data IS NOT NULL AND Nascita_Data != '' AND Nascita_Data != '//'");

    while (query.next()) {
        InfoPersona p;
        p.codice = query.value(0).toString();
        p.cognome = query.value(1).toString().trimmed().toLower();
        p.nome = query.value(2).toString().trimmed().toLower();
        p.dataNascita = query.value(3).toString();
        personePerData.insert(p.dataNascita, p);
    }

    // Per ogni data di nascita, confrontiamo solo le persone di quel
    // gruppo (tipicamente poche unita', anche su un albero di migliaia di
    // persone), non piu' l'intero elenco.
    const QList<QString> dateUniche = personePerData.uniqueKeys();
    for (const QString &data : dateUniche) {
        const QList<InfoPersona> gruppo = personePerData.values(data);

        for (int i = 0; i < gruppo.size(); ++i) {
            for (int j = i + 1; j < gruppo.size(); ++j) {
                const auto &p1 = gruppo[i];
                const auto &p2 = gruppo[j];

                // Se sono identici o molto simili (soglia di tolleranza Levenshtein <= 2 caratteri errati)
                int distCognome = calcolaLevenshtein(p1.cognome, p2.cognome);
                int distNome = calcolaLevenshtein(p1.nome, p2.nome);

                // Soglia di tolleranza configurabile (es: max 2 modifiche totali sommate, o tolleranza specifica)
                if ((distCognome <= 2 && distNome <= 1) || (distCognome <= 1 && distNome <= 2)) {
                    GestDbase::CoppiaDuplicato coppia;
                    coppia.codice1 = p1.codice;
                    coppia.codice2 = p2.codice;

                    // Per mostrare all'utente i nomi formattati correttamente
                    // (non quelli convertiti in minuscolo usati per il
                    // confronto), li rileggiamo dall'anagrafica.
                    // (dipendenza ponte verso GestDbase, vedi nota nell'header)
                    QStringList anag1 = m_database->get_anagrafica(p1.codice, 1);
                    QStringList anag2 = m_database->get_anagrafica(p2.codice, 1);

                    if (anag1.size() >= 4 && anag2.size() >= 4) {
                        coppia.info1 = QString("ID %1: %2 %3, Nascita: %4").arg(anag1[0], anag1[1], anag1[2], anag1[3]);
                        coppia.info2 = QString("ID %2: %3 %4, Nascita: %5").arg(anag2[0], anag2[1], anag2[2], anag2[3]);
                        duplicatiTrovati.append(coppia);
                    }
                }
            }
        }
    }
    return duplicatiTrovati;
}
