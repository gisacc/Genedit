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
#include "mainwindow.h"
#include "new_tree.h"
#include <QApplication>
#include <QFileInfo>
#include <QSplashScreen>
#include <QThread>
#include <QSettings>
#include <QTranslator>
#include <QLocale>
#include <QScreen>

int main(int argc, char *argv[])
{
    QString nomealbero="";
    QString pathalbero="";
    QApplication a(argc, argv);
    QPixmap pixmap(":/images/splashscreen.png");

    QScreen *screen = QApplication::primaryScreen();
    if (screen)
    {
        QRect screenGeometry = screen->geometry();
        int screenWidth = screenGeometry.width();
        int screenHeight = screenGeometry.height();

        // Definisci la dimensione massima della splash screen (es. max 50% dello schermo)
        int maxSplashWidth = screenWidth * 0.8;
        int maxSplashHeight = screenHeight * 0.8;

        // Se l'immagine è più grande della dimensione massima calcolata, ridimensionala proporzionalmente
        if (pixmap.width() > maxSplashWidth || pixmap.height() > maxSplashHeight) {
            pixmap = pixmap.scaled(maxSplashWidth, maxSplashHeight,
                                   Qt::KeepAspectRatio,
                                   Qt::SmoothTransformation); // Mantiene l'immagine definita
        }
    }

    QSplashScreen *splash = new QSplashScreen(pixmap);
    splash->show();
    splash->showMessage("Loading configuration...", Qt::AlignBottom | Qt::AlignCenter, Qt::white);
    QThread::msleep(1000);

    QString nome_file_settings = QApplication::applicationDirPath() + "/genealogia_settings.ini";
    QSettings settings(nome_file_settings, QSettings::IniFormat);

    // Se la chiave "lingua" non esiste, usa la lingua di sistema (es. "it" o "en") come predefinita
    QString lingua_default = QLocale::system().name().section('_', 0, 0); // Estrae solo "it" o "en"
    QString lingua_scelta = settings.value("Interfaccia/lingua", lingua_default).toString();

    QTranslator translator;
    // Carica il file genedit_it.qm o genedit_en.qm dalle risorse (es. sotto il prefisso ":/i18n")
    if (translator.load(":/i18n/translations/genedit_" + lingua_scelta))
    {
        a.installTranslator(&translator);
    }

    if (!QFileInfo::exists(nome_file_settings))
        {
        New_Tree albero;
        if (albero.exec() != QDialog::Accepted)
            {
            return 0; // Termina l'applicazione immediatamente
            }
        else
            {
            nomealbero=albero.nome_albero;
            pathalbero=albero.path_albero;
            }
        }

    MainWindow w(nomealbero, pathalbero, lingua_scelta);
    if (w.Path_corrente.isEmpty())
    {
        return 0; // Non mostrare nemmeno la finestra
    }
//    w.show();
    w.caricaEMostra();
    splash->finish(&w);
    delete splash;

    return a.exec();
}
