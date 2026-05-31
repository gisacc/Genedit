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
    int calcolaPunteggioGraduatoria(const GestDbase::Persona& p);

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
    void Find_item_out(void);
    void close_window(void);
    void vaiAlReale(int);
    void gestisciRichiestaSalto(int idReale);

protected:
    bool eventFilter(QObject *obj, QEvent *event) override;
};

#endif // FINESTRAGRAFICA_H
