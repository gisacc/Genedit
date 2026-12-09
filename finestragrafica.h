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
#ifndef FINESTRAGRAFICA_H
#define FINESTRAGRAFICA_H

#include "gestdbase.h"
#include "alberocontroller.h"
#include "personaitem.h"
#include <QGraphicsScene>
#include <QMap>
#include <QDialog>

namespace Ui {
class FinestraGrafica;
}

class FinestraGrafica : public QDialog
{
    Q_OBJECT

public:
    explicit FinestraGrafica(QWidget *parent = nullptr,
                             const QString &codiceAna = "",
                             const QString &pathCorrente = "",
                             GestDbase* database = nullptr);
    ~FinestraGrafica();

    // Codice dell'albero (codice_Ana) mostrato in questa scheda: "0" per
    // l'albero principale, altrimenti il codice del capostipite del ramo
    // collaterale. Pubblico perche' altre finestre (es.
    // FinestraDocumentiMancanti) devono poter verificare quale scheda gia'
    // aperta corrisponde all'albero di una persona, prima di saltarci.
    QString codiceAna() const { return m_codiceAna; }
    // Centra la vista e seleziona la persona con questo codice (idscena
    // reale, non ghost), se presente sulla scena corrente. Era "private
    // slots" (mai usata tramite connect(), sempre chiamata direttamente):
    // resa pubblica perche' ora viene richiamata anche da altre finestre
    // (es. FinestraDocumentiMancanti) dopo aver aperto/selezionato la
    // scheda giusta.
    void vaiAlReale(int idReale);
private:
    Ui::FinestraGrafica *ui;
    GestDbase* imp_dbase;
    QGraphicsScene* m_scene;
    QMap<int, PersonaItem*> m_personaItemMap;
    QString m_path_corrente;
    QString m_codiceAna;
    bool m_firstLoad = true; // Inizializzato a true
    void popolaScena(const QList<GestDbase::Persona>& personeArray);
    void popolaRelazioni(const QList<GestDbase::Relazione>& relazioniArray);
    void agg_pers(QString c1, QString c2, QString c3, QString c4, QString c5);
    void setScene(QGraphicsScene *scene,const QList<GestDbase::Persona>& personeArray);
    void refreshScene();
    void highlightAndCenter(PersonaItem*);
    // Fase 5 refactoring: calcolaPunteggioGraduatoria spostata in AlberoController.

private slots:
    void on_verticalSlider_valueChanged(int value);
    void inserisci_progenitore();
    void EditItem(const GestDbase::Persona& persona);
    void AddPartner(const GestDbase::Persona& persona);
    void SelPartner(const GestDbase::Persona& persona);
    void AddFigli(const GestDbase::Persona& persona);
    void ChooseParent(const GestDbase::Persona& persona);
    void AddDelRow(const GestDbase::Persona& persona);
    void AccessCollateralTree(const GestDbase::Persona& persona);
    // Gestisce il segnale PersonaItem::correggiPartner: individua
    // l'ancoraggio (la persona di questo albero con cui "persona" risulta
    // in coppia), fa scegliere la persona corretta e delega a
    // GestDbase::sostituisciPartnerErrato la correzione di matrimonio e
    // figli. Applicabile SOLO se "persona" e' un partner (m_partner!=0,
    // libero o di un ramo collaterale), MAI su un discendente diretto di
    // sangue (m_partner==0): vedi il controllo in cima all'implementazione.
    void CorreggiPartner(const GestDbase::Persona& persona);
    void Find_item_out(void);
    void close_window(void);
//    void vaiAlReale(int);
    void gestisciRichiestaSalto(int idReale);

protected:
    bool eventFilter(QObject *obj, QEvent *event) override;
};

#endif // FINESTRAGRAFICA_H
