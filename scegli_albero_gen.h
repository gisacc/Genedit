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
#ifndef SCEGLI_ALBERO_GEN_H
#define SCEGLI_ALBERO_GEN_H

#include <QDialog>

QT_BEGIN_NAMESPACE
namespace Ui { class scegli_albero_gen; }
QT_END_NAMESPACE

class scegli_albero_gen : public QDialog
{
    Q_OBJECT

public:
    explicit scegli_albero_gen(QWidget *parent = nullptr,QStringList a=QStringList(),QStringList b=QStringList());
    ~scegli_albero_gen();
    Ui::scegli_albero_gen *a_ui;
    QStringList nomi,path;

private:
    void riempi_tabella();

private slots:
//    void OKbtn_clicked();
};

#endif // SCEGLI_ALBERO_GEN_H
