QT       += core gui widgets printsupport

greaterThan(QT_MAJOR_VERSION, 4): QT += widgets

CONFIG += c++17
CONFIG += opengles2

# You can make your code fail to compile if it uses deprecated APIs.
# In order to do so, uncomment the following line.
DEFINES += QT_DISABLE_DEPRECATED_BEFORE=0x060000    # disables all the APIs deprecated before Qt 6.0.0


SOURCES += \
    main.cpp \
    mainwindow.cpp \
    filemanager.cpp \
    jisencoding.cpp \
    paragraph.cpp \
    position.cpp \
    japanesetextedit.cpp \
    kanainput.cpp \
    dictionary.cpp \
    candidatewindow.cpp \
    undostack.cpp \
    edictdictionary.cpp \
    jistable.cpp \
    kanjiinfo.cpp \
    kanjinfodata.cpp \
    kanjicountdialog.cpp \
    findreplacedialog.cpp \
    dictionarylookup.cpp \
    dictionariesdialog.cpp \
    wnndict.cpp \
    moreinfodialog.cpp \
    radicallookup.cpp \
    kanjibar.cpp \
    optionsdialog.cpp \
    languagemanager.cpp

HEADERS += \
    mainwindow.h \
    filemanager.h \
    jisencoding.h \
    paragraph.h \
    position.h \
    japanesetextedit.h \
    kanainput.h \
    kanjidict.h \
    dictionary.h \
    candidatewindow.h \
    undostack.h \
    edictdictionary.h \
    jistable.h \
    kanjiinfo.h \
    kanjinfodata.h \
    kanjicountdialog.h \
    findreplacedialog.h \
    dictionarylookup.h \
    dictionariesdialog.h \
    wnndict.h \
    moreinfodialog.h \
    radicallookup.h \
    kanjibar.h \
    optionsdialog.h \
    languagemanager.h

RESOURCES += \
    resources.qrc

TRANSLATIONS += \
    translations/jwpqt_es_MX.ts

FORMS += \
    mainwindow.ui

# Default rules for deployment.
qnx: target.path = /tmp/$${TARGET}/bin
else: unix:!android: target.path = /opt/$${TARGET}/bin
!isEmpty(target.path): INSTALLS += target

TARGET = JWPQt
TEMPLATE = app

# Fix OpenGL library linking on Linux
unix:!mac {
    QMAKE_LIBS_OPENGL = /usr/lib/x86_64-linux-gnu/libGL.so.1
    LIBS -= -lGL
    LIBS += /usr/lib/x86_64-linux-gnu/libGL.so.1
}
