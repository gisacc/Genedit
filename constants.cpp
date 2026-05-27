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

void dialog_chiedi2(const QString &richiesta, const QString &richiesta2)
{
    QMessageBox msgBox;
    msgBox.setText(richiesta);
    msgBox.setInformativeText(richiesta2);
    msgBox.setStandardButtons(QMessageBox::Ok);
    msgBox.exec();
}

bool dialog_chiedi(const QString &titolo, const QString &testo)
{
    QMessageBox::StandardButton reply;
    reply = QMessageBox::question(nullptr, titolo, testo, QMessageBox::Ok | QMessageBox::No);
    return (reply == QMessageBox::Ok);
}
