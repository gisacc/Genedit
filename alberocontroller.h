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
#ifndef ALBEROCONTROLLER_H
#define ALBEROCONTROLLER_H

#include "gestdbase.h"

// AlberoController raccoglie la logica di business (senza dipendenze da
// widget/dialog Qt) che decide il comportamento delle operazioni sull'albero
// grafico, tenendola separata da FinestraGrafica.
//
// Fase 5 del refactoring: per ora contiene solo calcolaPunteggioGraduatoria
// (ex FinestraGrafica::calcolaPunteggioGraduatoria), l'unica parte di
// SelPartner/AddFigli/ChooseParent che e' logica pura senza intreccio con
// dialog o selezioni utente. Il resto di quelle tre funzioni non e' stato
// spostato qui: decidere quale caso applicare e' inseparabile dal flusso dei
// dialog (dialog.exec(), righe selezionate nelle tabelle) senza ristrutturare
// il flusso di controllo - un intervento di ridisegno vero e proprio, non
// un'estrazione incrementale a basso rischio come le fasi precedenti.
class AlberoController
{
public:
    // Punteggio di "priorita'" di una persona nella graduatoria usata da
    // SelPartner (Caso D) per decidere chi tra due partner con legami gia'
    // strutturati resta il nodo "reale" e chi diventa "ghost" nel nuovo
    // matrimonio. Piu' alto il punteggio, piu' la persona e' "centrale"
    // nell'albero (discendente diretto dell'albero principale, maschio).
    static int calcolaPunteggioGraduatoria(const GestDbase::Persona &p);
};

#endif // ALBEROCONTROLLER_H
