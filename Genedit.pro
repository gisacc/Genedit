QT       += core gui sql printsupport

greaterThan(QT_MAJOR_VERSION, 4): QT += widgets sql printsupport

CONFIG += c++17

# You can make your code fail to compile if it uses deprecated APIs.
# In order to do so, uncomment the following line.
#DEFINES += QT_DISABLE_DEPRECATED_BEFORE=0x060000    # disables all the APIs deprecated before Qt 6.0.0

SOURCES += \
    add_genitori.cpp \
    aggiungi_persona.cpp \
    alberocontroller.cpp \
    alberolayoutengine.cpp \
    chiediconfermaduplicato.cpp \
    constants.cpp \
    documentirepository.cpp \
    duplicatefinder.cpp \
    finestradatimancanti.cpp \
    finestradocumentianno.cpp \
    finestradocumentimancanti.cpp \
    finestragrafica.cpp \
    finestrarecordgrezzi.cpp \
    finestrarecordorfani.cpp \
    gedcomimporter.cpp \
    gestdbase.cpp \
    helppage.cpp \
    integritachecker.cpp \
    main.cpp \
    mainwindow.cpp \
    new_tree.cpp \
    personaitem.cpp \
    personarepository.cpp \
    relazione2.cpp \
    relazioneitem.cpp \
    relazionirepository.cpp \
    scegli_albero_gen.cpp \
    scegli_documento.cpp \
    scegli_persona.cpp

HEADERS += \
    add_genitori.h \
    aggiungi_persona.h \
    alberocontroller.h \
    alberolayoutengine.h \
    chiediconfermaduplicato.h \
    constants.h \
    documentirepository.h \
    duplicatefinder.h \
    finestradatimancanti.h \
    finestradocumentianno.h \
    finestradocumentimancanti.h \
    finestragrafica.h \
    finestrarecordgrezzi.h \
    finestrarecordorfani.h \
    gedcomimporter.h \
    gestdbase.h \
    helppage.h \
    integritachecker.h \
    mainwindow.h \
    new_tree.h \
    personaitem.h \
    personarepository.h \
    relazione2.h \
    relazioneitem.h \
    relazionirepository.h \
    scegli_albero_gen.h \
    scegli_documento.h \
    scegli_persona.h

FORMS += \
    add_genitori.ui \
    aggiungi_persona.ui \
    chiediconfermaduplicato.ui \
    finestradatimancanti.ui \
    finestradocumentianno.ui \
    finestradocumentimancanti.ui \
    finestragrafica.ui \
    helppage.ui \
    mainwindow.ui \
    new_tree.ui \
    relazione2.ui \
    scegli_albero_gen.ui \
    scegli_documento.ui \
    scegli_persona.ui

RC_ICONS = genealogia.ico

# Default rules for deployment.
qnx: target.path = /tmp/$${TARGET}/bin
else: unix:!android: target.path = /opt/$${TARGET}/bin
!isEmpty(target.path): INSTALLS += target

RESOURCES += \
    risorse.qrc

# =====================================================================
# SEZIONE INTERNAZIONALIZZAZIONE (i18n)
# =====================================================================

# Definiamo i file .ts che lupdate e lrelease devono gestire
TRANSLATIONS += \
    translations/genedit_it.ts \
    translations/genedit_en.ts

# Ordiniamo a qmake di compilare automaticamente i file .qm ad ogni build
CONFIG += lrelease

# Opzionale ma consigliato: esegue anche lupdate in automatico
CONFIG += lupdate_impl