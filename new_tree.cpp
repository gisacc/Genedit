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
#include "new_tree.h"
#include "ui_new_tree.h"
#include <QFileDialog>
New_Tree::New_Tree(QWidget *parent)
    : QDialog(parent)
    , ui(new Ui::New_Tree)
{
    ui->setupUi(this);
    //Cambia testo dei bottoni
    ui->buttonBox->button(QDialogButtonBox::Ok)->setText(tr("Salva ed Esci"));
    ui->buttonBox->button(QDialogButtonBox::Cancel)->setText(tr("Esci senza salvare"));
    connect(ui->push_seleziona, SIGNAL(clicked()), this, SLOT(Seleziona()));
    connect(ui->buttonBox->button(QDialogButtonBox::Ok), SIGNAL(clicked()), this, SLOT(accetta()));
    connect(ui->buttonBox->button(QDialogButtonBox::Cancel), SIGNAL(clicked()), this, SLOT(rifiuta()));
}

New_Tree::~New_Tree()
{
    delete ui;
}

void New_Tree::rifiuta()
{
    nome_albero="";
    path_albero="";
    reject();
}

void New_Tree::accetta()
{
    if (ui->line_nomealbero->text().isEmpty() || ui->line_pathalbero->text().isEmpty())
        return;
    nome_albero=ui->line_nomealbero->text();
    path_albero=ui->line_pathalbero->text();
    accept();
}

void New_Tree::Seleziona()
{
    QString dir = QFileDialog::getExistingDirectory(this, tr("Crea la nuova Directory"), "c:\"", QFileDialog::ShowDirsOnly | QFileDialog::DontResolveSymlinks);
    ui->line_pathalbero->setText(dir);
}
