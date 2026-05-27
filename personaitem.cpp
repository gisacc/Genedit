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
#include "personaitem.h"
#include "constants.h"
#include <QMenu>
#include <QAction>
#include <QGraphicsSceneContextMenuEvent>
#include <QPainter>
#include <QMainWindow>
#include <QStatusBar>
#include <QApplication>

//#include <QCursor> // Necessario per ottenere la posizione globale del cursore
//#include "gestdbase.h"

PersonaItem::PersonaItem(const GestDbase::Persona& dati, QString codiceAna, QGraphicsItem *parent) : QGraphicsObject(parent), m_dati(dati)
{
    codice_ana=codiceAna;
    setPos(m_dati.m_colonna, m_dati.m_riga);
    setFlag(QGraphicsItem::ItemIsSelectable, true);
//    setPos(m_dati.m_colonna, m_dati.riGa);

    if (m_dati.m_isGhost)
    {
        // PROVA 1: Percorso Radice (quello che usavi)
        bool ok = m_linkIcon.load(":/links.jpg");

        if (!ok) {
            // PROVA 2: Percorso con Prefisso (spesso /images nel qrc)
            ok = m_linkIcon.load(":/images/links.jpg");
        }

        if (!ok) {
            // ERRORE CRITICO: Non troviamo l'icona in nessun posto nel QRC
            qCritical() << "ATTENZIONE: links.jpg NON trovata nel QRC! Controlla il file risorse.";
        }
    }
}

void PersonaItem::paint(QPainter *painter, const  QStyleOptionGraphicsItem *option, QWidget *widget)
{
    // 1. Configurazione Colori e Penne
    QColor coloreSfondo;
    QColor coloreTesto;
    QPen pennaBordo;

    QColor pink(0xf0, 0xb0, 0xbc);
    QColor pinkIntenso(0xFF, 0x14, 0x93);
    QColor bluIntenso(0x00, 0x00, 0xFF);

    if (this->isSelected())
    {
        // Stile quando SELEZIONATO
        coloreSfondo = QColor(60, 60, 60); // Grigio antracite
        coloreTesto = Qt::white;
        if (m_dati.m_sesso == "M")
            pennaBordo = QPen(bluIntenso, 6);
        else
            pennaBordo = QPen(pinkIntenso, 6);
    }
    else
    {
        // Stile STANDARD (Non selezionato)
        coloreSfondo = Qt::lightGray;
        coloreTesto = Qt::black;
        if (m_dati.m_sesso == "M")
            pennaBordo = QPen(Qt::blue, 5);
        else
            pennaBordo = QPen(pink, 5);
    }

    // Gestione Ghost (opzionale, basata sul tuo codice precedente)
    if (m_dati.m_isGhost)
    {
        pennaBordo.setStyle(Qt::DashLine);
//        coloreSfondo.setAlpha(150);
    }

    // 2. Disegno della Forma (Rettangolo arrotondato)
    painter->setRenderHint(QPainter::Antialiasing);
    painter->setBrush(QBrush(coloreSfondo));
    painter->setPen(pennaBordo);
    painter->drawRoundedRect(rect(), 10, 10);

    // 3. Disegno del Testo
    painter->setPen(coloreTesto);
    QFont fontTesto("Verdana", 8);
    QFont fontSimboli("Wingdings", 10);

    QRectF internalRect = rect().adjusted(5, 5, -5, -5);
    qreal currentY = internalRect.top();
    const qreal iconWidth = 20.0;

    // A. Nome e m_cognome
    painter->setFont(fontTesto);
    QString nominativo = m_dati.m_nome + " " + m_dati.m_cognome;
    QRectF nameRect = painter->boundingRect(internalRect, Qt::AlignHCenter | Qt::TextWordWrap, nominativo);
    painter->drawText(internalRect, Qt::AlignHCenter | Qt::TextWordWrap, nominativo);

    currentY += nameRect.height() + 4;

    // B. Funzione di supporto per righe info (Nascita/Morte)
    auto drawInfoRow = [&](QChar icon, const QString& info) {
        if (info.trimmed().isEmpty()) return;

        painter->setFont(fontSimboli);
        painter->drawText(QRectF(internalRect.left(), currentY, iconWidth, 20), Qt::AlignLeft, icon);

        painter->setFont(fontTesto);
        QRectF textConstraint(internalRect.left() + iconWidth, currentY, internalRect.width() - iconWidth, 100);
        QRectF actualTextRect = painter->boundingRect(textConstraint, Qt::AlignLeft | Qt::TextWordWrap, info);
        painter->drawText(textConstraint, Qt::AlignLeft | Qt::TextWordWrap, info);

        currentY += actualTextRect.height() + 2;
    };

    drawInfoRow(QChar(0xF0AF), m_dati.m_luogodinascita + " " + m_dati.m_datadinascita);
    drawInfoRow(QChar(0xF055), m_dati.m_luogodimorte + " " + m_dati.m_datadimorte);

    // 4. Disegno Icone Speciali (Collaterale/Albero)
    if (m_dati.m_collaterale != 0)
    {
        if (m_dati.m_collaterale!= codice_ana.toInt())
        {
            // Disegno Freccia (Usa coloreTesto per coerenza visiva)
            qreal arrowWidth = 20.0, arrowHeight = 15.0, margin = 5.0;
            QRectF r = rect();
            qreal startX = r.right() - arrowWidth - margin;
            qreal startY = r.bottom() - arrowHeight - margin;

            QPolygonF arrowHead;
            arrowHead << QPointF(startX, startY + arrowHeight * 0.5)
                      << QPointF(startX + arrowWidth * 0.6, startY + arrowHeight * 0.5)
                      << QPointF(startX + arrowWidth * 0.6, startY)
                      << QPointF(startX + arrowWidth, startY + arrowHeight * 0.5)
                      << QPointF(startX + arrowWidth * 0.6, startY + arrowHeight)
                      << QPointF(startX + arrowWidth * 0.6, startY + arrowHeight * 0.5);

            painter->setPen(QPen(coloreTesto, 2));
            painter->setBrush(QBrush(coloreTesto));
            painter->drawPolygon(arrowHead);
        }
        else
        {
            // Indicatore "Siamo in questa finestra"
            painter->setBrush(Qt::blue);
            painter->setPen(Qt::NoPen);
            painter->drawRect(5, 5, 10, 10);
        }
    }
    // Disegna l'icona del link nell'angolo in alto a destra se è un ghost
    if (m_dati.m_isGhost && !m_linkIcon.isNull())
    {
        qreal size = 16.0;    // Icona leggermente più piccola per eleganza
        qreal margin = 5.0;
        QRectF r = rect();

        // Coordinate X e Y per posizionarla in BASSO a SINISTRA
        qreal startX = r.left() + margin;
        // Allineata verticalmente con la freccia del collaterale (r.bottom() - size - margin)
        qreal startY = r.bottom() - size - margin;

        QRectF iconArea(startX, startY, size, size);

        // painter->setRenderHint(QPainter::SmoothPixmapTransform); // Migliora la qualità
        painter->drawPixmap(iconArea, m_linkIcon, m_linkIcon.rect());
    }
}

void PersonaItem::contextMenuEvent(QGraphicsSceneContextMenuEvent *event)   // questa funzione viene chiamata quando l'utente tenta di aprire
{                                                                           // un menu contestuale sull'item, con tasto dx del mouse, di default
    if (!m_dati.m_isGhost)
    {
        QMenu menu;
        menu.setStyleSheet("QMenu { background-color: white; color: black; border: 1px solid gray; }");

        QMainWindow* mainWin = qobject_cast<QMainWindow*>(qApp->activeWindow());
        if (mainWin)
        {
            connect(&menu, &QMenu::hovered, mainWin, [mainWin](QAction *action)
            {
                if (action && !action->statusTip().isEmpty())
                {
                    mainWin->statusBar()->showMessage(action->statusTip());
                }
                else
                {
                    mainWin->statusBar()->clearMessage();
                }
            });
        }

        // \u00E0 à \u00E8 è  \u00E9 é  \u00EC  ì  \u00F2 ò   \u00F9 ù
        // \u00C0 à \u00C8 è  \u00C9 é  \u00CC  ì  \u00D2 ò   \u00D9 ù    maiuscole

        QAction *pInsertProgAction = menu.addAction("Inserisci persona");
        pInsertProgAction->setStatusTip("Inserisci una persona non presente nel database");
        QAction *pEditAction = menu.addAction("Visualizza/correggi persona");
        pEditAction->setStatusTip("Visualizza o correggi una persona");
        QMenu   *submenuPartner = menu.addMenu("Partner:");
        QAction *pAdd_Con_Action = submenuPartner->addAction("Aggiungi come partner una nuova persona");
        pAdd_Con_Action->setStatusTip("Aggiungi come partner una nuova persona, non presente nel database");
        QAction *pAdd_Con_Action3 = submenuPartner->addAction("Aggiungi come partner una persona presente nel DB");
        pAdd_Con_Action3->setStatusTip("Aggiungi come partner una persona gi\u00E0 presente nel database");
//        QAction *pAdd_Con_Action2 = submenuPartner->addAction("Sostituisci partner con persona presente nel DB");
//        pAdd_Con_Action2->setStatusTip("Se il partner non \u00E8 corretto, sostituiscilo con una persona gi\u00E0 presente nel database");
        QAction *pAdd_Fig_Action = menu.addAction("Aggiungi figlio/a");
        pAdd_Fig_Action->setStatusTip("Aggiungi un figlio o una figlia");
        QAction *pChoose_Pad_Action = menu.addAction("Scegli/modifica genitori");
        pChoose_Pad_Action->setStatusTip("Scegli o modifica i genitori (i nuovi genitori devono essere gi\u00E0 presenti nel database");
        QAction *pAdd_Del_Action = menu.addAction("Cancella persona");
        pAdd_Del_Action->setStatusTip("Cancella completamente una persona dal database");
        QAction *pAdd_Gencoll_Action = menu.addAction("Accedi ad albero genealogico collaterale");
        pAdd_Gencoll_Action->setStatusTip("Accedi ad un albero collaterale, in cui ci sono i parenti della persona selezionata non facenti parte di questo albero");
        QAction *selectedAction = menu.exec(QCursor::pos());                    // Parte fondamentale: esegue il menu in modo bloccante e lo posiziona
                                                                                // nella posizione corrente globale del cursore. Restituisce l'azione
                                                                                // che è stata cliccata, oppure nullptr se il menu viene chiuso senza
                                                                                // selezionare nulla

        // Pulizia finale della barra di stato dopo la chiusura del menu
        if (mainWin) {
            mainWin->statusBar()->clearMessage();
        }
        // 4. Gestisci l'azione selezionata
        if (selectedAction == pInsertProgAction)
        {
            emit addProgenitor(m_dati);
        }
        else if (selectedAction == pEditAction)
        {
            emit editPerson(m_dati);
        }
        else if (selectedAction == pAdd_Con_Action)
        {
            emit addPartner(m_dati);
        }
//        else if (selectedAction == pAdd_Con_Action2)
//        {
//            emit choosePartner(m_dati);
//        }
        else if (selectedAction == pAdd_Con_Action3)
        {
            emit selPartner(m_dati);
        }
        else if (selectedAction == pAdd_Fig_Action)
        {
            emit addChildren(m_dati);
        }
        else if (selectedAction == pChoose_Pad_Action)
        {
            emit chooseParents(m_dati);
        }
        else if (selectedAction == pAdd_Del_Action)
        {
            emit delPerson(m_dati);
        }
        else if (selectedAction == pAdd_Gencoll_Action)
        {
            emit collateralTree(m_dati);
        }
        else
        {
            // Nessuna azione selezionata (es. l'utente ha cliccato fuori dal menu)
            //        QGraphicsRectItem::contextMenuEvent(event); // Chiama l'implementazione base
            QGraphicsObject::contextMenuEvent(event);
        }
        menu.setToolTipsVisible(true);
    }
}

void PersonaItem::mouseDoubleClickEvent(QGraphicsSceneMouseEvent *event)
{
    QGraphicsObject::mouseDoubleClickEvent(event);
    if (event->button() == Qt::LeftButton)
    {
        event->accept();
        emit editPerson(m_dati);
    }
}

void PersonaItem::mousePressEvent(QGraphicsSceneMouseEvent *event)
{
    // Verifichiamo che sia un ghost e che l'icona sia carica
    if (m_dati.m_isGhost && !m_linkIcon.isNull())
    {
        // Stessa area definita nel paint
        qreal size = 16.0;
        qreal margin = 5.0;
        QRectF r = rect();
        qreal startX = r.left() + margin;
        qreal startY = r.bottom() - size - margin;
        QRectF clickArea(startX, startY, size, size);
        // Se il click è nell'area dell'icona, teletrasportiamo!
        if (clickArea.contains(event->pos()))
        {
            int idReale = m_dati.m_idscena - 1000000;
            emit richiestaSalto(idReale); // Verso FinestraGrafica::vaiAlReale
            event->accept();
            return;
        }
    }
    // Altrimenti, propaghiamo l'evento (selezione, etc.)
    QGraphicsObject::mousePressEvent(event);
}

void PersonaItem::updateVisualizzazione(const GestDbase::Persona& p)
{
    // Manteniamo i valori grafici attuali
    int rigaVecchia = m_dati.m_riga;
    int colonnaVecchia = m_dati.m_colonna;
    bool isGhostVecchio = m_dati.m_isGhost;
    int idScenaVecchio = m_dati.m_idscena;
    // Aggiorniamo tutto l'oggetto con i dati del DB
    m_dati = p;
    // Ripristiniamo i valori grafici che il DB non conosce
    m_dati.m_riga = rigaVecchia;
    m_dati.m_colonna = colonnaVecchia;
    m_dati.m_isGhost = isGhostVecchio;
    m_dati.m_idscena = idScenaVecchio;
    update(); // Ridisegna l'item con i nuovi testi/colori ma nelle stesse coordinate
}
