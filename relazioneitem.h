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
#ifndef RELAZIONEITEM_H
#define RELAZIONEITEM_H

#include <QGraphicsItem>
#include <QPainter>
//#include <stdexcept> // Necessario per il costruttore
#include "personaitem.h"

class RelazioneItem : public QGraphicsItem
{
public:
    RelazioneItem(PersonaItem *source1, PersonaItem *source2, PersonaItem *destination, QGraphicsItem *parent = nullptr);

    QRectF boundingRect() const override;
    void paint(QPainter *painter, const QStyleOptionGraphicsItem *option, QWidget *widget = nullptr) override;

    void updatePosition();

private:
    PersonaItem *m_spouse1;      // Coniuge 1 (parte la linea)
    PersonaItem *m_spouse2;      // Coniuge 2 (dove si calcola l'offset)
    PersonaItem *m_child;        // Figlio
    bool m_isCoupleRelation;     // Flag per determinare il tipo di relazione

    // Valore corretto: 50.0 px a sinistra del bordo di spouse2.
//    const qreal CONNECTION_OFFSET_X = 50.0;

    // DICHIARAZIONI MANCANTI
    QPointF connectionPointScene() const; // Posizione unica del cerchio
    qreal alignmentYScene() const;        // Y comune per la linea orizzontale
};

#endif // RELAZIONEITEM_H
