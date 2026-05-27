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
#ifndef GESTDBASE_H
#define GESTDBASE_H
#include <QtSql/QSqlDatabase>
#include <QMessageBox>
#include <QTreeWidget>
#include <QtSql/QSqlQuery>
#include <QList>

struct Antenato {
    QString anagrafica; // "Cognome Nome - Data"
    int generazione;    // Grado di parentela / sequenza
    QString tipo;       // "D" = Discendente, "P" = Partner
};

class GestDbase
{
public:
    GestDbase(QString a="");
    ~GestDbase();
    bool check_open_db();
    QString nome_database;
    void add_parents(QString,QString,QString);
    bool check_presence_sons(QString);
    bool check_presence_parents(QString);
    QStringList get_anagrafica(QString, int);
    bool check_presence_partner(QString);
    void delete_item(QString,QString);
    QStringList get_list_items();
    void delete_document(QString,QString,QString,QString);
    void save_documents(QStringList,QStringList,QStringList,QString);
    QStringList get_parents_codes(QString);
    QStringList get_sons_datas(QString,QString);
    QStringList get_marriage_datas(QString,int,QString);
    QString get_residence(QString);
    QString retrieve_lavoro(QString);
    QStringList get_list_documents();
    QString search_code(int);
    QStringList get_documents(QString);
    QStringList get_siblings_datas(QStringList,QString);
    QStringList get_list_data_empty();
    void close_db();
    struct Persona
    {
        QString m_codice;
        QString m_cognome;
        QString m_nome;
        QString m_sesso;
        QString m_luogodinascita;
        QString m_datadinascita;
        QString m_luogodimorte;
        QString m_datadimorte;
        int m_codicepadre;
        int m_codicemadre;
        int m_codiceana;
        int m_collaterale;
        int m_partner;
        int m_riga;
        int m_colonna;
        bool m_isGhost;
        int m_idscena;
    };
    QList<Persona> personeArray;

    struct Relazione
    {
        int idGenitore1; // idScena del primo partner
        int idGenitore2; // idScena del secondo partner
        int idFiglio;    // idScena del figlio (0 se è solo un matrimonio)
    };
    QList<Relazione> relazioniArray;

    QHash<int, Persona> personeHash;

    QList<Persona> retrieveElement1(QString);
    QString check_code_coll(QString);
    void crea_record_coll(QStringList);
    QStringList get_tbl_names(void);
    QStringList get_col_names(QString);
    QStringList get_elements(QString);
    QStringList retrieveTableParents(QString, QString);
    QList<Antenato> getListAncestors(QString Codice, QString codice_Ana);
    QStringList find_items(QString, QString, QString);
    void set_coll(QString);
    QStringList get_persone(QString);
    void edit_marr(QString,QString,QString,QString);
    void save_generic_infos(const QString &tabella, const QString &colonna, const QString &codice, const QString &valore);
    QString get_generic_datas(const QString &tabella, const QString &colonna, const QString &codice);
    Persona get_persona(QString codice);
    bool salva_tutto_persona(const QString& codice,
                             const QMap<QString, QString>& datiAnag,
                             const QList<QStringList>& dati_matrimoni,
                             const QList<QStringList>& listaDoc,
                             const QString& lavoro,
                             const QString& residenza,
                             const QString& foto);
    void create_marriage(QString ,QString ,int);
    bool haLegamiNellAlbero(const QString& codicePersona);
    void assorbiPartnerLibero(const QString& codicePartner1, const QString& codicePartner2, const int& nuovoCodiceAna);
    QStringList get_persona_by_collaterale(int codiceCollaterale);

private:
    QString codiceAna;
    const QString CONNECTION_NAME = "connessione_genealogia";
    QString dbPath;
    bool open_db();
    bool create_db();
    QStringList chiedi_elenco();
    void retrievePartner(QString,int &,int &);
    void retrieveSons(QString,int &,int &);
    void retrieveElement2(QString, int &, int &, int &, QString);
    void retrieveElement3(QString,QString,int &,int &,int &, QString, int);
//    QSet<int> elencoCodiciSet;
//    void correggiPartnerInGhost(int idReale);
    void mappaPersonaDaQuery(Persona &p, const QSqlQuery &query);
    QStringList getPartner(QString, QString);
};

#endif // GESTDBASE_H
