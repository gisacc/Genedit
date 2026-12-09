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
#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QtSql/QSqlDatabase>
#include <QMessageBox>
#include <QTableWidgetItem>
#include <QTreeWidgetItem>
#include <QSettings>
#include "new_tree.h"
#include "gestdbase.h"
#include "relazione2.h"
#include "finestragrafica.h"

QT_BEGIN_NAMESPACE
namespace Ui { class MainWindow; }
QT_END_NAMESPACE

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    MainWindow(QString nomealberogenealogico,QString pathalberogenealogico,QString linguascelta, QWidget *parent = nullptr);
    ~MainWindow();
    QSettings *impostazioni;
    New_Tree *albero;
    QStringList nome_albero_genealogico,path_albero_genealogico;
    QString Albero_corrente,Path_corrente;
    GestDbase *imp_dbase2;
//    QSqlDatabase db;
    void caricaEMostra();
    Ui::MainWindow *ui;

private:
    QString lingua_corrente;
    QMessageBox msgBox;
    Relazione *CWC;
    FinestraGrafica *finestra3;
    void apriAlbero(void);
    void setupMenu(int);
    void readSettings(void);
    void writeSettings(void);
    QString NomeFileSettings;
    QString escapeCsvField(QString);
    void apriRecordGrezzi();
    // Fase 3 refactoring: convertiDataGedcom/estraiCittaGedcom spostate in GedcomImporter.

private slots:
    void esciApp(void);
    void chiudiAlbero(void);
    void selezionaAlbero(void);
    void nuovoAlbero(void);
    void docMancanti(void);
    void docAnno(void);
    void datiMancanti(void);
    void closeTab(int index);
    void helpPage(void);
    void exp_csv(void);
    void relazione(void);
    void cambiaLinguaInItaliano();
    void cambiaLinguaInEnglish();
    void cercaDoppi();
    void importaFileGed();
    void cercaRecordOrfani();
};
#endif // MAINWINDOW_H
