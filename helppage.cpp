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
#include "helppage.h"
#include "ui_helppage.h"
#include <QFile>
#include <QDebug>

HelpPage::HelpPage(const QString &helpFilePath, QWidget *parent)
    : QWidget(parent)
    , ui(new Ui::HelpPage)
{
    ui->setupUi(this);
    connect(ui->pushButton, &QPushButton::clicked, this, &HelpPage::closeRequested);
    loadHelpContent(helpFilePath);
}

HelpPage::~HelpPage()
{
    delete ui;
}

void HelpPage::closePage()
{

}

void HelpPage::loadHelpContent(const QString &filePath)
{
    QFile file(filePath);

    if (!file.open(QIODevice::ReadOnly | QIODevice::Text))
    {
        // Se il file non si trova o non si apre
        qWarning() << tr("Errore: Impossibile aprire il file di aiuto:") << filePath;
        ui->textBrowser->setHtml(tr("<h1>Errore di caricamento</h1>"
                                    "Impossibile trovare il file di aiuto. Verificare il percorso: ") + filePath);

        return;
    }

    // Leggi tutto il contenuto del file
    QTextStream in(&file);
    QString htmlContent = in.readAll();

    // Imposta il contenuto (QTextBrowser supporta HTML)
    ui->textBrowser->setHtml(htmlContent);

    file.close();
}
