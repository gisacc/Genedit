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
#include "documentirepository.h"  // Fase 4 del refactoring (serve per il wrapper inline rangoTipoDocumento)

class AlberoLayoutEngine;   // Fase 1 del refactoring: vedi alberolayoutengine.h
class DuplicateFinder;      // Fase 2 del refactoring: vedi duplicatefinder.h
class RelazioniRepository;  // Fase 4 del refactoring: vedi relazionirepository.h
class PersonaRepository;    // Fase 4 del refactoring: vedi personarepository.h
class IntegrityChecker;     // vedi integritachecker.h

enum AnagCol
{
    AnagCol_Codice = 0,
    AnagCol_Cognome,
    AnagCol_Nome,
    AnagCol_Sesso,
    AnagCol_Note,
    AnagCol_NascitaData,
    AnagCol_NascitaLuogo,
    AnagCol_NascitaProvincia,
    AnagCol_NascitaNazione,
    AnagCol_NascitaNote,
    AnagCol_MorteData,
    AnagCol_MorteLuogo,
    AnagCol_MorteProvincia,
    AnagCol_MorteNazione,
    AnagCol_MorteNote,
    AnagCol_CodicePadre,
    AnagCol_CodiceMadre,
    AnagCol_CodiceAna,
    AnagCol_Collaterale,
    AnagCol_Partner
};

struct Antenato {
    QString anagrafica; // "Cognome Nome - Data"
    int generazione;    // Grado di parentela / sequenza
    QString tipo;       // "D" = Discendente, "P" = Partner
};

// Un singolo riferimento rotto trovato da IntegrityChecker: una riga (di
// anagrafica, matrimoni, o di una tabella satellite come documenti/foto/
// lavoro/residenza) che punta a un Codice che non esiste piu' in anagrafica.
struct RecordOrfano {
    QString tabella;        // "anagrafica", "matrimoni", "documenti", "foto", "lavoro", "residenza"
    QString chiaveRecord;   // Codice (anagrafica/satellite) oppure "Marito=X / Moglie=Y" (matrimoni)
    QString campo;          // campo che contiene il riferimento rotto
    QString valoreOrfano;   // il codice referenziato che non esiste piu'
    QStringList datiGrezzi; // l'intera riga, colonna per colonna, per l'ispezione manuale
};

// Tipo di evento per la ricerca per anno (vedi GestDbase::cercaEventiAnno).
enum class TipoEvento
{
    Nascita,
    Matrimonio,
    Morte
};

// Una persona con un evento nell'anno richiesto, con la presenza del documento.
struct EventoAnno
{
    QString codice;
    QString cognome;
    QString nome;
    QString data;                 // data dell'evento, formato del DB
    QString luogo;
    QString coniuge;              // solo per i matrimoni
    bool    hasDocumento = false;
};

class GestDbase
{
public:
    GestDbase(QString a="");
    // Nome della connessione QSqlDatabase usata da questa istanza. Serve alle
    // classi esterne (es. GedcomImporter, costruito da MainWindow) che devono
    // eseguire proprie query sulla stessa connessione.
    QString connectionName() const { return CONNECTION_NAME; }
    ~GestDbase();
    bool check_open_db();
    QString nome_database;
    void add_parents(QString,QString,QString);
    bool check_presence_sons(QString);
    bool check_presence_parents(QString);
    QStringList get_anagrafica(QString, int);
    bool check_presence_partner(QString);
    void delete_item(QString);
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
    // Posizione di un tipo di documento nell'ordine di visualizzazione
    // (nascita, matrimonio, processetto, morte, altro). Funzione pura, senza
    // accesso al DB: delega a DocumentiRepository, che e' l'unico punto in cui
    // l'ordine e' definito. Statica, quindi chiamabile senza istanza.
    static int rangoTipoDocumento(const QString &tipo) { return DocumentiRepository::rangoTipoDocumento(tipo); }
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
        int idFiglio;    // idScena del figlio (0 se e' solo un matrimonio)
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
    void edit_marr(QString,QString,QString);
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
    // Corregge un partner agganciato per errore (es. omonimo sbagliato
    // scelto per errore come coniuge): sposta il matrimonio con
    // codiceAncora e gli eventuali figli di quella coppia dal codice
    // errato a quello corretto. Vedi RelazioniRepository per i dettagli.
    bool sostituisciPartnerErrato(const QString& codiceAncora, const QString& codicePartnerErrato, const QString& codicePartnerCorretto);
    QStringList get_persona_by_collaterale(int codiceCollaterale);
    bool esisteDuplicato(const QString &cognome, const QString &nome, const QString &dataNascita, const QString &codiceEscluso);
    struct CoppiaDuplicato {
        QString codice1;
        QString info1; // Es: "ID 1 - ROSSI Mario (01/01/1980)"
        QString codice2;
        QString info2; // Es: "ID 4 - ROSY Mario (01/01/1980)"
    };
    QList<CoppiaDuplicato> controllaTuttiIDuplicati();
    struct PersonaGedcom {
        QString idGedcom;
        QString nome;
        QString cognome;
        QString sesso;
        QString dataNascita;
        QString luogoNascita;
        QString dataMorte;
        QString luogoMorte;
        // Add missing fields:
        QString nomePadreGed;
        QString nomeMadreGed;
    };
    // Cerca un'anagrafica compatibile.
    // Restituisce true se trova un record e popola la mappa 'datiDb' con i campi trovati.
    // Fase 3 refactoring: implementazione spostata in GedcomImporter.
    // Gestisce l'aggiornamento o l'inserimento nel DB
    // Fase 3 refactoring: implementazione spostata in GedcomImporter.
    QString getAnagraficaNomeCompleto(const QString &codice);

    // Cerca record "orfani": righe di anagrafica, matrimoni, documenti,
    // foto, lavoro o residenza che referenziano un Codice inesistente in
    // anagrafica. Sola lettura, non modifica mai il database.
    // Implementazione in IntegrityChecker.
    QList<RecordOrfano> trovaRecordOrfani();
    // Persone con l'evento "tipo" nell'anno indicato, con indicazione della
    // presenza del documento corrispondente. Per i matrimoni, una riga per
    // ciascun coniuge.
    QList<EventoAnno> cercaEventiAnno(TipoEvento tipo, int anno);

private:
    const QString CONNECTION_NAME = "connessione_genealogia";
    QString dbPath;
    bool open_db();
    bool create_db();
    QStringList chiedi_elenco();
    void retrievePartner(QString,int &,int &);
    void retrieveSons(QString,int &,int &);

    // Fase 1 refactoring: calcolo del layout della scena (ex retrieveElement1/2/3,
    // mappaPersonaDaQuery, retrieveTableParents) spostato in AlberoLayoutEngine.
    // Il puntatore resta qui e i metodi pubblici sotto restano wrapper, cosi'
    // il resto dell'app (es. FinestraGrafica) non deve cambiare in questa fase.
    AlberoLayoutEngine *layoutEngine;

    // Fase 2 refactoring: rilevamento duplicati (ex esisteDuplicato,
    // calcolaLevenshtein, controllaTuttiIDuplicati) spostato in DuplicateFinder.
    DuplicateFinder *duplicateFinder;

    // Fase 4 refactoring: gestione documenti (ex save_documents, get_documents,
    // delete_document, get_list_documents) spostata in DocumentiRepository.
    DocumentiRepository *documentiRepository;

    // Fase 4 refactoring: gestione relazioni (matrimoni, genitori, figli,
    // fratelli) spostata in RelazioniRepository.
    RelazioniRepository *relazioniRepository;

    // Fase 4 refactoring: repository principale (anagrafica, salvataggio
    // completo di una persona, ricerche, antenati) spostato in
    // PersonaRepository.
    PersonaRepository *personaRepository;

    // Diagnostica integrita' referenziale (record orfani): stesso pattern
    // di DuplicateFinder, ma per riferimenti rotti invece che duplicati.
    // Vedi integritachecker.h.
    IntegrityChecker *integrityChecker;
};

#endif // GESTDBASE_H
