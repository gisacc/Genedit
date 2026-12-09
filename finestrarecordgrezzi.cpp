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
#include "finestrarecordgrezzi.h"

#include <QtSql/QSqlQuery>
#include <QtSql/QSqlRecord>
#include <QtSql/QSqlError>
#include <QAbstractItemView>
#include <QComboBox>
#include <QFont>
#include <QFrame>
#include <QGridLayout>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QItemSelectionModel>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QRegularExpression>
#include <QRegularExpressionValidator>
#include <QScrollArea>
#include <QSet>
#include <QTableWidget>
#include <QTableWidgetItem>
#include <QVBoxLayout>
#include <algorithm>
#include <utility>

namespace {
// Formato data GG/MM/AAAA, con 00 per le parti sconosciute; campo vuoto ammesso
const QRegularExpression kRegexData(QStringLiteral("^$|^\\d{2}/\\d{2}/\\d{4}$"));
const QRegularExpression kRegexIntero(QStringLiteral("^$|^\\d+$"));
const QString kColoreModificato = QStringLiteral("#fff3cd");
const QString kColoreSolaLettura = QStringLiteral("#e9ecef");
const QString kColoreNormale = QStringLiteral("#ffffff");

void impostaTabellaSolaLettura(QTableWidget *t)
{
    t->setEditTriggers(QAbstractItemView::NoEditTriggers);
    t->setSelectionBehavior(QAbstractItemView::SelectRows);
    t->horizontalHeader()->setStretchLastSection(true);
    t->setMinimumHeight(100);
}
}

FinestraRecordGrezzi::FinestraRecordGrezzi(QWidget *parent, int tabIndex, const QString &pathAlbero, GestDbase *db)
    : QWidget(parent),
      m_db(db),
      m_tabIndex(tabIndex),
      m_pathAlbero(pathAlbero)
{
    costruisciInterfaccia();
    aggiornaStato();
}

FinestraRecordGrezzi::~FinestraRecordGrezzi() = default;

// ---------------------------------------------------------------------------
// Costruzione dell'interfaccia
// ---------------------------------------------------------------------------

void FinestraRecordGrezzi::costruisciInterfaccia()
{
    // Barra superiore: ricerca per codice
    m_txtCodice = new QLineEdit(this);
    m_txtCodice->setPlaceholderText(tr("Codice"));
    m_txtCodice->setMaximumWidth(120);
    QPushButton *btnCarica = new QPushButton(tr("Carica"), this);

    m_lblNomeCaricato = new QLabel(this);
    QFont fNome = m_lblNomeCaricato->font();
    fNome.setBold(true);
    fNome.setPointSize(fNome.pointSize() + 2);
    m_lblNomeCaricato->setFont(fNome);

    QHBoxLayout *barra = new QHBoxLayout;
    barra->addWidget(new QLabel(tr("Codice:"), this));
    barra->addWidget(m_txtCodice);
    barra->addWidget(btnCarica);
    barra->addSpacing(20);
    barra->addWidget(m_lblNomeCaricato, 1);

    // Barra inferiore: stato e azioni
    m_lblStato = new QLabel(this);
    m_btnAnnulla = new QPushButton(tr("Annulla modifiche"), this);
    m_btnSalva = new QPushButton(tr("Salva"), this);
    QPushButton *btnChiudi = new QPushButton(tr("Chiudi"), this);

    QHBoxLayout *fondo = new QHBoxLayout;
    fondo->addWidget(m_lblStato, 1);
    fondo->addWidget(m_btnAnnulla);
    fondo->addWidget(m_btnSalva);
    fondo->addWidget(btnChiudi);

    // Contenuto scorrevole con tutte le sezioni
    QWidget *contenuto = new QWidget(this);
    QVBoxLayout *colonna = new QVBoxLayout(contenuto);
    colonna->addWidget(creaSezioneAnagrafica());
    colonna->addWidget(creaSezioneLegami());
    colonna->addWidget(creaSezioneSatellite());
    colonna->addWidget(creaSezioneDocumenti());
    colonna->addWidget(creaSezioneMatrimoni());
    colonna->addWidget(creaSezioneFigli());
    colonna->addStretch();

    QScrollArea *scroll = new QScrollArea(this);
    scroll->setWidget(contenuto);
    scroll->setWidgetResizable(true);
    scroll->setFrameShape(QFrame::NoFrame);

    QVBoxLayout *principale = new QVBoxLayout(this);
    principale->addLayout(barra);
    principale->addWidget(scroll, 1);
    principale->addLayout(fondo);

    connect(btnCarica, &QPushButton::clicked, this, &FinestraRecordGrezzi::richiestaCaricamento);
    connect(m_txtCodice, &QLineEdit::returnPressed, this, &FinestraRecordGrezzi::richiestaCaricamento);
    connect(m_btnSalva, &QPushButton::clicked, this, &FinestraRecordGrezzi::salvaRecord);
    connect(m_btnAnnulla, &QPushButton::clicked, this, &FinestraRecordGrezzi::annullaModifiche);
    connect(btnChiudi, &QPushButton::clicked, this, &FinestraRecordGrezzi::chiudiFinestra);
}

QWidget *FinestraRecordGrezzi::creaWidget(const Def &d)
{
    QWidget *w = nullptr;
    switch (d.tipo) {
    case Tipo::Multiriga: {
        QPlainTextEdit *p = new QPlainTextEdit(this);
        p->setMinimumHeight(60);
        p->setMaximumHeight(120);
        w = p;
        break;
    }
    case Tipo::Sesso: {
        QComboBox *cb = new QComboBox(this);
        cb->addItems(QStringList{QString(), QStringLiteral("M"), QStringLiteral("F")});
        w = cb;
        break;
    }
    case Tipo::Data: {
        QLineEdit *e = new QLineEdit(this);
        e->setPlaceholderText(QStringLiteral("GG/MM/AAAA"));
        e->setToolTip(tr("Formato GG/MM/AAAA. Usare 00 per le parti sconosciute, es. 00/00/1900"));
        e->setValidator(new QRegularExpressionValidator(kRegexData, e));
        w = e;
        break;
    }
    case Tipo::Intero: {
        QLineEdit *e = new QLineEdit(this);
        e->setValidator(new QRegularExpressionValidator(kRegexIntero, e));
        w = e;
        break;
    }
    case Tipo::Testo:
    default:
        w = new QLineEdit(this);
        break;
    }

    if (d.soloLettura) {
        if (auto *e = qobject_cast<QLineEdit *>(w))
            e->setReadOnly(true);
        else if (auto *p = qobject_cast<QPlainTextEdit *>(w))
            p->setReadOnly(true);
        else
            w->setEnabled(false);
    }

    Campo c;
    c.tabella = QString::fromUtf8(d.tabella);
    c.colonna = QString::fromUtf8(d.colonna);
    c.etichetta = QString::fromUtf8(d.etichetta);
    c.tipo = d.tipo;
    c.soloLettura = d.soloLettura;
    c.widget = w;
    m_campi.insert(c.tabella + "." + c.colonna, c);

    if (auto *e = qobject_cast<QLineEdit *>(w))
        connect(e, &QLineEdit::textChanged, this, &FinestraRecordGrezzi::aggiornaStato);
    else if (auto *p = qobject_cast<QPlainTextEdit *>(w))
        connect(p, &QPlainTextEdit::textChanged, this, &FinestraRecordGrezzi::aggiornaStato);
    else if (auto *cb = qobject_cast<QComboBox *>(w))
        connect(cb, &QComboBox::currentTextChanged, this, &FinestraRecordGrezzi::aggiornaStato);

    return w;
}

QWidget *FinestraRecordGrezzi::posiziona(QGridLayout *g, int riga, int colonna, const Def &d)
{
    QLabel *lbl = new QLabel(QString::fromUtf8(d.etichetta) + ":", this);
    QWidget *w = creaWidget(d);
    g->addWidget(lbl, riga, colonna);
    g->addWidget(w, riga, colonna + 1);
    return w;
}

void FinestraRecordGrezzi::posizionaLargo(QGridLayout *g, int riga, const Def &d, int colspan)
{
    QLabel *lbl = new QLabel(QString::fromUtf8(d.etichetta) + ":", this);
    QWidget *w = creaWidget(d);
    g->addWidget(lbl, riga, 0, Qt::AlignTop);
    g->addWidget(w, riga, 1, 1, colspan);
}

QGroupBox *FinestraRecordGrezzi::creaSezioneAnagrafica()
{
    QGroupBox *box = new QGroupBox(tr("Anagrafica"), this);
    QGridLayout *g = new QGridLayout(box);

    posiziona(g, 0, 0, {"anagrafica", "Codice", "Codice", Tipo::Testo, true});
    posiziona(g, 0, 2, {"anagrafica", "Cognome", "Cognome", Tipo::Testo, false});
    posiziona(g, 0, 4, {"anagrafica", "Nome", "Nome", Tipo::Testo, false});
    posiziona(g, 1, 0, {"anagrafica", "Sesso", "Sesso", Tipo::Sesso, false});

    // Nascita e morte affiancate, con i campi collegati vicini
    QGroupBox *nascita = new QGroupBox(tr("Nascita"), box);
    QGridLayout *gn = new QGridLayout(nascita);
    posiziona(gn, 0, 0, {"anagrafica", "Nascita_Data", "Data", Tipo::Data, false});
    posiziona(gn, 0, 2, {"anagrafica", "Nascita_Luogo", "Luogo", Tipo::Testo, false});
    posiziona(gn, 1, 0, {"anagrafica", "Nascita_Provincia", "Provincia", Tipo::Testo, false});
    posiziona(gn, 1, 2, {"anagrafica", "Nascita_Nazione", "Nazione", Tipo::Testo, false});
    posizionaLargo(gn, 2, {"anagrafica", "Nascita_Note", "Note nascita", Tipo::Multiriga, false}, 3);

    QGroupBox *morte = new QGroupBox(tr("Morte"), box);
    QGridLayout *gm = new QGridLayout(morte);
    posiziona(gm, 0, 0, {"anagrafica", "Morte_Data", "Data", Tipo::Data, false});
    posiziona(gm, 0, 2, {"anagrafica", "Morte_Luogo", "Luogo", Tipo::Testo, false});
    posiziona(gm, 1, 0, {"anagrafica", "Morte_Provincia", "Provincia", Tipo::Testo, false});
    posiziona(gm, 1, 2, {"anagrafica", "Morte_Nazione", "Nazione", Tipo::Testo, false});
    posizionaLargo(gm, 2, {"anagrafica", "Morte_Note", "Note morte", Tipo::Multiriga, false}, 3);

    QHBoxLayout *eventi = new QHBoxLayout;
    eventi->addWidget(nascita);
    eventi->addWidget(morte);
    g->addLayout(eventi, 2, 0, 1, 6);

    posizionaLargo(g, 3, {"anagrafica", "Note", "Note", Tipo::Multiriga, false}, 5);
    return box;
}

QGroupBox *FinestraRecordGrezzi::creaSezioneLegami()
{
    QGroupBox *box = new QGroupBox(tr("Genitori e legami"), this);
    QGridLayout *g = new QGridLayout(box);

    // Padre e madre: modificabili, con il nome della persona collegata accanto
    QWidget *wPadre = posiziona(g, 0, 0, {"anagrafica", "Codice_padre", "Padre (codice)", Tipo::Intero, false});
    QLabel *nomePadre = new QLabel(box);
    g->addWidget(nomePadre, 0, 2, 1, 2);
    connect(qobject_cast<QLineEdit *>(wPadre), &QLineEdit::textChanged, this,
            [this, nomePadre](const QString &t) {
                nomePadre->setText(m_db->getAnagraficaNomeCompleto(t.trimmed()));
            });

    QWidget *wMadre = posiziona(g, 1, 0, {"anagrafica", "Codice_madre", "Madre (codice)", Tipo::Intero, false});
    QLabel *nomeMadre = new QLabel(box);
    g->addWidget(nomeMadre, 1, 2, 1, 2);
    connect(qobject_cast<QLineEdit *>(wMadre), &QLineEdit::textChanged, this,
            [this, nomeMadre](const QString &t) {
                nomeMadre->setText(m_db->getAnagraficaNomeCompleto(t.trimmed()));
            });

    // Campi di sola lettura: vengono cambiati solo dalle routine dedicate
    QWidget *wAna = posiziona(g, 2, 0, {"anagrafica", "Codice_ana", "Albero (Codice_ana)", Tipo::Intero, true});
    QLabel *lblAlbero = new QLabel(box);
    g->addWidget(lblAlbero, 2, 2, 1, 2);
    connect(qobject_cast<QLineEdit *>(wAna), &QLineEdit::textChanged, this,
            [this, lblAlbero](const QString &t) {
                if (t.isEmpty() || t == QStringLiteral("0"))
                    lblAlbero->setText(tr("albero principale"));
                else
                    lblAlbero->setText(tr("albero n. %1").arg(t));
            });

    posiziona(g, 3, 0, {"anagrafica", "Collaterale", "Collaterale", Tipo::Intero, true});

    QWidget *wPartner = posiziona(g, 4, 0, {"anagrafica", "Partner", "Partner", Tipo::Intero, true});
    QLabel *nomePartner = new QLabel(box);
    g->addWidget(nomePartner, 4, 2, 1, 2);
    connect(qobject_cast<QLineEdit *>(wPartner), &QLineEdit::textChanged, this,
            [this, nomePartner](const QString &t) {
                nomePartner->setText(m_db->getAnagraficaNomeCompleto(t.trimmed()));
            });

    return box;
}

QGroupBox *FinestraRecordGrezzi::creaSezioneSatellite()
{
    QGroupBox *box = new QGroupBox(tr("Residenza, lavoro e foto"), this);
    QGridLayout *g = new QGridLayout(box);
    posizionaLargo(g, 0, {"residenza", "Residenza", "Residenza", Tipo::Multiriga, false}, 3);
    posizionaLargo(g, 1, {"lavoro", "Lavoro", "Lavoro", Tipo::Multiriga, false}, 3);
    posizionaLargo(g, 2, {"foto", "Nome_file", "Foto (file)", Tipo::Testo, false}, 3);
    return box;
}

QGroupBox *FinestraRecordGrezzi::creaSezioneDocumenti()
{
    QGroupBox *box = new QGroupBox(tr("Documenti"), this);
    QVBoxLayout *v = new QVBoxLayout(box);

    m_tabDocumenti = new QTableWidget(0, 4, box);
    m_tabDocumenti->setHorizontalHeaderLabels(
        QStringList{tr("ID"), tr("Tipo documento"), tr("Nome file"), tr("URL")});
    m_tabDocumenti->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_tabDocumenti->horizontalHeader()->setStretchLastSection(true);
    m_tabDocumenti->setMinimumHeight(150);

    QPushButton *btnAggiungi = new QPushButton(tr("Aggiungi documento"), box);
    QPushButton *btnRimuovi = new QPushButton(tr("Rimuovi selezionati"), box);
    QHBoxLayout *bottoni = new QHBoxLayout;
    bottoni->addWidget(btnAggiungi);
    bottoni->addWidget(btnRimuovi);
    bottoni->addStretch();

    v->addWidget(m_tabDocumenti);
    v->addLayout(bottoni);

    connect(btnAggiungi, &QPushButton::clicked, this, &FinestraRecordGrezzi::aggiungiDocumento);
    connect(btnRimuovi, &QPushButton::clicked, this, &FinestraRecordGrezzi::rimuoviDocumento);
    connect(m_tabDocumenti, &QTableWidget::itemChanged, this, &FinestraRecordGrezzi::aggiornaStato);
    return box;
}

QGroupBox *FinestraRecordGrezzi::creaSezioneMatrimoni()
{
    QGroupBox *box = new QGroupBox(tr("Matrimoni (sola lettura)"), this);
    QVBoxLayout *v = new QVBoxLayout(box);
    m_tabMatrimoni = new QTableWidget(0, 7, box);
    m_tabMatrimoni->setHorizontalHeaderLabels(
        QStringList{tr("Marito"), tr("Moglie"), tr("Data"), tr("Luogo"), tr("Provincia"), tr("Nazione"), tr("Ghost")});
    impostaTabellaSolaLettura(m_tabMatrimoni);
    v->addWidget(m_tabMatrimoni);
    return box;
}

QGroupBox *FinestraRecordGrezzi::creaSezioneFigli()
{
    QGroupBox *box = new QGroupBox(tr("Figli (sola lettura)"), this);
    QVBoxLayout *v = new QVBoxLayout(box);
    m_tabFigli = new QTableWidget(0, 4, box);
    m_tabFigli->setHorizontalHeaderLabels(
        QStringList{tr("Codice"), tr("Nome"), tr("Data di nascita"), tr("Sesso")});
    impostaTabellaSolaLettura(m_tabFigli);
    v->addWidget(m_tabFigli);
    return box;
}

// ---------------------------------------------------------------------------
// Caricamento
// ---------------------------------------------------------------------------

void FinestraRecordGrezzi::richiestaCaricamento()
{
    if (!confermaAbbandono())
        return;
    caricaRecord(m_txtCodice->text());
}

void FinestraRecordGrezzi::caricaRecord(const QString &codiceInput)
{
    const QString codice = codiceInput.trimmed();
    if (codice.isEmpty()) {
        QMessageBox::warning(this, tr("Attenzione"), tr("Inserire un codice valido per la ricerca."));
        return;
    }

    QSqlQuery q(QSqlDatabase::database(m_db->connectionName()));
    q.prepare("SELECT * FROM anagrafica WHERE Codice = :cod");
    q.bindValue(":cod", codice);
    if (!q.exec()) {
        QMessageBox::critical(this, tr("Errore"), tr("Errore nella lettura dell'anagrafica: ") + q.lastError().text());
        return;
    }
    if (!q.next()) {
        QMessageBox::information(this, tr("Non trovato"), tr("Nessun record trovato per il codice specificato."));
        svuotaForm();
        return;
    }

    const QSqlRecord rec = q.record();
    m_codiceCaricato = rec.value(QStringLiteral("Codice")).toString();
    m_txtCodice->setText(m_codiceCaricato);

    // Anagrafica: valori originali, NULL mostrato come vuoto
    for (auto it = m_campi.begin(); it != m_campi.end(); ++it) {
        if (it.value().tabella != QStringLiteral("anagrafica"))
            continue;
        const QVariant v = rec.value(it.value().colonna);
        it.value().originale = v.isNull() ? QString() : v.toString();
        impostaTesto(it.value(), it.value().originale);
    }

    // Residenza, lavoro, foto
    caricaSatellite(QStringLiteral("residenza"), QStringLiteral("Residenza"));
    caricaSatellite(QStringLiteral("lavoro"), QStringLiteral("Lavoro"));
    caricaSatellite(QStringLiteral("foto"), QStringLiteral("Nome_file"));

    // Documenti: una riga per documento, con l'ID come riferimento
    m_tabDocumenti->blockSignals(true);
    m_tabDocumenti->setRowCount(0);
    m_docOriginali.clear();
    QSqlQuery d(QSqlDatabase::database(m_db->connectionName()));
    d.prepare("SELECT ID, Tipo_documento, Nome_file, URL FROM documenti WHERE Codice = :cod ORDER BY ID");
    d.bindValue(":cod", m_codiceCaricato);
    if (d.exec()) {
        while (d.next()) {
            const int id = d.value(0).toInt();
            const QStringList valori{d.value(1).toString(), d.value(2).toString(), d.value(3).toString()};
            m_docOriginali.insert(id, valori);
            aggiungiRigaDocumento(QString::number(id), valori);
        }
    }
    m_tabDocumenti->blockSignals(false);

    caricaMatrimoni();
    caricaFigli();

    m_lblNomeCaricato->setText(personaCella(m_codiceCaricato));
    aggiornaStato();
}

void FinestraRecordGrezzi::caricaSatellite(const QString &tabella, const QString &colonna)
{
    QSqlQuery q(QSqlDatabase::database(m_db->connectionName()));
    q.prepare(QString("SELECT \"%1\" FROM \"%2\" WHERE Codice = :cod").arg(colonna, tabella));
    q.bindValue(":cod", m_codiceCaricato);
    const bool esiste = q.exec() && q.next();
    m_esisteRiga.insert(tabella, esiste);

    Campo &c = m_campi[tabella + "." + colonna];
    c.originale = (esiste && !q.value(0).isNull()) ? q.value(0).toString() : QString();
    impostaTesto(c, c.originale);
}

void FinestraRecordGrezzi::caricaMatrimoni()
{
    m_tabMatrimoni->setRowCount(0);
    QSqlQuery q(QSqlDatabase::database(m_db->connectionName()));
    q.prepare("SELECT CodiceMarito, CodiceMoglie, DataMatrimonio, LuogoMatrimonio, Provincia, Nazione, is_ghost "
              "FROM matrimoni WHERE CodiceMarito = :cod OR CodiceMoglie = :cod");
    q.bindValue(":cod", m_codiceCaricato);
    if (!q.exec())
        return;
    while (q.next()) {
        const int r = m_tabMatrimoni->rowCount();
        m_tabMatrimoni->insertRow(r);
        const QStringList celle{
            personaCella(q.value(0).toString()),
            personaCella(q.value(1).toString()),
            q.value(2).toString(),
            q.value(3).toString(),
            q.value(4).toString(),
            q.value(5).toString(),
            q.value(6).toInt() ? tr("sì") : QString()
        };
        for (int c = 0; c < celle.size(); ++c)
            m_tabMatrimoni->setItem(r, c, new QTableWidgetItem(celle.at(c)));
    }
}

void FinestraRecordGrezzi::caricaFigli()
{
    m_tabFigli->setRowCount(0);
    QSqlQuery q(QSqlDatabase::database(m_db->connectionName()));
    q.prepare("SELECT Codice, Cognome, Nome, Nascita_Data, Sesso FROM anagrafica "
              "WHERE Codice_padre = :cod OR Codice_madre = :cod ORDER BY Codice");
    q.bindValue(":cod", m_codiceCaricato);
    if (!q.exec())
        return;
    while (q.next()) {
        const int r = m_tabFigli->rowCount();
        m_tabFigli->insertRow(r);
        const QStringList celle{
            q.value(0).toString(),
            (q.value(1).toString() + " " + q.value(2).toString()).trimmed(),
            q.value(3).toString(),
            q.value(4).toString()
        };
        for (int c = 0; c < celle.size(); ++c)
            m_tabFigli->setItem(r, c, new QTableWidgetItem(celle.at(c)));
    }
}

void FinestraRecordGrezzi::aggiungiRigaDocumento(const QString &id, const QStringList &valori)
{
    const int r = m_tabDocumenti->rowCount();
    m_tabDocumenti->insertRow(r);

    QTableWidgetItem *cellaId = new QTableWidgetItem(id);
    cellaId->setFlags(cellaId->flags() & ~Qt::ItemIsEditable);
    m_tabDocumenti->setItem(r, 0, cellaId);

    for (int c = 0; c < 3; ++c)
        m_tabDocumenti->setItem(r, c + 1, new QTableWidgetItem(valori.value(c)));
}

void FinestraRecordGrezzi::svuotaForm()
{
    m_codiceCaricato.clear();
    m_esisteRiga.clear();
    m_docOriginali.clear();

    for (auto it = m_campi.begin(); it != m_campi.end(); ++it) {
        it.value().originale.clear();
        impostaTesto(it.value(), QString());
    }

    m_tabDocumenti->setRowCount(0);
    m_tabMatrimoni->setRowCount(0);
    m_tabFigli->setRowCount(0);
    m_lblNomeCaricato->clear();
    aggiornaStato();
}

// ---------------------------------------------------------------------------
// Lettura e scrittura dei campi
// ---------------------------------------------------------------------------

QString FinestraRecordGrezzi::personaCella(const QString &codice) const
{
    if (codice.isEmpty())
        return QString();
    const QString nome = m_db->getAnagraficaNomeCompleto(codice);
    return nome.isEmpty() ? codice : codice + " - " + nome;
}

QString FinestraRecordGrezzi::testo(const Campo &c) const
{
    if (auto *e = qobject_cast<QLineEdit *>(c.widget))
        return e->text();
    if (auto *p = qobject_cast<QPlainTextEdit *>(c.widget))
        return p->toPlainText();
    if (auto *cb = qobject_cast<QComboBox *>(c.widget))
        return cb->currentText();
    return QString();
}

void FinestraRecordGrezzi::impostaTesto(const Campo &c, const QString &t)
{
    if (auto *e = qobject_cast<QLineEdit *>(c.widget)) {
        e->setText(t);
    } else if (auto *p = qobject_cast<QPlainTextEdit *>(c.widget)) {
        p->setPlainText(t);
    } else if (auto *cb = qobject_cast<QComboBox *>(c.widget)) {
        if (cb->findText(t) < 0)
            cb->addItem(t);   // valore presente nel database ma non previsto nella lista
        cb->setCurrentIndex(cb->findText(t));
    }
}

bool FinestraRecordGrezzi::campoModificato(const Campo &c) const
{
    return !c.soloLettura && testo(c) != c.originale;
}

QString FinestraRecordGrezzi::cellaDocumento(int riga, int colonna) const
{
    const QTableWidgetItem *it = m_tabDocumenti->item(riga, colonna);
    return it ? it->text() : QString();
}

FinestraRecordGrezzi::OperazioniDocumenti FinestraRecordGrezzi::analizzaDocumenti() const
{
    OperazioniDocumenti op;
    QSet<int> presenti;

    for (int r = 0; r < m_tabDocumenti->rowCount(); ++r) {
        const QString idTxt = cellaDocumento(r, 0);
        const QStringList valori{cellaDocumento(r, 1), cellaDocumento(r, 2), cellaDocumento(r, 3)};

        if (idTxt.isEmpty()) {
            // Riga nuova: inserita solo se contiene qualcosa
            const bool vuota = valori.join(QString()).trimmed().isEmpty();
            if (!vuota) {
                op.daInserire << valori;
                op.riepilogo << tr("Nuovo documento: %1 - %2").arg(valori.at(0), valori.at(2));
            }
            continue;
        }

        const int id = idTxt.toInt();
        presenti.insert(id);
        if (m_docOriginali.value(id) != valori) {
            op.daAggiornare.append(qMakePair(id, valori));
            op.riepilogo << tr("Documento %1 modificato").arg(id);
        }
    }

    // Documenti caricati ma non più presenti in tabella: da eliminare
    for (auto it = m_docOriginali.cbegin(); it != m_docOriginali.cend(); ++it) {
        if (!presenti.contains(it.key())) {
            op.daEliminare << it.key();
            op.riepilogo << tr("Documento %1 eliminato").arg(it.key());
        }
    }
    return op;
}

QStringList FinestraRecordGrezzi::riepilogoModifiche() const
{
    QStringList righe;
    for (auto it = m_campi.cbegin(); it != m_campi.cend(); ++it) {
        const Campo &c = it.value();
        if (campoModificato(c))
            righe << QString("%1: \"%2\" -> \"%3\"").arg(c.etichetta, c.originale, testo(c));
    }
    righe << analizzaDocumenti().riepilogo;
    return righe;
}

bool FinestraRecordGrezzi::validaCampi(QString &errore) const
{
    for (auto it = m_campi.cbegin(); it != m_campi.cend(); ++it) {
        const Campo &c = it.value();
        if (!campoModificato(c))
            continue;
        const QString v = testo(c);
        if (c.tipo == Tipo::Data && !kRegexData.match(v).hasMatch()) {
            errore = tr("Data non valida in \"%1\".\nUsare GG/MM/AAAA, con 00 per le parti sconosciute (es. 00/00/1900).").arg(c.etichetta);
            return false;
        }
        if (c.tipo == Tipo::Intero && !kRegexIntero.match(v).hasMatch()) {
            errore = tr("Il campo \"%1\" deve contenere un numero intero, oppure essere vuoto.").arg(c.etichetta);
            return false;
        }
    }
    return true;
}

bool FinestraRecordGrezzi::eseguiControllata(QSqlQuery &q, int righeAttese, QString &errore)
{
    if (!q.exec()) {
        errore = q.lastError().text();
        return false;
    }
    if (q.numRowsAffected() != righeAttese) {
        errore = tr("Attesa la modifica di %1 riga/e, ne sono state modificate %2. Operazione annullata.")
                     .arg(righeAttese)
                     .arg(q.numRowsAffected());
        return false;
    }
    return true;
}

bool FinestraRecordGrezzi::applicaModifiche(QSqlDatabase db, const OperazioniDocumenti &op, QString &errore)
{
    // 1. Anagrafica: un solo UPDATE con i soli campi modificati
    QList<QPair<QString, QString>> valoriAna;
    for (auto it = m_campi.cbegin(); it != m_campi.cend(); ++it) {
        const Campo &c = it.value();
        if (c.tabella == QStringLiteral("anagrafica") && campoModificato(c))
            valoriAna.append(qMakePair(c.colonna, testo(c)));
    }
    if (!valoriAna.isEmpty()) {
        QStringList assegnazioni;
        for (int i = 0; i < valoriAna.size(); ++i)
            assegnazioni << QString("\"%1\" = :v%2").arg(valoriAna.at(i).first).arg(i);

        QSqlQuery q(db);
        q.prepare(QString("UPDATE anagrafica SET %1 WHERE Codice = :cod").arg(assegnazioni.join(", ")));
        for (int i = 0; i < valoriAna.size(); ++i)
            q.bindValue(QString(":v%1").arg(i), valoriAna.at(i).second);
        q.bindValue(":cod", m_codiceCaricato);
        if (!eseguiControllata(q, 1, errore))
            return false;
    }

    // 2. Residenza, lavoro, foto: UPDATE se la riga esiste, INSERT altrimenti
    for (auto it = m_campi.cbegin(); it != m_campi.cend(); ++it) {
        const Campo &c = it.value();
        if (c.tabella == QStringLiteral("anagrafica") || !campoModificato(c))
            continue;

        const QString nuovo = testo(c);
        QSqlQuery q(db);
        if (m_esisteRiga.value(c.tabella)) {
            q.prepare(QString("UPDATE \"%1\" SET \"%2\" = :v WHERE Codice = :cod").arg(c.tabella, c.colonna));
            q.bindValue(":v", nuovo);
            q.bindValue(":cod", m_codiceCaricato);
            if (!eseguiControllata(q, 1, errore))
                return false;
        } else if (!nuovo.isEmpty()) {
            q.prepare(QString("INSERT INTO \"%1\" (Codice, \"%2\") VALUES (:cod, :v)").arg(c.tabella, c.colonna));
            q.bindValue(":cod", m_codiceCaricato);
            q.bindValue(":v", nuovo);
            if (!eseguiControllata(q, 1, errore))
                return false;
        }
    }

    // 3. Documenti: eliminazioni, modifiche e inserimenti, tutti per ID
    for (int id : op.daEliminare) {
        QSqlQuery q(db);
        q.prepare("DELETE FROM documenti WHERE ID = :id AND Codice = :cod");
        q.bindValue(":id", id);
        q.bindValue(":cod", m_codiceCaricato);
        if (!eseguiControllata(q, 1, errore))
            return false;
    }

    for (const auto &agg : op.daAggiornare) {
        QSqlQuery q(db);
        q.prepare("UPDATE documenti SET Tipo_documento = :tipo, Nome_file = :nome, URL = :url "
                  "WHERE ID = :id AND Codice = :cod");
        q.bindValue(":tipo", agg.second.value(0));
        q.bindValue(":nome", agg.second.value(1));
        q.bindValue(":url", agg.second.value(2));
        q.bindValue(":id", agg.first);
        q.bindValue(":cod", m_codiceCaricato);
        if (!eseguiControllata(q, 1, errore))
            return false;
    }

    for (const QStringList &nuovo : op.daInserire) {
        QSqlQuery q(db);
        q.prepare("INSERT INTO documenti (Codice, Tipo_documento, Nome_file, URL) VALUES (:cod, :tipo, :nome, :url)");
        q.bindValue(":cod", m_codiceCaricato);
        q.bindValue(":tipo", nuovo.value(0));
        q.bindValue(":nome", nuovo.value(1));
        q.bindValue(":url", nuovo.value(2));
        if (!eseguiControllata(q, 1, errore))
            return false;
    }

    return true;
}

// ---------------------------------------------------------------------------
// Azioni
// ---------------------------------------------------------------------------

void FinestraRecordGrezzi::salvaRecord()
{
    if (m_codiceCaricato.isEmpty()) {
        QMessageBox::warning(this, tr("Attenzione"), tr("Nessun record caricato da salvare."));
        return;
    }

    QString errore;
    if (!validaCampi(errore)) {
        QMessageBox::warning(this, tr("Dato non valido"), errore);
        return;
    }

    const QStringList riepilogo = riepilogoModifiche();
    if (riepilogo.isEmpty()) {
        QMessageBox::information(this, tr("Salvataggio"), tr("Nessuna modifica da salvare."));
        return;
    }

    // Riepilogo "vecchio -> nuovo" prima di scrivere
    QMessageBox conferma(this);
    conferma.setIcon(QMessageBox::Warning);
    conferma.setWindowTitle(tr("Conferma salvataggio"));
    conferma.setText(tr("Stai modificando direttamente il database, record %1.\nProcedere con il salvataggio?")
                         .arg(m_codiceCaricato));
    conferma.setInformativeText(riepilogo.join(QStringLiteral("\n")));
    conferma.setStandardButtons(QMessageBox::Yes | QMessageBox::No);
    conferma.setDefaultButton(QMessageBox::No);
    if (conferma.exec() != QMessageBox::Yes)
        return;

    QSqlDatabase db = QSqlDatabase::database(m_db->connectionName());
    if (!db.transaction()) {
        QMessageBox::critical(this, tr("Errore"), tr("Impossibile avviare la transazione: ") + db.lastError().text());
        return;
    }

    const OperazioniDocumenti op = analizzaDocumenti();
    if (!applicaModifiche(db, op, errore) || !db.commit()) {
        db.rollback();
        const QString dettaglio = errore.isEmpty() ? db.lastError().text() : errore;
        QMessageBox::critical(this, tr("Errore"),
                              tr("Salvataggio annullato, nessuna modifica è stata scritta.\n") + dettaglio);
        return;
    }

    const QString codice = m_codiceCaricato;
    QMessageBox::information(this, tr("Salvataggio"), tr("%1 modifiche salvate.").arg(riepilogo.size()));
    caricaRecord(codice);   // rilegge il record, così i valori originali sono aggiornati
}

void FinestraRecordGrezzi::annullaModifiche()
{
    if (m_codiceCaricato.isEmpty() || riepilogoModifiche().isEmpty())
        return;
    if (QMessageBox::question(this, tr("Annulla modifiche"),
                              tr("Annullare tutte le modifiche non salvate?")) != QMessageBox::Yes)
        return;
    caricaRecord(m_codiceCaricato);
}

void FinestraRecordGrezzi::aggiungiDocumento()
{
    if (m_codiceCaricato.isEmpty())
        return;
    aggiungiRigaDocumento(QString(), QStringList{QString(), QString(), QString()});
    m_tabDocumenti->setCurrentCell(m_tabDocumenti->rowCount() - 1, 1);
    aggiornaStato();
}

void FinestraRecordGrezzi::rimuoviDocumento()
{
    QList<int> righe;
    if (m_tabDocumenti->selectionModel()) {
        const QModelIndexList sel = m_tabDocumenti->selectionModel()->selectedRows();
        for (const QModelIndex &idx : sel)
            righe << idx.row();
    }
    if (righe.isEmpty() && m_tabDocumenti->currentRow() >= 0)
        righe << m_tabDocumenti->currentRow();

    std::sort(righe.begin(), righe.end());
    for (int i = righe.size() - 1; i >= 0; --i)
        m_tabDocumenti->removeRow(righe.at(i));
    aggiornaStato();
}

bool FinestraRecordGrezzi::confermaAbbandono()
{
    if (riepilogoModifiche().isEmpty())
        return true;
    return QMessageBox::question(this, tr("Modifiche non salvate"),
                                 tr("Ci sono modifiche non salvate. Abbandonarle?")) == QMessageBox::Yes;
}

void FinestraRecordGrezzi::chiudiFinestra()
{
    if (confermaAbbandono())
        emit richiediChiusura();
}

void FinestraRecordGrezzi::aggiornaStato()
{
    // Evidenzia i campi modificati
    for (auto it = m_campi.cbegin(); it != m_campi.cend(); ++it) {
        const Campo &c = it.value();
        const QString sfondo = campoModificato(c) ? kColoreModificato
                             : (c.soloLettura ? kColoreSolaLettura : kColoreNormale);
        c.widget->setStyleSheet(QString("background-color: %1; color: #000000;").arg(sfondo));
    }

    const bool caricato = !m_codiceCaricato.isEmpty();
    const int n = riepilogoModifiche().size();

    m_btnSalva->setEnabled(caricato && n > 0);
    m_btnAnnulla->setEnabled(caricato && n > 0);

    if (!caricato)
        m_lblStato->setText(tr("Nessun record caricato"));
    else if (n == 0)
        m_lblStato->setText(tr("Nessuna modifica"));
    else
        m_lblStato->setText(tr("%1 modifiche da salvare").arg(n));
}