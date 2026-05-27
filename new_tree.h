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
#ifndef NEW_TREE_H
#define NEW_TREE_H

#include <QDialog>

namespace Ui {
class New_Tree;
}

class New_Tree : public QDialog
{
    Q_OBJECT

public:
    explicit New_Tree(QWidget *parent = nullptr);
    ~New_Tree();
    QString nome_albero,path_albero;

private:
    Ui::New_Tree *ui;

private slots:
    void accetta();
    void rifiuta();
    void Seleziona();
};

#endif // NEW_TREE_H
