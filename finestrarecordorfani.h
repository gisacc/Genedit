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
#ifndef FINESTRARECORDORFANI_H
#define FINESTRARECORDORFANI_H

#include <QWidget>
#include "gestdbase.h"

class QTableWidget;

// Mostra l'elenco (lista piatta, una riga per riferimento rotto) dei record
// orfani trovati da IntegrityChecker, con la riga grezza completa
// affiancata, cosi' l'utente puo' decidere come sistemarli manualmente
// (o esportarli in CSV per lavorarci fuori dall'app).
class FinestraRecordOrfani : public QWidget
{
    Q_OBJECT

public:
    explicit FinestraRecordOrfani(QWidget *parent = nullptr, const QString &pathCorrente = "", GestDbase* database = nullptr);
    ~FinestraRecordOrfani();

private:
    GestDbase *imp_dbase;
    QString m_pathCorrente;
    QTableWidget *m_tabella;
    void inizializzaTabella();

private slots:
    void Salva_CSV();
    void Esci();
};

#endif // FINESTRARECORDORFANI_H
