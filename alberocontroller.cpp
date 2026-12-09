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
#include "alberocontroller.h"

int AlberoController::calcolaPunteggioGraduatoria(const GestDbase::Persona& p)
{
    bool isDiscendenteDiretto = (p.m_partner == 0);
    bool isAlberoPrincipale    = (p.m_codiceana == 0);
    bool haAlberoCollaterale   = (p.m_collaterale != 0);
    bool isMaschio             = (p.m_sesso == "M");

    // 2a) partner=0, codice_ana=0, sesso=M
    if (isDiscendenteDiretto && isAlberoPrincipale && isMaschio) return 8;
    // 2b) partner=0, codice_ana=0, sesso=F
    if (isDiscendenteDiretto && isAlberoPrincipale && !isMaschio) return 7;
    // 2c) partner!=0, codice_ana!=0, codice_coll=codice_ana, sesso=M
    if (!isDiscendenteDiretto && !isAlberoPrincipale && haAlberoCollaterale && isMaschio) return 6;
    // 2d) partner!=0, codice_ana!=0, codice_coll=codice_ana, sesso=F
    if (!isDiscendenteDiretto && !isAlberoPrincipale && haAlberoCollaterale && !isMaschio) return 5;
    // 2e) partner=0, codice_ana!=0, sesso=M
    if (isDiscendenteDiretto && !isAlberoPrincipale && isMaschio) return 4;
    // 2f) partner=0, codice_ana!=0, sesso=F
    if (isDiscendenteDiretto && !isAlberoPrincipale && !isMaschio) return 3;
    // 2g) partner!=0, codice_ana!=0, sesso=M
    if (!isDiscendenteDiretto && !isAlberoPrincipale && isMaschio) return 2;
    // 2h) partner!=0, codice_ana!=0, sesso=F
    if (!isDiscendenteDiretto && !isAlberoPrincipale && !isMaschio) return 1;

    return 0;
}
