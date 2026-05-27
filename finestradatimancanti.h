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
//#include <QSqlDatabase>
#include <QWidget>
#include <QMainWindow>
//#include "mainwindow.h"
#include "gestdbase.h"

namespace Ui {
class FinestraDatiMancanti;
}

class FinestraDatiMancanti : public QWidget
{
    Q_OBJECT

public:
    explicit FinestraDatiMancanti(QWidget *parent = nullptr,int=0,QString="",GestDbase* database=nullptr);
    ~FinestraDatiMancanti();
    int indice2;
//    QMainWindow mainwindow;
    QString pathcorrente;
    GestDbase *imp_dbase;

private:
    Ui::FinestraDatiMancanti *wui;

private slots:
    void Stampa();
    void Salva_CSV();
    void Esci();

signals:
    void tabCloseRequested(int);

};

#endif // FINESTRADATIMANCANTI_H
