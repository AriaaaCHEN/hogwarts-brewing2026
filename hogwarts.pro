
QT       += core gui widgets network

CONFIG   += c++17

TARGET   = hogwarts-brewing
TEMPLATE = app

INCLUDEPATH += $$PWD/src

msvc:QMAKE_CXXFLAGS += -utf-8

win32: LIBS += -lwinhttp

SOURCES += \
    main.cpp \
    src/arkclient.cpp \
    src/mainwindow.cpp \
    src/gamedata.cpp \
    src/pages/chatdialog.cpp \
    src/pages/chatlistpage.cpp \
    src/pages/menudialog.cpp \
    src/pages/sortinghatpage.cpp \
    src/pages/taskdialog.cpp \
    src/pages/titlepage.cpp \
    src/pages/introdialog.cpp \
    src/pages/sortingpage.cpp \
    src/pages/storypage.cpp \
    src/pages/brewingpage.cpp \
    src/pages/dialogpage.cpp

HEADERS += \
    src/arkclient.h \
    src/mainwindow.h \
    src/gamedata.h \
    src/pages/chatdialog.h \
    src/pages/chatlistpage.h \
    src/pages/menudialog.h \
    src/pages/sortinghatpage.h \
    src/pages/taskdialog.h \
    src/pages/titlepage.h \
    src/pages/introdialog.h \
    src/pages/sortingpage.h \
    src/pages/storypage.h \
    src/pages/brewingpage.h \
    src/pages/dialogpage.h

RESOURCES += assets.qrc
