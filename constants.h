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
#ifndef CONSTANTS_H
#define CONSTANTS_H
#include <QString>
#include <QMessageBox>

const int WIDTH_ELEMENT = 140;
const int HEIGHT_ELEMENT = 90;
//const int SPACE_PARTNERS = 100;
//const int SPACE_SIBLINGS = 100;
const int SPACE_PARTNERS = 70;
const int SPACE_SIBLINGS = 70;
const int SPACE_OTHERS = 120;
const int SPACE_ROWS = 100;

void dialog_chiedi2(const QString &richiesta, const QString &richiesta2);
bool dialog_chiedi(const QString &titolo, const QString &testo);

#endif // CONSTANTS_H
