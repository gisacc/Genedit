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
#ifndef FINESTRADOCUMENTIMANCANTI_H
#define FINESTRADOCUMENTIMANCANTI_H

#include <QWidget>
#include "gestdbase.h"

namespace Ui {
class FinestraDocumentiMancanti;
}

class FinestraDocumentiMancanti : public QWidget
{
    Q_OBJECT

public:
    explicit FinestraDocumentiMancanti(QWidget *parent = nullptr, int indice = 0, const QString &pathCorrente = "", GestDbase* database = nullptr);
    ~FinestraDocumentiMancanti();

private:
    Ui::FinestraDocumentiMancanti *zui;
    GestDbase *imp_dbase;
    int m_indice;
    QString m_pathCorrente;
    void inizializzaTabella();

private slots:
    void Stampa();
    void Salva_CSV();
    void Esci();
    void Aggiorna();
    // Doppio click su una riga: apre (o seleziona, se gia' aperta) la
    // scheda dell'albero a cui appartiene quella persona, e la centra/
    // evidenzia sulla scena - stesso meccanismo di
    // FinestraGrafica::Find_item_out/gestisciRichiestaSalto, qui richiamato
    // da fuori dato che FinestraGrafica::vaiAlReale e' ora pubblico.
    void VaiAlAlbero(int riga, int colonna);

signals:
//    void tabCloseRequested(int);

};

#endif // FINESTRADOCUMENTIMANCANTI_H
