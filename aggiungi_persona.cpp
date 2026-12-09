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
#include "aggiungi_persona.h"
#include "ui_aggiungi_persona.h"
#include "scegli_documento.h"
#include "ui_scegli_documento.h"
#include <QSqlQuery>
#include <QMessageBox>
#include <QSqlError>
#include <QDesktopServices>
#include <QFile>
#include <QFileDialog>
#include <QFileInfo>
#include <QDebug>
#include <QScrollArea>
#include <QTimer>
#include <QPushButton>
#include "constants.h"

Aggiungi_persona::Aggiungi_persona(QWidget *parent, const QStringList &argString, GestDbase* database) :
    QDialog(parent),                    // Inizializza la classe base QDialog
    Path_foto(""),                      // Inizializza il percorso della foto come stringa vuota
    imp_dbase(database),                // Salva il puntatore al database passato come parametro
    c_ui(new Ui::Aggiungi_persona),     // Alloca l'interfaccia grafica
    matrimonio_nuovo(false)             // Di base assume che non si stia creando un nuovo matrimonio
{
    c_ui->setupUi(this);
    // CONTROLLO DIFENSIVO: Verifica che siano stati passati tutti i parametri necessari in argString    // Configura e dispone i widget della UI sulla dialog
    if (argString.count() < 7)
    {
        dialog_chiedi2(tr("Errore"), tr("Parametri insufficienti passati ad Aggiungi_persona!"));
        // Chiude la finestra in modo sicuro rimandando il reject al ciclo degli eventi
        QTimer::singleShot(0, this, &QDialog::reject); // Chiude la dialog in sicurezza al prossimo ciclo eventi
        return;
    }

    // Estrazione dei dati di configurazione dal vettore di stringhe argString
    Path_corrente = argString[0];       // Cartella base dell'applicazione
    Codice        = argString[1];       // ID della persona da modificare (se "0", indica una nuova persona)
    codicepartner = argString[2];       // ID del partner associato
    codicep       = argString[3];       // ID del padre
    codicem       = argString[4];       // ID della madre
    codiceAna     = argString[5];       // Codice dell'albero (es. "0" per principale)
    collat        = argString[6];       // Flag/Codice per albero collaterale

    // Configurazione del menu a tendina (ComboBox) per la selezione del sesso
    QStringList sessi;
    sessi << " " << "F" << "M";
    c_ui->c_sex->addItems(sessi);

    // Forza la visualizzazione del primo tab (scheda anagrafica) all'apertura
    c_ui->tabWidget->setCurrentIndex(0);

    // Applica le impostazioni cromatiche/grafiche personalizzate ai campi di testo
    colora();

    // Configurazione della tabella dei documenti (QTableWidget)
    QStringList titoli;
    titoli << tr("Tipo di documento") << tr("Nome del file") << tr("URL pagina WEB");
    c_ui->t_documenti->setColumnCount(3);
    c_ui->t_documenti->setHorizontalHeaderLabels(titoli);
    c_ui->t_documenti->setColumnWidth(0,150);
    c_ui->t_documenti->setColumnWidth(1,350);
    c_ui->t_documenti->setColumnWidth(2,350);
    c_ui->t_documenti->verticalHeader()->hide();

    // Traduzione dinamica e personalizzazione del testo dei pulsanti standard della Dialog
    if (c_ui->buttonBox->button(QDialogButtonBox::Ok))
        c_ui->buttonBox->button(QDialogButtonBox::Ok)->setText(tr("Salva ed Esci"));
    if (c_ui->buttonBox->button(QDialogButtonBox::Cancel))
        c_ui->buttonBox->button(QDialogButtonBox::Cancel)->setText(tr("Esci senza salvare"));

    // CONTROLLO DIFENSIVO: Se il puntatore al database � nullo, interrompe l'inizializzazione
    if (!imp_dbase)
    {
        dialog_chiedi2(tr("Errore"), tr("Database nullo in Aggiungi_persona!"));
        return;
    }

    // CASO A: Modifica di una persona esistente (Codice diverso da "0")
    if (Codice!="0")
    {
        view_anagrafica();          // Carica dati anagrafici e genitori
        view_siblings();            // Mostra fratelli/sorelle
        view_marriage_sons();       // Mostra matrimoni e figli
        view_residence();           // Carica lo storico delle residenze
        view_work();                // Carica lo storico dei lavori
        view_doc();                 // Carica l'elenco dei documenti allegati
        view_foto(1);               // Cerca e mostra la foto profilo (modalit� lettura disco)
    }
    // CASO B: Creazione di una nuova persona (Codice uguale a "0")
    else
    {
        // Generazione del nuovo codice univoco interrogando il database
        if (codiceAna=="0")
            Codice=imp_dbase->search_code(0);  // Cerca codice libero sotto 10000 (albero principale)
        else
            Codice=imp_dbase->search_code(1);  // Cerca codice libero sopra 10000 (albero secondario)

    if (Codice=="0")               // Se fallisce la generazione del codice, interrompe
        return;

    c_ui->l_codice->setText(Codice);    // Mostra il codice generato nella label della UI

    // Inizializza la lista dei dati anagrafici precedenti impostando campi vuoti di default
    dati_anagrafica_pre.clear();
    dati_anagrafica_pre << Codice;
    for (int i=1;i<15;i++)
    {
        dati_anagrafica_pre << " ";
    }

    // Sotto-caso B1: Inserimento di un coniuge/partner senza genitori
    if (codicepartner!="0" && codicep=="0" && codicem=="0")
    {
        matrimonio_nuovo=true;      // Segnala che verr� registrato un nuovo matrimonio
        QStringList dati_coniuge=imp_dbase->get_anagrafica(codicepartner,1);   // recupera i dati anagrafici del coniuge dell'albero
        if (dati_coniuge.count() > 7)
        {
            QString sesso_coniuge = dati_coniuge[7];
            if (sesso_coniuge == "M")
                dati_matrimonio_pre << dati_coniuge[0] << Codice;
            else
                dati_matrimonio_pre << Codice << dati_coniuge[0];
            for (int i=2;i<8;i++)
                dati_matrimonio_pre << "";                          // i dati del matrimonio sono vuoti
            view_marriage_sons();
        }
    }
    else if (codicep!="0" && codicem!="0")   // figli*
        {
        QLabel *label = new QLabel(this);
        label->setFrameStyle(QFrame::Panel | QFrame::Sunken);
        label->setText(tr("Genitori"));
        label->setStyleSheet("QLabel { font-size: 16px;font-family: Arial;color: black;font:Bold; }");
        label->setAlignment(Qt::AlignTop | Qt::AlignCenter);
        c_ui->layout_familiari->addWidget(label);

        dati_genitore=imp_dbase->get_anagrafica(codicep,1);
        QLabel *label2 = new QLabel(this);
        label2->setFrameStyle(QFrame::Panel | QFrame::Sunken);

        label2->setStyleSheet("QLabel { font-size: 14px;font-family: Arial;color: rgb(0,127,255); }");
        label2->setText(tr("Padre: ")+dati_genitore[1]+" "+dati_genitore[2]+" ; "+dati_genitore[4]+" "+dati_genitore[3]+" ; "+dati_genitore[6]+" "+dati_genitore[5]);
        label2->setAlignment(Qt::AlignTop | Qt::AlignLeft);
        c_ui->layout_familiari->addWidget(label2);
        dati_genitore.clear();

        dati_genitore=imp_dbase->get_anagrafica(codicem,1);
        QLabel *label3 = new QLabel(this);
        label3->setFrameStyle(QFrame::Panel | QFrame::Sunken);
        label3->setStyleSheet("QLabel { font-size: 14px;font-family: Arial;color: rgb(255, 68, 204); }");
        label3->setText(tr("Madre: ")+dati_genitore[1]+" "+dati_genitore[2]+" ; "+dati_genitore[4]+" "+dati_genitore[3]+" ; "+dati_genitore[6]+" "+dati_genitore[5]);
        label3->setAlignment(Qt::AlignTop | Qt::AlignLeft);
        c_ui->layout_familiari->addWidget(label3);
        dati_genitore.clear();
        }
    }

    connect(c_ui->pushButton_apridocumento, &QPushButton::clicked, this, &Aggiungi_persona::apri_documento);
    connect(c_ui->pushButton_apripaginaWEB, &QPushButton::clicked, this, &Aggiungi_persona::apri_pagina);
    connect(c_ui->pushButton_cercadocumenti, &QPushButton::clicked, this, &Aggiungi_persona::cerca_documento);
    connect(c_ui->pushButton_cancelladocumento, &QPushButton::clicked, this, &Aggiungi_persona::cancella_documento);
    connect(c_ui->p_caricafoto, &QPushButton::clicked, this, &Aggiungi_persona::seleziona_foto);
    connect(c_ui->p_cancellafoto, &QPushButton::clicked, this, &Aggiungi_persona::cancella_foto);
    connect(c_ui->buttonBox->button(QDialogButtonBox::Ok), &QPushButton::clicked, this, &Aggiungi_persona::accetta);
}

Aggiungi_persona::~Aggiungi_persona()
{
delete c_ui;
}

void Aggiungi_persona::accetta(void)
{
    // //////////////////////////////////////////////
    // CONTROLLO ANTI-DUPLICATI
    // //////////////////////////////////////////////
    QString cognome = c_ui->l_cognome->text();
    QString nome    = c_ui->l_nome->text();
    QString dNasc   = c_ui->l_nascita_esatta->text();

    if (imp_dbase->esisteDuplicato(cognome, nome, dNasc, Codice))
    {
        QString titolo = tr("Possibile Duplicato Rilevato");
        QString testo  = tr("Attenzione: una persona con lo stesso cognome, nome e data di nascita (%1 %2 - %3) esiste gi\u00e0 nel database.\n\nVuoi salvarla comunque come una persona distinta?")
                            .arg(cognome, nome, dNasc);

        // Chiamata alla tua funzione di utility
        if (!dialog_chiedi(titolo, testo, this))
        {
            return; // L'utente ha risposto 'No' (o chiuso la finestra), interrompiamo il salvataggio
        }
    }

    // //////////////////////////////////////////////
    // 1. Prepariamo i dati anagrafici in una mappa
    // //////////////////////////////////////////////
    QMap<QString, QString> datiAnag;
    datiAnag["cognome"]     = c_ui->l_cognome->text();
    datiAnag["nome"]        = c_ui->l_nome->text();
    datiAnag["sesso"]       = c_ui->c_sex->currentText();
    datiAnag["note"]        = c_ui->t_note->toPlainText();
    datiAnag["dnasc"]       = c_ui->l_nascita_esatta->text();
    datiAnag["lnasc"]       = c_ui->l_nascita_luogo->text();
    datiAnag["pnasc"]       = c_ui->l_nascita_prov->text();
    datiAnag["nnasc"]       = c_ui->l_nascita_nazione->text();
    datiAnag["notenasc"]    = c_ui->t_nascita_note->toPlainText();
    datiAnag["dmort"]       = c_ui->l_morte_esatta->text();
    datiAnag["lmort"]       = c_ui->l_morte_luogo->text();
    datiAnag["pmort"]       = c_ui->l_morte_prov->text();
    datiAnag["nmort"]       = c_ui->l_morte_nazione->text();
    datiAnag["notemort"]    = c_ui->t_morte_note->toPlainText();
    datiAnag["cpadre"]      = codicep;
    datiAnag["cmadre"]      = codicem;

 //   datiAnag["cana"]        = codiceAna;
    datiAnag["cana"]        = (Codice != "0" && dati_anagrafica_pre.size() > AnagCol_CodiceAna)
                           ? dati_anagrafica_pre[AnagCol_CodiceAna]
                           : codiceAna;
//
    datiAnag["collat"]      = collat;
    datiAnag["partner"]     = codicepartner;

    // /////////////////////////////////////////////////////
    // 2. Prepariamo i dati dei Matrimoni
    // /////////////////////////////////////////////////////
    QList<QStringList> dati_matrimoni;
    int numero_matrimoni=dati_matrimonio_pre.length()/8;
    for (int i=0;i<numero_matrimoni;i++)
    {
        if (i < data_edit.count() && i < luogo.count() && i < provincia.count() && i < nazione.count() && i < nota.count())
        {
            QStringList dati;
            dati << dati_matrimonio_pre[i*8+0];
            dati << dati_matrimonio_pre[i*8+1];
            dati << data_edit[i]->text();
            dati << luogo[i]->text();
            dati << provincia[i]->text();
            dati << nazione[i]->text();
            dati << nota[i]->toPlainText();
            dati << dati_matrimonio_pre[i*8+7];
            dati_matrimoni << dati;
        }
    }
    // /////////////////////////////////////////////////////
    // 3. Raccolta Documenti da QTableWidget
    // /////////////////////////////////////////////////////
    // Nota (correzione path documenti): la colonna 1 della tabella contiene
    // ORMAI solo il nome del file (vedi cerca_documento()/view_doc()), non
    // pi� il percorso completo. Cos� il documento resta raggiungibile anche
    // aprendo l'albero da un PC diverso, con una cartella base diversa:
    // il percorso completo viene sempre ricostruito al volo come
    // Path_corrente + "/Documenti/" + nomefile (vedi apri_documento()).
    QList<QStringList> listaDoc;
    for(int i = 0; i < c_ui->t_documenti->rowCount(); ++i)
    {
        QTableWidgetItem *itemTipo = c_ui->t_documenti->item(i, 0);
        QTableWidgetItem *itemFile = c_ui->t_documenti->item(i, 1);
        QTableWidgetItem *itemUrl  = c_ui->t_documenti->item(i, 2);
        // Adesso usiamo le variabili per fare il controllo di sicurezza ed estrarre il testo
        QString tipo = itemTipo ? itemTipo->text() : "";
        QString file = itemFile ? itemFile->text() : "";
        QString url  = itemUrl  ? itemUrl->text()  : "";
        QStringList doc;
        // Recuperiamo il testo dalle celle (0: Tipo, 1: Nome File, 2: URL)
        doc << tipo;
        doc << file;
        doc << url;
        listaDoc << doc;
    }
    // /////////////////////////////////////////////////////
    // 4. Raccolta lavoro
    // /////////////////////////////////////////////////////
    QString lavoro=c_ui->t_lavoro->toPlainText();
    // /////////////////////////////////////////////////////
    // 5. Raccolta residenze
    // /////////////////////////////////////////////////////
    QString residenze=c_ui->t_residenze->toPlainText();
    // /////////////////////////////////////////////////////
    // 6. Raccolta foto
    // /////////////////////////////////////////////////////
    QString foto=Path_foto;
    // /////////////////////////////////////////////////////
    // 7. Chiamata alla funzione master del database
    // /////////////////////////////////////////////////////
    if (imp_dbase->salva_tutto_persona(Codice, datiAnag, dati_matrimoni, listaDoc, lavoro, residenze, foto))
    {
        this->accept();
    }
    else
    {
        dialog_chiedi2(tr("Errore"), tr("Salvataggio non riuscito."));
    }
}

// //////////////////////////////////
// FOTO
// //////////////////////////////////

void Aggiungi_persona::seleziona_foto(void)
{
    QString fileName = QFileDialog::getOpenFileName(this, tr("Scegli foto"), QDir::homePath(), tr("Image Files (*.png *.jpg *.jpeg *.bmp)"));
    if (!fileName.isEmpty())
    {
        QFileInfo fi(fileName);
        QString estensione = fi.suffix().toLower(); // meglio suffix() di completeSuffix() per le estensioni standard
        QString nuovaPath = Path_corrente + "/Immagini/" + Codice + "." + estensione;

        rimuovi_file_foto_esistenti();
        if (QFile::copy(fileName, nuovaPath))
        {
            Path_foto = nuovaPath;
            view_foto(2); // Aggiorna la UI
        }
        else
        {
             dialog_chiedi2(tr("Errore"), tr("Impossibile copiare l'immagine nella cartella dell'applicazione."));
        }
    }
}

void Aggiungi_persona::view_foto(int scelta)
{
    // Se scelta == 1 (apertura scheda), cerchiamo il file su disco
    if (scelta == 1)
    {
        Path_foto = "";
        QStringList estensioni = {".jpg", ".png", ".jpeg", ".bmp"};
        for (const QString &ext : estensioni)
        {
            QString pathTest = Path_corrente + "/Immagini/" + Codice + ext;
            if (QFile::exists(pathTest))
            {
                Path_foto = pathTest;
                break; // Trovata!
            }
        }
    }

    if (Path_foto.isEmpty())
    {
        c_ui->label_photo->clear();
        c_ui->label_photo->setText(tr("Nessuna foto"));
        c_ui->p_cancellafoto->setDisabled(true);
        c_ui->p_caricafoto->setEnabled(true);
        return;
    }

    c_ui->label_photo->setAlignment(Qt::AlignCenter);
    QPixmap pix;
    if (pix.load(Path_foto))
    {
        pix = pix.scaled(c_ui->label_photo->size(), Qt::KeepAspectRatio, Qt::SmoothTransformation);
        c_ui->label_photo->setPixmap(pix);
        c_ui->p_cancellafoto->setEnabled(true);
        c_ui->p_caricafoto->setDisabled(true);
    }
}

void Aggiungi_persona::cancella_foto(void)
{
    if (!Path_foto.isEmpty())
    {
        if (QFile::remove(Path_foto))
        {
            Path_foto = "";
            c_ui->label_photo->clear();
            c_ui->label_photo->setText(tr("Foto eliminata"));
            view_foto(2); // Aggiorna lo stato dei pulsanti
        }
    }
}

void Aggiungi_persona::rimuovi_file_foto_esistenti()
{
    QStringList estensioni = {".jpg", ".png", ".jpeg", ".bmp"};
    for (const QString &ext : estensioni)
    {
        QString fileDaRimuovere = Path_corrente + "/Immagini/" + Codice + ext;
        if (QFile::exists(fileDaRimuovere))
        {
            QFile::remove(fileDaRimuovere);
        }
    }
}

void Aggiungi_persona::salva_foto(void)
{
}

void Aggiungi_persona::view_doc()
{
    // CONTROLLO DIFENSIVO: Evita il warning "Called C++ object pointer is null" e potenziali crash
    if (!imp_dbase)
        return;
    QStringList dati=imp_dbase->get_documents(Codice);
    int lunghezza=dati.length()/3;
    // Imposta il numero totale di righe una sola volta, fuori dal ciclo
    c_ui->t_documenti->setRowCount(lunghezza);

    for (int contatore = 0; contatore < lunghezza; contatore++)
    {
        QTableWidgetItem *iitt  = new QTableWidgetItem(dati[contatore * 3]);
        // Correzione path documenti: mostriamo SEMPRE e SOLO il nome del
        // file, mai il path completo. Questo normalizza automaticamente
        // anche i vecchi record che contenevano ancora il percorso completo
        // di un altro PC (QFileInfo::fileName() ne estrae solo l'ultima
        // componente): al successivo salvataggio della persona, il record
        // in DB viene riscritto gia' "ripulito".
        QTableWidgetItem *iitt2 = new QTableWidgetItem(QFileInfo(dati[contatore * 3 + 1]).fileName());
        QTableWidgetItem *iitt3 = new QTableWidgetItem(dati[contatore * 3 + 2]);

        c_ui->t_documenti->setItem(contatore, 0, iitt);
        c_ui->t_documenti->setItem(contatore, 1, iitt2);
        c_ui->t_documenti->setItem(contatore, 2, iitt3);
    }
}

void Aggiungi_persona::cerca_documento(void)
{
QString tipo_documento,url_documento,path_new,path_old,nome_file;
Scegli_documento *scegli=new Scegli_documento(this,path_archivio_documenti);
if (scegli->exec()==Scegli_documento::Accepted && scegli->e_ui)
    {
    path_old        =   scegli->e_ui->label_2->text();
    tipo_documento  =   scegli->e_ui->tipodocumento->currentText();
    url_documento   =   scegli->e_ui->lineEdit->text();
    if (tipo_documento!="" && (path_old!="" || url_documento!=""))
        {
        // Il file locale e' facoltativo: si puo' registrare un documento che
        // e' SOLO un URL (pagina web), senza alcun file allegato. In quel
        // caso non c'e' nulla da copiare o rinominare, e nome_file deve
        // restare vuoto: niente path (nemmeno vuoto/ambiguo) finisce nel
        // campo Nome_file ne' in path_archivio_documenti.
        if (!path_old.isEmpty())
        {
            QFileInfo fi(path_old);
            path_archivio_documenti =   fi.absoluteFilePath();
            nome_file               =   fi.fileName();
            path_new                =   Path_corrente+"/Documenti/"+nome_file;
            QFile::copy(path_old,path_new);

            QString file_da_rinominare=path_old+".arch";
            QFile::rename(path_old,file_da_rinominare);
        }

        // Il nuovo documento va inserito nell'ordine di visualizzazione (dopo
        // gli eventuali documenti dello stesso tipo gia' presenti), non
        // accodato: cosi' la tabella e' coerente subito, senza attendere il
        // salvataggio e la riapertura della scheda. L'ordine e' definito in un
        // solo punto (DocumentiRepository), raggiunto tramite la facade.
        int rowcount=c_ui->t_documenti->rowCount();
        int riga=rowcount;
        const int rangoNuovo=GestDbase::rangoTipoDocumento(tipo_documento);
        for (int i=0;i<rowcount;++i)
        {
            QTableWidgetItem *itemEsistente=c_ui->t_documenti->item(i,0);
            if (GestDbase::rangoTipoDocumento(itemEsistente ? itemEsistente->text() : QString())>rangoNuovo)
            {
                riga=i;
                break;
            }
        }
        c_ui->t_documenti->insertRow(riga);
        c_ui->t_documenti->setItem(riga, 0, new QTableWidgetItem(tipo_documento));
        // Correzione path documenti: salviamo in tabella (e quindi poi nel
        // DB, tramite accetta()) SOLO il nome del file (nome_file), non
        // path_new (il percorso completo con la cartella dell'albero
        // corrente). Il file fisico resta comunque copiato in
        // Path_corrente/Documenti/, ma nel DB non compare mai un percorso
        // legato a UNA specifica macchina: cosi' il documento si ritrova
        // anche aprendo lo stesso albero da un PC diverso, con un
        // Path_corrente differente (vedi apri_documento()/cancella_documento(),
        // che ricostruiscono il percorso completo al momento dell'uso).
        c_ui->t_documenti->setItem(riga, 1, new QTableWidgetItem(nome_file));
        c_ui->t_documenti->setItem(riga, 2, new QTableWidgetItem(url_documento));
        }
    }
delete scegli;
}

void Aggiungi_persona::apri_documento(void)
{
int riga_selezionata=c_ui->t_documenti->currentRow();
if (riga_selezionata==-1 || !c_ui->t_documenti->item(riga_selezionata, 1))
    return;
QString nomeFile=c_ui->t_documenti->item(riga_selezionata,1)->text();
// Correzione path documenti: in tabella (e nel DB) e' salvato solo il nome
// del file. Ricostruiamo qui il percorso completo usando la cartella
// Documenti DI QUESTO albero (Path_corrente), che e' sempre corretta
// indipendentemente dal PC su cui gira Genedit in questo momento.
// QFileInfo(...).fileName() e' una sicurezza in pi\u00F9 per i vecchi record
// che contenessero ancora un percorso completo (magari di un altro PC):
// ne estrae comunque solo il nome, scartando il resto del path.
QString soloNomeFile = QFileInfo(nomeFile).fileName();
if (soloNomeFile.isEmpty())
    return;
QString percorsoCompleto = Path_corrente + "/Documenti/" + soloNomeFile;
if (!QFile::exists(percorsoCompleto))
{
    dialog_chiedi2(tr("ATTENZIONE"), tr("Il file \"%1\" non \u00E8 presente nella cartella Documenti di questo albero.").arg(soloNomeFile));
    return;
}
QDesktopServices::openUrl(QUrl::fromLocalFile(percorsoCompleto));
}

void Aggiungi_persona::apri_pagina(void)
{
int riga_selezionata=c_ui->t_documenti->currentRow();
if (riga_selezionata==-1 || !c_ui->t_documenti->item(riga_selezionata, 2))
    return;
QString url=c_ui->t_documenti->item(riga_selezionata,2)->text();
QDesktopServices::openUrl(QUrl(url));
}

void Aggiungi_persona::cancella_documento(void)
{
    int riga_selezionata = c_ui->t_documenti->currentRow();
    if (riga_selezionata == -1)
        return;

    if (!dialog_chiedi(tr("Il documento verr\u00E0 cancellato"),tr("Vuoi davvero cancellare il documento?")))
        return;

    QTableWidgetItem *itemTipo = c_ui->t_documenti->item(riga_selezionata, 0);
    QTableWidgetItem *itemNome = c_ui->t_documenti->item(riga_selezionata, 1);
    QTableWidgetItem *itemUrl  = c_ui->t_documenti->item(riga_selezionata, 2);
    QString tipo = itemTipo ? itemTipo->text() : "";
    // "nome" e' esattamente il valore mostrato/salvato per questo record
    // (ormai solo il nome del file): lo usiamo COSI' COM'E' per il DELETE
    // sul DB, dato che deve corrispondere esattamente a quanto memorizzato.
    QString nome = itemNome ? itemNome->text() : "";
    QString url  = itemUrl  ? itemUrl->text()  : "";

    if (imp_dbase)
    {
        imp_dbase->delete_document(Codice, tipo, nome, url);
    }
    c_ui->t_documenti->setRowCount(0);
    view_doc();

    // Correzione path documenti: il file fisico si trova sempre in
    // Path_corrente/Documenti/<nomefile>, indipendentemente da come e'
    // (o era) memorizzato nel DB. Prima di rinominarlo in .deleted,
    // ricostruiamo quindi il percorso corretto per QUESTA macchina invece
    // di operare direttamente su "nome" (che in vecchi record poteva
    // essere un percorso completo di un altro PC, ormai inesistente qui).
    QString soloNomeFile = QFileInfo(nome).fileName();
    if (!soloNomeFile.isEmpty())
    {
        QString percorsoCompleto = Path_corrente + "/Documenti/" + soloNomeFile;
        if (QFile::exists(percorsoCompleto))
        {
            QString file_da_rinominare = percorsoCompleto + ".deleted";
            QFile::rename(percorsoCompleto, file_da_rinominare);
        }
    }
}

// //////////////////////////////////
// FRATELLI
// //////////////////////////////////

void Aggiungi_persona::view_siblings()
{
    QStringList parents=imp_dbase->get_parents_codes(Codice);     // in parents abbiamo il codice del padre e della madre
    if (parents.count() >= 2 && parents[0]!="0" && parents[1]!="0")     // se sono riportati tutti e due i genitori
    {
        QStringList siblings;
        siblings=imp_dbase->get_siblings_datas(parents,Codice);  // andiamo a recuperare i dati dei fratelli, che hanno stesso padre e stessa madre
        if (siblings.isEmpty())
            return;
        bool inizio=true;
        for (int i=0 ; i<siblings.length() ; i++)
        {
            if (inizio)
            {
                QLabel *label = new QLabel(this);
                label->setFrameStyle(QFrame::Panel | QFrame::Sunken);
                label->setText(tr("Fratelli/Sorelle"));
                label->setAlignment(Qt::AlignTop | Qt::AlignCenter);
                label->setStyleSheet("QLabel { font-size: 16px;font-family: Arial;color: black;font:Bold; }");
                c_ui->layout_familiari->addWidget(label);
                inizio=false;
            }
            QLabel *label2 = new QLabel(this);

            if (siblings[i].right(1)=="M")
                label2->setStyleSheet("QLabel { font-size: 14px;font-family: Arial;color: rgb(0,127,255); }");
            else if (siblings[i].right(1)=="F")
                label2->setStyleSheet("QLabel { font-size: 14px;font-family: Arial;color: rgb(255, 68, 204); }");
            label2->setFrameStyle(QFrame::Panel | QFrame::Sunken);
            label2->setText(siblings[i]);
            label2->setAlignment(Qt::AlignTop | Qt::AlignLeft);
            c_ui->layout_familiari->addWidget(label2);
        }
    }
}

// //////////////////////////////////
// FIGLI
// //////////////////////////////////

void Aggiungi_persona::view_sons(const QString &codice_padre, const QString &codice_madre)
{
    QStringList dati_figli = imp_dbase->get_sons_datas(codice_padre,codice_madre);
    if (!dati_figli.isEmpty())
    {
        QLabel *label = new QLabel(this);
        label->setFrameStyle(QFrame::Panel | QFrame::Sunken);
        label->setText("Figli");
        label->setStyleSheet("QLabel { font-size: 16px;font-family: Arial;color: black;font:Bold; }");
        label->setAlignment(Qt::AlignTop | Qt::AlignCenter);
        c_ui->layout_familiari->addWidget(label);
    }
    for (int i=0;i<dati_figli.length();i++)
    {
        QLabel *label2 = new QLabel(this);
        if (dati_figli[i].right(1)=="M")
            label2->setStyleSheet("QLabel { font-size: 14px;font-family: Arial;color: rgb(0,127,255); }");
        else if (dati_figli[i].right(1)=="F")
            label2->setStyleSheet("QLabel { font-size: 14px;font-family: Arial;color: rgb(255, 68, 204); }");

        label2->setFrameStyle(QFrame::Panel | QFrame::Sunken);
        label2->setText(dati_figli[i]);
        label2->setAlignment(Qt::AlignTop | Qt::AlignLeft);
        c_ui->layout_familiari->addWidget(label2);
    }
}

// //////////////////////////////////
// ANAGRAFICA
// //////////////////////////////////

void Aggiungi_persona::view_anagrafica()
{
    dati_anagrafica_pre.clear();
    dati_anagrafica_pre=imp_dbase->get_anagrafica(Codice,0);
    this->setWindowTitle("Scheda "+dati_anagrafica_pre[AnagCol_Nome]+" "+dati_anagrafica_pre[AnagCol_Cognome]+" "+dati_anagrafica_pre[AnagCol_NascitaData]);
    c_ui->l_codice->setText(dati_anagrafica_pre[AnagCol_Codice]);
    c_ui->l_cognome->setText(dati_anagrafica_pre[AnagCol_Cognome]);
    c_ui->l_nome->setText(dati_anagrafica_pre[AnagCol_Nome]);
    c_ui->c_sex->setCurrentText(dati_anagrafica_pre[AnagCol_Sesso]);
    c_ui->t_note->setText(dati_anagrafica_pre[AnagCol_Note]);
    c_ui->l_nascita_esatta->setText(dati_anagrafica_pre[AnagCol_NascitaData]);
    c_ui->l_nascita_luogo->setText(dati_anagrafica_pre[AnagCol_NascitaLuogo]);
    c_ui->l_nascita_prov->setText(dati_anagrafica_pre[AnagCol_NascitaProvincia]);
    c_ui->l_nascita_nazione->setText(dati_anagrafica_pre[AnagCol_NascitaNazione]);
    c_ui->t_nascita_note->setText(dati_anagrafica_pre[AnagCol_NascitaNote]);
    c_ui->l_morte_esatta->setText(dati_anagrafica_pre[AnagCol_MorteData]);
    c_ui->l_morte_luogo->setText(dati_anagrafica_pre[AnagCol_MorteLuogo]);
    c_ui->l_morte_prov->setText(dati_anagrafica_pre[AnagCol_MorteProvincia]);
    c_ui->l_morte_nazione->setText(dati_anagrafica_pre[AnagCol_MorteNazione]);
    c_ui->t_morte_note->setText(dati_anagrafica_pre[AnagCol_MorteNote]);

    if (dati_anagrafica_pre[AnagCol_CodicePadre]!="0")   // se il codice padre è != da 0 lo riporta nella finestra
    {
        // visualizza il titolo Genitori
        QLabel *label = new QLabel(this);
        label->setFrameStyle(QFrame::Panel | QFrame::Sunken);
        label->setText(tr("Genitori"));
        label->setStyleSheet("QLabel { font-size: 16px;font-family: Arial;color: black;font:Bold; }");
        label->setAlignment(Qt::AlignTop | Qt::AlignCenter);
        c_ui->layout_familiari->addWidget(label);
        // visualizza il primo genitore, facente parte dell'albero

        dati_genitore=imp_dbase->get_anagrafica(dati_anagrafica_pre[AnagCol_CodicePadre],1);
        if (dati_genitore.count() >= 7)
        {
            QLabel *label2 = new QLabel(this);
            label2->setFrameStyle(QFrame::Panel | QFrame::Sunken);
            label2->setStyleSheet("QLabel { font-size: 14px;font-family: Arial;color: rgb(0,127,255); }");
            label2->setText(tr("Padre: ")+dati_genitore[1]+" "+dati_genitore[2]+" ; "+dati_genitore[4]+" "+dati_genitore[3]+" ; "+dati_genitore[6]+" "+dati_genitore[5]);
            label2->setAlignment(Qt::AlignTop | Qt::AlignLeft);
            c_ui->layout_familiari->addWidget(label2);
        }
        dati_genitore.clear();
    }
    if (dati_anagrafica_pre[AnagCol_CodiceMadre]!="0")
    {
        // visualizza il secondo genitore, in genere non facente parte dell'albero
        dati_genitore=imp_dbase->get_anagrafica(dati_anagrafica_pre[AnagCol_CodiceMadre],1);
        if (dati_genitore.count() >= 7)
        {
            QLabel *label3 = new QLabel(this);
            label3->setFrameStyle(QFrame::Panel | QFrame::Sunken);
            label3->setStyleSheet("QLabel { font-size: 14px;font-family: Arial;color: rgb(255, 68, 204); }");
            label3->setText(tr("Madre: ")+dati_genitore[1]+" "+dati_genitore[2]+" ; "+dati_genitore[4]+" "+dati_genitore[3]+" ; "+dati_genitore[6]+" "+dati_genitore[5]);
            label3->setAlignment(Qt::AlignTop | Qt::AlignLeft);
            c_ui->layout_familiari->addWidget(label3);
        }
        dati_genitore.clear();
    }
}

// //////////////////////////////////
// MATRIMONIO
// //////////////////////////////////

void Aggiungi_persona::view_marriage_sons(void)
{
    QStringList dati_coniuge;
    if (! matrimonio_nuovo)
        dati_matrimonio_pre=imp_dbase->get_marriage_datas(Codice,1,"");
    int numero_matrimoni=dati_matrimonio_pre.length()/8;
    if (numero_matrimoni==0)
        return;
    for (int i=0;i<numero_matrimoni;i++)
    {
        // crea il rettangolo per il matrimonio con il titolo "Matrimonio"
        QLabel *label = new QLabel(this);
        label->setFrameStyle(QFrame::Panel | QFrame::Sunken);
        label->setText((numero_matrimoni == 1) ? tr("Matrimonio") : tr("Matrimonio ") + QString::number(i + 1));
        label->setAlignment(Qt::AlignTop | Qt::AlignCenter);
        label->setStyleSheet("QLabel { font-size: 16px;font-family: Arial;color: black;font:Bold; }");
        c_ui->layout_familiari->addWidget(label);

        // aggiunge i dati anagrafici ridotti del coniuge
        QLabel *label2 = new QLabel(this);
        label2->setAttribute(Qt::WA_DeleteOnClose);
        if (Codice==dati_matrimonio_pre[i*8])  // il codice richiamato � quello del marito
        {
            label2->setStyleSheet("QLabel { font-size: 14px;font-family: Arial;color: rgb(255, 68, 204); }");
            dati_coniuge=imp_dbase->get_anagrafica(dati_matrimonio_pre[i*8+1],1);
            codice_coniuge.append(dati_matrimonio_pre[i*8+1]);
        }
        else if (Codice==dati_matrimonio_pre[i*8+1]) // il codice richiamato � quello della moglie
        {
            label2->setStyleSheet("QLabel { font-size: 14px;font-family: Arial;color: rgb(0,127,255); }");
            dati_coniuge=imp_dbase->get_anagrafica(dati_matrimonio_pre[i*8+0],1);
            codice_coniuge.append(dati_matrimonio_pre[i*8+0]);
        }

        if (dati_coniuge.count() >= 6)
        {
            label2->setFrameStyle(QFrame::Panel | QFrame::Sunken);
            label2->setText(tr("con: ")+dati_coniuge[1]+" "+dati_coniuge[2]+" ; "+dati_coniuge[4]+" "+dati_coniuge[3]+" ; "+dati_coniuge[5]);
            label2->setAlignment(Qt::AlignTop | Qt::AlignLeft);
            c_ui->layout_familiari->addWidget(label2);
        }
        // visualizza i dati del matrimonio
        QHBoxLayout *container = new QHBoxLayout();
        QLineEdit *data_edit2  = new QLineEdit(dati_matrimonio_pre[i*8+2]); data_edit2->setFixedWidth(100);  data_edit.append(data_edit2);
        QLineEdit *luogo2      = new QLineEdit(dati_matrimonio_pre[i*8+3]); luogo2->setFixedWidth(300);      luogo.append(luogo2);
        QLineEdit *provincia2  = new QLineEdit(dati_matrimonio_pre[i*8+4]); provincia2->setFixedWidth(40);  provincia2->setMaxLength(2); provincia.append(provincia2);
        QLineEdit *nazione2    = new QLineEdit(dati_matrimonio_pre[i*8+5]); nazione2->setFixedWidth(40);    nazione.append(nazione2);
        container->addWidget(new QLabel(tr("In data: "))); container->addWidget(data_edit[i]);
        container->addWidget(new QLabel(tr(" A: ")));       container->addWidget(luogo[i]);
        container->addWidget(new QLabel(tr(" Prov.: ")));   container->addWidget(provincia[i]);
        container->addWidget(new QLabel(tr(" Nazione: "))); container->addWidget(nazione[i]);
        container->addStretch(0);
        c_ui->layout_familiari->addRow(container);

        // visualizza le note relative al matrimonio
        QTextEdit *nota2=new QTextEdit(dati_matrimonio_pre[i*8+6]);nota.append(nota2);
        c_ui->layout_familiari->addWidget(nota[i]);
        view_sons(dati_matrimonio_pre[i*8+0],dati_matrimonio_pre[i*8+1]);
    }
}


// //////////////////////////////////
// RESIDENZA
// //////////////////////////////////

void Aggiungi_persona::view_residence()
{
    QString residenza=imp_dbase->get_generic_datas("residenza", "Residenza", Codice);
    c_ui->t_residenze->insertPlainText(residenza);
    residenza_pre=residenza;
}

// //////////////////////////////////
// LAVORO
// //////////////////////////////////

void Aggiungi_persona::view_work()
{
    QString lavoro=imp_dbase->get_generic_datas("lavoro", "Lavoro", Codice);
    c_ui->t_lavoro->insertPlainText(lavoro);
    lavoro_pre=lavoro;
}

// //////////////////////////////////
// UTILITY
// //////////////////////////////////

void Aggiungi_persona::colora()
{
QPalette *palette = new QPalette(); palette->setColor(QPalette::Base,Qt::gray);
c_ui->l_cognome->setPalette(*palette);          c_ui->l_nome->setPalette(*palette);
c_ui->t_note->setPalette(*palette);             c_ui->c_sex->setPalette(*palette);                  c_ui->l_nascita_esatta->setPalette(*palette);
c_ui->l_nascita_luogo->setPalette(*palette);        c_ui->l_nascita_prov->setPalette(*palette);
c_ui->l_nascita_nazione->setPalette(*palette);     c_ui->t_nascita_note->setPalette(*palette);
c_ui->l_morte_esatta->setPalette(*palette);     c_ui->l_morte_luogo->setPalette(*palette);
c_ui->l_morte_prov->setPalette(*palette);       c_ui->l_morte_nazione->setPalette(*palette);
c_ui->t_morte_note->setPalette(*palette);
}

QString Aggiungi_persona::getNuovoCodice()
{
    return Codice;
}
