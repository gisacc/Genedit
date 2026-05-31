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
#include "constants.h"

void dialog_chiedi2(const QString &richiesta, const QString &richiesta2, QWidget *parent)
{
    QMessageBox::information(parent, richiesta, richiesta2, QMessageBox::Ok);
}

bool dialog_chiedi(const QString &titolo, const QString &testo, QWidget *parent)
{
    QMessageBox::StandardButton reply = QMessageBox::question(
        parent,
        titolo,
        testo,
        QMessageBox::Yes | QMessageBox::No, // Usare Yes/No è più semanticamente corretto per una "domanda" rispetto a Ok/No
        QMessageBox::No                     // Bottone evidenziato di default (per sicurezza)
        );
    return (reply == QMessageBox::Yes);
}
