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
#include "mainwindow.h"
#include "ui_mainwindow.h"
#include "scegli_albero_gen.h"
#include "ui_scegli_albero_gen.h"
#include <QSettings>
#include "new_tree.h"
#include "finestradatimancanti.h"
#include "finestradocumentimancanti.h"
#include "relazione2.h"
#include "helppage.h"
//#include "constants.h"
#include <QtSql/QSqlDatabase>
#include <QtSql/QSqlQuery>
#include <QMessageBox>
#include <QtSql/QSqlError>
#include <QDebug>
#include <QSize>
#include <QTimer>
#include <QDir>
#include <QGridLayout>
#include <QTabBar>
#include <QTabWidget>
#include <QTreeWidget>
#include <QFile>
#include "finestradatimancanti.h"

// \u00E0 à \u00E8 è  \u00E9 é  \u00EC  ì  \u00F2 ò   \u00F9 ù
// \u00C0 à \u00C8 è  \u00C9 é  \u00CC  ì  \u00D2 ò   \u00D9 ù    maiuscole

MainWindow::MainWindow(QString nomeAlbero,QString pathAlbero,QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
{
    ui->setupUi(this);
    connect(ui->actionEsci, SIGNAL(triggered()), this, SLOT(esciApp()));
    connect(ui->actionChiudi_albero, SIGNAL(triggered()), this, SLOT(chiudiAlbero()));
    connect(ui->actionNuovo_albero, SIGNAL(triggered()),this,SLOT(nuovoAlbero()));
    connect(ui->actionApri_albero, SIGNAL(triggered()), this, SLOT(selezionaAlbero()));
    connect(ui->actionRelazione, SIGNAL(triggered()), this, SLOT(relazione()));
    connect(ui->actionDatiMancanti, SIGNAL(triggered()), this, SLOT(datiMancanti()));
    connect(ui->actionDocumentiMancanti, SIGNAL(triggered()), this, SLOT(docMancanti()));
    connect(ui->actionHelp,SIGNAL(triggered()), this, SLOT(helpPage()));
    connect(ui->push_esci,SIGNAL(clicked()),this,SLOT(esciApp()));
    connect(ui->actionEsportaCSV,SIGNAL(triggered()),this,SLOT(exp_csv()));
    connect(ui->tabWidget, &QTabWidget::tabCloseRequested, this, &MainWindow::closeTab);
    //
    //ui->tabWidget->setTabsClosable(false);
    ui->tabWidget->setTabsClosable(true);
    //

    // /////////////////////////////
    // Gestione del file settings //
    // /////////////////////////////
    NomeFileSettings=QApplication::applicationDirPath() + "/genealogia_settings.ini";
    impostazioni=new QSettings(NomeFileSettings, QSettings::IniFormat);
    if (nomeAlbero!="" && pathAlbero!="")
    {
        Albero_corrente = nomeAlbero;  // il nuovo albero è quello appena creato
        Path_corrente = pathAlbero;
        nome_albero_genealogico.append(Albero_corrente);
        path_albero_genealogico.append(Path_corrente);
    }
    else
    {
        readSettings();
    }
    this->setWindowTitle("GENEDIT: gestione alberi genealogici");

//    apriAlbero();
}

MainWindow::~MainWindow()
{
delete ui;
}

void MainWindow::esciApp()
{
    writeSettings();
    delete imp_dbase2;
    close();
}

void MainWindow::readSettings()
{
    int app_width = impostazioni->value("width", 800).toInt();
    int app_height = impostazioni->value("height", 600).toInt();
    this->resize(app_width,app_height);
    Albero_corrente = impostazioni->value("nome").toString();
    Path_corrente = impostazioni->value("path").toString();
    int size = impostazioni->beginReadArray("Alberi");
    for (int i = 0; i < size; ++i)
    {
        impostazioni->setArrayIndex(i);
        nome_albero_genealogico.append(impostazioni->value("Nome_albero").toString());
        path_albero_genealogico.append(impostazioni->value("Path_albero").toString());
    }
    impostazioni->endArray();
}

void MainWindow::writeSettings()
{
int altezza = this->size().height();
int larghezza = this->size().width();
impostazioni->setValue("width", larghezza);
impostazioni->setValue("height", altezza);
impostazioni->setValue("nome",Albero_corrente);
impostazioni->setValue("path",Path_corrente);
impostazioni->beginWriteArray("Alberi");
for (int i = 0; i < nome_albero_genealogico.size(); i++)
    {
    impostazioni->setArrayIndex(i);
    impostazioni->setValue("Nome_albero", nome_albero_genealogico[i]);
    impostazioni->setValue("Path_albero", path_albero_genealogico[i]);
    }
impostazioni->endArray();
}

void MainWindow::docMancanti()
{
int numero_tab=ui->tabWidget->count();
FinestraDocumentiMancanti *finestra=new FinestraDocumentiMancanti(this,numero_tab,Path_corrente,imp_dbase2);
ui->tabWidget->addTab(finestra,"Elenco documenti");
ui->tabWidget->setCurrentIndex(numero_tab);
//connect(finestra, SIGNAL(tabCloseRequested(int)), this, SLOT(closeTab(int)));
}

void MainWindow::datiMancanti()
{
int numero_tab=ui->tabWidget->count();
FinestraDatiMancanti *finestra=new FinestraDatiMancanti(this,numero_tab,Path_corrente,imp_dbase2);
ui->tabWidget->addTab(finestra,"Elenco dati mancanti");
ui->tabWidget->setCurrentIndex(numero_tab);
//connect(finestra, SIGNAL(tabCloseRequested(int)), this, SLOT(closeTab(int)));
}

void MainWindow::closeTab(int index)
{
/*if (index!=0)
    ui->tabWidget->removeTab(index);
else
    {
    dialog_chiedi2("ATTENZIONE", "Impossibile chiudere la tab!");
    }*/

    if (index==0)
    {
        dialog_chiedi2("ATTENZIONE", "Impossibile chiudere questa tab!");
        return;
    }
    QWidget* w = ui->tabWidget->widget(index);
    ui->tabWidget->removeTab(index);
    delete w;
}

void MainWindow::apriAlbero()
{
    if (Path_corrente.isEmpty())
        return; // Protezione aggiuntiva
    this->imp_dbase2 = new GestDbase(Path_corrente);
    if (! this->imp_dbase2->check_open_db())
    {
        dialog_chiedi2("ERRORE!", "Impossibile aprire il database!");
        QTimer::singleShot(0, this, SLOT(esciApp()));
        return;
    }
    QDir dir1(Path_corrente+"/Documenti");
    QDir dir2(Path_corrente+"/Immagini");
    if (! dir1.exists())
        QDir().mkdir(Path_corrente+"/Documenti");
    if (! dir2.exists())
        QDir().mkdir(Path_corrente+"/Immagini");
// Crea la prima finestra di visualizzazione
//    this->finestra=new FinestraElencoPersone(this,0,Path_corrente,"0",this->imp_dbase2);
//    ui->tabWidget->insertTab(0,finestra,"Albero famiglia: "+Albero_corrente);
//    // crea la seconda finestra di visualizzazione
//    this->finestra2=new FinestraAlbero(this,0,Path_corrente,"0",this->imp_dbase2);
//    ui->tabWidget->insertTab(1,finestra2,"Albero alternativo famiglia: "+Albero_corrente);
    this->finestra3=new FinestraGrafica(this,"0",Path_corrente,this->imp_dbase2);
    ui->tabWidget->insertTab(0,finestra3,"Albero famiglia: "+Albero_corrente);
    // Rendi la prima tab non chiudibile
    ui->tabWidget->tabBar()->setTabButton(0, QTabBar::RightSide, nullptr);
    ui->tabWidget->tabBar()->setTabButton(0, QTabBar::LeftSide, nullptr);
    ui->tabWidget->setCurrentIndex(0);
    setupMenu(1);
}

void MainWindow::nuovoAlbero()
{
    this->albero=new New_Tree();
    if (albero->exec()==New_Tree::Accepted)
    {
        Albero_corrente = albero->nome_albero;  // il nuovo albero è quello appena creato
        Path_corrente = albero->path_albero;
        nome_albero_genealogico.append(Albero_corrente);
        path_albero_genealogico.append(Path_corrente);
        apriAlbero();
        setupMenu(1);
    }
}

void MainWindow::selezionaAlbero()
{
scegli_albero_gen *elenco=new scegli_albero_gen(this,nome_albero_genealogico,path_albero_genealogico);
if (elenco->exec()==scegli_albero_gen::Accepted)
    {
    QList<QTableWidgetItem *> riga=elenco->a_ui->tableWidget->selectedItems();
    Albero_corrente=riga[0]->data(0).toString();
    Path_corrente=riga[1]->data(0).toString();
    elenco->close();
    this->setWindowTitle("GENEDIT: gestione alberi genealogici");
    apriAlbero();
    }
else
    {
    QTimer::singleShot(0, this, SLOT(esciApp()));
    }
}

void MainWindow::chiudiAlbero()
{
    this->imp_dbase2->close_db();
    this->setWindowTitle("");
    ui->tabWidget->clear();
    ui->actionApri_albero->setEnabled(true);
    setupMenu(2);
}

void MainWindow::setupMenu(int impostazione)
{
    if (impostazione==1)
    {
        ui->actionApri_albero->setEnabled(false);
        ui->actionChiudi_albero->setEnabled(true);
        ui->actionNuovo_albero->setEnabled(false);
    }
    else if (impostazione==2)
    {
        ui->actionApri_albero->setEnabled(true);
        ui->actionChiudi_albero->setEnabled(false);
        ui->actionNuovo_albero->setEnabled(true);
    }
}

void MainWindow::helpPage()
{
    QString pathAiuto = QApplication::applicationDirPath() + "/guida.html";
    // Evita di aprire più volte la stessa tab di aiuto
    for (int i = 0; i < ui->tabWidget->count(); ++i)
    {
        if (ui->tabWidget->tabText(i) == "Aiuto")
        {
            ui->tabWidget->setCurrentIndex(i);
            return;
        }
    }
    HelpPage *paginaAiuto = new HelpPage(pathAiuto, this);
    int index = ui->tabWidget->addTab(paginaAiuto, "Aiuto");
    ui->tabWidget->setCurrentIndex(index);
    // Gestione chiusura se l'utente preme il tasto "Esci" interno alla pagina
    connect(paginaAiuto, &HelpPage::closeRequested, [this, paginaAiuto](){
        int idx = ui->tabWidget->indexOf(paginaAiuto);
        if (idx != -1) {
            closeTab(idx);
        }
    });
}

void MainWindow::exp_csv()
{
    QStringList tableNames=imp_dbase2->get_tbl_names();
    for (int i=0;i<tableNames.size();i++)
    {
        QString nomeFile=Path_corrente+"\\"+Albero_corrente.replace(" ","_")+"_"+tableNames[i]+".csv";
        QFile file(nomeFile);
        if (file.exists())
        {
            if(!dialog_chiedi("Il file "+nomeFile+" \u00E8 gi\u00E0 presente!\n Attenzione! Lo vuoi sovrascrivere o no?","Ok per sovrascrivere, No per tornare indietro"))
                continue;
        }
        if (!file.open(QIODevice::WriteOnly | QIODevice::Text))
        {
            dialog_chiedi2("ATTENZIONE", "Impossibile creare il file!");
            return;
        }
        QTextStream output(&file);
        output.setEncoding(QStringConverter::Utf8);
        QStringList colNames = imp_dbase2->get_col_names(tableNames[i]);
        int numeroCampi=colNames.count();
        for (int ii=0;ii<numeroCampi;ii++)
        {
            output << escapeCsvField(colNames[ii]);
            if (ii < numeroCampi - 1)
                output << "|";
        }
        output << "\n";

        QStringList elements = imp_dbase2->get_elements(tableNames[i]);
        for (int ii=0;ii<elements.count();ii++)
        {
            output << escapeCsvField(elements[ii]);
            if ((ii+1) % numeroCampi == 0)
                output << "\n";
            else
                output << "|";
        }
        file.close();
    }
}

QString MainWindow::escapeCsvField(QString field)
{
    // Se contiene virgolette, dobbiamo raddoppiarle per lo standard CSV
    if (field.contains('"'))
    {
        field.replace("\"", "\"\"");
    }

    // Se il campo contiene un punto a capo, una virgoletta o il separatore '|',
    // l'intero campo DEVE essere racchiuso tra virgolette doppie.
    if (field.contains('\n') || field.contains('\r') || field.contains('|') || field.contains('"'))
    {
        return "\"" + field + "\"";
    }

    return field;
}

void MainWindow::relazione()
{
    // 1. Controlliamo se esiste già una scheda di tipo "Relazione" aperta
    for (int i = 0; i < ui->tabWidget->count(); ++i)
    {
        // Tentiamo il cast del widget al tipo Relazione*
        Relazione* finestraEsistente = qobject_cast<Relazione*>(ui->tabWidget->widget(i));

        if (finestraEsistente)
        {
            // Trovata! Spostiamo il focus su questa scheda e usciamo dalla funzione
            ui->tabWidget->setCurrentIndex(i);
            return;
        }
    }
    // 2. Se il ciclo finisce senza ritorni, significa che la scheda NON è aperta.
    // Procediamo con la creazione standard.
    int numero_tab = ui->tabWidget->count();
    Relazione *finestra = new Relazione(this,numero_tab,Path_corrente,imp_dbase2);
    // Cruciale: evita memory leak alla chiusura del tab
    finestra->setAttribute(Qt::WA_DeleteOnClose);
    ui->tabWidget->addTab(finestra,"Relazione fra due persone");
    ui->tabWidget->setCurrentIndex(numero_tab);
    connect(finestra, SIGNAL(tabCloseRequested(int)), this, SLOT(closeTab(int)));
}

void MainWindow::caricaEMostra()
{
    apriAlbero();
    this->show();
}
