#ifndef CHIEDICONFERMADUPLICATO_H
#define CHIEDICONFERMADUPLICATO_H

#include <QDialog>
#include <QVariantMap>
#include "gestdbase.h"

namespace Ui {
class ChiediConfermaDuplicato;
}

class ChiediConfermaDuplicato : public QDialog
{
    Q_OBJECT

public:
    enum Scelta {
        Salta = 0,
        Unisci = 1,
        Nuovo = 2
    };

    explicit ChiediConfermaDuplicato(QWidget *parent = nullptr);
    ~ChiediConfermaDuplicato();

    // Firma aggiornata per ricevere tutti i dettagli
    void setDati(const QVariantMap &datiDb, const GestDbase::PersonaGedcom &pGed,
                 const QString &nomePadreDb = "", const QString &nomeMadreDb = "",
                 const QString &nomePadreGed = "", const QString &nomeMadreGed = "");

    Scelta getScelta() const;

private slots:
    void on_btnUnisci_clicked();
    void on_btnNuovo_clicked();
    void on_btnSalta_clicked();

private:
    Ui::ChiediConfermaDuplicato *ui;
    Scelta m_scelta;
};

#endif // CHIEDICONFERMADUPLICATO_H