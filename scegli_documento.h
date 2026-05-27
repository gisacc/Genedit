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
#ifndef SCEGLI_DOCUMENTO_H
#define SCEGLI_DOCUMENTO_H

#include <QDialog>


namespace Ui {
class Scegli_documento;
}

class Scegli_documento : public QDialog
{
    Q_OBJECT

public:
    explicit Scegli_documento(QWidget *parent = nullptr,QString path_archivio_documenti="");
    ~Scegli_documento();
    Ui::Scegli_documento *e_ui;

private:
    QString path2;

private slots:
    void cerca(void);
};

#endif // SCEGLI_DOCUMENTO_H
