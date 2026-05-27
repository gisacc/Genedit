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
//#include "constants.h"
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
#include "gestdbase.h"
#include "constants.h"

//static QString path_archivio_documenti;     // da ricontrollare, se può essere eliminato

//    QStringList Arg_stringhe;
//    arg_stringhe << Path_corrente << codice << child << codice_padre << codice_madre << codice_Ana;
//    Aggiungi_persona *aggiungi=new Aggiungi_persona(this,arg_stringhe,imp_dbase);
Aggiungi_persona::Aggiungi_persona(QWidget *parent, QStringList argString,GestDbase* database) :
QDialog(parent),
c_ui(new Ui::Aggiungi_persona)
{
imp_dbase = database;
Path_corrente=argString[0];
Codice=argString[1];codicepartner=argString[2];codicep=argString[3];codicem=argString[4];codiceAna=argString[5];collat=argString[6];Path_foto="";
c_ui->setupUi(this);
matrimonio_nuovo=false;
// IMPOSTA LA COMBO BOX SESSI
QStringList sessi;
sessi << " " << "F" << "M";
c_ui->c_sex->addItems(sessi);
c_ui->tabWidget->setCurrentIndex(0);
// IMPOSTA LE PALETTE DEI COLORI DELLA FINESTRA
colora();
//IMPOSTA I TITOLI DELLE COLONNE DELLA T_DOCUMENTI
QStringList titoli;
titoli << "Tipo di documento" << "Nome del file" << "URL pagina WEB";
c_ui->t_documenti->setColumnCount(3);
c_ui->t_documenti->setHorizontalHeaderLabels(titoli);
c_ui->t_documenti->setColumnWidth(0,150);
c_ui->t_documenti->setColumnWidth(1,350);
c_ui->t_documenti->setColumnWidth(2,350);
c_ui->t_documenti->verticalHeader()->hide();
//Cambia testo dei bottoni
c_ui->buttonBox->button(QDialogButtonBox::Ok)->setText("Salva ed Esci");
c_ui->buttonBox->button(QDialogButtonBox::Cancel)->setText("Esci senza salvare");
// se dobbiamo aprire la scheda di un elemento già esistente
if (Codice!="0")        // il codice è diverso da 0, quindi stiamo aprendo la scheda per modificarla o solo visualizzarla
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
    else
        {
        c_ui->l_codice->setText(Codice);    // scrive il codice sulla schermata
        dati_anagrafica_pre.clear();        // pulisce i dati anagrafici precedenti
        dati_anagrafica_pre << Codice;      // inserisce come primo dato il codice
        for (int i=1;i<15;i++)
            dati_anagrafica_pre << " ";     // inserisce gli altri 14 dati vuoti
        }
    if (codicepartner!="0" && codicep=="0" && codicem=="0")   // è il/la partner: codicep e codicem sono =0 perchè l* stiamo inserendo
        {
        matrimonio_nuovo=true;  // è un matrimonio nuovo
        QStringList dati_coniuge=imp_dbase->get_anagrafica(codicepartner,1);   // recupera i dati anagrafici del coniuge dell'albero
        QString sesso_coniuge=dati_coniuge[7];                                    // vede il sesso del coniuge
        if (sesso_coniuge=="M")                                 // nella tabella matrimoni inserisce prima il codice maschile, poi il femminile
            dati_matrimonio_pre << dati_coniuge[0] << Codice;   // inserisce prima il codice del coniuge dell'albero, poi il codice del partner
        else
            dati_matrimonio_pre << Codice << dati_coniuge[0];   // inserisce prima il codice del partner, poi del coniuge dell'albero
        for (int i=2;i<7;i++)
            dati_matrimonio_pre << "";                          // i dati del matrimonio sono vuoti
        view_marriage_sons();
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
//        label2->setStyleSheet("QLabel { font-size: 14px;font-family: Arial;color: blue; }");
        label2->setStyleSheet("QLabel { font-size: 14px;font-family: Arial;color: rgb(0,127,255); }");
        label2->setText("Padre: "+dati_genitore[1]+" "+dati_genitore[2]+" ; "+dati_genitore[4]+" "+dati_genitore[3]+" ; "+dati_genitore[6]+" "+dati_genitore[5]);
        label2->setAlignment(Qt::AlignTop | Qt::AlignLeft);
        c_ui->layout_familiari->addWidget(label2);
        dati_genitore.clear();

        dati_genitore=imp_dbase->get_anagrafica(codicem,1);
        QLabel *label3 = new QLabel(this);
        label3->setFrameStyle(QFrame::Panel | QFrame::Sunken);
        label3->setStyleSheet("QLabel { font-size: 14px;font-family: Arial;color: rgb(255, 68, 204); }");
//                label3->setStyleSheet("QLabel { font-size: 14px;font-family: Arial;color: pinkBrush; }");
        label3->setText("Madre: "+dati_genitore[1]+" "+dati_genitore[2]+" ; "+dati_genitore[4]+" "+dati_genitore[3]+" ; "+dati_genitore[6]+" "+dati_genitore[5]);
        label3->setAlignment(Qt::AlignTop | Qt::AlignLeft);
        c_ui->layout_familiari->addWidget(label3);
        dati_genitore.clear();
        }
    }

connect(c_ui->pushButton_apridocumento,SIGNAL(clicked()),this,SLOT(apri_documento()));
connect(c_ui->pushButton_apripaginaWEB,SIGNAL(clicked()),this,SLOT(apri_pagina()));
connect(c_ui->pushButton_cercadocumenti,SIGNAL(clicked()),this,SLOT(cerca_documento()));
connect(c_ui->pushButton_cancelladocumento,SIGNAL(clicked()),this,SLOT(cancella_documento()));
connect(c_ui->p_caricafoto,SIGNAL(clicked()),this, SLOT (seleziona_foto()));
connect(c_ui->p_cancellafoto,SIGNAL(clicked()),this, SLOT (cancella_foto()));
connect(c_ui->buttonBox->button(QDialogButtonBox::Ok), SIGNAL(clicked()), this, SLOT(accetta()));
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
    datiAnag["partner"]      = codicepartner;
    // /////////////////////////////////////////////////////
    // 2. Prepariamo i dati dei Matrimoni
    // /////////////////////////////////////////////////////
    QList<QStringList> dati_matrimoni;
    int numero_matrimoni=dati_matrimonio_pre.length()/7;
    for (int i=0;i<numero_matrimoni;i++)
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
    // /////////////////////////////////////////////////////
    // 3. Raccolta Documenti da QTableWidget
    // /////////////////////////////////////////////////////
    QList<QStringList> listaDoc;
    for(int i = 0; i < c_ui->t_documenti->rowCount(); ++i)
    {
        QStringList doc;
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
/*QString fileName = QFileDialog::getOpenFileName(this,tr("Scegli foto"), "C:\\", tr("Image Files (*.png *.jpg *.jpeg *.bmp)"));
if (fileName!="")
    {
    QFileInfo fi(fileName);
    QString fileName= fi.absoluteFilePath();
    QString estensione=fi.completeSuffix();
    Path_foto=Path_corrente+"\\Immagini\\"+Codice+"."+estensione;
//    bool risposta=QFile::copy(fileName,Path_foto);
    }
view_foto(2);*/

    QString fileName = QFileDialog::getOpenFileName(this, tr("Scegli foto"), "C:\\", tr("Image Files (*.png *.jpg *.jpeg *.bmp)"));
    if (!fileName.isEmpty())
    {
        QFileInfo fi(fileName);
        QString estensione = fi.suffix().toLower(); // meglio suffix() di completeSuffix() per le estensioni standard
        // Definiamo il percorso di destinazione (es. Immagini/123.jpg)
        QString nuovaPath = Path_corrente + "/Immagini/" + Codice + "." + estensione;
        // Se esiste già una foto con lo stesso codice (anche con estensione diversa),
        // sarebbe meglio pulire per evitare doppioni tipo 123.jpg e 123.png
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
/*if (scelta==1)
    Path_foto=imp_dbase->get_foto(Codice);
if (Path_foto=="")
    {
    c_ui->p_cancellafoto->setDisabled(true);
    return;
    }
c_ui->label_photo->setAlignment(Qt::AlignCenter);
QPixmap pix;
if(pix.load(Path_foto))
    {
    pix = pix.scaled(c_ui->label_photo->size(),Qt::KeepAspectRatio);
    c_ui->label_photo->setPixmap(pix);
    }
c_ui->p_caricafoto->setDisabled(true);*/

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
/*c_ui->label_photo->deleteLater();
Path_foto="";*/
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
/*QString Path_foto_db=imp_dbase->get_foto(Codice);
if (Path_foto_db!="" && Path_foto_db!=Path_foto)     //situazione in cui è stata cambiata la foto, bisogna fare l'update
    imp_dbase->change_foto(Codice,Path_foto);
if (Path_foto_db=="" && Path_foto!="")           // situazione in cui è stata inserita una nuova foto
    imp_dbase->save_foto(Codice,Path_foto);
if (Path_foto_db!="" && Path_foto=="")           // situazione in cui la foto è stata cancellata
    imp_dbase->delete_foto(Codice);*/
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
        c_ui->t_documenti->setItem(contatore,0,iitt);
        QTableWidgetItem *iitt2=new QTableWidgetItem(dati[contatore*3+1]);
        c_ui->t_documenti->setItem(contatore,1,iitt2);
        QTableWidgetItem *iitt3=new QTableWidgetItem(dati[contatore*3+2]);
        c_ui->t_documenti->setItem(contatore,2,iitt3);
        contatore++;
    }
}

void Aggiungi_persona::cerca_documento(void)
{
QString tipo_documento,url_documento,path_new,path_old,nome_file;
Scegli_documento *scegli=new Scegli_documento(this,path_archivio_documenti);
if (scegli->exec()==Scegli_documento::Accepted)
    {
    path_old=scegli->e_ui->label_2->text();
    tipo_documento=scegli->e_ui->tipodocumento->currentText();
    url_documento=scegli->e_ui->lineEdit->text();
    if (tipo_documento!="" && (path_old!="" || url_documento!=""))
        {
        QFileInfo fi(path_old);
        path_archivio_documenti=fi.absoluteFilePath();
        nome_file= fi.fileName();
        path_new=Path_corrente+"/Documenti/"+nome_file;
        QFile::copy(path_old,path_new);

        QString file_da_rinominare=path_old+".arch";
        QFile::rename(path_old,file_da_rinominare);

        int rowcount=c_ui->t_documenti->rowCount();
        c_ui->t_documenti->setRowCount(rowcount+1);
        QTableWidgetItem *iitt=new QTableWidgetItem(tipo_documento);
        c_ui->t_documenti->setItem(rowcount,0,iitt);
        QTableWidgetItem *iitt2=new QTableWidgetItem(path_new);
        c_ui->t_documenti->setItem(rowcount,1,iitt2);
        QTableWidgetItem *iitt3=new QTableWidgetItem(url_documento);
        c_ui->t_documenti->setItem(rowcount,2,iitt3);
        }
    }
}

void Aggiungi_persona::apri_documento(void)
{
//QPushButton* buttonSender = qobject_cast<QPushButton*>(sender());
//QString testo=buttonSender->objectName();
int riga_selezionata=c_ui->t_documenti->currentRow();
if (riga_selezionata==-1)
    return;
QString fileName=c_ui->t_documenti->item(riga_selezionata,1)->text();
QDesktopServices::openUrl(QUrl::fromLocalFile(fileName));
}

void Aggiungi_persona::apri_pagina(void)
{
int riga_selezionata=c_ui->t_documenti->currentRow();
if (riga_selezionata==-1)
    return;
QString url=c_ui->t_documenti->item(riga_selezionata,2)->text();
QDesktopServices::openUrl(QUrl(url));
}

void Aggiungi_persona::cancella_documento(void)
{
QMessageBox msgBox;
msgBox.setText("Il documento verr\u00E0 cancellato");
msgBox.setInformativeText("Vuoi davvero cancellare il documento?");
msgBox.setStandardButtons(QMessageBox::Yes | QMessageBox::No);
msgBox.setDefaultButton(QMessageBox::No);
int ret = msgBox.exec();
switch (ret) {
case QMessageBox::Yes:
    {
    // Save was clicked
    int riga_selezionata=c_ui->t_documenti->currentRow();
    QString tipo=c_ui->t_documenti->item(riga_selezionata,0)->text();
    QString nome=c_ui->t_documenti->item(riga_selezionata,1)->text();
    QString url=c_ui->t_documenti->item(riga_selezionata,2)->text();
    imp_dbase->delete_document(Codice,tipo,nome,url);
    c_ui->t_documenti->setRowCount(0);
    view_doc();
    QString file_da_rinominare=nome+".deleted";
    QFile::rename(nome,file_da_rinominare);
    }
case QMessageBox::No:
    return;
    }
}

/*void Aggiungi_persona::salva_documenti()
{
QStringList tipodocumento,nomedocumento,urldocumento;
for (int i=0;i<c_ui->t_documenti->rowCount();i++)
    {
    QTableWidgetItem *itemTipo = c_ui->t_documenti->item(i, 0);
    QTableWidgetItem *itemNome = c_ui->t_documenti->item(i, 1);
    QTableWidgetItem *itemUrl  = c_ui->t_documenti->item(i, 2);
    // Verifichiamo che i puntatori non siano NULL prima di usare .text()
    // Se una cella è vuota, usiamo una stringa vuota "" per evitare il crash
    tipodocumento << (itemTipo ? itemTipo->text() : "");
    nomedocumento << (itemNome ? itemNome->text() : "");
    urldocumento  << (itemUrl  ? itemUrl->text()  : "");
    }
imp_dbase->save_documents(tipodocumento,nomedocumento,urldocumento,Codice);
}*/

// //////////////////////////////////
// FRATELLI
// //////////////////////////////////

void Aggiungi_persona::view_siblings()
{
QStringList parents;
bool inizio=true;
parents=imp_dbase->get_parents_codes(Codice);     // in parents abbiamo il codice del padre e della madre
if (parents[0]!="0" && parents[1]!="0")     // se sono riportati tutti e due i genitori
    {
    QStringList siblings;
    siblings=imp_dbase->get_siblings_datas(parents,Codice);  // andiamo a recuperare i dati dei fratelli, che hanno stesso padre e stessa madre
    if (siblings.length()==0)
        return;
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
return;
}

// //////////////////////////////////
// FIGLI
// //////////////////////////////////

void Aggiungi_persona::view_sons(QString codice_padre,QString codice_madre)
{
QStringList dati_figli;
dati_figli=imp_dbase->get_sons_datas(codice_padre,codice_madre);
if (dati_figli.length()>0)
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
//        label2->setStyleSheet("QLabel { font-size: 14px;font-family: Arial;color: blue; }");
        label2->setStyleSheet("QLabel { font-size: 14px;font-family: Arial;color: rgb(0,127,255); }");
    else if (dati_figli[i].right(1)=="F")
        label2->setStyleSheet("QLabel { font-size: 14px;font-family: Arial;color: rgb(255, 68, 204); }");
//        label2->setStyleSheet("QLabel { font-size: 14px;font-family: Arial;color: pinkBrush; }");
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
//    collat = dati_anagrafica_pre[19];
//    codicepartner = dati_anagrafica_pre[20];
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
        QLabel *label2 = new QLabel(this);
        label2->setFrameStyle(QFrame::Panel | QFrame::Sunken);
        label2->setStyleSheet("QLabel { font-size: 14px;font-family: Arial;color: rgb(0,127,255); }");
        label2->setText("Padre: "+dati_genitore[1]+" "+dati_genitore[2]+" ; "+dati_genitore[4]+" "+dati_genitore[3]+" ; "+dati_genitore[6]+" "+dati_genitore[5]);
        label2->setAlignment(Qt::AlignTop | Qt::AlignLeft);
        c_ui->layout_familiari->addWidget(label2);
        dati_genitore.clear();
    }
    if (dati_anagrafica_pre[16]!="0")
    {
        // visualizza il secondo genitore, in genere non facente parte dell'albero
        dati_genitore=imp_dbase->get_anagrafica(dati_anagrafica_pre[16],1);
        QLabel *label3 = new QLabel(this);
        label3->setFrameStyle(QFrame::Panel | QFrame::Sunken);
        label3->setStyleSheet("QLabel { font-size: 14px;font-family: Arial;color: rgb(255, 68, 204); }");
        label3->setText("Madre: "+dati_genitore[1]+" "+dati_genitore[2]+" ; "+dati_genitore[4]+" "+dati_genitore[3]+" ; "+dati_genitore[6]+" "+dati_genitore[5]);
        label3->setAlignment(Qt::AlignTop | Qt::AlignLeft);
        c_ui->layout_familiari->addWidget(label3);
        dati_genitore.clear();
    }
}

/*void Aggiungi_persona::save_anag()
{
    // salva in dati_anagrafici_post i dati anagrafici del soggetto
    dati_anagrafica_post.clear();
    dati_anagrafica_post << c_ui->l_codice->text() << c_ui->l_cognome->text() << c_ui->l_nome->text();
    dati_anagrafica_post << c_ui->c_sex->currentText() << c_ui->t_note->toPlainText() << c_ui->l_nascita_esatta->text();
    dati_anagrafica_post << c_ui->l_nascita_luogo->text() << c_ui->l_nascita_prov->text() << c_ui->l_nascita_nazione->text();
    dati_anagrafica_post << c_ui->t_nascita_note->toPlainText() << c_ui->l_morte_esatta->text() << c_ui->l_morte_luogo->text();
    dati_anagrafica_post << c_ui->l_morte_prov->text() << c_ui->l_morte_nazione->text() << c_ui->t_morte_note->toPlainText();
    // controlla se ci sono stati modifiche rispetto a prima
    bool cambio=false;
    for (int i=0;i<15;i++)
    {
        if (dati_anagrafica_pre[i]!=dati_anagrafica_post[i])
        {
            cambio=true;
            break;
        }
    }
    // se ci sono state modifiche, prima crea il record, se non c'è, e poi lo modifica
    if (cambio)
    {
        if (dati_anagrafica_pre[1]==" " && dati_anagrafica_pre[2]==" ")
        {
            imp_dbase->crea_record_anagrafica(Codice,codicep,codicem,codiceAna,codicepartner);
        }
        imp_dbase->modifica_record_anagrafica(dati_anagrafica_post);
    }
    return;
}*/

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
    else if (numero_matrimoni>0)
    {
        for (int i=0;i<numero_matrimoni;i++)
        {
            // crea il rettangolo per il matrimonio con il titolo "Matrimonio"
            QLabel *label = new QLabel(this);
            label->setFrameStyle(QFrame::Panel | QFrame::Sunken);
            if (numero_matrimoni==1)
                label->setText("Matrimonio");
            else if (numero_matrimoni>1)
                label->setText("Matrimonio "+QString::number(i+1));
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
            label2->setFrameStyle(QFrame::Panel | QFrame::Sunken);
            label2->setText("con: "+dati_coniuge[1]+" "+dati_coniuge[2]+" ; "+dati_coniuge[4]+" "+dati_coniuge[3]+" ; "+dati_coniuge[5]);
            label2->setAlignment(Qt::AlignTop | Qt::AlignLeft);
            c_ui->layout_familiari->addWidget(label2);
            // visualizza i dati del matrimonio
            QHBoxLayout *container=new QHBoxLayout();
            QLabel *label3=new QLabel("In data: ");QLineEdit *data_edit2=new QLineEdit(dati_matrimonio_pre[i*7+2]);data_edit2->setFixedWidth(100);data_edit.append(data_edit2);
            QLabel *label4=new QLabel(" A: "); QLineEdit *luogo2=new QLineEdit(dati_matrimonio_pre[i*7+3]); luogo2->setFixedWidth(300);luogo.append(luogo2);
            QLabel *label5=new QLabel(" Prov.: "); QLineEdit *provincia2=new QLineEdit(dati_matrimonio_pre[i*7+4]); provincia2->setFixedWidth(40);provincia2->setMaxLength(2);provincia.append(provincia2);
            QLabel *label6=new QLabel(" Nazione: "); QLineEdit *nazione2=new QLineEdit(dati_matrimonio_pre[i*7+5]); nazione2->setFixedWidth(40);nazione.append(nazione2);
            container->addWidget(label3);container->addWidget(data_edit[i]);container->addWidget(label4);container->addWidget(luogo[i]);
            container->addWidget(label5);container->addWidget(provincia[i]);container->addWidget(label6);container->addWidget(nazione[i]);
            container->addStretch(0);
            c_ui->layout_familiari->addRow(container);
            // visualizza le note relative al matrimonio
            QTextEdit *nota2=new QTextEdit(dati_matrimonio_pre[i*7+6]);nota.append(nota2);
            //        nota->setFixedHeight(150);
            c_ui->layout_familiari->addWidget(nota[i]);
            // visualizza i figli
            view_sons(dati_matrimonio_pre[i*7+0],dati_matrimonio_pre[i*7+1]);
        }
    }
}

/*void Aggiungi_persona::salva_matrimonio()
{
    dati_matrimonio_post.clear();
    int numero_matrimoni=dati_matrimonio_pre.length()/7;
    for (int i=0;i<numero_matrimoni;i++)
        {
        dati_matrimonio_post << dati_matrimonio_pre[i*7+0];
        dati_matrimonio_post << dati_matrimonio_pre[i*7+1];
        dati_matrimonio_post << data_edit[i]->text();
        dati_matrimonio_post << luogo[i]->text();
        dati_matrimonio_post << provincia[i]->text();
        dati_matrimonio_post << nazione[i]->text();
        dati_matrimonio_post << nota[i]->toPlainText();
        }

    QStringList dati_da_inviare;
    if (matrimonio_nuovo)
        {
        for (int i=0;i<7;i++)
            dati_da_inviare << dati_matrimonio_post[i];
        imp_dbase->crea_record_matrimonio(dati_da_inviare);
        }
    else
        {
        bool cambio=false;
        for (int ii=0;ii<numero_matrimoni;ii++)
            {
            for (int i=0;i<7;i++)
                {
                if (dati_matrimonio_pre[ii*7+i]!=dati_matrimonio_post[ii*7+i])
                    {
                    cambio=true;
                    break;
                    }
                }
            if (cambio)
                {
                for (int z=0;z<7;z++)
                    dati_da_inviare << dati_matrimonio_post[ii*7+z];
//                if (dati_matrimonio_pre[ii*7+2]=="")
//                    imp_dbase->crea_record_matrimonio(dati_da_inviare);
//                else
                imp_dbase->modifica_record_matrimonio(dati_da_inviare);
                cambio=false;
                }
            dati_da_inviare.clear();
            }
        }
}*/

// //////////////////////////////////
// RESIDENZA
// //////////////////////////////////

void Aggiungi_persona::view_residence()
{
//    QString residenza=imp_dbase->get_residence(Codice);
    QString residenza=imp_dbase->get_generic_datas("residenza", "Residenza", Codice);
    c_ui->t_residenze->insertPlainText(residenza);
    residenza_pre=residenza;
}

/*void Aggiungi_persona::salva_residenza()
{
    residenza_post=c_ui->t_residenze->toPlainText();
    if (residenza_pre!=residenza_post)
//        imp_dbase->save_residenza(Codice,residenza_post);
        imp_dbase->save_generic_infos("residenza", "Residenza", Codice, residenza_post);
}*/

// //////////////////////////////////
// LAVORO
// //////////////////////////////////

void Aggiungi_persona::view_work()
{
//    QString lavoro=imp_dbase->retrieve_lavoro(Codice);
    QString lavoro=imp_dbase->get_generic_datas("lavoro", "Lavoro", Codice);
    c_ui->t_lavoro->insertPlainText(lavoro);
    lavoro_pre=lavoro;
}

/*void Aggiungi_persona::salva_lavoro()
{
    lavoro_post=c_ui->t_lavoro->toPlainText();
    if (lavoro_pre!=lavoro_post)
//        imp_dbase->save_lavoro(Codice,lavoro_post);
        imp_dbase->save_generic_infos("lavoro", "Lavoro", Codice, lavoro_post);

}*/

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
