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
#ifndef FINESTRADATIMANCANTI_H
#define FINESTRADATIMANCANTI_H

#include <QWidget>
#include "gestdbase.h"

namespace Ui {
class FinestraDatiMancanti;
}

class FinestraDatiMancanti : public QWidget
{
    Q_OBJECT

public:
    explicit FinestraDatiMancanti(QWidget *parent = nullptr,int indice=0,const QString &pathCorrente="",GestDbase* database=nullptr);
    ~FinestraDatiMancanti();

private:
    Ui::FinestraDatiMancanti *wui;
    int indice2;
    QString pathcorrente;
    GestDbase *imp_dbase;
    void inizializzaTabella();

private slots:
    void Stampa();
    void Salva_CSV();
    void Esci();
    void Aggiorna();
    // Doppio click su una riga: apre (o seleziona) la scheda dell'albero
    // a cui appartiene la persona e la centra sulla scena.
    void VaiAlAlbero(int riga, int colonna);

//signals:
//    void tabCloseRequested(int);

};

#endif // FINESTRADATIMANCANTI_H
