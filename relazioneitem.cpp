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
#include "relazioneitem.h"
#include <QDebug>
#include <QPen>
#include <stdexcept>

RelazioneItem::RelazioneItem(PersonaItem *source1, PersonaItem *source2, PersonaItem *destination, QGraphicsItem *parent)
    : QGraphicsItem(parent),
    m_spouse1(source1),
    m_spouse2(source2),
    m_child(destination)
{
    m_isCoupleRelation = (m_child == nullptr);  // m_isCoupleRelation è true se è relazione marito-moglie, false se è il figlio

    if (!m_spouse1 || !m_spouse2)
        throw std::runtime_error("RelazioneItem richiede due coniugi validi (source1 e source2).");

    setFlag(ItemIsSelectable, false);
    setZValue(-1); // Metti le linee sotto gli item persona
    updatePosition();
}

// Implementazione: Calcola la Y di allineamento (basata sul centro di spouse1)
qreal RelazioneItem::alignmentYScene() const
{
    // Usa la Y del centro di spouse1 come riferimento per l'allineamento orizzontale
    QPointF spouse1Center = m_spouse1->mapToScene(m_spouse1->rect().center());          // altezza y di P1
    return spouse1Center.y();
}

// Implementazione: Calcola il punto di connessione (Cerchio)
QPointF RelazioneItem::connectionPointScene() const
{
    // Troviamo il bordo sinistro di m_spouse2 in coordinate di scena
    QPointF spouse2TopLeft = m_spouse2->mapToScene(m_spouse2->rect().topLeft());        // coordinate alto a sx di P2

    // Calcoliamo la X del punto di connessione applicando l'offset (50.0) a sinistra
    // qreal x_conn = spouse2TopLeft.x() - CONNECTION_OFFSET_X;                            // coordinate x di P2 - 50
    qreal x_conn = spouse2TopLeft.x() - SPACE_PARTNERS/2;                               // coordinate x di P2 - 50

    // Usiamo la Y allineata
    qreal y_conn = alignmentYScene();                                                   // coordinata y di P1

    // Questo è il punto centrale (cerchio) unico
    return QPointF(x_conn, y_conn);                                                     // ritorna il connectionPointScene (P2 - 50)
}

// **AGGIORNATO: QRectF RelazioneItem::boundingRect() const**
QRectF RelazioneItem::boundingRect() const
{
    qreal extra = 5.0;
    qreal alignedY = alignmentYScene();

    // Punti Bordo in coordinate di SCENA
    // Punto sul bordo destro di spouse1, all'altezza allineata
    QPointF P_start_scene = m_spouse1->mapToScene(QPointF(m_spouse1->rect().right(), m_spouse1->rect().center().y()));
    P_start_scene.setY(alignedY); // Forziamo la Y ad essere l'allineamento comune

    // Punto sul bordo sinistro di spouse2, all'altezza allineata
    QPointF P_end_scene = m_spouse2->mapToScene(m_spouse2->rect().topLeft());
    P_end_scene.setY(alignedY); // Forziamo la Y ad essere l'allineamento comune

    QPointF connPoint = connectionPointScene();     // punto di connessione: a -50 dal box del partner2

    QRectF bounds;

    if (m_isCoupleRelation)
    {
        // Copre dalla destra di spouse1 (P_start_scene) alla sinistra di spouse2 (P_end_scene), unendo il punto di connessione
        bounds = QRectF(P_start_scene, P_end_scene).normalized().united(QRectF(connPoint, connPoint)).normalized();
    }
    else // Relazione Genitore-Figlio
    {
        if (!m_child) return QRectF();

        QPointF childCenter = m_child->mapToScene(m_child->rect().center());    // coordinate del centro del box figlio

        // Copre l'area che va dal punto di connessione al centro del figlio.
        QPointF p_min(connPoint.x(), alignedY);                                 // coordinate del punto di connessione fra P1 e P2
        QPointF p_max(childCenter.x(), childCenter.y());                        // coordinate del centro x e y di F

        bounds = QRectF(p_min, p_max).normalized();
    }

    // Assicurati che l'origine (0,0) di RelazioneItem sia all'interno dei limiti del bound
    // Se l'item non ha un genitore, il suo bound deve coprire tutti i punti in coordinate di scena.
    return bounds.adjusted(-extra, -extra, extra, extra);
}

// **AGGIORNATO: void RelazioneItem::paint(...)**
void RelazioneItem::paint(QPainter *painter, const QStyleOptionGraphicsItem *option, QWidget *widget)
{
    Q_UNUSED(option);
    Q_UNUSED(widget);

    qreal alignedY = alignmentYScene();

    // --- Calcolo dei Punti di Connessione della Coppia (Sui Bordi) ---

    // P1 Scena: Bordo destro di spouse1, all'altezza allineata
    QPointF P_start_scene = m_spouse1->mapToScene(QPointF(m_spouse1->rect().right(), m_spouse1->rect().center().y())); // coordinate dx P1
    P_start_scene.setY(alignedY);

    // P2 Scena: Bordo sinistro di spouse2, all'altezza allineata
    QPointF P_end_scene = m_spouse2->mapToScene(QPointF(m_spouse2->rect().left(), m_spouse2->rect().center().y())); // coordinate sx p2
    P_end_scene.setY(alignedY);

    QPointF P_conn_scene = connectionPointScene();      // P_conn_scene è il punto di connessione con i figli, il punto a -50 da p2

    // Mappa i punti in coordinate locali (dell'item) - Essenziale se RelazioneItem ha un genitore
    QPointF P_start_couple = mapFromScene(P_start_scene); // Parte dal bordo destro di Sposo 1
    QPointF P_end_couple = mapFromScene(P_end_scene);   // Arriva al bordo sinistro di Sposo 2
    QPointF P_conn = mapFromScene(P_conn_scene);             // Punto del cerchio in locale UNICO

    // --- 1. Impostazione della Penna ---
    QPen pen(Qt::darkGreen, 2);
    pen.setStyle(Qt::SolidLine);
    painter->setPen(pen);
    painter->setRenderHint(QPainter::Antialiasing);

    // --- 2. Disegno della Relazione di Coppia (Linea orizzontale e Cerchio) ---

    // A. Linea di partenza: dal bordo destro di Sposo 1 fino al punto di connessione (P_conn)
    painter->drawLine(P_start_couple, P_conn);

    // B. Linea di arrivo: dal punto di connessione (P_conn) fino al bordo sinistro di Sposo 2
    painter->drawLine(P_conn, P_end_couple);

    // C. Cerchio di Connessione (posizionato in P_conn) - UNICO PUNTO DI GIUNZIONE
    qreal circleRadius = 5;
    painter->setBrush(Qt::darkGreen);
    painter->drawEllipse(P_conn, circleRadius, circleRadius);


    // --- 3. Disegno della Relazione Genitore-Figlio (Linea spezzata) ---
    if (!m_isCoupleRelation && m_child)
    {
        // P_start è P_conn, il singolo cerchio di giunzione da cui scende la linea.
        QPointF P_start = P_conn;

        QPointF childCenterScene = m_child->mapToScene(m_child->rect().center());
        QPointF P_end_child = mapFromScene(childCenterScene);

        // B. Calcolo dei punti intermedi per la linea spezzata:

        // P1_vertical: Primo punto spezzato - Scende verticalmente da P_start (stessa X, Y intermedia)
        qreal break_Y = P_start.y() + (P_end_child.y() - P_start.y()) / 2.0;
        QPointF P1_vertical = QPointF(P_start.x(), break_Y);

        // P2_horizontal: Si sposta orizzontalmente (X del figlio, Y del break)
        QPointF P2_horizontal = QPointF(P_end_child.x(), break_Y);

        // --- 4. Disegno dei segmenti ---

        painter->drawLine(P_start, P1_vertical);     // Segmento 1: Verticale (dal cerchio)
        painter->drawLine(P1_vertical, P2_horizontal); // Segmento 2: Orizzontale
        painter->drawLine(P2_horizontal, P_end_child); // Segmento 3: Verticale al figlio
    }
}

// Aggiorna la geometria dell'item e ridisegna
void RelazioneItem::updatePosition()
{
    prepareGeometryChange();
}
