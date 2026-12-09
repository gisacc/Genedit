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
#ifndef DOCUMENTIREPOSITORY_H
#define DOCUMENTIREPOSITORY_H

#include <QString>
#include <QStringList>
#include <QSqlError>

// DocumentiRepository gestisce i documenti (atti di nascita, matrimonio,
// morte, ecc.) collegati a una persona, memorizzati nella tabella
// "documenti".
//
// Estratta da GestDbase (Fase 4 del refactoring, primo dei tre repository):
// ex save_documents, get_documents, delete_document, get_list_documents.
// Nessuna dipendenza da altre parti di GestDbase: legge/scrive solo la
// tabella documenti (e, per il riepilogo, anagrafica in sola lettura).
class DocumentiRepository
{
public:
    explicit DocumentiRepository(const QString &connectionName);

    // Sostituisce tutti i documenti della persona Codice con le tre liste
    // parallele fornite (stesso indice = stesso documento).
    void save_documents(QStringList tipodocumento, QStringList nomedocumento,
                       QStringList url, QString Codice);

    // Elenco piatto dei documenti della persona Codice: per ogni documento,
    // tre elementi consecutivi (Tipo_documento, Nome_file, URL).
    QStringList get_documents(QString Codice);

    // Elimina un singolo documento identificato da tutti e quattro i campi.
    void delete_document(QString Codice, QString Tipo, QString Nome, QString Url);

    // Riepilogo per la finestra "documenti mancanti": una riga per persona,
    // con "X" nelle colonne dei tipi di documento presenti.
    QStringList get_list_documents();

    // Posizione di un tipo di documento nell'ordine di visualizzazione: Atto
    // di nascita (0), Atto di matrimonio (1), Processetto matrimoniale (2),
    // Atto di morte (3), Altro (4); un tipo sconosciuto o vuoto vale 5 (in
    // fondo). Il confronto ignora maiuscole/minuscole e riconosce anche le
    // traduzioni inglesi. E' l'UNICA definizione dell'ordine: la usano sia
    // get_documents() (ORDER BY) sia la UI, via GestDbase::rangoTipoDocumento(),
    // per inserire al posto giusto un documento appena aggiunto.
    static int rangoTipoDocumento(const QString &tipo);

private:
    QString m_connectionName;
};

#endif // DOCUMENTIREPOSITORY_H
