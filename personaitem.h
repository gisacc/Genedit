#ifndef PERSONAITEM_H
#define PERSONAITEM_H
#include "constants.h"
#include <QGraphicsRectItem>
#include <QGraphicsSceneMouseEvent>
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
#include <QPainter>
#include <QMenu>
#include <QObject>
#include <QGraphicsObject> // Cambia da QGraphicsItem
#include "gestdbase.h"

class PersonaItem : public QGraphicsObject
{
Q_OBJECT            // macro necessaria per abilitare segnali e slot

public:
    PersonaItem(const GestDbase::Persona& dati, QString codiceAna, QGraphicsItem *parent = nullptr);
    void paint(QPainter *painter, const QStyleOptionGraphicsItem *option, QWidget *widget = nullptr) override;
    const GestDbase::Persona& getPersona() const {return m_dati;}
    bool isGhost() const { return m_dati.m_isGhost; }
    void updateDati(const QString &nuovoNome, const QString &nuovoCognome);
    QRectF boundingRect() const override
    {
        return QRectF(0, 0, 140,90);
    }
    QRectF rect() const { return boundingRect(); }

    void updateVisualizzazione(const GestDbase::Persona& p);

signals:
    void addProgenitor(const GestDbase::Persona& dati);         // Segnale emesso quando l'utente vuole inserire un nuovo progenitore
    void editPerson(const GestDbase::Persona& dati);            // Segnale emesso quando l'utente vuole visualizzare/correggere una persona
    void addPartner(const GestDbase::Persona& dati);            // Segnale emesso quando l'utente vuole inserire un partner alla persona selezionata
//    void choosePartner(const GestDbase::Persona& dati);         // Segnale emesso quando l'utente vuole sostituire con un partner gi� esistente nell'albero
    void selPartner(const GestDbase::Persona& dati);            // Segnale emesso quando l'utente vuole scegliere un partner gi� esistente nell'albero
    void chooseParents(const GestDbase::Persona& dati);         // Segnale emesso quando l'utente vuole scegliere i genitori se gi� presenti
    void addChildren(const GestDbase::Persona& dati);           // Segnale emesso quando l'utente vuole inserire figli* alla persona selezionata
    void delPerson(const GestDbase::Persona& dati);             // Segnale emesso quando l'utente vuole cancellare la persona selezionata
    void collateralTree(const GestDbase::Persona& dati);        // Segnale emesso quando l'utente vuole accedere ad un albero collaterale
    void personaDoubleClicked(const GestDbase::Persona& persona);
    void richiestaSalto(int idReale);
    // Segnale emesso quando l'utente clicca sul quadratino di un partner
    // agganciato per errore (tipicamente un omonimo sbagliato) e vuole
    // sostituirlo con la persona corretta gia' presente nel database,
    // aggiornando anche gli eventuali figli attribuiti per errore a quella
    // coppia. Gestito da FinestraGrafica::CorreggiPartner.
    void correggiPartner(const GestDbase::Persona& dati);
protected: // Sovrascrive l'handler dell'evento mouse void
    void contextMenuEvent(QGraphicsSceneContextMenuEvent *event) override;
    void mouseDoubleClickEvent(QGraphicsSceneMouseEvent *event) override;
    void mousePressEvent(QGraphicsSceneMouseEvent *event) override;
private:
    GestDbase::Persona m_dati;
    QPixmap m_linkIcon; // Variabile per contenere l'icona
    QString codice_ana;
};
#endif // PERSONAITEM_H
