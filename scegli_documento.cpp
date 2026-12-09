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
#include "scegli_documento.h"
#include "ui_scegli_documento.h"
#include <QFileDialog>

Scegli_documento::Scegli_documento(QWidget *parent,QString path_archivio_documenti) :
    QDialog(parent),
    e_ui(new Ui::Scegli_documento)
{
e_ui->setupUi(this);
path2=path_archivio_documenti;
connect(e_ui->cercadocumento,SIGNAL(clicked()),this,SLOT(cerca()));
QStringList dati={tr("Atto di nascita"),tr("Atto di matrimonio"),tr("Processetto matrimoniale"),tr("Atto di morte"),tr("Altro")};
e_ui->tipodocumento->addItems(dati);
}

Scegli_documento::~Scegli_documento()
{
delete e_ui;
}

void Scegli_documento::cerca()
{
QString path_archivio;
if (path2=="")
    path_archivio="C:/";
else
    path_archivio=path2;
//QString fileName = QFileDialog::getOpenFileName(this,tr("Scegli documento"), "C:/Users/gisac/Desktop/Genealogia", tr("Image Files (*.png *.jpg *.jpeg *.bmp *.pdf)"));
QString fileName = QFileDialog::getOpenFileName(this,tr("Scegli documento"), path_archivio, tr("PDF (*.pdf);;Immagini (*.png *.jpg *.jpeg *.bmp)"));
e_ui->label_2->setText(fileName);
}
