#include "chiediconfermaduplicato.h"
#include "ui_chiediconfermaduplicato.h"

ChiediConfermaDuplicato::ChiediConfermaDuplicato(QWidget *parent) :
    QDialog(parent),
    ui(new Ui::ChiediConfermaDuplicato),
    m_scelta(Salta)
{
    ui->setupUi(this);
}

ChiediConfermaDuplicato::~ChiediConfermaDuplicato()
{
    delete ui;
}

void ChiediConfermaDuplicato::setDati(const QVariantMap &datiDb, const GestDbase::PersonaGedcom &pGed,
                                      const QString &nomePadreDb, const QString &nomeMadreDb,
                                      const QString &nomePadreGed, const QString &nomeMadreGed)
{
    // --- LATO DATABASE ---
    QString txtDb = QString(
                        "<b>Cognome:</b> %1<br>"
                        "<b>Nome:</b> %2<br>"
                        "<b>Nascita:</b> %3 %4<br>"
                        "<b>Morte:</b> %5 %6<br><br>"
                        "<b>Padre:</b> %7<br>"
                        "<b>Madre:</b> %8"
                        ).arg(datiDb["Cognome"].toString().isEmpty() ? "-" : datiDb["Cognome"].toString(),
                             datiDb["Nome"].toString().isEmpty() ? "-" : datiDb["Nome"].toString(),
                             datiDb["Nascita_Data"].toString().isEmpty() ? "-" : datiDb["Nascita_Data"].toString(),
                             datiDb["Nascita_Luogo"].toString().isEmpty() ? "" : "(" + datiDb["Nascita_Luogo"].toString() + ")",
                             datiDb["Morte_Data"].toString().isEmpty() ? "-" : datiDb["Morte_Data"].toString(),
                             datiDb["Morte_Luogo"].toString().isEmpty() ? "" : "(" + datiDb["Morte_Luogo"].toString() + ")",
                             nomePadreDb.isEmpty() ? "-" : nomePadreDb,
                             nomeMadreDb.isEmpty() ? "-" : nomeMadreDb);

    ui->lblDatiDb->setText(txtDb);

    // --- LATO GEDCOM ---
    QString txtGed = QString(
                         "<b>Cognome:</b> %1<br>"
                         "<b>Nome:</b> %2<br>"
                         "<b>Nascita:</b> %3 %4<br>"
                         "<b>Morte:</b> %5 %6<br><br>"
                         "<b>Padre:</b> %7<br>"
                         "<b>Madre:</b> %8"
                         ).arg(pGed.cognome.isEmpty() ? "-" : pGed.cognome,
                              pGed.nome.isEmpty() ? "-" : pGed.nome,
                              pGed.dataNascita.isEmpty() ? "-" : pGed.dataNascita,
                              pGed.luogoNascita.isEmpty() ? "" : "(" + pGed.luogoNascita + ")",
                              pGed.dataMorte.isEmpty() ? "-" : pGed.dataMorte,
                              pGed.luogoMorte.isEmpty() ? "" : "(" + pGed.luogoMorte + ")",
                              nomePadreGed.isEmpty() ? "-" : nomePadreGed,
                              nomeMadreGed.isEmpty() ? "-" : nomeMadreGed);

    ui->lblDatiGed->setText(txtGed);
}

ChiediConfermaDuplicato::Scelta ChiediConfermaDuplicato::getScelta() const
{
    return m_scelta;
}

void ChiediConfermaDuplicato::on_btnUnisci_clicked()
{
    m_scelta = Unisci;
    accept();
}

void ChiediConfermaDuplicato::on_btnNuovo_clicked()
{
    m_scelta = Nuovo;
    accept();
}

void ChiediConfermaDuplicato::on_btnSalta_clicked()
{
    m_scelta = Salta;
    reject();
}