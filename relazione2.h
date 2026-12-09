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
#ifndef RELAZIONE2_H
#define RELAZIONE2_H

#include <QDialog>
#include "gestdbase.h"
#include <QGraphicsScene>

namespace Ui {
class Relazione;
}

class Relazione : public QDialog
{
    Q_OBJECT

public:
    explicit Relazione(QWidget *parent = nullptr,int indice=0, QString path_corrente="",GestDbase* database=nullptr);
    ~Relazione();
    GestDbase *imp_dbase;

private:
    Ui::Relazione *h_ui;
    int indice;

    // --- Caso "stesso albero" (invariato nella logica, solo spostato in un
    // metodo dedicato per separarlo dal nuovo caso "alberi diversi") ---
    void relazioneStessoAlbero(const QString &codice1, const QString &codice2, const QString &codiceAna);
    void mostraRisultato(QStringList, QStringList, QString);
    void disegnaRamo(QGraphicsScene *scene, QStringList percorso, int direzione, int xStep, int yStep, int startY, int livelloCapostipite);

    // Estrae, da una lista di Antenato gia' calcolata, la sequenza di
    // stringhe "Cognome Nome - Data" dal capostipite (escluso) fino alla
    // persona di partenza. Usata sia dal caso stesso-albero sia dal caso
    // alberi-diversi. Emette SEMPRE coppie [discendente, partner-o-"-"]:
    // vedi il commento nell'implementazione per il perche'.
    QStringList costruisciPercorso(const QList<Antenato> &lista, int generazioneAntenatoComune);

    // --- Caso "alberi diversi" (nuovo) ---

    // Un segmento rappresenta il confronto, DENTRO UN SINGOLO ALBERO, fra
    // due persone (o due "identita'" della stessa persona-ponte) fino al
    // loro antenato comune LOCALE a quell'albero.
    struct SegmentoRelazione {
        QString titolo;               // etichetta del segmento (nome dell'albero/ponte attraversato)
        QString capostipite;          // antenato comune locale di questo segmento (casella sinistra, solida)
        QString capostipitePartner;   // eventuale partner del capostipite (casella destra, tratteggiata)
        QStringList percorsoSinistra; // dal capostipite (escluso) fino a chi "entra" nell'albero
        QStringList percorsoDestra;   // dal capostipite (escluso) fino alla persona ponte di questo salto
        QString testoPonte;           // testo ("Cognome Nome - Data") della persona ponte di questo
                                       // segmento, cosi' come appare nella sua ascendenzaPropriaAlbero -
                                       // usato per ritrovarla (rigaDiPersonaNelSegmento) sia qui sia nel
                                       // segmento "esterno" a cui si aggancia, per allinearla esattamente.
    };

    // Indica in quale delle QUATTRO "colonne" di un segmento e' stata
    // trovata una persona da rigaDiPersonaNelSegmento: le due caselle del
    // capostipite (sinistra=solida, destra=tratteggiata) sono distinte
    // esplicitamente, non trattate come un'unica "colonna capostipite",
    // perche' hanno centri X diversi (il confine fra le due, X=0 relativo
    // al segmento, non e' il centro di NESSUNA delle due).
    enum class ColonnaSegmento { CapostipiteSinistra, CapostipiteDestra, Sinistra, Destra };

    // Risale la gerarchia degli alberi collaterali partendo da
    // codiceAnaIniziale, fino a raggiungere l'albero principale "0" (o fino
    // a un anello rotto, es. un record orfano). Ogni elemento della catena
    // (tranne eventualmente l'ultimo, "0") coincide con il Codice della
    // persona "ponte" che ancora quell'albero collaterale al suo albero
    // genitore.
    QStringList catenaAlberi(const QString &codiceAnaIniziale);

    // Cerca l'albero comune piu' vicino fra due catene (ordinate dal basso,
    // cioe' dall'albero di partenza, verso la radice "0"). Ritorna false se
    // le catene non si incontrano mai (catena interrotta).
    bool trovaAlberoComune(const QStringList &catena1, const QStringList &catena2, int &idx1, int &idx2);

    // Come getListAncestors, ma specializzata per il caso in cui la persona
    // di partenza e' la persona "ponte" che ancora l'albero collaterale
    // stesso in cui la stiamo esplorando: qui va sempre trattata come
    // discendente diretto ("D"), anche se il suo campo Partner e' diverso
    // da zero (lo e' sempre, essendo un requisito per diventare ponte) -
    // perche' il suo VERO coniuge appartiene all'albero genitore, non a
    // questo, e getListAncestors standard fallirebbe subito cercando
    // (invano) quel coniuge in questo albero collaterale.
    QList<Antenato> ascendenzaPropriaAlbero(const QString &codicePonte);

    // Cerca l'antenato comune fra due liste di ascendenza gia' calcolate
    // (nello stesso albero) e, se trovato, costruisce il segmento completo
    // (percorsi + capostipite). Ritorna false se non trovato.
    bool costruisciSegmento(const QList<Antenato> &listaA, const QList<Antenato> &listaB,
                            const QString &titolo, SegmentoRelazione &segmento);

    // Costruisce, per un lato (una delle due persone scelte dall'utente),
    // la sequenza di segmenti necessari per risalire dall'albero di
    // partenza fino all'albero comune: un segmento per ogni salto di
    // albero collaterale attraversato (catena "ponti", dal piu' vicino
    // alla persona scelta al piu' vicino all'albero comune).
    QList<SegmentoRelazione> costruisciSegmentiSalti(const QString &codicePartenza, const QStringList &ponti);

    void relazioneAlberiDiversi(const QString &codice1, const QString &codiceAna1,
                                const QString &codice2, const QString &codiceAna2);

    // Cerca il testo di una persona (tipicamente una persona ponte)
    // all'interno di un segmento gia' costruito, e restituisce la sua
    // "riga" relativa al capostipite di quel segmento: 0 se compare come
    // capostipite o suo partner (stessa altezza del capostipite), N se
    // compare N generazioni piu' in basso, dentro uno dei due percorsi.
    // Se colonnaTrovata non e' nullptr, vi scrive anche IN QUALE delle
    // quattro colonne e' stata trovata: serve, insieme alla riga, per
    // calcolare la sua posizione X esatta nel disegno, non solo quella Y.
    // Ritorna -1 se non trovata (non dovrebbe succedere in condizioni
    // normali: la persona ponte compare sempre nel proprio segmento).
    int rigaDiPersonaNelSegmento(const SegmentoRelazione &segmento, const QString &nomeCercato,
                                 ColonnaSegmento *colonnaTrovata = nullptr);

    // Disegna la casella (o coppia di caselle) del capostipite di un
    // segmento, centrata su centroX, alla quota y indicata. Ritorna la Y
    // del fondo della casella.
    int disegnaCapostipite(QGraphicsScene *scene, const QString &capostipite,
                           const QString &capostipitePartner, int y, int centroX);

    // Disegna una colonna di caselle generazione per generazione (persona +
    // eventuale partner affiancato), a partire dalla riga subito sotto il
    // capostipite (disegnato altrove) fino alla persona finale del
    // percorso. centroCapostipite e' la X del confine fra le due caselle
    // del capostipite di questo segmento: serve per disegnare, sulla prima
    // riga, una linea diagonale che parte davvero dal capostipite (come nel
    // caso stesso-albero) invece di una linea verticale scollegata da esso.
    int disegnaColonnaGenerica(QGraphicsScene *scene, const QStringList &percorso,
                               int posXSinistra, int yStep, int startY, int centroCapostipite);

    // Disegna il risultato completo del caso "alberi diversi": il livello
    // dell'antenato comune (come nel caso stesso-albero) al centro,
    // seguito da una cascata di segmenti per ciascun lato (uno per ogni
    // salto di albero collaterale attraversato). Ogni salto viene
    // posizionato in modo che la persona ponte compaia ESATTAMENTE ALLA
    // STESSA POSIZIONE (X e Y, non solo Y) sia nel segmento in cui e' "di
    // casa" sia in cima al proprio albero collaterale: la sua posizione
    // viene calcolata una sola volta e riusata sia per dimensionare la
    // scena sia per disegnare, cosi' le due non possono disallinearsi.
    // testoIngresso1/2 sono i testi ("Cognome Nome - Data") dei punti di
    // ingresso nell'albero comune per i due lati (la persona scelta stessa,
    // se non ci sono salti; altrimenti l'ultima persona ponte incontrata).
    void mostraRisultatoMultiAlbero(const QList<SegmentoRelazione> &segmenti1,
                                    const QList<SegmentoRelazione> &segmenti2,
                                    const SegmentoRelazione &segmentoComune,
                                    const QString &testoIngresso1, const QString &testoIngresso2);

private slots:
    void relazione_vai(void);
    void relazione_stampa(void);
    void relazione_esci(void);

signals:
    void tabCloseRequested(int);
};

#endif // RELAZIONE2_H
