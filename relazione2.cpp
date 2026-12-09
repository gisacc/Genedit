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
#include <QSet>

Relazione::Relazione(QWidget *parent,int indice2, QString path_corrente, GestDbase* database)
    : QDialog(parent)
    , h_ui(new Ui::Relazione)
{
    Q_UNUSED(path_corrente); // Annulla il warning del parametro inutilizzato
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
        dialog_chiedi2(tr("ATTENZIONE"), tr("Per procedere scegliere due persone!"));
        return;
    }

    // Leggiamo il contenuto delle due comboBox
    QString testo1 = h_ui->comboBox->currentText();
    QString testo2 = h_ui->comboBox_2->currentText();
    // Estrapoliamo il codice dalle stringhe del testo e recuperiamo l'anagrafica ed i codiceAna
    QString Codice1 = testo1.section(' ', 0, 0);
    QStringList dati_persona1 = imp_dbase->get_anagrafica(Codice1, 0);
    QString Codice2 = testo2.section(' ', 0, 0);
    QStringList dati_persona2 = imp_dbase->get_anagrafica(Codice2, 0);

    if (dati_persona1.size() <= AnagCol_CodiceAna || dati_persona2.size() <= AnagCol_CodiceAna)
    {
        dialog_chiedi2(tr("ATTENZIONE"), tr("Impossibile leggere l'anagrafica completa di una delle due persone selezionate."));
        return;
    }

    QString Codiceana1 = dati_persona1[AnagCol_CodiceAna];
    QString Codiceana2 = dati_persona2[AnagCol_CodiceAna];

    // =========================================================================
    // CASO 1: STESSO ALBERO GENEALOGICO
    // =========================================================================
    if (Codiceana1 == Codiceana2)
    {
        relazioneStessoAlbero(Codice1, Codice2, Codiceana1);
        return;
    }

    // =========================================================================
    // CASO 2: ALBERI DIFFERENTI (eventualmente attraverso piu' alberi
    // collaterali annidati)
    // =========================================================================
    relazioneAlberiDiversi(Codice1, Codiceana1, Codice2, Codiceana2);
}

void Relazione::relazioneStessoAlbero(const QString &codice1, const QString &codice2, const QString &codiceAna)
{
    QList<Antenato> lista1 = imp_dbase->getListAncestors(codice1, codiceAna);
    QList<Antenato> lista2 = imp_dbase->getListAncestors(codice2, codiceAna);

    if (lista1.isEmpty() || lista2.isEmpty())
    {
        dialog_chiedi2(tr("INFO"), tr("Impossibile recuperare i rami degli antenati."));
        h_ui->pushStampa->setEnabled(false);
        return;
    }

    bool trovato = false;
    int rigaAntenatoComune1 = 0;
    int rigaAntenatoComune2 = 0;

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
        QStringList percorso1 = costruisciPercorso(lista1, rigaAntenatoComune1);
        QStringList percorso2 = costruisciPercorso(lista2, rigaAntenatoComune2);

        int livelloMassimo = qMax(rigaAntenatoComune1, rigaAntenatoComune2);
        mostraRisultato(percorso1, percorso2, QString::number(livelloMassimo));
        h_ui->pushStampa->setEnabled(true);
    }
    else
    {
        dialog_chiedi2(tr("INFO"), tr("Nessun antenato comune trovato tra i due rami."));
        h_ui->pushStampa->setEnabled(false);
    }
}

QStringList Relazione::costruisciPercorso(const QList<Antenato> &lista, int generazioneAntenatoComune)
{
    QStringList percorso;
    for (int g = generazioneAntenatoComune; g >= 1; --g)
    {
        QString discendente = "";
        QString partner = "";
        for (const Antenato &ant : lista)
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
        // Emettiamo SEMPRE due elementi per generazione (discendente +
        // partner, quest'ultimo "-" se assente), invece di omettere lo slot
        // del partner quando manca. Chi legge il percorso a valle consuma
        // sempre esattamente due elementi per riga: omettere lo slot
        // mancante disallineava le generazioni successive nell'array.
        if (!discendente.isEmpty())
        {
            percorso << discendente;
            percorso << (partner.isEmpty() ? "-" : partner);
        }
    }
    return percorso;
}

// =========================================================================
// CASO "ALBERI DIVERSI"
// =========================================================================

QStringList Relazione::catenaAlberi(const QString &codiceAnaIniziale)
{
    QStringList catena;
    QString alberoCorrente = codiceAnaIniziale;
    catena << alberoCorrente;

    int guardia = 0; // sicurezza anti-loop-infinito in caso di dati corrotti (es. ciclo A->B->A)
    while (alberoCorrente != "0" && guardia < 50)
    {
        guardia++;
        QStringList datiPonte = imp_dbase->get_persona_by_collaterale(alberoCorrente.toInt());
        if (datiPonte.size() < 3)
            break; // catena interrotta: probabile record orfano (vedi IntegrityChecker)

        QString alberoGenitore = datiPonte[2];
        if (alberoGenitore.isEmpty() || alberoGenitore == alberoCorrente)
            break; // dato incoerente, ci fermiamo per sicurezza

        catena << alberoGenitore;
        alberoCorrente = alberoGenitore;
    }
    return catena;
}

bool Relazione::trovaAlberoComune(const QStringList &catena1, const QStringList &catena2, int &idx1, int &idx2)
{
    QSet<QString> presentiInCatena2;
    for (const QString &t : catena2)
        presentiInCatena2.insert(t);

    for (int i = 0; i < catena1.size(); ++i)
    {
        if (presentiInCatena2.contains(catena1[i]))
        {
            idx1 = i;
            idx2 = catena2.indexOf(catena1[i]);
            return true;
        }
    }
    return false;
}

QList<Antenato> Relazione::ascendenzaPropriaAlbero(const QString &codicePonte)
{
    QList<Antenato> ancestors;
    QStringList datiPonte = imp_dbase->get_anagrafica(codicePonte, 0);
    if (datiPonte.size() <= AnagCol_CodiceMadre)
        return ancestors;

    int i = 1;
    // La persona ponte e' sempre trattata come discendente diretto ("D") in
    // questo contesto, indipendentemente dal suo campo Partner (che e'
    // sempre diverso da zero, essendo un requisito per diventare ponte): il
    // suo vero coniuge appartiene all'albero genitore, non a questo, quindi
    // qui la vogliamo come radice della sua PROPRIA ascendenza.
    ancestors.append({datiPonte[AnagCol_Cognome] + " " + datiPonte[AnagCol_Nome] + " - " + datiPonte[AnagCol_NascitaData], i, "D"});
    QString codicePadre = datiPonte[AnagCol_CodicePadre];
    QString codiceMadre = datiPonte[AnagCol_CodiceMadre];

    // Protezione anti-loop-infinito, coerente con la stessa correzione in
    // PersonaRepository::getListAncestors: teniamo traccia dei codici gia'
    // incontrati e limitiamo comunque le iterazioni, in caso di dati
    // corrotti (es. un ciclo nei riferimenti Codice_padre/Codice_madre).
    QSet<QString> visitati;
    visitati.insert(codicePonte);
    int guardia = 0;

    while (true)
    {
        if ((codicePadre == "0" || codicePadre.isEmpty()) && (codiceMadre == "0" || codiceMadre.isEmpty()))
            break;
        if (visitati.contains(codicePadre) || visitati.contains(codiceMadre) || ++guardia > 200)
            break; // ciclo nei dati, o risalita anomala troppo lunga: ci fermiamo per sicurezza
        visitati.insert(codicePadre);
        visitati.insert(codiceMadre);
        i++;
        QStringList datiPersona1 = imp_dbase->get_anagrafica(codicePadre, 0);
        QStringList datiPersona2 = imp_dbase->get_anagrafica(codiceMadre, 0);
        if (datiPersona1.size() <= AnagCol_Partner || datiPersona2.size() <= AnagCol_Partner)
            break; // dati incompleti/orfani: ci fermiamo per sicurezza

        if (datiPersona1[AnagCol_Partner] == "0")
        {
            ancestors.append({datiPersona1[AnagCol_Cognome] + " " + datiPersona1[AnagCol_Nome] + " - " + datiPersona1[AnagCol_NascitaData], i, "D"});
            ancestors.append({datiPersona2[AnagCol_Cognome] + " " + datiPersona2[AnagCol_Nome] + " - " + datiPersona2[AnagCol_NascitaData], i, "P"});
            codicePadre = datiPersona1[AnagCol_CodicePadre];
            codiceMadre = datiPersona1[AnagCol_CodiceMadre];
        }
        else if (datiPersona2[AnagCol_Partner] == "0")
        {
            ancestors.append({datiPersona2[AnagCol_Cognome] + " " + datiPersona2[AnagCol_Nome] + " - " + datiPersona2[AnagCol_NascitaData], i, "D"});
            ancestors.append({datiPersona1[AnagCol_Cognome] + " " + datiPersona1[AnagCol_Nome] + " - " + datiPersona1[AnagCol_NascitaData], i, "P"});
            codicePadre = datiPersona2[AnagCol_CodicePadre];
            codiceMadre = datiPersona2[AnagCol_CodiceMadre];
        }
        else
        {
            // Nessuno dei due genitori e' un discendente diretto (caso
            // anomalo, entrambi con Partner!=0): non sappiamo da che parte
            // proseguire, ci fermiamo qui per evitare di seguire un ramo
            // scelto arbitrariamente.
            break;
        }
    }
    return ancestors;
}

bool Relazione::costruisciSegmento(const QList<Antenato> &listaA, const QList<Antenato> &listaB,
                                   const QString &titolo, SegmentoRelazione &segmento)
{
    int genA = 0, genB = 0;
    bool trovato = false;

    for (const Antenato &a : listaA)
    {
        if (a.anagrafica.trimmed().isEmpty() || a.anagrafica.contains("-  -"))
            continue;
        for (const Antenato &b : listaB)
        {
            if (a.anagrafica == b.anagrafica)
            {
                genA = a.generazione;
                genB = b.generazione;
                trovato = true;
                break;
            }
        }
        if (trovato)
            break;
    }

    if (!trovato)
        return false;

    QStringList percorsoA = costruisciPercorso(listaA, genA);
    QStringList percorsoB = costruisciPercorso(listaB, genB);

    // Capostipite (ed eventuale partner) = la PRIMA RIGA (2 elementi:
    // discendente + partner-o-"-") di qualunque percorso sia non vuoto.
    // Per costruzione, la prima riga di percorsoA e percorsoB e' la STESSA
    // (e' letteralmente l'antenato comune appena trovato), quindi la
    // rimuoviamo da ENTRAMBI - un'intera riga alla volta, mai un singolo
    // elemento: rimuovere solo il discendente e lasciare il partner-o-"-"
    // pendente in testa disallineava tutte le righe successive.
    QString capostipite, capostipitePartner;
    if (!percorsoA.isEmpty())
    {
        capostipite = percorsoA.at(0);
        capostipitePartner = percorsoA.size() > 1 ? percorsoA.at(1) : QString();
    }
    else if (!percorsoB.isEmpty())
    {
        capostipite = percorsoB.at(0);
        capostipitePartner = percorsoB.size() > 1 ? percorsoB.at(1) : QString();
    }

    auto rimuoviPrimaRiga = [](QStringList &percorso) {
        if (percorso.size() >= 2) { percorso.removeFirst(); percorso.removeFirst(); }
        else if (percorso.size() == 1) percorso.removeFirst();
    };
    if (!percorsoA.isEmpty() && percorsoA.at(0) == capostipite)
        rimuoviPrimaRiga(percorsoA);
    if (!percorsoB.isEmpty() && percorsoB.at(0) == capostipite)
        rimuoviPrimaRiga(percorsoB);

    segmento.titolo = titolo;
    segmento.capostipite = capostipite;
    segmento.capostipitePartner = capostipitePartner;
    segmento.percorsoSinistra = percorsoA;
    segmento.percorsoDestra = percorsoB;
    return true;
}

QList<Relazione::SegmentoRelazione> Relazione::costruisciSegmentiSalti(const QString &codicePartenza,
                                                                       const QStringList &ponti)
{
    QList<SegmentoRelazione> segmenti;
    QString entrata = codicePartenza;

    for (int k = 0; k < ponti.size(); ++k)
    {
        const QString &alberoSalto = ponti[k]; // = Codice della persona ponte di questo salto

        QList<Antenato> listaEntrata = imp_dbase->getListAncestors(entrata, alberoSalto);
        QList<Antenato> listaPonte = ascendenzaPropriaAlbero(alberoSalto);

        QString nomePonte = imp_dbase->getAnagraficaNomeCompleto(alberoSalto);
        QString titolo = tr("Albero collaterale di ") + (nomePonte.isEmpty() ? alberoSalto : nomePonte);

        SegmentoRelazione segmento;
        if (!costruisciSegmento(listaEntrata, listaPonte, titolo, segmento))
            break; // catena interrotta (dati mancanti): il chiamante avvisera' l'utente

        // Testo della persona ponte cosi' come appare nella propria
        // ascendenza (generazione1, sempre il primo elemento inserito da
        // ascendenzaPropriaAlbero): serve per ritrovarla, con
        // rigaDiPersonaNelSegmento, sia in questo segmento sia in quello
        // "esterno" a cui si aggancia, per allinearla esattamente.
        segmento.testoPonte = listaPonte.isEmpty() ? QString() : listaPonte.first().anagrafica;

        segmenti.append(segmento);
        entrata = alberoSalto; // il prossimo salto (piu' vicino all'albero comune) riparte da qui
    }
    return segmenti;
}

void Relazione::relazioneAlberiDiversi(const QString &codice1, const QString &codiceAna1,
                                       const QString &codice2, const QString &codiceAna2)
{
    QStringList catena1 = catenaAlberi(codiceAna1);
    QStringList catena2 = catenaAlberi(codiceAna2);

    int idx1 = -1, idx2 = -1;
    if (!trovaAlberoComune(catena1, catena2, idx1, idx2))
    {
        dialog_chiedi2(tr("ATTENZIONE"),
                       tr("Non e' stato possibile individuare un albero comune fra le due persone "
                          "(la catena di alberi collaterali risulta interrotta)."));
        h_ui->pushStampa->setEnabled(false);
        return;
    }

    QString alberoComune = catena1[idx1];
    QStringList ponti1 = catena1.mid(0, idx1);
    QStringList ponti2 = catena2.mid(0, idx2);

    QList<SegmentoRelazione> segmenti1 = costruisciSegmentiSalti(codice1, ponti1);
    QList<SegmentoRelazione> segmenti2 = costruisciSegmentiSalti(codice2, ponti2);

    if (segmenti1.size() != ponti1.size() || segmenti2.size() != ponti2.size())
    {
        dialog_chiedi2(tr("INFO"),
                       tr("Impossibile ricostruire completamente la catena di alberi collaterali: "
                          "mancano dei dati (ad esempio i genitori di una persona ponte non sono ancora "
                          "stati inseriti nel proprio albero collaterale)."));
        h_ui->pushStampa->setEnabled(false);
        return;
    }

    QString ingresso1 = ponti1.isEmpty() ? codice1 : ponti1.last();
    QString ingresso2 = ponti2.isEmpty() ? codice2 : ponti2.last();

    QList<Antenato> listaIngresso1 = imp_dbase->getListAncestors(ingresso1, alberoComune);
    QList<Antenato> listaIngresso2 = imp_dbase->getListAncestors(ingresso2, alberoComune);

    SegmentoRelazione segmentoComune;
    if (!costruisciSegmento(listaIngresso1, listaIngresso2, tr("Antenato comune"), segmentoComune))
    {
        dialog_chiedi2(tr("INFO"), tr("Nessun antenato comune trovato, nemmeno passando per gli alberi collaterali."));
        h_ui->pushStampa->setEnabled(false);
        return;
    }

    QString testoIngresso1 = listaIngresso1.isEmpty() ? QString() : listaIngresso1.first().anagrafica;
    QString testoIngresso2 = listaIngresso2.isEmpty() ? QString() : listaIngresso2.first().anagrafica;

    mostraRisultatoMultiAlbero(segmenti1, segmenti2, segmentoComune, testoIngresso1, testoIngresso2);
    h_ui->pushStampa->setEnabled(true);
}

int Relazione::rigaDiPersonaNelSegmento(const SegmentoRelazione &segmento, const QString &nomeCercato,
                                        ColonnaSegmento *colonnaTrovata)
{
    if (nomeCercato.isEmpty())
        return -1;

    if (segmento.capostipite == nomeCercato)
    {
        if (colonnaTrovata)
            *colonnaTrovata = ColonnaSegmento::CapostipiteSinistra;
        return 0;
    }
    if (segmento.capostipitePartner == nomeCercato)
    {
        if (colonnaTrovata)
            *colonnaTrovata = ColonnaSegmento::CapostipiteDestra;
        return 0;
    }

    // Da quando costruisciPercorso emette sempre coppie [discendente,
    // partner-o-"-"], ogni riga occupa esattamente due elementi consecutivi.
    int riga = 1;
    for (int i = 0; i < segmento.percorsoSinistra.size(); i += 2)
    {
        if (segmento.percorsoSinistra[i] == nomeCercato ||
            (i + 1 < segmento.percorsoSinistra.size() && segmento.percorsoSinistra[i + 1] == nomeCercato))
        {
            if (colonnaTrovata)
                *colonnaTrovata = ColonnaSegmento::Sinistra;
            return riga;
        }
        riga++;
    }

    riga = 1;
    for (int i = 0; i < segmento.percorsoDestra.size(); i += 2)
    {
        if (segmento.percorsoDestra[i] == nomeCercato ||
            (i + 1 < segmento.percorsoDestra.size() && segmento.percorsoDestra[i + 1] == nomeCercato))
        {
            if (colonnaTrovata)
                *colonnaTrovata = ColonnaSegmento::Destra;
            return riga;
        }
        riga++;
    }

    return -1;
}

int Relazione::disegnaCapostipite(QGraphicsScene *scene, const QString &capostipite,
                                  const QString &capostipitePartner, int y, int centroX)
{
    const int rectWidth = 180;
    const int rectHeight = 60;

    if (capostipite.isEmpty())
        return y;

    if (!capostipitePartner.isEmpty() && capostipitePartner.trimmed() != "-")
    {
        int xD = centroX - rectWidth;
        int xP = centroX;
        scene->addRect(xD, y, rectWidth, rectHeight, QPen(Qt::blue, 2.5), QBrush(Qt::white));
        QGraphicsTextItem *t1 = scene->addText(capostipite);
        t1->setDefaultTextColor(Qt::black);
        t1->setPos(xD + 5, y + 5);
        t1->setTextWidth(rectWidth - 10);

        scene->addRect(xP, y, rectWidth, rectHeight, QPen(Qt::darkGray, 1.5, Qt::DashLine), QBrush(QColor(250, 250, 250)));
        QGraphicsTextItem *t2 = scene->addText(capostipitePartner);
        t2->setDefaultTextColor(Qt::black);
        t2->setPos(xP + 5, y + 5);
        t2->setTextWidth(rectWidth - 10);
    }
    else
    {
        int x = centroX - rectWidth / 2;
        scene->addRect(x, y, rectWidth, rectHeight, QPen(Qt::blue, 2.5), QBrush(Qt::white));
        QGraphicsTextItem *t = scene->addText(capostipite);
        t->setDefaultTextColor(Qt::black);
        t->setPos(x + 5, y + 5);
        t->setTextWidth(rectWidth - 10);
    }
    return y + rectHeight;
}

int Relazione::disegnaColonnaGenerica(QGraphicsScene *scene, const QStringList &percorso,
                                      int posXSinistra, int yStep, int startY, int centroCapostipite)
{
    const int rectWidth = 180;
    const int rectHeight = 60;
    int posXDestra = posXSinistra + rectWidth + 10;

    int lastY = startY - yStep;
    int livello = 0;

    for (int i = 0; i < percorso.size(); )
    {
        QString discendente = percorso[i];
        i++;
        QString partner;
        if (i < percorso.size())
        {
            partner = percorso[i];
            i++;
        }

        int posY = startY + (livello * yStep);

        scene->addRect(posXSinistra, posY, rectWidth, rectHeight, QPen(Qt::black, 1.5), QBrush(Qt::white));
        QGraphicsTextItem *t1 = scene->addText(discendente);
        t1->setDefaultTextColor(Qt::black);
        t1->setPos(posXSinistra + 5, posY + 5);
        t1->setTextWidth(rectWidth - 10);

        if (!partner.isEmpty() && partner.trimmed() != "-")
        {
            scene->addRect(posXDestra, posY, rectWidth, rectHeight, QPen(Qt::darkGray, 1, Qt::DashLine), QBrush(QColor(250, 250, 250)));
            QGraphicsTextItem *t2 = scene->addText(partner);
            t2->setDefaultTextColor(Qt::black);
            t2->setPos(posXDestra + 5, posY + 5);
            t2->setTextWidth(rectWidth - 10);
        }

        int centroX = posXSinistra + rectWidth / 2;
        if (livello == 0)
            // Prima riga: la linea parte davvero dal centro del capostipite
            // (stesso stile "a ventaglio" del caso stesso-albero), non da
            // una X scollegata dalla sua casella.
            scene->addLine(centroCapostipite, startY - yStep + rectHeight, centroX, posY, QPen(Qt::black, 1.5));
        else
            scene->addLine(centroX, lastY + rectHeight, centroX, posY, QPen(Qt::black, 1.5));

        lastY = posY;
        livello++;
    }
    return lastY + rectHeight;
}

void Relazione::mostraRisultatoMultiAlbero(const QList<SegmentoRelazione> &segmenti1,
                                           const QList<SegmentoRelazione> &segmenti2,
                                           const SegmentoRelazione &segmentoComune,
                                           const QString &testoIngresso1, const QString &testoIngresso2)
{
    const int rectWidth = 180;
    const int rectHeight = 60;
    const int yStep = 95;
    const int margine = 50;
    // Le due colonne di un salto (ponte/entrata) restano vicine al proprio
    // centroX: la colonna "ponte" (che deve ricollegarsi verso il centro
    // del disegno) sta dal lato rivolto verso l'albero principale, la
    // colonna "entrata" (che non deve ricollegarsi a nient'altro) sta dal
    // lato piu' esterno - cosi' il collegamento e' sempre il piu' breve
    // possibile, invece di dover attraversare l'intero salto.
    const int reachVersoCentro = 60;
    const int reachVersoEsterno = 20;

    struct Posizionamento {
        int capostipiteY;
        int centroX;
        int colEntrataX;
        int colPonteX;
        int connettoreY;
        int connettoreX;
    };

    // -----------------------------------------------------------------
    // FASE 1: calcoliamo TUTTE le posizioni prima di disegnare qualsiasi
    // cosa, tenendo traccia degli estremi minimi/massimi realmente
    // occupati (per dimensionare la scena esattamente su quanto serve) e
    // calcolando la posizione della persona ponte UNA SOLA VOLTA per
    // segmento: sia il ridimensionamento sia il disegno vero e proprio
    // (Fase 2) riusano questi stessi valori, cosi' non possono
    // disallinearsi fra loro.
    // -----------------------------------------------------------------
    const int capostipiteComuneY = 0; // riferimento provvisorio, traslato nella Fase 2

    // Estremi minimi: solo la larghezza della coppia capostipite comune
    // (invece di un margine forfettario esagerato), cosi' la distanza dei
    // salti si adatta a quanto l'albero principale occupa VERAMENTE.
    int minX = -200, maxX = 200;
    int minY = capostipiteComuneY, maxY = capostipiteComuneY;

    auto aggiornaEstremiPercorso = [&](int posXSinistra, int startYColonna, const QStringList &percorso) {
        int leftX = posXSinistra;
        int rightX = posXSinistra + rectWidth * 2 + 10; // colonna + eventuale partner affiancato
        minX = qMin(minX, leftX);
        maxX = qMax(maxX, rightX);
        if (!percorso.isEmpty())
        {
            int numRighe = percorso.size() / 2;
            int fondoY = startYColonna + qMax(numRighe - 1, 0) * yStep + rectHeight;
            minY = qMin(minY, startYColonna - yStep);
            maxY = qMax(maxY, fondoY);
        }
    };

    aggiornaEstremiPercorso(-380, capostipiteComuneY + yStep, segmentoComune.percorsoSinistra);
    aggiornaEstremiPercorso(20, capostipiteComuneY + yStep, segmentoComune.percorsoDestra);

    // Ingombro reale dell'albero principale, PRIMA di aggiungere i salti:
    // serve a calcolare quanto distante deve stare il primo salto di
    // ciascun lato per non sovrapporglisi, senza indovinare un margine
    // fisso troppo largo o troppo stretto.
    int limiteSinistroComune = minX;
    int limiteDestroComune = maxX;

    // Posizione della persona ponte all'interno dell'antenato comune, punto
    // di partenza per l'aggancio del primo salto di ciascun lato. La X
    // restituita e' sempre il centro della casella ESATTA in cui compare
    // (sinistra o destra della coppia capostipite, o una delle due
    // colonne), non un valore approssimato o il confine fra due caselle.
    auto posizioneNelComune = [&](const QString &testo) {
        ColonnaSegmento colonna;
        int riga = rigaDiPersonaNelSegmento(segmentoComune, testo, &colonna);
        if (riga < 0) { riga = 0; colonna = ColonnaSegmento::CapostipiteDestra; }
        int x = 0;
        if (colonna == ColonnaSegmento::CapostipiteSinistra) x = -rectWidth / 2;
        else if (colonna == ColonnaSegmento::CapostipiteDestra) x = rectWidth / 2;
        else if (colonna == ColonnaSegmento::Sinistra) x = -380 + rectWidth / 2;
        else if (colonna == ColonnaSegmento::Destra) x = 20 + rectWidth / 2;
        return QPair<int,int>(x, capostipiteComuneY + riga * yStep);
    };

    QList<Posizionamento> pos1, pos2;

    // --- Lato 1 (sinistra) ---
    {
        QPair<int,int> riferimento = posizioneNelComune(testoIngresso1);
        int xRiferimento = riferimento.first;
        int yRiferimento = riferimento.second;
        int limiteCorrente = limiteSinistroComune; // confine da non oltrepassare (si aggiorna ad ogni salto)

        for (int k = segmenti1.size() - 1; k >= 0; --k)
        {
            const SegmentoRelazione &seg = segmenti1[k];

            // Il centro del salto deve stare abbastanza a sinistra perche'
            // la colonna "ponte" (verso il centro, cioe' verso destra
            // rispetto al centro del salto) non oltrepassi limiteCorrente.
            int offsetX = limiteCorrente - margine - reachVersoCentro - rectWidth;

            ColonnaSegmento colonnaPonte;
            int rigaPonte = rigaDiPersonaNelSegmento(seg, seg.testoPonte, &colonnaPonte);
            if (rigaPonte < 0) { rigaPonte = 0; colonnaPonte = ColonnaSegmento::CapostipiteDestra; }

            int colPonteX = offsetX + reachVersoCentro;                         // verso il centro (destra)
            int colEntrataX = offsetX - reachVersoEsterno - rectWidth - 10 - rectWidth; // verso l'esterno (sinistra)

            int capostipiteYSalto = yRiferimento - rigaPonte * yStep;

            int connettoreX = offsetX;
            if (colonnaPonte == ColonnaSegmento::Sinistra) connettoreX = colEntrataX + rectWidth / 2;
            else if (colonnaPonte == ColonnaSegmento::Destra) connettoreX = colPonteX + rectWidth / 2;
            else if (colonnaPonte == ColonnaSegmento::CapostipiteSinistra) connettoreX = offsetX - rectWidth / 2;
            else if (colonnaPonte == ColonnaSegmento::CapostipiteDestra) connettoreX = offsetX + rectWidth / 2;

            pos1.append({capostipiteYSalto, offsetX, colEntrataX, colPonteX, yRiferimento, connettoreX});

            aggiornaEstremiPercorso(colEntrataX, capostipiteYSalto + yStep, seg.percorsoSinistra);
            aggiornaEstremiPercorso(colPonteX, capostipiteYSalto + yStep, seg.percorsoDestra);
            minX = qMin(minX, offsetX - rectWidth - 20);
            minY = qMin(minY, capostipiteYSalto - 30);
            maxY = qMax(maxY, yRiferimento + 40);

            xRiferimento = connettoreX;
            yRiferimento = capostipiteYSalto;
            limiteCorrente = colEntrataX; // il prossimo salto (piu' annidato) non deve oltrepassare questo
        }
    }

    // --- Lato 2 (destra), simmetrico ---
    {
        QPair<int,int> riferimento = posizioneNelComune(testoIngresso2);
        int xRiferimento = riferimento.first;
        int yRiferimento = riferimento.second;
        int limiteCorrente = limiteDestroComune;

        for (int k = segmenti2.size() - 1; k >= 0; --k)
        {
            const SegmentoRelazione &seg = segmenti2[k];

            int offsetX = limiteCorrente + margine + reachVersoCentro + rectWidth;

            ColonnaSegmento colonnaPonte;
            int rigaPonte = rigaDiPersonaNelSegmento(seg, seg.testoPonte, &colonnaPonte);
            if (rigaPonte < 0) { rigaPonte = 0; colonnaPonte = ColonnaSegmento::CapostipiteSinistra; }

            int colPonteX = offsetX - reachVersoCentro - rectWidth;   // verso il centro (sinistra)
            int colEntrataX = offsetX + reachVersoEsterno;            // verso l'esterno (destra)

            int capostipiteYSalto = yRiferimento - rigaPonte * yStep;

            int connettoreX = offsetX;
            if (colonnaPonte == ColonnaSegmento::Sinistra) connettoreX = colEntrataX + rectWidth / 2;
            else if (colonnaPonte == ColonnaSegmento::Destra) connettoreX = colPonteX + rectWidth / 2;
            else if (colonnaPonte == ColonnaSegmento::CapostipiteSinistra) connettoreX = offsetX - rectWidth / 2;
            else if (colonnaPonte == ColonnaSegmento::CapostipiteDestra) connettoreX = offsetX + rectWidth / 2;

            pos2.append({capostipiteYSalto, offsetX, colEntrataX, colPonteX, yRiferimento, connettoreX});

            aggiornaEstremiPercorso(colEntrataX, capostipiteYSalto + yStep, seg.percorsoSinistra);
            aggiornaEstremiPercorso(colPonteX, capostipiteYSalto + yStep, seg.percorsoDestra);
            maxX = qMax(maxX, offsetX + rectWidth + 20);
            minY = qMin(minY, capostipiteYSalto - 30);
            maxY = qMax(maxY, yRiferimento + 40);

            xRiferimento = connettoreX;
            yRiferimento = capostipiteYSalto;
            limiteCorrente = colEntrataX + rectWidth; // il prossimo salto non deve oltrepassare questo
        }
    }

    // -----------------------------------------------------------------
    // FASE 2: dimensioniamo la scena sugli estremi reali appena
    // calcolati, e disegniamo tutto traslando le Y di "-minY + margine"
    // cosi' che nessuna casella cada in coordinate negative.
    // -----------------------------------------------------------------
    int traslazioneY = -minY + margine;

    QGraphicsScene *scene = new QGraphicsScene(this);
    h_ui->graphicsView->setScene(scene);
    scene->setSceneRect(minX - margine, 0, (maxX - minX) + margine * 2, (maxY - minY) + margine * 2);

    int startY = capostipiteComuneY + traslazioneY;

    disegnaCapostipite(scene, segmentoComune.capostipite, segmentoComune.capostipitePartner, startY, 0);
    disegnaColonnaGenerica(scene, segmentoComune.percorsoSinistra, -380, yStep, startY + yStep, 0);
    disegnaColonnaGenerica(scene, segmentoComune.percorsoDestra, 20, yStep, startY + yStep, 0);

    QPen pennaConnettore(Qt::darkMagenta, 2, Qt::DashDotLine);

    // Il connettore va dal bordo (destro o sinistro, secondo la direzione)
    // della casella di partenza al bordo opposto della casella di arrivo, a
    // META' ALTEZZA di entrambe: grazie allo scambio entrata/ponte sopra,
    // la colonna "ponte" e' sempre quella piu' vicina al centro, quindi il
    // collegamento non deve mai attraversare la colonna "entrata" (che sta
    // piu' all'esterno) per raggiungerla.

    {
        QPair<int,int> riferimento = posizioneNelComune(testoIngresso1);
        int xRif = riferimento.first;
        for (int idx = 0; idx < pos1.size(); ++idx)
        {
            int k = segmenti1.size() - 1 - idx;
            const SegmentoRelazione &seg = segmenti1[k];
            int capostipiteYSalto = pos1[idx].capostipiteY + traslazioneY;
            int offsetX = pos1[idx].centroX;
            int yEsterno = pos1[idx].connettoreY + traslazioneY;

            QGraphicsTextItem *etichetta = scene->addText(seg.titolo);
            etichetta->setDefaultTextColor(Qt::darkBlue);
            etichetta->setPos(offsetX - 180, capostipiteYSalto - 30);

            disegnaCapostipite(scene, seg.capostipite, seg.capostipitePartner, capostipiteYSalto, offsetX);
            disegnaColonnaGenerica(scene, seg.percorsoSinistra, pos1[idx].colEntrataX, yStep, capostipiteYSalto + yStep, offsetX);
            disegnaColonnaGenerica(scene, seg.percorsoDestra, pos1[idx].colPonteX, yStep, capostipiteYSalto + yStep, offsetX);

            int xTarget = pos1[idx].connettoreX;
            int xInizio = (xTarget >= xRif) ? xRif + rectWidth / 2 : xRif - rectWidth / 2;
            int xFine = (xTarget >= xRif) ? xTarget - rectWidth / 2 : xTarget + rectWidth / 2;
            int yLinea = yEsterno + rectHeight / 2;
            scene->addLine(xInizio, yLinea, xFine, yLinea, pennaConnettore);
            QGraphicsTextItem *nota = scene->addText(tr("stessa persona"));
            nota->setDefaultTextColor(Qt::darkMagenta);
            nota->setPos((xInizio + xFine) / 2 - 40, yLinea - 20);

            xRif = xTarget;
        }
    }

    {
        QPair<int,int> riferimento = posizioneNelComune(testoIngresso2);
        int xRif = riferimento.first;
        for (int idx = 0; idx < pos2.size(); ++idx)
        {
            int k = segmenti2.size() - 1 - idx;
            const SegmentoRelazione &seg = segmenti2[k];
            int capostipiteYSalto = pos2[idx].capostipiteY + traslazioneY;
            int offsetX = pos2[idx].centroX;
            int yEsterno = pos2[idx].connettoreY + traslazioneY;

            QGraphicsTextItem *etichetta = scene->addText(seg.titolo);
            etichetta->setDefaultTextColor(Qt::darkBlue);
            etichetta->setPos(offsetX, capostipiteYSalto - 30);

            disegnaCapostipite(scene, seg.capostipite, seg.capostipitePartner, capostipiteYSalto, offsetX);
            disegnaColonnaGenerica(scene, seg.percorsoSinistra, pos2[idx].colEntrataX, yStep, capostipiteYSalto + yStep, offsetX);
            disegnaColonnaGenerica(scene, seg.percorsoDestra, pos2[idx].colPonteX, yStep, capostipiteYSalto + yStep, offsetX);

            int xTarget = pos2[idx].connettoreX;
            int xInizio = (xTarget >= xRif) ? xRif + rectWidth / 2 : xRif - rectWidth / 2;
            int xFine = (xTarget >= xRif) ? xTarget - rectWidth / 2 : xTarget + rectWidth / 2;
            int yLinea = yEsterno + rectHeight / 2;
            scene->addLine(xInizio, yLinea, xFine, yLinea, pennaConnettore);
            QGraphicsTextItem *nota = scene->addText(tr("stessa persona"));
            nota->setDefaultTextColor(Qt::darkMagenta);
            nota->setPos((xInizio + xFine) / 2 - 40, yLinea - 20);

            xRif = xTarget;
        }
    }

    h_ui->graphicsView->centerOn(0, startY);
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

void Relazione::disegnaRamo(QGraphicsScene *scene, QStringList percorso, int direzione, int /*xStep*/, int yStep, int startY, int /*livelloCapostipite*/)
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
