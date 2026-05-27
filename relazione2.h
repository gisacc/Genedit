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
#ifndef RELAZIONE2_H
#define RELAZIONE2_H

#include <QDialog>
#include "gestdbase.h"
#include <QGraphicsScene>

namespace Ui {
class Relazione;
}

class Relazione : public QDialog
{
    Q_OBJECT

public:
    explicit Relazione(QWidget *parent = nullptr,int indice=0, QString path_corrente="",GestDbase* database=nullptr);
    ~Relazione();
    GestDbase *imp_dbase;

private:
    Ui::Relazione *h_ui;
    int indice;
    void mostraRisultato(QStringList, QStringList, QString);
    void disegnaRamo(QGraphicsScene *scene, QStringList percorso, int direzione, int xStep, int yStep, int startY, int livelloCapostipite);
    void disegnaCatenaAlberi(QList<QStringList> sinistri, QList<QStringList> destri, QList<QString> precursori);
    void disegnaColonnaFissa(QGraphicsScene *scene, QStringList percorso, int posX_D, int yStep, int startY, int centroPrecursoreX);

private slots:
    void relazione_vai(void);
    void relazione_stampa(void);
    void relazione_esci(void);

signals:
    void tabCloseRequested(int);
};

#endif // RELAZIONE2_H
