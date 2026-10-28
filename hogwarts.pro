QT       += core gui widgets
CONFIG   += c++17
TARGET   = hogwarts-brewing
TEMPLATE = app

INCLUDEPATH += $$PWD/src

SOURCES += main.cpp \
    src/mainwindow.cpp \
    src/gamedata.cpp \
    src/pages/sortinghatpage.cpp \
    src/pages/titlepage.cpp \
    src/pages/introdialog.cpp \
    src/pages/sortingpage.cpp \
    src/pages/storypage.cpp \
    src/pages/brewingpage.cpp \
    src/pages/dialogpage.cpp

HEADERS += \
    src/mainwindow.h \
    src/gamedata.h \
    src/pages/sortinghatpage.h \
    src/pages/titlepage.h \
    src/pages/introdialog.h \
    src/pages/sortingpage.h \
    src/pages/storypage.h \
    src/pages/brewingpage.h \
    src/pages/dialogpage.h

RESOURCES += assets.qrc