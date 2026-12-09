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
#include "gestdbase.h"
#include "constants.h"
#include <QMessageBox>
#include <QAbstractButton>
#include <QPushButton>
#include <QTreeWidget>
#include <QtSql/QSqlQuery>
#include <QtSql/QSqlError>
#include <QtSql/QSqlRecord>
#include <QFile>
#include <QSet>
#include "constants.h"
#include "alberolayoutengine.h"
#include "duplicatefinder.h"
#include "documentirepository.h"
#include "relazionirepository.h"
#include "personarepository.h"
#include "integritachecker.h"

namespace {
// Parole chiave per riconoscere il tipo di documento in documenti.Tipo_documento.
// Verificarle rispetto alle voci reali della combo in scegli_documento.ui.
const char * const KW_EVENTO_NASCITA    = "%nascita%";
const char * const KW_EVENTO_MATRIMONIO = "%matrimonio%";   // non matcha "Processetto matrimoniale"
const char * const KW_EVENTO_MORTE      = "%morte%";
}

GestDbase::GestDbase(QString a)
{
    dbPath=a;
    nome_database=dbPath+"/Genealogia.sql";
    layoutEngine = new AlberoLayoutEngine(CONNECTION_NAME);
    duplicateFinder = new DuplicateFinder(CONNECTION_NAME, this);
    documentiRepository = new DocumentiRepository(CONNECTION_NAME);
    relazioniRepository = new RelazioniRepository(CONNECTION_NAME);
    personaRepository = new PersonaRepository(CONNECTION_NAME);
    integrityChecker = new IntegrityChecker(CONNECTION_NAME);
}

// Destructor definition
GestDbase::~GestDbase()
{
    close_db();
    delete layoutEngine;
    delete duplicateFinder;
    delete documentiRepository;
    delete relazioniRepository;
    delete personaRepository;
    delete integrityChecker;
}

bool GestDbase::check_open_db()
{
    if (! QFile::exists(nome_database))
    {
        QMessageBox mbox;
        mbox.setWindowTitle(QObject::tr("database non trovato"));
        mbox.setText(QObject::tr("Il database Genealogia.sql non \u00E8 stato trovato"));
        QAbstractButton* pButtonCreate = mbox.addButton(QObject::tr("Crea nuovo database"), QMessageBox::YesRole);
        QAbstractButton* pButtonExit=mbox.addButton(QObject::tr("Esci da Genedit"), QMessageBox::RejectRole);
        mbox.exec();
        if (mbox.clickedButton()==pButtonCreate)    // Stiamo creando un nuovo database
            return create_db();
        else if (mbox.clickedButton()==pButtonExit)
            return false;
        else
            return false;
    }
    else
        return open_db();
    return true;
}

bool GestDbase::open_db()
{
    QSqlDatabase db;
    if (QSqlDatabase::contains(CONNECTION_NAME))
    {
        db=QSqlDatabase::database("CONNECTION_NAME");
    }
    else
    {
        db = QSqlDatabase::addDatabase("QSQLITE", CONNECTION_NAME);
        db.setDatabaseName(nome_database);
    }
    if (! db.open())
    {
        dialog_chiedi2(QObject::tr("Errore apertura database! "), db.lastError().text());
        return false;
    }
    else
    {
        return true;
    }
}

bool GestDbase::create_db()
{
    QSqlDatabase db;
    if (QSqlDatabase::contains(CONNECTION_NAME))
    {
        db = QSqlDatabase::database(CONNECTION_NAME);
    }
    else
    {
        db = QSqlDatabase::addDatabase("QSQLITE", CONNECTION_NAME);
        db.setDatabaseName(nome_database);
    }
    if (!db.open())
    {
        dialog_chiedi2(QObject::tr("Errore"), QObject::tr("Impossibile creare il file del database."));
        return false;
    }

    QSqlQuery query(db);

    // 3. Avviamo la transazione per garantire l'integrit�
    if (!db.transaction())
    {
        dialog_chiedi2(QObject::tr("Errore"), QObject::tr("Impossibile avviare la transazione: ") + db.lastError().text());
        return false;
    }

    // Usiamo una variabile di controllo per fermarci al primo errore
    bool success = true;

    // --- CREAZIONE TABELLE ---

    if (success)
        success = query.exec("CREATE TABLE IF NOT EXISTS anagrafica (Codice INTEGER PRIMARY KEY, Cognome VARCHAR(40), Nome Varchar(40), "
            "Sesso Varchar(1), Note TEXT, Nascita_Data VARCHAR(10), Nascita_Luogo Varchar(40), Nascita_Provincia Varchar(2), "
            "Nascita_Nazione Varchar(10), Nascita_Note TEXT, Morte_Data VARCHAR(10), Morte_Luogo Varchar(40), "
            "Morte_Provincia Varchar(2), Morte_Nazione Varchar(10), Morte_Note TEXT,Codice_padre INTEGER,Codice_madre INTEGER, "
            "Codice_ana INTEGER, Collaterale INTEGER, Partner INTEGER)");

    if (success)
        success = query.exec("CREATE TABLE IF NOT EXISTS matrimoni (CodiceMarito INTEGER,CodiceMoglie INTEGER,DataMatrimonio Varchar(10),"
            "LuogoMatrimonio Varchar(100), Provincia Varchar(2),Nazione Varchar(10), Note TEXT, is_ghost INTEGER DEFAULT 0, "
            "PRIMARY KEY (CodiceMarito, CodiceMoglie))");

    if (success)
        success = query.exec("CREATE TABLE IF NOT EXISTS residenza (Codice INTEGER PRIMARY KEY, Residenza Varchar(10000))");

    if (success)
        success = query.exec("CREATE TABLE IF NOT EXISTS lavoro (Codice INTEGER PRIMARY KEY, Lavoro Varchar(10000))");

    if (success)
        success = query.exec("CREATE TABLE IF NOT EXISTS documenti (Codice INTEGER, ID INTEGER PRIMARY KEY AUTOINCREMENT, "
                " Tipo_documento Varchar(30), Nome_file Varchar(255), URL Varchar(255))");

    if (success)
        success = query.exec("CREATE TABLE IF NOT EXISTS foto (Codice INTEGER PRIMARY KEY, Nome_file VARCHAR(50))");

    if (success)
    {
        if (db.commit())
        {
            return true;
        }
        else
        {
            dialog_chiedi2(QObject::tr("Errore"), QObject::tr("Errore durante il commit: ") + db.lastError().text());
            db.rollback();
            return false;
        }
    }
    else
    {
        // Se siamo qui, almeno una query � fallita
        QString lastError = query.lastError().text();
        db.rollback();
        dialog_chiedi2(QObject::tr("Errore Creazione"), QObject::tr("Una tabella non \u00E9 stata creata. Rollback eseguito.\nErrore: ") + lastError);
        return false;
    }
}

void GestDbase::close_db()
{
    QSqlDatabase::removeDatabase(CONNECTION_NAME);
}

QStringList GestDbase::get_anagrafica(QString Codice,int modo)
{
    // Fase 4 refactoring: implementazione spostata in PersonaRepository.
    return personaRepository->get_anagrafica(Codice, modo);
}

QString GestDbase::search_code(int table)      // FATTO
{
    // Fase 4 refactoring: implementazione spostata in PersonaRepository.
    return personaRepository->search_code(table);
}

void GestDbase::add_parents(QString codice_figlio,QString codice_padre,QString codice_madre) // FATTO
{
    // Fase 4 refactoring: implementazione spostata in RelazioniRepository.
    relazioniRepository->add_parents(codice_figlio, codice_padre, codice_madre);
}

QStringList GestDbase::get_marriage_datas(QString Codice, int tipo, QString codiceAna)
{
    // Fase 4 refactoring: implementazione spostata in RelazioniRepository.
    return relazioniRepository->get_marriage_datas(Codice, tipo, codiceAna);
}

QStringList GestDbase::get_sons_datas(QString CodiceP,QString CodiceM)
{
    // Fase 4 refactoring: implementazione spostata in RelazioniRepository.
    return relazioniRepository->get_sons_datas(CodiceP, CodiceM);
}

QStringList GestDbase::get_parents_codes(QString Codice)
{
    // Fase 4 refactoring: implementazione spostata in RelazioniRepository.
    return relazioniRepository->get_parents_codes(Codice);
}

QStringList GestDbase::get_siblings_datas(QStringList parents, QString Codice)   // FATTO
{
    // Fase 4 refactoring: implementazione spostata in RelazioniRepository.
    return relazioniRepository->get_siblings_datas(parents, Codice);
}

QString GestDbase::get_generic_datas(const QString &tabella, const QString &colonna, const QString &codice)
{
    // Fase 4 refactoring: implementazione spostata in PersonaRepository.
    return personaRepository->get_generic_datas(tabella, colonna, codice);
}

void GestDbase::save_generic_infos(const QString &tabella, const QString &colonna, const QString &codice, const QString &valore)
{
    // Fase 4 refactoring: implementazione spostata in PersonaRepository.
    personaRepository->save_generic_infos(tabella, colonna, codice, valore);
}

bool GestDbase::check_presence_sons(QString Codice)   // FATTO
{
    // Fase 4 refactoring: implementazione spostata in RelazioniRepository.
    // Bug corretto: il vecchio filtro su codiceAna (mai assegnato) e' stato
    // rimosso, vedi nota in relazionirepository.h.
    return relazioniRepository->check_presence_sons(Codice);
}

bool GestDbase::check_presence_partner(QString Codice)  // FATTO
{
    // Fase 4 refactoring: implementazione spostata in RelazioniRepository.
    return relazioniRepository->check_presence_partner(Codice);
}

bool GestDbase::check_presence_parents(QString Codice)
{
    // Fase 4 refactoring: implementazione spostata in RelazioniRepository.
    return relazioniRepository->check_presence_parents(Codice);
}

void GestDbase::delete_item(QString Codice)
{
    // Fase 4 refactoring: implementazione spostata in PersonaRepository.
    personaRepository->delete_item(Codice);
}

void GestDbase::save_documents(QStringList tipodocumento,QStringList nomedocumento,QStringList url,QString Codice)
{
    // Fase 4 refactoring: implementazione spostata in DocumentiRepository.
    documentiRepository->save_documents(tipodocumento, nomedocumento, url, Codice);
}

QStringList GestDbase::get_documents(QString Codice)
{
    // Fase 4 refactoring: implementazione spostata in DocumentiRepository.
    return documentiRepository->get_documents(Codice);
}

void GestDbase::delete_document(QString Codice,QString Tipo,QString Nome,QString Url)
{
    // Fase 4 refactoring: implementazione spostata in DocumentiRepository.
    documentiRepository->delete_document(Codice, Tipo, Nome, Url);
}

QStringList GestDbase::get_list_items()
{
    // Fase 4 refactoring: implementazione spostata in PersonaRepository.
    return personaRepository->get_list_items();
}

QStringList GestDbase::get_list_data_empty()
{
    // Fase 4 refactoring: implementazione spostata in PersonaRepository.
    return personaRepository->get_list_data_empty();
}

QStringList GestDbase::get_list_documents()
{
    // Fase 4 refactoring: implementazione spostata in DocumentiRepository.
    return documentiRepository->get_list_documents();
}


QList<GestDbase::Persona> GestDbase::retrieveElement1(QString codice_Ana)
{
    // Fase 1 refactoring: il calcolo del layout e' stato spostato in AlberoLayoutEngine.
    // Questo wrapper mantiene invariata l'interfaccia pubblica e i membri
    // personeArray/relazioniArray/personeHash, usati direttamente da FinestraGrafica,
    // finche' quei chiamanti non vengono aggiornati a usare AlberoLayoutEngine.
    personeArray = layoutEngine->retrieveElement1(codice_Ana);
    relazioniArray = layoutEngine->relazioni();
    personeHash = layoutEngine->personeHash();
    return personeArray;
}


QString GestDbase::check_code_coll(QString codice)
{
    // Fase 4 refactoring: implementazione spostata in PersonaRepository.
    return personaRepository->check_code_coll(codice);
}

QStringList GestDbase::get_tbl_names(void)
{
    QStringList tableNames;
    QSqlQuery query(QSqlDatabase::database(CONNECTION_NAME));
    query.exec("SELECT name FROM sqlite_master WHERE type='table'");
    if (!query.isActive())
    {
        dialog_chiedi2(QObject::tr("Non funziona la query sulle tabelle - Errore"),query.lastError().text());
        return tableNames;
    }
    while (query.next())
    {
        tableNames << query.value(0).toString();
    }
    return tableNames;
}

QStringList GestDbase::get_col_names(QString table)
{
    QStringList colNames;
    QSqlQuery query(QSqlDatabase::database(CONNECTION_NAME));
    query.exec("SELECT * FROM '"+table+"'");
    if (!query.isActive())
    {
        dialog_chiedi2(QObject::tr("Non funziona la query sulle tabelle 2 - Errore"),query.lastError().text());
        return colNames;
    }
    query.next();
    QSqlRecord record = query.record();
    for (int i = 0; i < record.count(); i++)
    {
        colNames << record.fieldName(i);
    }
    return colNames;
}

QStringList GestDbase::get_elements(QString table)
{
    QStringList elements;
    QSqlQuery query(QSqlDatabase::database(CONNECTION_NAME));
    query.exec("SELECT * FROM '"+table+"'");
    if (!query.isActive())
    {
        dialog_chiedi2(QObject::tr("Non funziona la query sui tabelle 3 - Errore"),query.lastError().text());
//        return;
//        msgBox.setText("Non funziona la query sulle tabelle 3 - Errore: "+query.lastError().text());
//        msgBox.exec();
        return elements;
    }
    int columnCount = query.record().count();
    while(query.next())
        for(int i = 0; i < columnCount; i++)
        {
            elements << query.value(i).toString();
        }
    return elements;
}

QStringList GestDbase::retrieveTableParents(QString codice_Ana,QString codiceFiglio)
{
    // Fase 1 refactoring: implementazione spostata in AlberoLayoutEngine.
    return layoutEngine->retrieveTableParents(codice_Ana, codiceFiglio);
}


QList<Antenato> GestDbase::getListAncestors(QString Codice,QString codice_Ana)
{
    // Fase 4 refactoring: implementazione spostata in PersonaRepository
    // (insieme a getPartner, ora privata li'; non serve piu' nessun
    // puntatore-ponte come nella Fase 1).
    return personaRepository->getListAncestors(Codice, codice_Ana);
}

void GestDbase::set_coll(QString Codice)
{
    // Fase 4 refactoring: implementazione spostata in PersonaRepository.
    personaRepository->set_coll(Codice);
}

QStringList GestDbase::find_items(QString cognomeCerca, QString nomeCerca, QString annoCerca)
{
    // Fase 4 refactoring: implementazione spostata in PersonaRepository.
    return personaRepository->find_items(cognomeCerca, nomeCerca, annoCerca);
}

QStringList GestDbase::get_persone(QString sessoPartner2)
{
    // Fase 4 refactoring: implementazione spostata in PersonaRepository.
    return personaRepository->get_persone(sessoPartner2);
}

void GestDbase::edit_marr (QString codicePartner1 , QString codicePartner2 , QString codicePartner3)
{
    // Fase 4 refactoring: implementazione spostata in RelazioniRepository.
    relazioniRepository->edit_marr(codicePartner1, codicePartner2, codicePartner3);
}

GestDbase::Persona GestDbase::get_persona(QString codice)
{
    // Fase 4 refactoring: implementazione spostata in PersonaRepository.
    return personaRepository->get_persona(codice);
}

bool GestDbase::salva_tutto_persona(const QString & codice,
                         const QMap<QString, QString>& datiAnag,
                         const QList<QStringList>& dati_matrimoni,
                         const QList<QStringList>& listaDoc,
                         const QString& lavoro,
                         const QString& residenza,
                         const QString& foto)
{
    // Fase 4 refactoring: implementazione spostata in PersonaRepository
    // (splittata internamente in salvaAnagrafica/salvaDocumenti/salvaMatrimoni,
    // eseguiti nella stessa transazione).
    return personaRepository->salva_tutto_persona(codice, datiAnag, dati_matrimoni, listaDoc, lavoro, residenza, foto);
}

void GestDbase::create_marriage(QString partner1,QString partner2,int ghost)
{
    // Fase 4 refactoring: implementazione spostata in RelazioniRepository.
    relazioniRepository->create_marriage(partner1, partner2, ghost);
}

bool GestDbase::haLegamiNellAlbero(const QString& codicePersona)
{
    // Fase 4 refactoring: implementazione spostata in RelazioniRepository.
    return relazioniRepository->haLegamiNellAlbero(codicePersona);
}

void GestDbase::assorbiPartnerLibero(const QString& codicePartner1, const QString& codicePartner2, const int& nuovoCodiceAna)
{
    // Fase 4 refactoring: implementazione spostata in RelazioniRepository.
    relazioniRepository->assorbiPartnerLibero(codicePartner1, codicePartner2, nuovoCodiceAna);
}

bool GestDbase::sostituisciPartnerErrato(const QString& codiceAncora, const QString& codicePartnerErrato, const QString& codicePartnerCorretto)
{
    // Corregge un omonimo agganciato per errore come partner: vedi
    // RelazioniRepository::sostituisciPartnerErrato per i dettagli
    // (matrimonio, figli, campo Partner, tutto in un'unica transazione).
    return relazioniRepository->sostituisciPartnerErrato(codiceAncora, codicePartnerErrato, codicePartnerCorretto);
}

QStringList GestDbase::get_persona_by_collaterale(int codiceCollaterale)
{
    // Fase 4 refactoring: implementazione spostata in PersonaRepository.
    return personaRepository->get_persona_by_collaterale(codiceCollaterale);
}

bool GestDbase::esisteDuplicato(const QString &cognome, const QString &nome, const QString &dataNascita, const QString &codiceEscluso)
{
    // Fase 2 refactoring: implementazione spostata in DuplicateFinder.
    return duplicateFinder->esisteDuplicato(cognome, nome, dataNascita, codiceEscluso);
}

QList<GestDbase::CoppiaDuplicato> GestDbase::controllaTuttiIDuplicati()
{
    // Fase 2 refactoring: implementazione spostata in DuplicateFinder.
    return duplicateFinder->controllaTuttiIDuplicati();
}

QString GestDbase::getAnagraficaNomeCompleto(const QString &codice)
{
    // Fase 4 refactoring: implementazione spostata in PersonaRepository.
    return personaRepository->getAnagraficaNomeCompleto(codice);
}

QList<RecordOrfano> GestDbase::trovaRecordOrfani()
{
    // Implementazione in IntegrityChecker: cerca riferimenti rotti in
    // anagrafica, matrimoni, documenti, foto, lavoro e residenza.
    return integrityChecker->trovaRecordOrfani();
}

QList<EventoAnno> GestDbase::cercaEventiAnno(TipoEvento tipo, int anno)
{
    QList<EventoAnno> risultati;
    const QString annoStr = QString::number(anno);

    QString sql;
    if (tipo == TipoEvento::Matrimonio)
    {
        // Ogni matrimonio produce due righe: una per il marito e una per la moglie.
        sql =
            "SELECT a.Codice, a.Cognome, a.Nome, m.DataMatrimonio, m.LuogoMatrimonio, "
            "       c.Cognome, c.Nome, "
            "       EXISTS (SELECT 1 FROM documenti d WHERE d.Codice = a.Codice "
            "               AND d.Tipo_documento LIKE :kwM1), "
            "       (SUBSTR(TRIM(a.Nascita_Data), -4) || SUBSTR(TRIM(a.Nascita_Data), 4, 2) "
            "        || SUBSTR(TRIM(a.Nascita_Data), 1, 2)) AS OrdNascita "
            "FROM matrimoni m "
            "JOIN anagrafica a ON a.Codice = m.CodiceMarito "
            "LEFT JOIN anagrafica c ON c.Codice = m.CodiceMoglie "
            "WHERE SUBSTR(TRIM(m.DataMatrimonio), -4) = :anno1 "
            "UNION ALL "
            "SELECT a.Codice, a.Cognome, a.Nome, m.DataMatrimonio, m.LuogoMatrimonio, "
            "       c.Cognome, c.Nome, "
            "       EXISTS (SELECT 1 FROM documenti d WHERE d.Codice = a.Codice "
            "               AND d.Tipo_documento LIKE :kwM2), "
            "       (SUBSTR(TRIM(a.Nascita_Data), -4) || SUBSTR(TRIM(a.Nascita_Data), 4, 2) "
            "        || SUBSTR(TRIM(a.Nascita_Data), 1, 2)) AS OrdNascita "
            "FROM matrimoni m "
            "JOIN anagrafica a ON a.Codice = m.CodiceMoglie "
            "LEFT JOIN anagrafica c ON c.Codice = m.CodiceMarito "
            "WHERE SUBSTR(TRIM(m.DataMatrimonio), -4) = :anno2 "
            "ORDER BY OrdNascita, 2, 3";
    }
    else
    {
        // Nascita e morte differiscono solo per i campi data/luogo e per la
        // parola chiave del documento. I nomi di colonna sono costanti interne.
        const bool nascita = (tipo == TipoEvento::Nascita);
        const QString campoData  = nascita ? "a.Nascita_Data"  : "a.Morte_Data";
        const QString campoLuogo = nascita ? "a.Nascita_Luogo" : "a.Morte_Luogo";

        sql = QString(
                  "SELECT a.Codice, a.Cognome, a.Nome, %1, %2, '', '', "
                  "       EXISTS (SELECT 1 FROM documenti d WHERE d.Codice = a.Codice "
                  "               AND d.Tipo_documento LIKE :kw), "
                  "       (SUBSTR(TRIM(a.Nascita_Data), -4) || SUBSTR(TRIM(a.Nascita_Data), 4, 2) "
                  "        || SUBSTR(TRIM(a.Nascita_Data), 1, 2)) AS OrdNascita "
                  "FROM anagrafica a "
                  "WHERE SUBSTR(TRIM(%1), -4) = :anno "
                  "ORDER BY OrdNascita, a.Cognome, a.Nome").arg(campoData, campoLuogo);
    }

    QSqlQuery query(QSqlDatabase::database(CONNECTION_NAME));
    query.prepare(sql);
    if (tipo == TipoEvento::Matrimonio)
    {
        query.bindValue(":kwM1",  QString(KW_EVENTO_MATRIMONIO));
        query.bindValue(":kwM2",  QString(KW_EVENTO_MATRIMONIO));
        query.bindValue(":anno1", annoStr);
        query.bindValue(":anno2", annoStr);
    }
    else
    {
        const char *kw = (tipo == TipoEvento::Nascita) ? KW_EVENTO_NASCITA : KW_EVENTO_MORTE;
        query.bindValue(":kw",   QString(kw));
        query.bindValue(":anno", annoStr);
    }

    if (!query.exec())
    {
        dialog_chiedi2(QObject::tr("Errore nella ricerca degli eventi per anno"),
                       query.lastError().text());
        return risultati;
    }

    while (query.next())
    {
        EventoAnno e;
        e.codice       = query.value(0).toString();
        e.cognome      = query.value(1).toString();
        e.nome         = query.value(2).toString();
        e.data         = query.value(3).toString().trimmed();
        e.luogo        = query.value(4).toString().trimmed();
        e.coniuge      = (query.value(5).toString() + " " + query.value(6).toString()).trimmed();
        e.hasDocumento = query.value(7).toInt() != 0;
        risultati.append(e);
    }
    return risultati;
}