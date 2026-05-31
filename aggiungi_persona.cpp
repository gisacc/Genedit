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
    QDialog(parent),
    c_ui(new Ui::Aggiungi_persona),
    imp_dbase(database),
    matrimonio_nuovo(false),
    Path_foto("")
{
//imp_dbase = database;
//Path_corrente=argString[0];
//Codice=argString[1];codicepartner=argString[2];codicep=argString[3];codicem=argString[4];codiceAna=argString[5];collat=argString[6];Path_foto="";
c_ui->setupUi(this);
if (argString.count() < 7)
{
    dialog_chiedi2("Errore", "Parametri insufficienti passati ad Aggiungi_persona!");
    QTimer::singleShot(0, this, &QDialog::reject); // Chiude la dialog in sicurezza al prossimo ciclo eventi
    return;
}
Path_corrente = argString[0];
Codice        = argString[1];
codicepartner = argString[2];
codicep       = argString[3];
codicem       = argString[4];
codiceAna     = argString[5];
collat        = argString[6];
// Configurazione Combo box sessi
QStringList sessi;
sessi << " " << "F" << "M";
c_ui->c_sex->addItems(sessi);
c_ui->tabWidget->setCurrentIndex(0);

colora();

// Configurazione tabella documenti
QStringList titoli;
titoli << "Tipo di documento" << "Nome del file" << "URL pagina WEB";
c_ui->t_documenti->setColumnCount(3);
c_ui->t_documenti->setHorizontalHeaderLabels(titoli);
c_ui->t_documenti->setColumnWidth(0,150);
c_ui->t_documenti->setColumnWidth(1,350);
c_ui->t_documenti->setColumnWidth(2,350);
c_ui->t_documenti->verticalHeader()->hide();

// Traduzione dinamica Bottoni standard
if (c_ui->buttonBox->button(QDialogButtonBox::Ok))
    c_ui->buttonBox->button(QDialogButtonBox::Ok)->setText("Salva ed Esci");
if (c_ui->buttonBox->button(QDialogButtonBox::Cancel))
    c_ui->buttonBox->button(QDialogButtonBox::Cancel)->setText("Esci senza salvare");

// CONTROLLO DIFENSIVO: Se il database è nullo interrompe l'inizializzazione dei dati grafici
if (!imp_dbase)
{
    dialog_chiedi2("Errore", "Database nullo in Aggiungi_persona!");
    return;
}

// Apriamo la scheda di un elemento già esistente
if (Codice!="0")
    {
    view_anagrafica();
    view_siblings();
    view_marriage_sons();
    view_residence();
    view_work();
    view_doc();
    view_foto(1);
    }
else                    // il codice = 0, quindi si tratta di una persona nuova
    {
    // se Codice=0, codicepartner=0, codicep=0, codicem=0 inserisci progenitore
    // se Codice=0, codicepartner!=0, codicep=0,codicem=0 inserisci coniuge
    // se Codice=0, codicepartner=0, codicep!=0,codicem!=0 inserisci figlio
    if (codiceAna=="0")     // fa parte dell'albero principale?
        Codice=imp_dbase->search_code(0);  // Sì, quindi cerchiamo il primo numero disponibile sotto 10000
    else
        Codice=imp_dbase->search_code(1);  // No, quindi cerchiamo il primo numero disponibile sopra 10000
                                        // Cerca il codice massimo utilizzato e lo incrementa
    if (Codice=="0")                    // se il codice è uguale a 0 vuol dire che qualcosa è andato storto e ritorna
        return;

    c_ui->l_codice->setText(Codice);    // scrive il codice sulla schermata
    dati_anagrafica_pre.clear();        // pulisce i dati anagrafici precedenti
    dati_anagrafica_pre << Codice;      // inserisce come primo dato il codice
    for (int i=1;i<15;i++)
    {
        dati_anagrafica_pre << " ";     // inserisce gli altri 14 dati vuoti
    }
    if (codicepartner!="0" && codicep=="0" && codicem=="0")   // è il/la partner: codicep e codicem sono =0 perchè l* stiamo inserendo
    {
        matrimonio_nuovo=true;  // è un matrimonio nuovo
        QStringList dati_coniuge=imp_dbase->get_anagrafica(codicepartner,1);   // recupera i dati anagrafici del coniuge dell'albero
        if (dati_coniuge.count() > 7)
        {
            QString sesso_coniuge = dati_coniuge[7];
            if (sesso_coniuge == "M")
                dati_matrimonio_pre << dati_coniuge[0] << Codice;
            else
                dati_matrimonio_pre << Codice << dati_coniuge[0];
            for (int i=2;i<7;i++)
                dati_matrimonio_pre << "";                          // i dati del matrimonio sono vuoti
            view_marriage_sons();
        }
    }
    else if (codicep!="0" && codicem!="0")   // figli*
        {
        QLabel *label = new QLabel(this);
        label->setFrameStyle(QFrame::Panel | QFrame::Sunken);
        label->setText("Genitori");
        label->setStyleSheet("QLabel { font-size: 16px;font-family: Arial;color: black;font:Bold; }");
        label->setAlignment(Qt::AlignTop | Qt::AlignCenter);
        c_ui->layout_familiari->addWidget(label);

        dati_genitore=imp_dbase->get_anagrafica(codicep,1);
        QLabel *label2 = new QLabel(this);
        label2->setFrameStyle(QFrame::Panel | QFrame::Sunken);

        label2->setStyleSheet("QLabel { font-size: 14px;font-family: Arial;color: rgb(0,127,255); }");
        label2->setText("Padre: "+dati_genitore[1]+" "+dati_genitore[2]+" ; "+dati_genitore[4]+" "+dati_genitore[3]+" ; "+dati_genitore[6]+" "+dati_genitore[5]);
        label2->setAlignment(Qt::AlignTop | Qt::AlignLeft);
        c_ui->layout_familiari->addWidget(label2);
        dati_genitore.clear();

        dati_genitore=imp_dbase->get_anagrafica(codicem,1);
        QLabel *label3 = new QLabel(this);
        label3->setFrameStyle(QFrame::Panel | QFrame::Sunken);
        label3->setStyleSheet("QLabel { font-size: 14px;font-family: Arial;color: rgb(255, 68, 204); }");
        label3->setText("Madre: "+dati_genitore[1]+" "+dati_genitore[2]+" ; "+dati_genitore[4]+" "+dati_genitore[3]+" ; "+dati_genitore[6]+" "+dati_genitore[5]);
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
    datiAnag["cana"]        = codiceAna;
    datiAnag["collat"]      = collat;
    datiAnag["partner"]     = codicepartner;
    // /////////////////////////////////////////////////////
    // 2. Prepariamo i dati dei Matrimoni
    // /////////////////////////////////////////////////////
    QList<QStringList> dati_matrimoni;
    int numero_matrimoni=dati_matrimonio_pre.length()/7;
    for (int i=0;i<numero_matrimoni;i++)
    {
        if (i < data_edit.count() && i < luogo.count() && i < provincia.count() && i < nazione.count() && i < nota.count())
        {
            QStringList dati;
            dati << dati_matrimonio_pre[i*7+0];
            dati << dati_matrimonio_pre[i*7+1];
            dati << data_edit[i]->text();
            dati << luogo[i]->text();
            dati << provincia[i]->text();
            dati << nazione[i]->text();
            dati << nota[i]->toPlainText();
            dati_matrimoni << dati;
        }
    }
    // /////////////////////////////////////////////////////
    // 3. Raccolta Documenti da QTableWidget
    // /////////////////////////////////////////////////////
    QList<QStringList> listaDoc;
    for(int i = 0; i < c_ui->t_documenti->rowCount(); ++i)
    {
        QStringList doc;
        // CONTROLLO DIFENSIVO: Evita crash se un record/cella della riga è nullo
        QTableWidgetItem *itemTipo = c_ui->t_documenti->item(i, 0);
        QTableWidgetItem *itemFile = c_ui->t_documenti->item(i, 1);
        QTableWidgetItem *itemUrl  = c_ui->t_documenti->item(i, 2);
        // Recuperiamo il testo dalle celle (0: Tipo, 1: Nome File, 2: URL)
        doc << c_ui->t_documenti->item(i, 0)->text();
        doc << c_ui->t_documenti->item(i, 1)->text();
        doc << c_ui->t_documenti->item(i, 2)->text();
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
        dialog_chiedi2("Errore", "Salvataggio non riuscito.");
    }
}

// //////////////////////////////////
// FOTO
// //////////////////////////////////

void Aggiungi_persona::seleziona_foto(void)
{
    QString fileName = QFileDialog::getOpenFileName(this, tr("Scegli foto"), "C:\\", tr("Image Files (*.png *.jpg *.jpeg *.bmp)"));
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
             dialog_chiedi2("Errore", "Impossibile copiare l'immagine nella cartella dell'applicazione.");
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
        c_ui->label_photo->setText("Nessuna foto");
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
            c_ui->label_photo->setText("Foto eliminata");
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
    QStringList dati=imp_dbase->get_documents(Codice);
    int lunghezza=dati.length()/3;
    int contatore=0;
    while (contatore<lunghezza)
    {
        c_ui->t_documenti->setRowCount(contatore+1);
        QTableWidgetItem *iitt=new QTableWidgetItem(dati[contatore*3]);
        QTableWidgetItem *iitt2=new QTableWidgetItem(dati[contatore*3+1]);
        QTableWidgetItem *iitt3=new QTableWidgetItem(dati[contatore*3+2]);
        c_ui->t_documenti->setItem(contatore,0,iitt);
        c_ui->t_documenti->setItem(contatore,1,iitt2);
        c_ui->t_documenti->setItem(contatore,2,iitt3);
        contatore++;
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
        QFileInfo fi(path_old);
        path_archivio_documenti =   fi.absoluteFilePath();
        nome_file               =   fi.fileName();
        path_new                =   Path_corrente+"/Documenti/"+nome_file;
        QFile::copy(path_old,path_new);

        QString file_da_rinominare=path_old+".arch";
        QFile::rename(path_old,file_da_rinominare);

        int rowcount=c_ui->t_documenti->rowCount();
        c_ui->t_documenti->setRowCount(rowcount+1);
        c_ui->t_documenti->setItem(rowcount, 0, new QTableWidgetItem(tipo_documento));
        c_ui->t_documenti->setItem(rowcount, 1, new QTableWidgetItem(path_new));
        c_ui->t_documenti->setItem(rowcount, 2, new QTableWidgetItem(url_documento));
        }
    }
}

void Aggiungi_persona::apri_documento(void)
{
int riga_selezionata=c_ui->t_documenti->currentRow();
if (riga_selezionata==-1 || !c_ui->t_documenti->item(riga_selezionata, 1))
    return;
QString fileName=c_ui->t_documenti->item(riga_selezionata,1)->text();
QDesktopServices::openUrl(QUrl::fromLocalFile(fileName));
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

    QMessageBox msgBox;
    msgBox.setText("Il documento verr\u00E0 cancellato");
    msgBox.setInformativeText("Vuoi davvero cancellare il documento?");
    msgBox.setStandardButtons(QMessageBox::Yes | QMessageBox::No);
    msgBox.setDefaultButton(QMessageBox::No);
    int ret = msgBox.exec();

    switch (ret)
    {
        case QMessageBox::Yes:
        {
            QTableWidgetItem *itemTipo = c_ui->t_documenti->item(riga_selezionata, 0);
            QTableWidgetItem *itemNome = c_ui->t_documenti->item(riga_selezionata, 1);
            QTableWidgetItem *itemUrl  = c_ui->t_documenti->item(riga_selezionata, 2);
            QString tipo = itemTipo ? itemTipo->text() : "";
            QString nome = itemNome ? itemNome->text() : "";
            QString url  = itemUrl  ? itemUrl->text()  : "";

            if (imp_dbase) {
                imp_dbase->delete_document(Codice, tipo, nome, url);
            }
            c_ui->t_documenti->setRowCount(0);
            view_doc();
            if (!nome.isEmpty())
            {
                QString file_da_rinominare = nome + ".deleted";
                QFile::rename(nome, file_da_rinominare);
            }
            break;
        }
        case QMessageBox::No:
            return;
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
                label->setText("Fratelli/Sorelle");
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
    this->setWindowTitle("Scheda "+dati_anagrafica_pre[2]+" "+dati_anagrafica_pre[1]+" "+dati_anagrafica_pre[5]);
    c_ui->l_codice->setText(dati_anagrafica_pre[0]);
    c_ui->l_cognome->setText(dati_anagrafica_pre[1]);
    c_ui->l_nome->setText(dati_anagrafica_pre[2]);
    c_ui->c_sex->setCurrentText(dati_anagrafica_pre[3]);
    c_ui->t_note->setText(dati_anagrafica_pre[4]);
    c_ui->l_nascita_esatta->setText(dati_anagrafica_pre[5]);
    c_ui->l_nascita_luogo->setText(dati_anagrafica_pre[6]);
    c_ui->l_nascita_prov->setText(dati_anagrafica_pre[7]);
    c_ui->l_nascita_nazione->setText(dati_anagrafica_pre[8]);
    c_ui->t_nascita_note->setText(dati_anagrafica_pre[9]);
    c_ui->l_morte_esatta->setText(dati_anagrafica_pre[10]);
    c_ui->l_morte_luogo->setText(dati_anagrafica_pre[11]);
    c_ui->l_morte_prov->setText(dati_anagrafica_pre[12]);
    c_ui->l_morte_nazione->setText(dati_anagrafica_pre[13]);
    c_ui->t_morte_note->setText(dati_anagrafica_pre[14]);

    if (dati_anagrafica_pre[15]!="0")   // se il codice padre è != da 0 lo riporta nella finestra
    {
        // visualizza il titolo Genitori
        QLabel *label = new QLabel(this);
        label->setFrameStyle(QFrame::Panel | QFrame::Sunken);
        label->setText("Genitori");
        label->setStyleSheet("QLabel { font-size: 16px;font-family: Arial;color: black;font:Bold; }");
        label->setAlignment(Qt::AlignTop | Qt::AlignCenter);
        c_ui->layout_familiari->addWidget(label);
        // visualizza il primo genitore, facente parte dell'albero

        dati_genitore=imp_dbase->get_anagrafica(dati_anagrafica_pre[15],1);
        if (dati_genitore.count() >= 7)
        {
            QLabel *label2 = new QLabel(this);
            label2->setFrameStyle(QFrame::Panel | QFrame::Sunken);
            label2->setStyleSheet("QLabel { font-size: 14px;font-family: Arial;color: rgb(0,127,255); }");
            label2->setText("Padre: "+dati_genitore[1]+" "+dati_genitore[2]+" ; "+dati_genitore[4]+" "+dati_genitore[3]+" ; "+dati_genitore[6]+" "+dati_genitore[5]);
            label2->setAlignment(Qt::AlignTop | Qt::AlignLeft);
            c_ui->layout_familiari->addWidget(label2);
        }
        dati_genitore.clear();
    }
    if (dati_anagrafica_pre[16]!="0")
    {
        // visualizza il secondo genitore, in genere non facente parte dell'albero
        dati_genitore=imp_dbase->get_anagrafica(dati_anagrafica_pre[16],1);
        if (dati_genitore.count() >= 7)
        {
            QLabel *label3 = new QLabel(this);
            label3->setFrameStyle(QFrame::Panel | QFrame::Sunken);
            label3->setStyleSheet("QLabel { font-size: 14px;font-family: Arial;color: rgb(255, 68, 204); }");
            label3->setText("Madre: "+dati_genitore[1]+" "+dati_genitore[2]+" ; "+dati_genitore[4]+" "+dati_genitore[3]+" ; "+dati_genitore[6]+" "+dati_genitore[5]);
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
    int numero_matrimoni=dati_matrimonio_pre.length()/7;
    if (numero_matrimoni==0)
        return;
    for (int i=0;i<numero_matrimoni;i++)
    {
        // crea il rettangolo per il matrimonio con il titolo "Matrimonio"
        QLabel *label = new QLabel(this);
        label->setFrameStyle(QFrame::Panel | QFrame::Sunken);
        label->setText((numero_matrimoni == 1) ? "Matrimonio" : "Matrimonio " + QString::number(i + 1));
        label->setAlignment(Qt::AlignTop | Qt::AlignCenter);
        label->setStyleSheet("QLabel { font-size: 16px;font-family: Arial;color: black;font:Bold; }");
        c_ui->layout_familiari->addWidget(label);

        // aggiunge i dati anagrafici ridotti del coniuge
        QLabel *label2 = new QLabel(this);
        if (Codice==dati_matrimonio_pre[i*7])  // il codice richiamato è quello del marito
        {
            label2->setStyleSheet("QLabel { font-size: 14px;font-family: Arial;color: rgb(255, 68, 204); }");
            dati_coniuge=imp_dbase->get_anagrafica(dati_matrimonio_pre[i*7+1],1);
            codice_coniuge.append(dati_matrimonio_pre[i*7+1]);
        }
        else if (Codice==dati_matrimonio_pre[i*7+1]) // il codice richiamato è quello della moglie
        {
            label2->setStyleSheet("QLabel { font-size: 14px;font-family: Arial;color: rgb(0,127,255); }");
            dati_coniuge=imp_dbase->get_anagrafica(dati_matrimonio_pre[i*7+0],1);
            codice_coniuge.append(dati_matrimonio_pre[i*7+0]);
        }

        if (dati_coniuge.count() >= 6)
        {
            label2->setFrameStyle(QFrame::Panel | QFrame::Sunken);
            label2->setText("con: "+dati_coniuge[1]+" "+dati_coniuge[2]+" ; "+dati_coniuge[4]+" "+dati_coniuge[3]+" ; "+dati_coniuge[5]);
            label2->setAlignment(Qt::AlignTop | Qt::AlignLeft);
            c_ui->layout_familiari->addWidget(label2);
        }
        // visualizza i dati del matrimonio
        QHBoxLayout *container = new QHBoxLayout();
        QLineEdit *data_edit2  = new QLineEdit(dati_matrimonio_pre[i*7+2]); data_edit2->setFixedWidth(100);  data_edit.append(data_edit2);
        QLineEdit *luogo2      = new QLineEdit(dati_matrimonio_pre[i*7+3]); luogo2->setFixedWidth(300);      luogo.append(luogo2);
        QLineEdit *provincia2  = new QLineEdit(dati_matrimonio_pre[i*7+4]); provincia2->setFixedWidth(40);  provincia2->setMaxLength(2); provincia.append(provincia2);
        QLineEdit *nazione2    = new QLineEdit(dati_matrimonio_pre[i*7+5]); nazione2->setFixedWidth(40);    nazione.append(nazione2);
        container->addWidget(new QLabel("In data: ")); container->addWidget(data_edit[i]);
        container->addWidget(new QLabel(" A: "));       container->addWidget(luogo[i]);
        container->addWidget(new QLabel(" Prov.: "));   container->addWidget(provincia[i]);
        container->addWidget(new QLabel(" Nazione: ")); container->addWidget(nazione[i]);
        container->addStretch(0);
        c_ui->layout_familiari->addRow(container);

        // visualizza le note relative al matrimonio
        QTextEdit *nota2=new QTextEdit(dati_matrimonio_pre[i*7+6]);nota.append(nota2);
        c_ui->layout_familiari->addWidget(nota[i]);
        view_sons(dati_matrimonio_pre[i*7+0],dati_matrimonio_pre[i*7+1]);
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
