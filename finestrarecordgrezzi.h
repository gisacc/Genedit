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

#ifndef FINESTRARECORDGREZZI_H
#define FINESTRARECORDGREZZI_H

#include <QWidget>
#include <QMap>
#include <QList>
#include <QPair>
#include <QStringList>
#include <QSqlDatabase>
#include "gestdbase.h"

class QGroupBox;
class QGridLayout;
class QLabel;
class QLineEdit;
class QPlainTextEdit;
class QComboBox;
class QTableWidget;
class QPushButton;
class QSqlQuery;

class FinestraRecordGrezzi : public QWidget
{
    Q_OBJECT

public:
    explicit FinestraRecordGrezzi(QWidget *parent, int tabIndex, const QString &pathAlbero, GestDbase *db);
    ~FinestraRecordGrezzi() override;

signals:
    void richiediChiusura();

private slots:
    void richiestaCaricamento();
    void caricaRecord(const QString &codice);
    void salvaRecord();
    void annullaModifiche();
    void aggiungiDocumento();
    void rimuoviDocumento();
    void chiudiFinestra();
    void aggiornaStato();

private:
    enum class Tipo { Testo, Data, Intero, Sesso, Multiriga };

    // Descrizione di un campo da creare nel form
    struct Def {
        const char *tabella;
        const char *colonna;
        const char *etichetta;
        Tipo tipo;
        bool soloLettura;
    };

    // Un campo del form: collegato a una colonna del database
    struct Campo {
        QString tabella;
        QString colonna;
        QString etichetta;
        Tipo tipo = Tipo::Testo;
        bool soloLettura = false;
        QWidget *widget = nullptr;
        QString originale;   // valore letto dal database ("" se NULL)
    };

    // Operazioni da eseguire sulla tabella documenti
    struct OperazioniDocumenti {
        QList<int> daEliminare;
        QList<QPair<int, QStringList>> daAggiornare;   // ID, {tipo, nome file, URL}
        QList<QStringList> daInserire;                 // {tipo, nome file, URL}
        QStringList riepilogo;
    };

    GestDbase *m_db;
    int m_tabIndex;
    QString m_pathAlbero;
    QString m_codiceCaricato;

    QMap<QString, Campo> m_campi;           // chiave "tabella.colonna"
    QMap<QString, bool> m_esisteRiga;       // residenza, lavoro, foto: esiste la riga?
    QMap<int, QStringList> m_docOriginali;  // ID documento -> {tipo, nome file, URL}

    QLineEdit *m_txtCodice = nullptr;
    QLabel *m_lblNomeCaricato = nullptr;
    QLabel *m_lblStato = nullptr;
    QPushButton *m_btnSalva = nullptr;
    QPushButton *m_btnAnnulla = nullptr;
    QTableWidget *m_tabDocumenti = nullptr;
    QTableWidget *m_tabMatrimoni = nullptr;
    QTableWidget *m_tabFigli = nullptr;

    void costruisciInterfaccia();
    QGroupBox *creaSezioneAnagrafica();
    QGroupBox *creaSezioneLegami();
    QGroupBox *creaSezioneSatellite();
    QGroupBox *creaSezioneDocumenti();
    QGroupBox *creaSezioneMatrimoni();
    QGroupBox *creaSezioneFigli();
    QWidget *creaWidget(const Def &d);
    QWidget *posiziona(QGridLayout *g, int riga, int colonna, const Def &d);
    void posizionaLargo(QGridLayout *g, int riga, const Def &d, int colspan);

    void caricaSatellite(const QString &tabella, const QString &colonna);
    void caricaMatrimoni();
    void caricaFigli();
    void aggiungiRigaDocumento(const QString &id, const QStringList &valori);
    void svuotaForm();
    bool confermaAbbandono();
    QString personaCella(const QString &codice) const;

    QString testo(const Campo &c) const;
    void impostaTesto(const Campo &c, const QString &t);
    bool campoModificato(const Campo &c) const;
    QString cellaDocumento(int riga, int colonna) const;
    OperazioniDocumenti analizzaDocumenti() const;
    QStringList riepilogoModifiche() const;
    bool validaCampi(QString &errore) const;
    bool eseguiControllata(QSqlQuery &q, int righeAttese, QString &errore);
    bool applicaModifiche(QSqlDatabase db, const OperazioniDocumenti &op, QString &errore);
};

#endif // FINESTRARECORDGREZZI_H