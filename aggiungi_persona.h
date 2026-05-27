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
#ifndef AGGIUNGI_PERSONA_H
#define AGGIUNGI_PERSONA_H

#include <QDialog>
#include <QSqlDatabase>
#include <QMessageBox>
#include <QHBoxLayout>
#include <QLineEdit>
#include <QTextEdit>
#include "gestdbase.h"

namespace Ui {
class Aggiungi_persona;
}

class Aggiungi_persona : public QDialog
{
    Q_OBJECT

public:
    explicit Aggiungi_persona(QWidget *parent = nullptr,QStringList={""},GestDbase* database=nullptr);
    ~Aggiungi_persona();
    Ui::Aggiungi_persona *c_ui;
    QStringList dati_genitore;
    QString Codice,codicepartner,codicep,codicem,codiceAna,partner,collat;
    QString Path_corrente,Path_foto;
    QStringList codice_coniuge;
    QList <QLineEdit*> data_edit;
    QList <QLineEdit*> luogo;
    QList <QLineEdit*> provincia;
    QList <QLineEdit*> nazione;
    QList <QTextEdit*> nota;
    GestDbase *imp_dbase;

private:
    bool matrimonio_nuovo;
    QMessageBox msgBox;
    QStringList dati_anagrafica_pre,dati_anagrafica_post;
    QStringList dati_matrimonio_pre,dati_matrimonio_post;
    QString residenza_pre,residenza_post;
    QString lavoro_pre,lavoro_post;
    void riempi_matrimonio(void);
    void view_anagrafica(void);
    void view_residence(void);
    void view_work(void);
    void view_sons(QString,QString);
    void view_siblings(void);
    void view_marriage_sons(void);
    void view_doc(void);
    void colora(void);
    QStringList cerca_dati_anagrafici(QString);
    void view_foto(int);
//    void salva_residenza();
//    void save_anag();
//    void salva_matrimonio();
//    void salva_lavoro();
//    void salva_documenti();
    void salva_foto();
    QString path_archivio_documenti;
    void rimuovi_file_foto_esistenti();

private slots:
    void cerca_documento(void);
    void apri_documento(void);
    void apri_pagina(void);
    void cancella_documento(void);
    void seleziona_foto(void);
    void cancella_foto(void);
    void accetta(void);

};

#endif // AGGIUNGI_PERSONA_H
