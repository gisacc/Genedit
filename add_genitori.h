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
#ifndef ADD_GENITORI_H
#define ADD_GENITORI_H
#include <QDialog>
#include "gestdbase.h"

namespace Ui {
class add_genitori;
}

class add_genitori : public QDialog
{
    Q_OBJECT

public:
    explicit add_genitori(QWidget *parent = nullptr, const QString &codiceAn="0",const QString &codiceFiglio="0",GestDbase* database=nullptr);
    ~add_genitori();
    int getRigaSelezionata() const;
    QString getCodicePadre() const;
    QString getCodiceMadre() const;

private:
    GestDbase* imp_dbase;
    void riempi_tabella();
    void accept();
    QString codiceAna;
    QString codiceFiglio;
    Ui::add_genitori *g_ui;
    QString m_codicePadre;
    QString m_codiceMadre;
};

#endif // ADD_GENITORI_H
