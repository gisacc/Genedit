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
#include "relazione2.h"
#include "ui_relazione2.h"
#include "mainwindow.h"
#include "ui_mainwindow.h"
#include <QMessageBox>
#include <QTabWidget>

Relazione::Relazione(QWidget *parent,int indice2, QString path_corrente, GestDbase* database)
    : QDialog(parent)
    , h_ui(new Ui::Relazione)
{
    imp_dbase=database;
    indice=indice2;
    h_ui->setupUi(this);

    // --- NUOVO: Crea la scena e assegnala alla vista ---
    QGraphicsScene *scenaIniziale = new QGraphicsScene(this);
    h_ui->graphicsView->setScene(scenaIniziale);

    // --- CONFIGURAZIONE SPOSTAMENTI COMPLETI ---
    h_ui->graphicsView->setRenderHint(QPainter::Antialiasing);
    h_ui->graphicsView->setDragMode(QGraphicsView::ScrollHandDrag); // Cliccando sullo sfondo compare la "Manina" per trascinare tutto!
    h_ui->graphicsView->setHorizontalScrollBarPolicy(Qt::ScrollBarAsNeeded); // Barre se esce orizzontalmente
    h_ui->graphicsView->setVerticalScrollBarPolicy(Qt::ScrollBarAsNeeded);   // Barre se esce verticalmente
    // Forziamo lo sfondo della vista a grigio chiaro
    h_ui->graphicsView->setBackgroundBrush(QBrush(QColor(240, 240, 240)));

    connect(h_ui->pushVai,SIGNAL(clicked()),this,SLOT(relazione_vai()));
    connect(h_ui->pushStampa,SIGNAL(clicked()),this,SLOT(relazione_stampa()));
    connect(h_ui->pushEsci,SIGNAL(clicked()),this,SLOT(relazione_esci()));
    QStringList elenco=imp_dbase->get_list_items();
    h_ui->comboBox->addItems(elenco);
    h_ui->comboBox_2->addItems(elenco);
    h_ui->pushStampa->setEnabled(false);
}

Relazione::~Relazione()
{
    delete h_ui;
}

void Relazione::relazione_vai()
{
    if (h_ui->comboBox->currentIndex() == 0 || h_ui->comboBox_2->currentIndex() == 0)
    {
        dialog_chiedi2("ATTENZIONE", "Per procedere scegliere due persone!");
        return;
    }
    bool trovato=false;
    int rigaAntenatoComune1=0;
    int rigaAntenatoComune2=0;

    // Leggiamo il contenuto delle due comboBox
    QString testo1 = h_ui->comboBox->currentText();
    QString testo2 = h_ui->comboBox_2->currentText();
    // Estrapoliamo il codice dalle stringhe del testo e recuperiamo l'anagrafica ed i codiceAna
    QString Codice1 = testo1.section(' ', 0, 0);
    QStringList dati_persona1 = imp_dbase->get_anagrafica(Codice1, 0);
    QString Codice2 = testo2.section(' ', 0, 0);
    QStringList dati_persona2 = imp_dbase->get_anagrafica(Codice2, 0);
    QString Codiceana1 = dati_persona1[17];
    QString Codiceana2 = dati_persona2[17];
    // =========================================================================
    // CASO 1: ALBERI DIFFERENTI (LA TUA LOGICA LINEARE ITERATIVA)
    // =========================================================================
    if (Codiceana1 != Codiceana2)
    {
        dialog_chiedi2("ATTENZIONE", "In questa versione non è possibile creare revisioni fra persone appartenenti ad alberi diversi.");
        return;

/*
        // Strutture per collezionare i segmenti intermedi
        QList<QStringList> catenaPercorsiSinistri;
        QList<QStringList> catenaPercorsiDestri;
        QList<QString> listaPrecursoriComuni;

        bool catenaRisolta = false;

        // Partiamo dall'albero di Persona Y
        int alberoDaCercare = Codiceana2.toInt();
        QString codiceSoggettoDestro = Codice2;

        int iterazione = 0;
        int maxIterazioni = 10;

        while (iterazione < maxIterazioni)
        {
            iterazione++;

            // 1. CHIAMATA ALLA NUOVA FUNZIONE PULITA
            QStringList datiAnello = imp_dbase->get_persona_by_collaterale(alberoDaCercare);

            if (datiAnello.isEmpty()) {
                break; // Nessun ponte trovato nel DB, interrompiamo
            }

            QString codiceTraitUnion = datiAnello[0];
            QString anagraficaTraitUnion = datiAnello[1];
            int anaTraitUnion = datiAnello[2].toInt();

            // 2. Calcoliamo la "V" degli antenati in questo albero (il resto del codice rimane intatto)
            QList<Antenato> ascendenzaSoggetto = imp_dbase->getListAncestors(codiceSoggettoDestro, QString::number(alberoDaCercare));
            QList<Antenato> ascendenzaTraitUnion = imp_dbase->getListAncestors(codiceTraitUnion, QString::number(alberoDaCercare));

            int genPrecursore_Sog = 0;
            int genPrecursore_Tra = 0;
            bool trovatoPrecursoreLocale = false;
            QString nomePrecursoreLocale = "";

            // Cerchiamo l'antenato comune all'interno di questo singolo albero
            for (const Antenato &antS : ascendenzaSoggetto) {
                if (antS.anagrafica.trimmed().isEmpty() || antS.anagrafica.contains("-  -")) continue;
                for (const Antenato &antT : ascendenzaTraitUnion) {
                    if (antS.anagrafica == antT.anagrafica) {
                        genPrecursore_Sog = antS.generazione;
                        genPrecursore_Tra = antT.generazione;
                        nomePrecursoreLocale = antS.anagrafica;
                        trovatoPrecursoreLocale = true;
                        break;
                    }
                }
                if (trovatoPrecursoreLocale) break;
            }

            if (trovatoPrecursoreLocale) {
                QStringList ramoSx, ramoDx;
                for (int g = genPrecursore_Tra; g >= 1; --g) {
                    for (const Antenato &ant : ascendenzaTraitUnion) {
                        if (ant.generazione == g) ramoSx << ant.anagrafica;
                    }
                }
                for (int g = genPrecursore_Sog; g >= 1; --g) {
                    for (const Antenato &ant : ascendenzaSoggetto) {
                        if (ant.generazione == g) ramoDx << ant.anagrafica;
                    }
                }

                if (!ramoSx.isEmpty()) ramoSx.removeFirst();
                if (!ramoDx.isEmpty()) ramoDx.removeFirst();

                // Inseriamo in testa alle liste per fare in modo che il disegno si sviluppi da sinistra a destra
                catenaPercorsiSinistri.prepend(ramoSx);
                catenaPercorsiDestri.prepend(ramoDx);
                listaPrecursoriComuni.prepend(nomePrecursoreLocale);
            }

            // 3. CONTROLLO DI CHIUSURA: Il codiceana della persona ponte corrisponde a quello di Persona X?
            if (anaTraitUnion == Codiceana1.toInt()) {
                // Abbiamo chiuso il cerchio! Ora calcoliamo l'ultimo tratto mancante: quello tra Persona X e il Trait d'Union
                QList<Antenato> ascendenzaX = imp_dbase->getListAncestors(Codice1, Codiceana1);
                QList<Antenato> ascendenzaUltimoTrait = imp_dbase->getListAncestors(codiceTraitUnion, Codiceana1);

                int genP_X = 0, genP_Tra = 0;
                bool trovatoUltimoPrecursore = false;
                QString nomeUltimoPrecursore = "";

                for (const Antenato &antX : ascendenzaX) {
                    if (antX.anagrafica.trimmed().isEmpty() || antX.anagrafica.contains("-  -")) continue;
                    for (const Antenato &antT : ascendenzaUltimoTrait) {
                        if (antX.anagrafica == antT.anagrafica) {
                            genP_X = antX.generazione;
                            genP_Tra = antT.generazione;
                            nomeUltimoPrecursore = antX.anagrafica;
                            trovatoUltimoPrecursore = true;
                            break;
                        }
                    }
                    if (trovatoUltimoPrecursore) break;
                }

                if (trovatoUltimoPrecursore) {
                    QStringList ramoSx, ramoDx;
                    for (int g = genP_X; g >= 1; --g) {
                        for (const Antenato &ant : ascendenzaX) {
                            if (ant.generazione == g) ramoSx << ant.anagrafica;
                        }
                    }
                    for (int g = genP_Tra; g >= 1; --g) {
                        for (const Antenato &ant : ascendenzaUltimoTrait) {
                            if (ant.generazione == g) ramoDx << ant.anagrafica;
                        }
                    }
                    if (!ramoSx.isEmpty()) ramoSx.removeFirst();
                    if (!ramoDx.isEmpty()) ramoDx.removeFirst();

                    catenaPercorsiSinistri.prepend(ramoSx);
                    catenaPercorsiDestri.prepend(ramoDx);
                    listaPrecursoriComuni.prepend(nomeUltimoPrecursore);

                    catenaRisolta = true;
                }
                break; // Usciamo dal ciclo while, catena completata
            }
            else {
                // Se non corrisponde, continuiamo iterativamente salendo di un livello
                alberoDaCercare = anaTraitUnion;
                codiceSoggettoDestro = codiceTraitUnion; // Il trait d'union diventa il nuovo soggetto destro del prossimo ciclo
            }
        }

        // Se la catena è stata risolta con successo, mandiamo tutto al disegno affiancato
        if (catenaRisolta) {
            disegnaCatenaAlberi(catenaPercorsiSinistri, catenaPercorsiDestri, listaPrecursoriComuni);
            h_ui->pushStampa->setEnabled(true);
        } else {
            dialog_chiedi2("INFO", "Impossibile ricreare una catena di congiunzione collaterale tra gli alberi scelti.");
            h_ui->pushStampa->setEnabled(false);
        }*/
    }
    else
        // =========================================================================
        // CASO 2: STESSO ALBERO GENEALOGICO (IL TUO CODICE ORIGINALE INTEGRATO)
        // =========================================================================
    {
        QList<Antenato> lista1 = imp_dbase->getListAncestors(Codice1, Codiceana1);
        QList<Antenato> lista2 = imp_dbase->getListAncestors(Codice2, Codiceana2);

        if (lista1.isEmpty() || lista2.isEmpty())
        {
            dialog_chiedi2("INFO", "Impossibile recuperare i rami degli antenati.");
            h_ui->pushStampa->setEnabled(false);
            return;
        }

        for (const Antenato &antenato1 : lista1)
        {
            if (antenato1.anagrafica.trimmed().isEmpty() || antenato1.anagrafica.contains("-  -"))
                continue;

            for (const Antenato &antenato2 : lista2)
            {
                if (antenato1.anagrafica == antenato2.anagrafica)
                {
                    rigaAntenatoComune1 = antenato1.generazione;
                    rigaAntenatoComune2 = antenato2.generazione;
                    trovato = true;
                    break;
                }
            }
            if (trovato)
                break;
        }

        if (trovato)
        {
            QStringList percorso1, percorso2;
            for (int g = rigaAntenatoComune1; g >= 1; --g)
            {
                QString discendente = "";
                QString partner = "";
                for (const Antenato &ant : lista1)
                {
                    if (ant.generazione == g)
                    {
                        if (ant.tipo == "D")
                            discendente = ant.anagrafica;
                        else if (ant.tipo == "P")
                            partner = ant.anagrafica;
                    }
                }
                if (discendente.isEmpty() && !partner.isEmpty())
                {
                    discendente = partner;
                    partner = "";
                }
                if (!discendente.isEmpty())
                    percorso1 << discendente;
                if (!partner.isEmpty())
                    percorso1 << partner;
            }

            for (int g = rigaAntenatoComune2; g >= 1; --g)
            {
                QString discendente = "";
                QString partner = "";
                for (const Antenato &ant : lista2)
                {
                    if (ant.generazione == g)
                    {
                        if (ant.tipo == "D")
                            discendente = ant.anagrafica;
                        else if (ant.tipo == "P")
                            partner = ant.anagrafica;
                    }
                }
                if (discendente.isEmpty() && !partner.isEmpty())
                {
                    discendente = partner;
                    partner = "";
                }
                if (!discendente.isEmpty())
                    percorso2 << discendente;
                if (!partner.isEmpty())
                    percorso2 << partner;
            }

            int livelloMassimo = qMax(rigaAntenatoComune1, rigaAntenatoComune2);
            mostraRisultato(percorso1, percorso2, QString::number(livelloMassimo));
            h_ui->pushStampa->setEnabled(true);
        }
        else
        {
            dialog_chiedi2("INFO", "Nessun antenato comune trovato tra i due rami.");
            h_ui->pushStampa->setEnabled(false);
        }
    }
}

void Relazione::mostraRisultato(QStringList percorso1, QStringList percorso2, QString rigaAntenatoComune)
{
    QGraphicsScene *scene = new QGraphicsScene(this);
    h_ui->graphicsView->setScene(scene);

    int yStep = 95;
    int startY = 40;
    int rectWidth = 180;
    int rectHeight = 60;
    int livelloCapostipite = rigaAntenatoComune.toInt();

    int altezzaTotale = startY + (livelloCapostipite * yStep) + 400;
    scene->setSceneRect(-800, 0, 1600, altezzaTotale);

    QString capostipiteText = "";
    QString capostipitePartnerText = "";

    if (!percorso1.isEmpty()) {
        capostipiteText = percorso1.first();
    } else if (!percorso2.isEmpty()) {
        capostipiteText = percorso2.first();
    }

    if (!percorso1.isEmpty() && percorso1.first() == capostipiteText) {
        percorso1.removeFirst();
    }
    if (!percorso2.isEmpty() && percorso2.first() == capostipiteText) {
        percorso2.removeFirst();
    }

    if (!percorso1.isEmpty() && !percorso2.isEmpty()) {
        capostipitePartnerText = percorso1.first();
    } else if (!percorso1.isEmpty()) {
        capostipitePartnerText = percorso1.first();
    } else if (!percorso2.isEmpty()) {
        capostipitePartnerText = percorso2.first();
    }

    if (!capostipitePartnerText.isEmpty()) {
        if (!percorso1.isEmpty() && percorso1.first() == capostipitePartnerText) {
            percorso1.removeFirst();
        }
        if (!percorso2.isEmpty() && percorso2.first() == capostipitePartnerText) {
            percorso2.removeFirst();
        }
    }

    if (!capostipitePartnerText.isEmpty() && capostipitePartnerText.trimmed() != "-") {
        int rootX_D = -rectWidth;
        int rootX_P = 0;

        scene->addRect(rootX_D, startY, rectWidth, rectHeight, QPen(Qt::blue, 2.5), QBrush(Qt::white));
        QGraphicsTextItem *textRootD = scene->addText(capostipiteText);
        textRootD->setDefaultTextColor(Qt::black);
        textRootD->setPos(rootX_D + 5, startY + 5);
        textRootD->setTextWidth(rectWidth - 10);

        scene->addRect(rootX_P, startY, rectWidth, rectHeight, QPen(Qt::darkGray, 1.5, Qt::DashLine), QBrush(QColor(250, 250, 250)));
        QGraphicsTextItem *textRootP = scene->addText(capostipitePartnerText);
        textRootP->setDefaultTextColor(Qt::black);
        textRootP->setPos(rootX_P + 5, startY + 5);
        textRootP->setTextWidth(rectWidth - 10);
    }
    else if (!capostipiteText.isEmpty()) {
        int rootX = -(rectWidth / 2);
        scene->addRect(rootX, startY, rectWidth, rectHeight, QPen(Qt::blue, 2.5), QBrush(Qt::white));
        QGraphicsTextItem *textItem = scene->addText(capostipiteText);
        textItem->setDefaultTextColor(Qt::black);
        textItem->setPos(rootX + 5, startY + 5);
        textItem->setTextWidth(rectWidth - 10);
    }

    int xStep = 0;
    if (!percorso1.isEmpty()) {
        disegnaRamo(scene, percorso1, -1, xStep, yStep, startY + yStep, livelloCapostipite);
    }
    if (!percorso2.isEmpty()) {
        disegnaRamo(scene, percorso2, 1, xStep, yStep, startY + yStep, livelloCapostipite);
    }

    h_ui->graphicsView->centerOn(0, startY + 50);
}

void Relazione::disegnaRamo(QGraphicsScene *scene, QStringList percorso, int direzione, int xStep, int yStep, int startY, int livelloCapostipite)
{
    int rectWidth = 180;
    int rectHeight = 60;
    int gapPartner = 0;

    int basePosX_D = (direzione == -1) ? -380 : 20;
    int basePosX_P = basePosX_D + rectWidth + gapPartner;

    int lastY = startY - yStep;
    int livelloGenerazione = 0;

    for (int i = 0; i < percorso.size(); )
    {
        QString discendente = percorso[i];
        QString partner = "";
        i++;

        if (i < percorso.size()) {
            partner = percorso[i];
            i++;
        }

        int posY = startY + (livelloGenerazione * yStep);

        scene->addRect(basePosX_D, posY, rectWidth, rectHeight, QPen(Qt::black, 1.5), QBrush(Qt::white));
        QGraphicsTextItem *textD = scene->addText(discendente);
        textD->setDefaultTextColor(Qt::black);
        textD->setPos(basePosX_D + 5, posY + 5);
        textD->setTextWidth(rectWidth - 10);

        if (!partner.isEmpty() && partner.trimmed() != "-") {
            scene->addRect(basePosX_P, posY, rectWidth, rectHeight, QPen(Qt::darkGray, 1, Qt::DashLine), QBrush(QColor(250, 250, 250)));
            QGraphicsTextItem *textP = scene->addText(partner);
            textP->setDefaultTextColor(Qt::black);
            textP->setPos(basePosX_P + 5, posY + 5);
            textP->setTextWidth(rectWidth - 10);
        }

        int currentCenterX = basePosX_D + (rectWidth / 2);

        if (livelloGenerazione == 0) {
            int capostipiteCenterX = 0;
            int capostipiteBottomY = startY - yStep + rectHeight;
            scene->addLine(capostipiteCenterX, capostipiteBottomY, currentCenterX, posY, QPen(Qt::black, 1.5));
        } else {
            int parentCenterX = currentCenterX;
            int parentBottomY = lastY + rectHeight;
            scene->addLine(parentCenterX, parentBottomY, currentCenterX, posY, QPen(Qt::black, 1.5));
        }

        lastY = posY;
        livelloGenerazione++;
    }
}

void Relazione::disegnaCatenaAlberi(QList<QStringList> sinistri, QList<QStringList> destri, QList<QString> precursori)
{
    QGraphicsScene *scene = h_ui->graphicsView->scene();
    if (!scene) return;
    scene->clear();

    int yStep = 95;
    int startY = 40;
    int rectWidth = 180;
    int rectHeight = 60;

    int larghezzaAlberoStep = 550;

    int altezzaTotale = startY + (10 * yStep) + 400;
    int larghezzaTotaleVirtuale = sinistri.size() * larghezzaAlberoStep * 2;
    scene->setSceneRect(-600, 0, larghezzaTotaleVirtuale, altezzaTotale);

    for (int k = 0; k < precursori.size(); ++k)
    {
        int centroAlberoX = (k * larghezzaAlberoStep) - 200;

        QString nomePrecursore = precursori[k];
        int rootX = centroAlberoX - (rectWidth / 2);

        scene->addRect(rootX, startY, rectWidth, rectHeight, QPen(Qt::blue, 2.5), QBrush(Qt::white));
        QGraphicsTextItem *t = scene->addText(nomePrecursore);
        t->setDefaultTextColor(Qt::black);
        t->setPos(rootX + 5, startY + 5);
        t->setTextWidth(rectWidth - 10);

        QStringList ramoSx = sinistri[k];
        int posX_Sx = centroAlberoX - 240;
        disegnaColonnaFissa(scene, ramoSx, posX_Sx, yStep, startY + yStep, centroAlberoX);

        QStringList ramoDx = destri[k];
        int posX_Dx = centroAlberoX + 60;
        disegnaColonnaFissa(scene, ramoDx, posX_Dx, yStep, startY + yStep, centroAlberoX);
    }

    h_ui->graphicsView->centerOn(-200, startY + 100);
}

void Relazione::disegnaColonnaFissa(QGraphicsScene *scene, QStringList percorso, int posX_D, int yStep, int startY, int centroPrecursoreX)
{
    int rectWidth = 180;
    int rectHeight = 60;
    int posX_P = posX_D + rectWidth;

    int lastY = startY - yStep;
    int livelloGen = 0;

    for (int i = 0; i < percorso.size(); ) {
        QString discendente = percorso[i];
        QString partner = "";
        i++;
        if (i < percorso.size()) { partner = percorso[i]; i++; }

        int posY = startY + (livelloGen * yStep);

        scene->addRect(posX_D, posY, rectWidth, rectHeight, QPen(Qt::black, 1.5), QBrush(Qt::white));
        QGraphicsTextItem *tD = scene->addText(discendente);
        tD->setDefaultTextColor(Qt::black);
        tD->setPos(posX_D + 5, posY + 5);
        tD->setTextWidth(rectWidth - 10);

        if (!partner.isEmpty() && partner.trimmed() != "-") {
            scene->addRect(posX_P, posY, rectWidth, rectHeight, QPen(Qt::darkGray, 1, Qt::DashLine), QBrush(QColor(250, 250, 250)));
            QGraphicsTextItem *tP = scene->addText(partner);
            tP->setDefaultTextColor(Qt::black);
            tP->setPos(posX_P + 5, posY + 4);
            tP->setTextWidth(rectWidth - 10);
        }

        int currentCenterX = posX_D + (rectWidth / 2);
        if (livelloGen == 0) {
            scene->addLine(centroPrecursoreX, startY - yStep + rectHeight, currentCenterX, posY, QPen(Qt::black, 1.5));
        } else {
            scene->addLine(currentCenterX, lastY + rectHeight, currentCenterX, posY, QPen(Qt::black, 1.5));
        }

        lastY = posY;
        livelloGen++;
    }
}

void Relazione::relazione_stampa()
{
    // Da implementare all'occorrenza
}

void Relazione::relazione_esci()
{
    MainWindow *mainwindow = qobject_cast<MainWindow *>(window());
    if (mainwindow)
    {
        int currentTab = mainwindow->ui->tabWidget->indexOf(this);
        if (currentTab != -1)
        {
            mainwindow->ui->tabWidget->removeTab(currentTab);
            this->deleteLater();
        }
    }
}
