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
#ifndef SCEGLI_PERSONA_H
#define SCEGLI_PERSONA_H

#include <QDialog>
#include <QSqlDatabase>

namespace Ui {
class Scegli_persona;
}

class Scegli_persona : public QDialog
{
    Q_OBJECT

public:
    explicit Scegli_persona(QWidget *parent = nullptr,QStringList a=QStringList());
    ~Scegli_persona();
//    QString nome_tabella;
//    int albero_corrente;
//    QSqlDatabase db;
    Ui::Scegli_persona *d_ui;

private:
    void riempi_tabella(QStringList);

private slots:

};

#endif // SCEGLI_PERSONA_H
