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
#include "finestragrafica.h"
#include "alberocontroller.h"
#include "ui_finestragrafica.h"
#include "personaitem.h"
#include "relazioneitem.h"
#include "aggiungi_persona.h"
//#include "ui_aggiungi_persona.h"
#include "scegli_persona.h"
#include "ui_scegli_persona.h"
#include "gestdbase.h"
#include "add_genitori.h"
//#include "ui_add_genitori.h"
#include "mainwindow.h"
#include "ui_mainwindow.h"
#include "constants.h"
#include <QGraphicsView>
#include <QGraphicsScene>
//#include <QMessageBox>
#include <QDebug>
#include <QTimer>
#include <QWheelEvent>

// \u00E0 � \u00E8 �  \u00E9 �  \u00EC  �  \u00F2 �   \u00F9 �
// \u00C0 � \u00C8 �  \u00C9 �  \u00CC  �  \u00D2 �   \u00D9 �    maiuscole

FinestraGrafica::FinestraGrafica(QWidget *parent, const QString &codice_Ana, const QString &Path_corrente2, GestDbase* database)
    : QDialog(parent)
    , ui(new Ui::FinestraGrafica)
    , imp_dbase(database)
    , m_scene(new QGraphicsScene(this)) // ?? Assegnazione corretta della scena
    , m_path_corrente(Path_corrente2)
    , m_codiceAna(codice_Ana)
    , m_firstLoad(true)
{
    ui->setupUi(this);

//    m_scene = new QGraphicsScene(this);

    ui->graphicsView->setScene(m_scene);
    ui->graphicsView->setRenderHint(QPainter::Antialiasing);
    ui->graphicsView->setRenderHint(QPainter::SmoothPixmapTransform);
    ui->graphicsView->setRenderHint(QPainter::TextAntialiasing);
    ui->graphicsView->setTransformationAnchor(QGraphicsView::AnchorUnderMouse);
    ui->graphicsView->setDragMode(QGraphicsView::ScrollHandDrag);
    ui->graphicsView->setStyleSheet("QGraphicsView { padding: 10px; }");

//    refreshScene();

    connect(ui->pushButton_2, &QPushButton::clicked, this, &FinestraGrafica::inserisci_progenitore);
    connect(ui->pushButton_6, &QPushButton::clicked, this, &FinestraGrafica::Find_item_out);

    if (m_codiceAna!="0")
        connect(ui->Button_chiudi, &QPushButton::clicked, this, &FinestraGrafica::close_window);
    else
        ui->Button_chiudi->hide();

    ui->lineEdit->setEnabled(true);

    ui->verticalSlider->setRange(0, 100);
    // Calcolo per posizionare lo slider esattamente su Zoom 100% (Scala 1.0)
    int neutralValue = qRound(100.0 * qLn(1.0 / 0.1) / qLn(5.0 / 0.1));
    ui->verticalSlider->setValue(neutralValue);
    on_verticalSlider_valueChanged(neutralValue);
    // Installiamo un filtro sulla viewport per catturare la rotella del mouse
    ui->graphicsView->viewport()->installEventFilter(this);

    // ?? VERIFICA DI SICUREZZA: Avviamo il disegno solo se il puntatore del database esiste davvero
    if (imp_dbase)
        refreshScene();
    else
        dialog_chiedi2(tr("ATTENZIONE"), tr("Puntatore imp_dbase nullo in FinestraGrafica!"));
}

FinestraGrafica::~FinestraGrafica()
{
    delete ui;
}

void FinestraGrafica::close_window()
{
    MainWindow *mainwindow = qobject_cast<MainWindow *>(window());
    if (!mainwindow)
        return; // Evita il crash se la finestra � floating o diversa
    int currentTab = mainwindow->ui->tabWidget->indexOf(this);
    // Non permettere mai di chiudere il tab 0 (Albero Principale)
    if (currentTab > 0)
    {
        mainwindow->ui->tabWidget->removeTab(currentTab);
        this->deleteLater(); // Importante per liberare memoria
    }
}

void FinestraGrafica::setScene(QGraphicsScene *m_scene,const QList<GestDbase::Persona>& personeArray)
{
int maxRow=0;
int maxCol=0;
for (const GestDbase::Persona& persona : personeArray)
{
    if (persona.m_riga>maxRow)
        maxRow=persona.m_riga;
    if (persona.m_colonna>maxCol)
        maxCol=persona.m_colonna;
}
m_scene->setSceneRect(0, 0, maxCol+140, maxRow+150);
}

void FinestraGrafica::popolaScena(const QList<GestDbase::Persona>& personeArray)
{
    ui->graphicsView->scene()->clear();
    m_personaItemMap.clear(); // Pulisci la mappa ad ogni popolamento
    for (const GestDbase::Persona& persona : personeArray)
    {
        PersonaItem *item = new PersonaItem(persona,m_codiceAna);
        m_scene->addItem(item);
        // Aggiungi l'item alla mappa

//        m_personaItemMap.insert(persona.m_idscena, item); //
        m_personaItemMap.insert(persona.m_idscena, item);
        if (!persona.m_isGhost)
        {
            QObject::connect(item, &PersonaItem::addProgenitor, this, &FinestraGrafica::inserisci_progenitore);
            QObject::connect(item, &PersonaItem::editPerson,    this, &FinestraGrafica::EditItem);
            QObject::connect(item, &PersonaItem::addPartner,    this, &FinestraGrafica::AddPartner);
//            QObject::connect(item, &PersonaItem::choosePartner, this, &FinestraGrafica::ChoosePartner);
            QObject::connect(item, &PersonaItem::selPartner,    this, &FinestraGrafica::SelPartner);
            QObject::connect(item, &PersonaItem::addChildren,   this, &FinestraGrafica::AddFigli);
            QObject::connect(item, &PersonaItem::chooseParents, this, &FinestraGrafica::ChooseParent);
            QObject::connect(item, &PersonaItem::delPerson,     this, &FinestraGrafica::AddDelRow);
            QObject::connect(item, &PersonaItem::collateralTree,this, &FinestraGrafica::AccessCollateralTree);
            QObject::connect(item, &PersonaItem::personaDoubleClicked, this, &FinestraGrafica::EditItem);
            QObject::connect(item, &PersonaItem::correggiPartner, this, &FinestraGrafica::CorreggiPartner);

            // Gemini <-- AGGIUNGI QUESTA RIGA: permette di intercettare il salto dal quadratino blu
            connect(item, &PersonaItem::richiestaSalto, this, &FinestraGrafica::gestisciRichiestaSalto);
        }
        else
        {
            connect(item, &PersonaItem::richiestaSalto, this, &FinestraGrafica::gestisciRichiestaSalto);
        }
    }
}

void FinestraGrafica::popolaRelazioni(const QList<GestDbase::Relazione>& relazioniArray)
{
    for (const auto& rel : relazioniArray)
    {
        PersonaItem *p1 = m_personaItemMap.value(rel.idGenitore1);
        PersonaItem *p2 = m_personaItemMap.value(rel.idGenitore2);
        PersonaItem *figlio = (rel.idFiglio != 0) ? m_personaItemMap.value(rel.idFiglio) : nullptr;

        if (p1 && p2)
        {
            m_scene->addItem(new RelazioneItem(p1, p2, figlio));
        }
    }
}

/*
// nuovo popolarelazioni consigliato da Claude
void FinestraGrafica::popolaRelazioni(const QList<GestDbase::Relazione>& relazioniArray)
{
    for (const auto& rel : relazioniArray)
    {
        PersonaItem *p1 = m_personaItemMap.value(rel.idGenitore1);
        PersonaItem *p2 = m_personaItemMap.value(rel.idGenitore2);

        PersonaItem *figlio = nullptr;
        if (rel.idFiglio != 0)
        {
            figlio = m_personaItemMap.value(rel.idFiglio);
            if (!figlio)
                continue; // dato incoerente: il figlio atteso non � sulla scena, salta questa relazione
        }

        if (p1 && p2)
            m_scene->addItem(new RelazioneItem(p1, p2, figlio));
    }
}*/

void FinestraGrafica::vaiAlReale(int idReale)
{
    // 1. Cerchiamo l'originale nella mappa degli item
    if (m_personaItemMap.contains(idReale))
    {
        PersonaItem *target = m_personaItemMap.value(idReale);
        // 2. Centra la visuale sull'item reale
        // Se FinestraGrafica � una QGraphicsView:
        highlightAndCenter(target);
    }
    else
    {
        dialog_chiedi2(tr("ATTENZIONE"), tr("L'elemento non \u00E8 presente sulla scena"));
    }
}

void FinestraGrafica::on_verticalSlider_valueChanged(int value)
{
    // 1. Definiamo i limiti dello zoom (es. da 0.1x a 5.0x)
    const qreal minZoom = 0.1;
    const qreal maxZoom = 5.0;
   // 2. Calcoliamo il fattore logaritmico.
    // Lo slider va da 0 a 100. Mappiamo lo 0 a minZoom e 100 a maxZoom.
    // Formula: scala = min * (max/min)^(valore/range)
    qreal scaleFactor = minZoom * std::pow(maxZoom / minZoom, value / 100.0);
    // 3. Reset della trasformazione per evitare accumuli
    ui->graphicsView->setTransform(QTransform());
    // 4. Applichiamo la nuova scala
    ui->graphicsView->scale(scaleFactor, scaleFactor);
    // Opzionale: centra la vista se necessario o lascia che l'anchor faccia il suo lavoro
    // ui->graphicsView->setTransformationAnchor(QGraphicsView::AnchorUnderMouse);
}

void FinestraGrafica::refreshScene()
{
    if (!imp_dbase)
        return;

    // Disabilitiamo temporaneamente gli aggiornamenti visivi della vista per evitare sfarfallii
    ui->graphicsView->setUpdatesEnabled(false);

    // 1. Puliamo la scena (Qt distrugge in automatico tutti i nodi grafici collegati)
    m_scene->clear();

    // 2. FONDAMENTALE: Svuotiamo la mappa dei puntatori per evitare puntatori fantasma (dangling pointers)
    m_personaItemMap.clear();

    // 2. Recupera i dati freschi dal database
    QList<GestDbase::Persona> personeArray = imp_dbase->retrieveElement1(m_codiceAna);
    // 3. Ricostruisci la grafica
    // setScene probabilmente imposta i limiti della scena (SceneRect)
    setScene(m_scene, personeArray);

    // Disegna le persone
    popolaScena(personeArray);
    // Disegna i collegamenti (linee)
    // Usiamo l'array aggiornato dal database
    popolaRelazioni(imp_dbase->relazioniArray);
    // 4. Forza il ridisegno finale
    m_scene->update();

    // --- AGGIUNTA PER IL POSIZIONAMENTO ---
    // Se abbiamo un codice da evidenziare (impostato dal costruttore o da AccessCollateralTree)
    if (m_firstLoad && !m_codiceAna.isEmpty())
    {
        // Cerchiamo l'item nella mappa appena popolata
        // Nota: uso toInt() perch� la tua mappa usa int (idscena o codice) come chiave
        int idCercato = m_codiceAna.toInt();
        if (m_personaItemMap.contains(idCercato))
        {
            PersonaItem* target = m_personaItemMap.value(idCercato);
            // Usiamo un piccolo timer per dare il tempo alla QGraphicsView
            // di aggiornare i suoi calcoli interni di layout
            QTimer::singleShot(100, this, [this, target]() {
                highlightAndCenter(target);
            });
        }
        m_firstLoad = false; // Impedisce i salti nei refresh successivi
    }
    // Riattiviamo gli aggiornamenti visivi a disegno ultimato
    ui->graphicsView->setUpdatesEnabled(true);
}

void FinestraGrafica::agg_pers(QString codice,QString partner, QString codice_padre,QString codice_madre,QString collat)
{
    QStringList argStringhe;
    argStringhe << m_path_corrente << codice << partner << codice_padre << codice_madre << m_codiceAna << collat;
    Aggiungi_persona aggiungi(this,argStringhe,imp_dbase);
    if (aggiungi.exec() == QDialog::Accepted)
    {
        QString codiceTarget;
        if (codice=="0")
        {
            codiceTarget=aggiungi.getNuovoCodice();
//            refreshScene();
        }
//        else if (codice!="0")
        else
        {
            codiceTarget=codice;
/*            GestDbase::Persona p_aggiornata = imp_dbase->get_persona(codice);
            int id = codice.toInt();
            if (m_personaItemMap.contains(id))
            {
                m_personaItemMap[id]->updateVisualizzazione(p_aggiornata);
            }
            else
            {
                refreshScene();
            }*/
        }
        refreshScene();
        if (!codiceTarget.isEmpty())
        {
            int idCercato = codiceTarget.toInt();
            // Il timer asincrono d� tempo alla QGraphicsView di elaborare il nuovo layout geometrico
            QTimer::singleShot(150, this, [this, idCercato]() {
                this->vaiAlReale(idCercato);
            });
        }
    }
//    QString data_return=aggiungi.c_ui->l_codice->text()+" "+aggiungi.c_ui->c_sex->currentText();
//    return data_return;
}

void FinestraGrafica::inserisci_progenitore()
{
    agg_pers("0","0","0","0","0");      // codice, partner, codice_padre, codice_madre
//    refreshScene();
}

void FinestraGrafica::EditItem(const GestDbase::Persona& persona)
{
    QString padre = QString::number(persona.m_codicepadre);
    QString madre = QString::number(persona.m_codicemadre);
    QString collat = QString::number(persona.m_collaterale);
    QString part = QString::number(persona.m_partner);
    agg_pers(persona.m_codice, part, padre, madre, collat);
//    refreshScene();
}

// ////////////////////////////////////////////////////////////////////////////////
void FinestraGrafica::AddPartner(const GestDbase::Persona& persona)
{
    QString testo=persona.m_codice;                 // in testo ci sono i dati anagrafici della persona della quale inseriamo il coniuge
    if (persona.m_partner!=0 && persona.m_collaterale!=m_codiceAna.toInt())
    {
        dialog_chiedi2(tr("Attenzione"), tr("Il partner di questa persona deve essere inserito tramite un albero collaterale!"));
        return;
    }
    QString codice1=persona.m_codice;
    agg_pers("0",codice1,"0","0","0");
//    refreshScene();
}

/*void FinestraGrafica::ChoosePartner(const GestDbase::Persona& persona)
{
// controlla quanti partner ci sono
    // se � zero, esce con segnale di errore
    // se � solo uno, chiede la conferma  e poi apre la window di scelta del nuovo partner
    // se sono pi� di uno, bisogna scegliere quale bisogna modificare

    QString codicePartner2;
    QString sessoPartner2;
    QString codicePartner1=persona.m_codice;       // quindi codicePartner1 � quello su cui si � cliccato
    QString sessoPartner1=persona.m_sesso;
    QStringList matrimoni=imp_dbase->get_marriage_datas(codicePartner1,2,m_codiceAna);
    int numero_matrimoni=matrimoni.length()/13;
    // ///////////////////////////////////////////////////////////////////////////
    // matrimoni 0////////////////////////////////////////////////////////////////
    // ///////////////////////////////////////////////////////////////////////////
    if (numero_matrimoni==0)
    {
        dialog_chiedi2("Non \u00C8 possibile aggiungere modificare partner visto che la persona non ne ha!","");
        return;
    }
    // ///////////////////////////////////////////////////////////////////////////
    // 1 matrimonio //////////////////////////////////////////////////////////////
    // ///////////////////////////////////////////////////////////////////////////
    else if (numero_matrimoni==1)
    {
        QString m_partner;
        if (sessoPartner1=="M")
            m_partner=matrimoni[10]+" "+matrimoni[11]+" "+matrimoni[12];
        else if (sessoPartner1=="F")
            m_partner=matrimoni[7]+" "+matrimoni[8]+" "+matrimoni[9];
        if (!dialog_chiedi("Attenzione! Vuoi modificare il partner "+m_partner+"?","Ok per modificarli, No per tornare indietro"))
            return;
        if (sessoPartner1=="M")     // il progenitore � maschio
        {
            codicePartner2=matrimoni[1];
            sessoPartner2="F";
        }
        else if (sessoPartner1=="F")    // il progenitore � donna
        {
            codicePartner2=matrimoni[0];
            sessoPartner2="M";
        }
        QStringList elencoPersone = imp_dbase->get_persone(sessoPartner2,m_codiceAna,codicePartner2);
        Scegli_persona crea(this,elencoPersone);
        if (crea.exec()==QDialog::Accepted)
        {
            int indice=crea.d_ui->tableWidget->currentRow();
//            QString testo=elencoPersone[indice];
            QString codicePartner3=elencoPersone[indice].section(' ',0,0);
            imp_dbase->edit_marr(codicePartner1 , codicePartner2 , codicePartner3);
        }






    }
    else if (numero_matrimoni>1)
    {
    Scegli_persona crea(this,elencoConiugi);
    if (crea.exec()==QDialog::Accepted)
    {
        int indice=crea.d_ui->tableWidget->currentRow();
        codicePartner2=elencoCodici[indice];
        if (sessoPartner1=="M")         // il progenitore � maschio
        {
            codicePartner2=matrimoni[indice*7+1];
            agg_pers("0","0", codicePartner1, codicePartner2);
        }
        else if (sessoPartner1=="F")    // il progenitore � donna
        {
            codicePartner2=matrimoni[indice*7+0];
            agg_pers("0","0", codicePartner2, codicePartner1);
        }
    }
    }
}*/

void FinestraGrafica::SelPartner(const GestDbase::Persona& persona1)
{
    if (!imp_dbase)
        return;

    QString codice_partner1=persona1.m_codice;
    QString sesso_partner1=persona1.m_sesso;
    int partner1=persona1.m_partner;
    int codice_ana1=persona1.m_codiceana;

    QString codice_partner2, sesso_partner2;
    int codice_ana2;
    int partner2;

    if (sesso_partner1=="M")
        sesso_partner2="F";
    else if (sesso_partner1=="F")
        sesso_partner2="M";

    // 2. Apriamo la finestra di scelta
    QStringList elencoPersone = imp_dbase->get_persone(sesso_partner2);
    Scegli_persona dialog(this, elencoPersone);
    dialog.setWindowTitle(tr("Seleziona il Partner dal database"));

    // CRITICO: Usciamo subito se l'utente annulla o preme la X
    if (dialog.exec() != QDialog::Accepted)
    {
        return;
    }

    int riga = dialog.d_ui->tableWidget->currentRow();
    if (riga == -1 || !dialog.d_ui->tableWidget->item(riga, 0))
        return; // Nessuna selezione

    QString riga_intera = dialog.d_ui->tableWidget->item(riga, 0)->text();
    QStringList parti = riga_intera.split(" - ");

    if (parti.isEmpty() || parti[0].trimmed().isEmpty())
    {
        dialog_chiedi2(tr("Errore"),tr("Formato dei dati non valido nella riga selezionata."));
        return;
    }

    codice_partner2=parti[0].trimmed();

    GestDbase::Persona persona2 = imp_dbase->get_persona(codice_partner2);
    codice_ana2=persona2.m_codiceana;
//    codice_coll2=persona2.m_collaterale;
    partner2=persona2.m_partner;
    sesso_partner2=persona2.m_sesso;

    // Controlliamo la presenza di qualsiasi tipo di legame (genitori, figli, partner)
    bool legami_partner1 = imp_dbase->haLegamiNellAlbero(persona1.m_codice);
    bool legami_partner2 = imp_dbase->haLegamiNellAlbero(persona2.m_codice);
    int valoreGhost = 0;

    // =========================================================================
    // CASO A: ENTRAMBI SONO COMPLETAMENTE LIBERI DA LEGAMI
    // =========================================================================
    if (!legami_partner1 && !legami_partner2)
    {
        // Scegliamo di mantenere fermo chi � gi� nell'albero principale (Codice_ana == "0")
        if (codice_ana1 == 0)
        {
            // Persona2 viene assorbita nell'albero "0" di Persona1
            imp_dbase->assorbiPartnerLibero(codice_partner2, codice_partner1, codice_ana1);
            codice_ana2 = codice_ana1;
            partner2 = codice_partner1.toInt();
        }
        else
        {
            // Altrimenti (Persona2 � a "0" o preferiamo Persona2), Persona1 viene assorbita da Persona2
            imp_dbase->assorbiPartnerLibero(codice_partner1, codice_partner2, codice_ana2);
            codice_ana1 = codice_ana2;
            partner1 = codice_partner2.toInt();
        }
        valoreGhost = 0; // Nessun ghost necessario
    }
    // =========================================================================
    // CASO B: SOLO PERSONA 2 � LIBERA (Viene assorbita da Persona 1)
    // =========================================================================
    else if (!legami_partner2)
    {
        imp_dbase->assorbiPartnerLibero(codice_partner2, codice_partner1, codice_ana1);
        codice_ana2 = codice_ana1;
        partner2 = codice_partner1.toInt();
        valoreGhost = 0;
    }
    // =========================================================================
    // CASO C: SOLO PERSONA 1 � LIBERA (Viene assorbita da Persona 2)
    // =========================================================================
    else if (!legami_partner1)
    {
        imp_dbase->assorbiPartnerLibero(codice_partner1, codice_partner2, codice_ana2);
        codice_ana1 = codice_ana2;
        partner1 = codice_partner2.toInt();
        valoreGhost = 0;
    }
    // =========================================================================
    // CASO D: ENTRAMBI HANNO GI� DEI LEGAMI STRUTTURATI -> SCATTA LA GRADUATORIA GHOST
    // =========================================================================
    else
    {
        int score1 = AlberoController::calcolaPunteggioGraduatoria(persona1);
        int score2 = AlberoController::calcolaPunteggioGraduatoria(persona2);

        if (score1 >= score2)
        {
            if (sesso_partner1 == "M")
                valoreGhost = 2; // Vince Marito (p1) -> Figli sotto Marito -> la Moglie (p2) diventa Ghost
            else
                valoreGhost = 1; // Vince Moglie (p1) -> Figli sotto Moglie -> il Marito (p2) diventa Ghost
        }
        else
        {
            if (sesso_partner2 == "M")
                valoreGhost = 2; // Vince Marito (p2) -> la Moglie (p1) diventa Ghost
            else
                valoreGhost = 1; // Vince Moglie (p2) -> il Marito (p1) diventa Ghost
        }
    }

    if (sesso_partner1=="M")
        imp_dbase->create_marriage(codice_partner1, codice_partner2, valoreGhost);
    else if (sesso_partner1=="F")
        imp_dbase->create_marriage(codice_partner2, codice_partner1, valoreGhost);

    refreshScene();
}

// Fase 5 refactoring: calcolaPunteggioGraduatoria spostata in
// AlberoController (logica pura, senza dipendenze da dialog/widget).

// ////////////////////////////////////////////////////////
void FinestraGrafica::AddFigli(const GestDbase::Persona& persona)
{
    if (!imp_dbase)
        return;

    QString codicePartner2;
    QString sessoPartner2;
    QString codicePartner1=persona.m_codice;       // quindi codicePartner1 � quello su cui si � cliccato
    QString sessoPartner1=persona.m_sesso;
    if (sessoPartner1=="M")
        sessoPartner2="F";
    else if (sessoPartner1=="F")
        sessoPartner2="M";

    if (persona.m_partner==0 || (persona.m_partner!=0 && persona.m_collaterale==m_codiceAna.toInt()))   // fa parte dell'albero, oppure di una albero collaterale, essendone l'iniziale
    {
        // prima di tutto controlliamo quanti partner ha
        QStringList matrimoni=imp_dbase->get_marriage_datas(codicePartner1,3,m_codiceAna);
        int numero_matrimoni=matrimoni.length()/7;
        // codicePartner1 progenitore - matrimoni 0///////////////////////////////////
        if (numero_matrimoni==0)
        {
            dialog_chiedi2(tr("Attenzione"),tr("Non \u00C8 possibile aggiungere figli ad una persona senza coniuge!"));
            return;
        }
        // codicePartner1 progenitore - matrimoni 1///////////////////////////////////
        else if (numero_matrimoni==1)
        {
            if (sessoPartner1=="M")     // il progenitore � maschio
            {
                codicePartner2=matrimoni[1];
                agg_pers("0","0", codicePartner1, codicePartner2,"0");
            }
            else if (sessoPartner1=="F")    // il progenitore � donna
            {
                codicePartner2=matrimoni[0];
                agg_pers("0","0", codicePartner2, codicePartner1,"0");
            }
        }
        // codicePartner1 progenitore - matrimoni > 1/////////////////////////////////
        else if (numero_matrimoni>1)
        {
            QStringList elencoCodici;
            QStringList elencoConiugi;
            for (int i = 0; i < numero_matrimoni; ++i)
            {
                QString codice = (sessoPartner1 == "M") ? matrimoni.value(i * 7 + 1) : matrimoni.value(i * 7 + 0);
                elencoCodici.append(codice);
                QStringList datiPartner = imp_dbase->get_anagrafica(codice, 0);
                if (datiPartner.size() >= 7)
                {
                    elencoConiugi.append(datiPartner.value(1) + " " + datiPartner.value(2) + " (" + datiPartner.value(5) + " " + datiPartner.value(6) + ")");
                }
                else
                {
                    elencoConiugi.append(tr("Codice Partner N. ") + codice + tr(" (Dati incompleti nel DB)"));
                }
            }
            Scegli_persona crea(this,elencoConiugi);
            crea.setWindowTitle("Seleziona l'altro genitore");
            if (crea.exec()==QDialog::Accepted)
            {
                int indice=crea.d_ui->tableWidget->currentRow();
                if (indice == -1)
                    return; // Sicurezza se l'utente accetta senza riga selezionata
                codicePartner2=elencoCodici[indice];
                if (sessoPartner1=="M")         // il progenitore � maschio
                    agg_pers("0","0", codicePartner1, codicePartner2,"0");
                else if (sessoPartner1=="F")    // il progenitore � donna
                    agg_pers("0","0", codicePartner2, codicePartner1,"0");
            }
            else
                return;
        }
    }
    else   // � un partner, quindi si pu� gi� manovrare
    {
        // codicePartner2 progenitore ////////////////////////////////////////////////
        int codice=persona.m_partner;
        codicePartner2=QString::number(codice);   // non � un progenitore, quindi nel child ha il codice del partner progenitore
        if (sessoPartner1=="M")         // il partner del progenitore � maschio
            agg_pers("0","0", codicePartner1, codicePartner2,"0");       // child=codice padre, padre e madre
        else if (sessoPartner1=="F")    // il progenitore � donna
            agg_pers("0","0", codicePartner2, codicePartner1,"0");       // child= codice madre, padre e madre
    }
}

void FinestraGrafica::ChooseParent(const GestDbase::Persona& persona)
{
    if (!imp_dbase)
        return;

    QString codiceFiglio=persona.m_codice;
    QString codicePadre=QString::number(persona.m_codicepadre);
    QString codiceMadre=QString::number(persona.m_codicemadre);
    QString collaterale=QString::number(persona.m_collaterale);
    QString partner=QString::number(persona.m_partner);
    QString codiceEna=QString::number(persona.m_codiceana);

    if (partner!="0" && collaterale!=m_codiceAna)     // � un partner, e non ci troviamo nell'albero collaterale
    {
        dialog_chiedi2("\u00C9 possibile attribuire i genitori solo in un albero collaterale!","");
        return;
    }
    if ((partner=="0" && codiceEna==m_codiceAna) || (partner!="0" && collaterale==m_codiceAna))
    // se fa parte dell'albero,                    o � un partner, ma � il suo albero collaterale
    {
        if (codicePadre=="0" && codiceMadre=="0")
        // se non ci sono i genitori
        {
            add_genitori aggiungi(this,m_codiceAna,codiceFiglio,imp_dbase);
            if (aggiungi.exec()==QDialog::Accepted)
            {
                codicePadre = aggiungi.getCodicePadre();
                codiceMadre = aggiungi.getCodiceMadre();
                imp_dbase->add_parents(codiceFiglio,codicePadre,codiceMadre);
                refreshScene();
            }
            else
                return;
        }
        else
        // deve modificarli
        {
            if (dialog_chiedi("Attenzione! Ci sono gi\u00E0 dei genitori! Vuoi modificarli?","Ok per modificarli, No per tornare indietro"))
            {
                add_genitori aggiungi(this,m_codiceAna,codiceFiglio,imp_dbase);
                if (aggiungi.exec()==QDialog::Accepted)
                {
                    codicePadre = aggiungi.getCodicePadre();
                    codiceMadre = aggiungi.getCodiceMadre();
                    imp_dbase->add_parents(codiceFiglio,codicePadre,codiceMadre);
                    refreshScene();
                }
                else
                    return;
            }
            else
                return;
        }

    }
}

void FinestraGrafica::AddDelRow(const GestDbase::Persona& persona)
{
    QString Codice=persona.m_codice;
    bool familiare;
    if (imp_dbase->check_presence_sons(Codice))      // se ci sono figli sono prima da eliminare
    {
        dialog_chiedi2("Questa persona ha figli; non \u00E8 possibile cancellarla! Bisogna cancellare prima i figli!","");
        return;
    }
    if (persona.m_collaterale!=0)
    {
        dialog_chiedi2("Questa persona ha un albero collaterale; non \u00E8 possibile cancellarla!\n Bisogna cancellare prima l'albero collaterale!","");
        return;
    }
    if ((persona.m_codicemadre!=0 && persona.m_codicepadre!=0) || persona.m_partner==0)
        familiare=true;
    else
        familiare=false;
    if ((familiare) && (imp_dbase->check_presence_partner(Codice)))   // se c'� un coniuge � prima da eliminare
    {
        dialog_chiedi2("Questa persona ha un partner; non \u00E8 possibile cancellarla! Bisogna cancellare prima il partner!","");
        return;
    }
    if (! dialog_chiedi(tr("Attenzione! Sei proprio sicuro di voler cancellare questa persona?"),tr("Ok per cancellare, No per tornare indietro")))
        return;
    else
        imp_dbase->delete_item(Codice);
    refreshScene();
}

void FinestraGrafica::AccessCollateralTree(const GestDbase::Persona& persona)
{
    QString Codice_ana=persona.m_codice;
    if (persona.m_partner==0)
    {
        dialog_chiedi2("Attenzione, pu\u00F2 accedere ad un albero collaterale solo un non familiare (partner di un familiare)!","");
        return;
    }
    if (m_codiceAna!="0" && persona.m_collaterale==m_codiceAna.toInt())
    {
        dialog_chiedi2("Siamo gi\u00E0 nell'albero collaterale di questa persona. Non ne puoi aprire un altro!","");
        return;
    }

    MainWindow *mainwindow = qobject_cast<MainWindow *>(window());
    if (!mainwindow)
        return;

    // =========================================================================
    // CONTROLlo SE LA FINESTRA DELL'ALBERO COLLATERALE � GI� APERTA
    // =========================================================================
    int totalTabs = mainwindow->ui->tabWidget->count();
    for (int i = 0; i < totalTabs; ++i)
    {
        FinestraGrafica *finestraEsistente = qobject_cast<FinestraGrafica*>(mainwindow->ui->tabWidget->widget(i));
        if (finestraEsistente)
        {
            if (finestraEsistente->m_codiceAna == Codice_ana)
            {
                mainwindow->ui->tabWidget->setCurrentIndex(i);
                // Il tab era gia' aperto: puo' contenere dati non aggiornati
                // (es. un matrimonio creato dopo l'ultima apertura di questo
                // tab, come un partner "ghost" aggiunto nel frattempo).
                // Ricarichiamo la scena da zero prima di navigare.
                finestraEsistente->refreshScene();
                finestraEsistente->vaiAlReale(Codice_ana.toInt());
                return; // Usciamo subito senza creare duplicati!
            }
        }
    }
    // =========================================================================

    QString cognome=persona.m_cognome;
    QString nome=persona.m_nome;
    if (persona.m_collaterale==0)   // se non esiste la finestra dell'albero collaterale
    {
        imp_dbase->set_coll(Codice_ana);    // scrive il campo Collaterale, visto che era vuoto
        // AGGIORNAMENTO GRAFICO ISTANTANEO
        if (m_personaItemMap.contains(persona.m_idscena))
        {
            PersonaItem* item = m_personaItemMap.value(persona.m_idscena);
            // Creiamo una copia della struttura dati e aggiorniamo il flag
            GestDbase::Persona p_aggiornata = persona;
            p_aggiornata.m_collaterale = persona.m_codice.toInt(); // O il valore che il DB assegna
            // Usiamo il metodo che abbiamo creato prima!
            item->updateVisualizzazione(p_aggiornata);
        }
    }
//    MainWindow *mainwindow=qobject_cast<MainWindow *>(window());
//    if (!mainwindow)
//        return;

    FinestraGrafica *nuovaFinestra = new FinestraGrafica(this, Codice_ana, m_path_corrente, imp_dbase);
    mainwindow->ui->tabWidget->addTab(nuovaFinestra, "Albero collaterale: " + nome + " " + cognome);
    int numero_tab=mainwindow->ui->tabWidget->count()-1;
    mainwindow->ui->tabWidget->setCurrentIndex(numero_tab);
}

void FinestraGrafica::CorreggiPartner(const GestDbase::Persona& persona)
{
    if (!imp_dbase)
        return;
    // GUARDIA FONDAMENTALE: questa correzione ha senso SOLO se "persona" e' un partner - libero o appartenente
    // a un albero collaterale - non un discendente diretto di sangue di questo albero. m_partner==0 e' esattamente
    // il campo che distingue le due cose in tutto il resto del codice (vedi AlberoController::calcolaPunteggioGraduatoria:
    // isDiscendenteDiretto = (p.m_partner == 0)). Un discendente diretto non puo' essere "sostituito" da qui: non e'
    // un aggancio erroneo, e' un legame di sangue - cambiarlo per errore romperebbe l'albero.
    if (persona.m_partner == 0)
    {
        dialog_chiedi2(tr("Attenzione"),
                       tr("Questa persona e' un discendente diretto di sangue di questo albero, non un "
                          "partner esterno: la correzione si applica solo a partner non appartenenti "
                          "all'albero, o appartenenti eventualmente a un ramo collaterale."));
        return;
    }

    // 1. Troviamo l'ANCORAGGIO: la persona di QUESTO albero con cui
    // "persona" risulta in coppia. Usiamo le relazioni gia' calcolate per
    // la scena corrente (imp_dbase->relazioniArray, popolate dall'ultima
    // retrieveElement1): una relazione di coppia ha idFiglio==0, e per
    // come AlberoLayoutEngine::retrieveElement2 le costruisce, il partner
    // e' sempre idGenitore2, il progenitore/ancoraggio idGenitore1. Non
    // serve quindi una query aggiuntiva: il dato e' gia' qui, coerente con
    // cio' che si vede a schermo.
    int idAncora = 0;
    for (const GestDbase::Relazione &rel : imp_dbase->relazioniArray)
    {
        if (rel.idFiglio == 0 && rel.idGenitore2 == persona.m_idscena)
        {
            idAncora = rel.idGenitore1;
            break;
        }
    }
    // Un idscena > 1000000 e' un ghost (vedi PersonaItem/AlberoLayoutEngine):
    // non ha senso correggere un partner il cui "coniuge sulla scena" e' in
    // realta' un ghost proveniente da un altro albero.
    if (idAncora == 0 || idAncora > 1000000)
    {
        dialog_chiedi2(tr("Attenzione"),
                       tr("Questa persona non risulta come partner di nessuno in questo albero "
                          "(o il/la coniuge visualizzato/a e' un ghost): impossibile individuare "
                          "il matrimonio da correggere."));
        return;
    }
    QString codiceAncora = QString::number(idAncora);
    QString codicePartnerErrato = persona.m_codice;

    if (codicePartnerErrato == codiceAncora)
    {
        dialog_chiedi2(tr("Errore"), tr("Dati incoerenti: la persona coincide con il proprio ancoraggio."));
        return;
    }

    // 2. Chiediamo conferma, mostrando con chi risulta attualmente sposata,
    // cosi' l'utente puo' verificare di aver cliccato sulla persona giusta
    // prima di procedere.
    QString nomeAncora = imp_dbase->getAnagraficaNomeCompleto(codiceAncora);
    QString nomePersona = (persona.m_nome + " " + persona.m_cognome).trimmed();
    if (!dialog_chiedi(tr("Correggi partner"),
                       tr("\"%1\" risulta sposato/a con \"%2\" in questo albero.\n\n"
                          "Se si tratta di un omonimo sbagliato, nella finestra successiva scegli "
                          "la persona corretta gia' presente nel database (dello stesso sesso).\n"
                          "Verranno aggiornati sia il matrimonio sia gli eventuali figli attribuiti "
                          "per errore a questa coppia.\n\nProcedere?")
                           .arg(nomePersona, nomeAncora.isEmpty() ? codiceAncora : nomeAncora)))
        return;

    // 3. Selezione della persona corretta: stesso sesso dell'omonimo
    // errato (stiamo correggendo un'identita', non organizzando un nuovo
    // matrimonio), esclusa implicitamente se stessa (verificato sotto).
    // Determina il sesso opposto a quello della persona da correggere
    QString sessoOpposto = (persona.m_sesso == "M") ? "F" : "M";
    // Filtra l'elenco dei candidati per sesso opposto
    QStringList elencoPersone = imp_dbase->get_persone(sessoOpposto);

//    QStringList elencoPersone = imp_dbase->get_persone(persona.m_sesso);
    Scegli_persona dialog(this, elencoPersone);
    dialog.setWindowTitle(tr("Seleziona la persona corretta dal database"));

    if (dialog.exec() != QDialog::Accepted)
        return;

    int riga = dialog.d_ui->tableWidget->currentRow();
    if (riga == -1 || !dialog.d_ui->tableWidget->item(riga, 0))
        return; // Nessuna selezione

    QString rigaIntera = dialog.d_ui->tableWidget->item(riga, 0)->text();
    QStringList parti = rigaIntera.split(" - ");
    if (parti.isEmpty() || parti[0].trimmed().isEmpty())
    {
        dialog_chiedi2(tr("Errore"), tr("Formato dei dati non valido nella riga selezionata."));
        return;
    }
    QString codicePartnerCorretto = parti[0].trimmed();

    if (codicePartnerCorretto == codicePartnerErrato)
    {
        dialog_chiedi2(tr("Attenzione"), tr("Hai selezionato la stessa persona gia' presente: nessuna modifica effettuata."));
        return;
    }
    if (codicePartnerCorretto == codiceAncora)
    {
        dialog_chiedi2(tr("Attenzione"), tr("Non puoi selezionare l'ancoraggio stesso come partner corretto."));
        return;
    }

    // 4. Applichiamo la correzione (matrimonio + figli + campo Partner,
    // tutto in un'unica transazione: vedi RelazioniRepository).
    if (imp_dbase->sostituisciPartnerErrato(codiceAncora, codicePartnerErrato, codicePartnerCorretto))
    {
        dialog_chiedi2(tr("Operazione completata"), tr("Il partner e' stato corretto: matrimonio e figli aggiornati."));
        refreshScene();
    }
    // In caso di fallimento, sostituisciPartnerErrato ha gia' mostrato
    // l'errore specifico (e fatto rollback): non serve altro qui.
}

void FinestraGrafica::Find_item_out(void)
{
    if (ui->lineEdit->text().isEmpty() && ui->lineEdit_2->text().isEmpty() && ui->lineEdit_3->text().isEmpty())
        return;
    QString cognomeCerca=ui->lineEdit->text().trimmed().toLower();
    QString nomeCerca=ui->lineEdit_2->text().trimmed().toLower();
    QString annoCerca=ui->lineEdit_3->text().trimmed().toLower();

    if (!imp_dbase)
        return;

    QStringList itemsTrovati=imp_dbase->find_items(cognomeCerca, nomeCerca, annoCerca);

    if (itemsTrovati.isEmpty())
    {
        dialog_chiedi2(tr("Ricerca fallita"), tr("Nessuna persona trovata con questo nome"));
        return;
    }
//    Scegli_persona *crea=new Scegli_persona(this,itemsTrovati);
//    if (crea->exec()==Scegli_persona::Accepted)
    Scegli_persona crea(this,itemsTrovati);
    if (crea.exec()==QDialog::Accepted)
    {
        if (!crea.d_ui->tableWidget->currentItem())
            return; // Sicurezza nel caso non ci sia nessuna selezione attiva

        QString testo=crea.d_ui->tableWidget->currentItem()->text();
        QStringList numbers = testo.split(QRegularExpression("\\D+"), Qt::SkipEmptyParts);

        // ?? PROTEZIONE ANTICRASH: Verifichiamo che la stringa contenesse effettivamente dei numeri estratti
        if ((numbers.size() < 2) ||(numbers.isEmpty()))
        {
            dialog_chiedi2(tr("Errore"), tr("Formato dei codici non valido nella riga selezionata!"));
            return;
        }

        int codiceUnivocoTrovato=numbers[0].toInt();

        // 2. Recuperiamo la persona dal database per leggere in modo CERTO il suo Codice_ana principale
        GestDbase::Persona personaTrovata = imp_dbase->get_persona(QString::number(codiceUnivocoTrovato));

        // Determiniamo il codice dell'albero di appartenenza della persona
        QString codiceAnaTrovato = QString::number(personaTrovata.m_codiceana);

//        QString codiceAnaTrovato=numbers.last();

        QTabWidget* tabWidget = nullptr;
        QWidget *topLevel = this->topLevelWidget();
        if (topLevel)
        {
            tabWidget = topLevel->findChild<QTabWidget*>();
        }

        if (!tabWidget)
        {
            dialog_chiedi2(tr("Errore"),tr("Impossibile trovare il contenitore delle schede."));
            return;
        }

        FinestraGrafica* finestraTarget = nullptr;

        // 3. Verifica se il Tab con quel codiceAna � gi� aperto nel TabWidget
        for (int i = 0; i < tabWidget->count(); ++i)
        {
            FinestraGrafica *f = qobject_cast<FinestraGrafica*>(tabWidget->widget(i));
            if (f && f->m_codiceAna == codiceAnaTrovato)
            {
                finestraTarget = f;
                tabWidget->setCurrentIndex(i); // Sposta il focus sul tab esistente
                break;
            }
        }

        // 4. Se il Tab non � aperto, lo creiamo dinamicamente
        if (!finestraTarget)
        {
            QStringList nomi = imp_dbase->get_anagrafica(codiceAnaTrovato, 0);
            QString titoloTab = tr("Albero collaterale: ") + nomi.value(2) + " " + nomi.value(1);

            if (nomi.isEmpty() || (nomi.value(1).isEmpty() && nomi.value(2).isEmpty())) {
                titoloTab = tr("Albero Collaterale N. ") + codiceAnaTrovato;
            }

            // Usiamo topLevel o tabWidget come parent per la corretta gestione memoria di Qt
            finestraTarget = new FinestraGrafica(tabWidget, codiceAnaTrovato, m_path_corrente, imp_dbase);
            finestraTarget->setAttribute(Qt::WA_DeleteOnClose);

            tabWidget->addTab(finestraTarget, titoloTab);
            tabWidget->setCurrentWidget(finestraTarget);
        }

        // 5. Salto asincrono per dare il tempo alla vista di completare il caricamento geometrico dei nodi
        QTimer::singleShot(250, finestraTarget, [finestraTarget, codiceUnivocoTrovato]()
        {
            // Verifichiamo se il codice cercato (idscena o idreale) � mappato direttamente
            if (finestraTarget->m_personaItemMap.contains(codiceUnivocoTrovato))
            {
                PersonaItem* item = finestraTarget->m_personaItemMap.value(codiceUnivocoTrovato);
                finestraTarget->highlightAndCenter(item);
            }
            else
            {
                // Se non lo trova direttamente tramite ID scena, usiamo il nostro salto protetto sui nodi reali
                finestraTarget->vaiAlReale(codiceUnivocoTrovato);
            }
        });
    }
}

void FinestraGrafica::highlightAndCenter(PersonaItem* item)
{
    if (!item)
        return;
    m_scene->clearSelection();
    item->setSelected(true);
    item->update();
    // Centra la vista sull'item con un'animazione fluida (se supportata)
    ui->graphicsView->centerOn(item);
}

bool FinestraGrafica::eventFilter(QObject *obj, QEvent *event)
{
    // 1. Gestione della Rotella del Mouse sulla Viewport (Il tuo zoom logaritmico automatico)
    if (obj == ui->graphicsView->viewport() && event->type() == QEvent::Wheel)
    {
        QWheelEvent *wheelEvent = static_cast<QWheelEvent *>(event);

        // Determiniamo la direzione dello zoom (sopra o sotto)
        int delta = wheelEvent->angleDelta().y();
        int step = (delta > 0) ? 2 : -2; // Incrementi o decrementi fluidi di 2 unit�

        // Calcoliamo il nuovo valore dello slider restando nei limiti 0-100
        int newValue = qBound(0, ui->verticalSlider->value() + step, 100);

        // Aggiornando lo slider, scatta automaticamente on_verticalSlider_valueChanged
        ui->verticalSlider->setValue(newValue);

        return true; // L'evento � stato catturato e gestito con successo, non si propaga oltre
    }

    // 2. Controllo di sicurezza sulla tastiera (Se l'utente preme tasti mentre naviga l'albero)
    if (obj == ui->graphicsView && event->type() == QEvent::KeyPress)
    {
        QKeyEvent *keyEvent = static_cast<QKeyEvent *>(event);
        if (keyEvent->key() == Qt::Key_F3)
        {
            Find_item_out();
            return true;
        }
    }

    // Deleghiamo qualsiasi altro evento standard alla classe base QDialog
    return QDialog::eventFilter(obj, event);
}


void FinestraGrafica::gestisciRichiestaSalto(int idReale)
{
    if (!imp_dbase)
        return;

    // 1. Chiediamo al database a quale albero appartiene la persona reale
    GestDbase::Persona personaReale = imp_dbase->get_persona(QString::number(idReale));
    if (personaReale.m_codice.isEmpty())
        return;

    QString codiceAnaDestinazione = QString::number(personaReale.m_codiceana);



    // modifica di Gemini INIZIO

    // Se stiamo cercando di tornare all'albero del partner (es. albero principale "0")
    if (personaReale.m_partner != 0 && codiceAnaDestinazione == this->m_codiceAna)
    {
        GestDbase::Persona partner = imp_dbase->get_persona(QString::number(personaReale.m_partner));
        if (!partner.m_codice.isEmpty())
        {
            codiceAnaDestinazione = QString::number(partner.m_codiceana);
        }
    }

    // modifica di Gemini FINE


    // =========================================================================
    // CASO A: IL REALE � NELLO STESSO ALBERO (Consanguinei)
    // =========================================================================
    if (this->m_codiceAna == codiceAnaDestinazione)
    {
        this->vaiAlReale(idReale);
        return;
    }
    // Recuperiamo il TabWidget della MainWindow per l'inserimento a schede
    QTabWidget* tabWidget = nullptr;
    QWidget *topLevel = this->topLevelWidget();
    if (topLevel)
        tabWidget = topLevel->findChild<QTabWidget*>();

    if (!tabWidget)
    {
        dialog_chiedi2("Attenzione","QTabWidget non trovato nella gerarchia dei widget!");
        return;
    }


    // =========================================================================
    // CASO B: L'ALBERO COLLATERALE � GI� APERTO IN UN TAB
    // =========================================================================
    if (tabWidget)
    {
        for (int i = 0; i < tabWidget->count(); ++i)
        {
            FinestraGrafica* finestraTab = qobject_cast<FinestraGrafica*>(tabWidget->widget(i));
            if (finestraTab && finestraTab->m_codiceAna == codiceAnaDestinazione)
            {
                tabWidget->setCurrentIndex(i); // Cambia scheda
                // Stesso motivo del caso precedente: il tab potrebbe non
                // riflettere ancora modifiche fatte dopo la sua ultima apertura.
                finestraTab->refreshScene();
                finestraTab->vaiAlReale(idReale); // Sposta la telecamera nella scheda bersaglio
                return;
            }
        }
    }
    // =========================================================================
    // CASO C: L'ALBERO COLLATERALE � CHIUSO -> CREIAMO IL NUOVO TAB
    // =========================================================================
    QWidget* parentPerNuovaFinestra = tabWidget ? qobject_cast<QWidget*>(tabWidget) : this->parentWidget();

    FinestraGrafica *finestraTarget = new FinestraGrafica(parentPerNuovaFinestra, codiceAnaDestinazione, m_path_corrente, imp_dbase);
    finestraTarget->setAttribute(Qt::WA_DeleteOnClose);

    if (tabWidget)
    {
        // 1. Recuperiamo i dati della persona PONTE (quella che ha il Codice uguale al codiceAnaDestinazione)
        GestDbase::Persona personaPonte = imp_dbase->get_persona(codiceAnaDestinazione);

        // 2. Componiamo il titolo del Tab con Nome e Cognome
        QString titoloTab = QString(tr("Albero Collaterale: %1 %2"))
                                .arg(personaPonte.m_nome)
                                .arg(personaPonte.m_cognome);

        // Se per qualche motivo la query non trova la persona, usiamo un fallback di sicurezza
        if (personaPonte.m_nome.isEmpty() && personaPonte.m_cognome.isEmpty())
        {
            titoloTab = tr("Albero Collaterale N. ") + codiceAnaDestinazione;
            // ?? Integrazione dialog_scelta2 per segnalare l'anomalia di dati
            dialog_chiedi2(tr("Avviso"),tr("Impossibile recuperare i dati anagrafici per la persona ponte/nIl tab verr\u00E0 creato con un nome generico."));
        }
        int nuovoIndex = tabWidget->addTab(finestraTarget, titoloTab);
        tabWidget->setCurrentIndex(nuovoIndex); // Rende il widget visibile
        // Eseguiamo il popolamento e il salto asincrono ora che le variabili hanno i valori corretti
        QTimer::singleShot(150, finestraTarget, [finestraTarget, idReale]()
                       {
//                           finestraTarget->refreshScene();
                           finestraTarget->vaiAlReale(idReale);
                       });
    }
}
