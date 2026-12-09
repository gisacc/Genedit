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
#include "relazionirepository.h"
#include "constants.h"
#include <QtSql/QSqlDatabase>
#include <QtSql/QSqlQuery>
#include <QMessageBox>
#include <QSqlError>

RelazioniRepository::RelazioniRepository(const QString &connectionName)
    : m_connectionName(connectionName)
{
}

void RelazioniRepository::add_parents(QString codice_figlio, QString codice_padre, QString codice_madre)
{
    QSqlQuery query(QSqlDatabase::database(m_connectionName));
    query.prepare("UPDATE anagrafica SET Codice_padre=:CodicePadre,Codice_madre=:CodiceMadre WHERE Codice=:CodiceFiglio");
    query.bindValue(":CodicePadre",codice_padre);
    query.bindValue(":CodiceMadre",codice_madre);
    query.bindValue(":CodiceFiglio",codice_figlio);
    query.exec();
    if (!query.isActive())
    {
        dialog_chiedi2(QObject::tr("Non riesco ad aggiornare i dati dei genitori!"),query.lastError().text());
        return;
    }
}

QStringList RelazioniRepository::get_marriage_datas(QString Codice, int tipo, QString codiceAna)
{
    QStringList dati_matrimonio={};
    QSqlQuery query(QSqlDatabase::database(m_connectionName));
    if (tipo==1)    // per riempire dati_matrimoni_pre
    {
        query.prepare("SELECT DISTINCT * FROM matrimoni where CodiceMarito=:codice1 OR CodiceMoglie=:codice2");
        query.bindValue(":codice1",Codice);
        query.bindValue(":codice2",Codice);
    }
    else if (tipo==2)   //per il momento non usato
    {
        query.prepare("SELECT DISTINCT m.*, anag_m.Cognome AS CognomeMarito, anag_m.Nome AS NomeMarito, anag_m.Nascita_Data AS DataNascitaMarito, "
                    "anag_f.Cognome AS CognomeMoglie, anag_f.Nome AS NomeMoglie, anag_f.Nascita_Data AS DataNascitaMoglie FROM matrimoni m"
                    " LEFT JOIN anagrafica anag_m ON m.CodiceMarito = anag_m.Codice "
                    " LEFT JOIN anagrafica anag_f ON m.CodiceMoglie = anag_f.Codice "
                    " WHERE (anag_m.Codice_ana = :codiceana OR anag_f.Codice_ana = :codiceana) "
                    " AND (m.CodiceMarito = :codice1 OR m.CodiceMoglie = :codice2)");
        query.bindValue(":codice1",Codice);
        query.bindValue(":codice2",Codice);
        query.bindValue(":codiceana",codiceAna);
    }
    else if (tipo==3)   //
    {
        query.prepare("SELECT DISTINCT m.* FROM matrimoni m "
                      "INNER JOIN anagrafica a1 ON m.CodiceMarito = a1.Codice "
                      "INNER JOIN anagrafica a2 ON m.CodiceMoglie = a2.Codice "
                      "WHERE (m.CodiceMarito = :codice1 OR m.CodiceMoglie = :codice2) "
                      "AND (a1.Codice_ana = :codiceana OR a1.Collaterale = :codiceana) "
                      "AND (a2.Codice_ana = :codiceana OR a2.Collaterale = :codiceana)");
        query.bindValue(":codice1",Codice);
        query.bindValue(":codice2",Codice);
        query.bindValue(":codiceana",codiceAna);
    }
    query.exec();
    if (!query.isActive())
    {
        dialog_chiedi2(QObject::tr("Non riesco a recuperare i dati dei matrimoni!"),query.lastError().text());
        return dati_matrimonio;
    }
    while (query.next())
    {
        if (tipo==1 || tipo==3)
        {
        //0 CodiceMarito, 1 CodiceMoglie, 2 DataMatrimonio, 3 LuogoMatrimonio, 4 Provincia, 5 Nazione, 6 Note, 7 is_ghost
            dati_matrimonio << query.value("CodiceMarito").toString() << query.value("CodiceMoglie").toString() << query.value("DataMatrimonio").toString() << query.value("LuogoMatrimonio").toString() << query.value("Provincia").toString() << query.value("Nazione").toString() << query.value("Note").toString() << query.value("is_ghost").toString();
        }
        else
        {
            dati_matrimonio << query.value("CodiceMarito").toString() << query.value("CodiceMoglie").toString() << query.value("DataMatrimonio").toString() << query.value("LuogoMatrimonio").toString() << query.value("Provincia").toString() << query.value("Nazione").toString() << query.value("Note").toString()  << query.value("CognomeMarito").toString() << query.value("NomeMarito").toString() << query.value("DataNascitaMarito").toString() << query.value("CognomeMoglie").toString() << query.value("NomeMoglie").toString() << query.value("DataNascitaMoglie").toString();
        }
    }
    return dati_matrimonio;
}

QStringList RelazioniRepository::get_sons_datas(QString CodiceP, QString CodiceM)
{
    QStringList dati_figli;
    QSqlQuery query(QSqlDatabase::database(m_connectionName));
    query.prepare("SELECT Codice,Cognome,Nome,Nascita_Data,Nascita_Luogo,Morte_Data,Morte_Luogo,Sesso FROM anagrafica where Codice_padre=:codicepadre AND Codice_madre=:codicemadre");
    query.bindValue(":codicepadre",CodiceP);
    query.bindValue(":codicemadre",CodiceM);
    query.exec();
    if (!query.isActive())
    {
        return dati_figli;
    }
    while (query.next())
    {
        dati_figli << query.value(1).toString()+" "+query.value(2).toString()+" ; "+query.value(4).toString()+" "+query.value(3).toString()+" ; "+query.value(6).toString()+" "+query.value(5).toString()+" "+query.value(7).toString();
    }
    query.clear();
    return dati_figli;
}

QStringList RelazioniRepository::get_parents_codes(QString Codice)
{
    QStringList parents;
    QSqlQuery query(QSqlDatabase::database(m_connectionName));
    query.prepare("SELECT Codice_padre,Codice_madre FROM anagrafica where Codice=:codice");
    query.bindValue(":codice",Codice);
    query.exec();
    if (!query.isActive())
    {
        dialog_chiedi2(QObject::tr("Non riesco a caricare i dati dei genitori!"),query.lastError().text());
        return parents;
    }
    while (query.next())
    {
        parents << query.value(0).toString();
        parents << query.value(1).toString();
    }
    query.clear();
    return parents;
}

QStringList RelazioniRepository::get_siblings_datas(QStringList parents, QString Codice)
{
    QStringList siblings;
    QString codiceP=parents[0];
    QString codiceM=parents[1];
    QSqlQuery query(QSqlDatabase::database(m_connectionName));
    query.prepare("SELECT Codice,Cognome,Nome,Nascita_Data,Nascita_Luogo,Morte_Data,Morte_Luogo,Sesso FROM anagrafica WHERE Codice_padre=:codicep AND Codice_madre=:codicem");
    query.bindValue(":codicep",codiceP);
    query.bindValue(":codicem",codiceM);
    query.exec();
    if (!query.isActive())
    {
        dialog_chiedi2(QObject::tr("Non riesco a caricare i dati relativi ai fratelli dalla tabella anagrafica"),query.lastError().text());
        return siblings;
    }
    while (query.next())
    {
        if (Codice!=query.value(0).toString())
            siblings << query.value(1).toString()+" "+query.value(2).toString()+" ; "+query.value(4).toString()+" "+query.value(3).toString()+" ; "+query.value(6).toString()+" "+query.value(5).toString()+" ; "+query.value(7).toString();
    }
    query.clear();
    return siblings;
}

bool RelazioniRepository::check_presence_sons(QString Codice)
{
    QSqlQuery query(QSqlDatabase::database(m_connectionName));
    query.prepare("SELECT Codice,Codice_padre,Codice_madre from anagrafica WHERE (Codice_padre=:codice OR Codice_madre=:codice)");
    query.bindValue(":codice",Codice);
    query.exec();
    if (query.next())
    {
        query.clear();
        return true;
    }
    else
    {
        query.clear();
        return false;
    }
}

bool RelazioniRepository::check_presence_partner(QString Codice)
{
    QSqlQuery query(QSqlDatabase::database(m_connectionName));
    query.prepare("SELECT CodiceMarito,CodiceMoglie from matrimoni where (CodiceMarito=:codice OR CodiceMoglie=:codice)");
    query.bindValue(":codice",Codice);
    query.exec();
    if (query.next())
    {
        query.clear();
        return true;
    }
    else
    {
        query.clear();
        return false;
    }
}

bool RelazioniRepository::check_presence_parents(QString Codice)
{
    QSqlQuery query(QSqlDatabase::database(m_connectionName));
    query.prepare("SELECT Codice_padre,Codice_madre from anagrafica where (Codice=:codice)");
    query.bindValue(":codice",Codice);
    query.exec();
    // Nota: il "query.clear()" dopo i due "return" nel ramo query.next()
    // era codice morto (irraggiungibile), rimosso.
    if (!query.next())
    {
        query.clear();
        return false;
    }
    bool haGenitori = !(query.value(0)==0 && query.value(1)==0);
    query.clear();
    return haGenitori;
}

bool RelazioniRepository::haLegamiNellAlbero(const QString &codicePersona)
{
    // Una persona ha legami se ha genitori OR ha partner OR ha figli
    return (check_presence_parents(codicePersona) ||
            check_presence_partner(codicePersona) ||
            check_presence_sons(codicePersona));
}

void RelazioniRepository::edit_marr(QString codicePartner1, QString codicePartner2, QString codicePartner3)
{
    QSqlDatabase db = QSqlDatabase::database(m_connectionName);
    QSqlQuery query(db);
    if (!db.transaction())
    {
        dialog_chiedi2("Errore nella transazione!",db.lastError().text());
        query.clear();
        return;
    }
    // applichiamo le modifiche alla tabella matrimoni
    query.prepare("UPDATE matrimoni SET "
                  "CodiceMarito = CASE WHEN CodiceMarito = :p2 THEN :p3 ELSE CodiceMarito END, "
                  "CodiceMoglie = CASE WHEN CodiceMoglie = :p2 THEN :p3 ELSE CodiceMoglie END "
                  "WHERE (CodiceMarito = :p1 AND CodiceMoglie = :p2) "
                  "   OR (codiceMarito = :p2 AND CodiceMoglie = :p1)");

    query.bindValue(":p1", codicePartner1);
    query.bindValue(":p2", codicePartner2);
    query.bindValue(":p3", codicePartner3);
    if (!query.exec())
    {
        dialog_chiedi2(QObject::tr("Errore nell'update della tabella matrimoni!"),query.lastError().text());
        db.rollback();
        query.clear();
        return;
    }
}

void RelazioniRepository::create_marriage(QString partner1, QString partner2, int ghost)
{
    QSqlDatabase db = QSqlDatabase::database(m_connectionName);
    QSqlQuery query(db);
    query.prepare("INSERT INTO matrimoni (CodiceMarito, CodiceMoglie, is_ghost) VALUES (?, ?, ?)");
    query.addBindValue(partner1);
    query.addBindValue(partner2);
    query.addBindValue(ghost);
    query.exec();
    if (! query.isActive())
        dialog_chiedi2(QObject::tr("Errore nella creazione del matrimonio"), query.lastError().text());
    query.clear();
    return;
}

void RelazioniRepository::assorbiPartnerLibero(const QString &codicePartner1, const QString &codicePartner2,
                                               const int &nuovoCodiceAna)
{
    QSqlQuery query(QSqlDatabase::database(m_connectionName));

    // Unifichiamo i due aggiornamenti in un'unica query atomica
    query.prepare("UPDATE anagrafica SET Codice_ana = :ana, Partner = :partner WHERE Codice = :id");
    query.bindValue(":ana", nuovoCodiceAna);
    query.bindValue(":partner", codicePartner2);
    query.bindValue(":id", codicePartner1);
    query.exec();
}

bool RelazioniRepository::sostituisciPartnerErrato(const QString &codiceAncora, const QString &codicePartnerErrato,
                                                    const QString &codicePartnerCorretto)
{
    QSqlDatabase db = QSqlDatabase::database(m_connectionName);
    if (!db.transaction())
    {
        dialog_chiedi2(QObject::tr("Errore nella transazione!"), db.lastError().text());
        return false;
    }

    QSqlQuery query(db);

    // 1. Matrimonio: sostituisce codicePartnerErrato con codicePartnerCorretto
    // SOLO nella riga fra codiceAncora e codicePartnerErrato. Non tocca
    // eventuali ALTRI matrimoni che codicePartnerErrato avesse con persone
    // diverse da codiceAncora (potrebbe essere davvero sposato altrove,
    // in un ramo diverso: quello resta un legame distinto e legittimo).
    query.prepare("UPDATE matrimoni SET "
                  "CodiceMarito = CASE WHEN CodiceMarito = :errato THEN :corretto ELSE CodiceMarito END, "
                  "CodiceMoglie = CASE WHEN CodiceMoglie = :errato THEN :corretto ELSE CodiceMoglie END "
                  "WHERE (CodiceMarito = :ancora AND CodiceMoglie = :errato) "
                  "   OR (CodiceMarito = :errato AND CodiceMoglie = :ancora)");
    query.bindValue(":ancora", codiceAncora);
    query.bindValue(":errato", codicePartnerErrato);
    query.bindValue(":corretto", codicePartnerCorretto);
    if (!query.exec())
    {
        dialog_chiedi2(QObject::tr("Errore nell'aggiornamento del matrimonio!"), query.lastError().text());
        db.rollback();
        return false;
    }
    query.clear();

    // 2. Figli nati da QUESTA specifica coppia (ancora + errato): sposta
    // Codice_padre/Codice_madre dal partner errato a quello corretto.
    // Il doppio OR gestisce entrambi gli ordinamenti padre/madre.
    query.prepare("UPDATE anagrafica SET "
                  "Codice_padre = CASE WHEN Codice_padre = :errato THEN :corretto ELSE Codice_padre END, "
                  "Codice_madre = CASE WHEN Codice_madre = :errato THEN :corretto ELSE Codice_madre END "
                  "WHERE (Codice_padre = :ancora AND Codice_madre = :errato) "
                  "   OR (Codice_madre = :ancora AND Codice_padre = :errato)");
    query.bindValue(":ancora", codiceAncora);
    query.bindValue(":errato", codicePartnerErrato);
    query.bindValue(":corretto", codicePartnerCorretto);
    if (!query.exec())
    {
        dialog_chiedi2(QObject::tr("Errore nell'aggiornamento dei figli!"), query.lastError().text());
        db.rollback();
        return false;
    }
    query.clear();

    // 3. Campo Partner di anagrafica: lo sincronizziamo SOLO quando e'
    // inequivocabilmente coerente con la correzione appena fatta, per non
    // toccare legami del tutto diversi che le due persone potessero avere
    // altrove (una persona puo' avere un solo valore in Partner, quindi se
    // punta a qualcos'altro non e' "nostro" da modificare qui).
    //
    //  - L'omonimo errato: se il suo Partner puntava proprio all'ancora,
    //    lo azzeriamo (non e' piu' sposato con lei in questo albero).
    query.prepare("UPDATE anagrafica SET Partner = 0 WHERE Codice = :errato AND Partner = :ancora");
    query.bindValue(":errato", codicePartnerErrato);
    query.bindValue(":ancora", codiceAncora);
    if (!query.exec())
    {
        dialog_chiedi2(QObject::tr("Errore nell'aggiornamento del campo Partner (omonimo errato)!"), query.lastError().text());
        db.rollback();
        return false;
    }
    query.clear();

    //  - Il partner corretto: se risultava del tutto "libero" (Partner=0),
    //    lo colleghiamo ora all'ancora, esattamente come farebbe
    //    normalmente SelPartner/assorbiPartnerLibero. Se invece aveva gia'
    //    un Partner diverso da 0 (un legame preesistente altrove), lo
    //    lasciamo invariato: conciliare quel caso spetta all'utente,
    //    eventualmente con SelPartner.
    query.prepare("UPDATE anagrafica SET Partner = :ancora WHERE Codice = :corretto AND Partner = 0");
    query.bindValue(":ancora", codiceAncora);
    query.bindValue(":corretto", codicePartnerCorretto);
    if (!query.exec())
    {
        dialog_chiedi2(QObject::tr("Errore nell'aggiornamento del campo Partner (persona corretta)!"), query.lastError().text());
        db.rollback();
        return false;
    }
    query.clear();

    if (!db.commit())
    {
        dialog_chiedi2(QObject::tr("Errore nel commit della correzione partner!"), db.lastError().text());
        db.rollback();
        return false;
    }
    return true;
}
