
QT       += core gui

greaterThan(QT_MAJOR_VERSION, 4): QT += widgets

TARGET = PhotoAlbum
TEMPLATE = app

DEFINES += QT_DEPRECATED_WARNINGS

CONFIG += c++11

SOURCES += \
        main.cpp \
        user.cpp \
        mainwindow.cpp \
        tag.cpp \
        photo.cpp \
        album.cpp \
        logindialog.cpp \
        searchbydescription.cpp \
        searchbytag.cpp \
        searchbydate.cpp \
        searchdialog.cpp \
        timelinedialog.cpp

HEADERS += \
        mainwindow.h \
        user.h \
        tag.h \
        photo.h \
        album.h \
        logindialog.h \
        searchstrategy.h \
        searchbydescription.h \
        searchbytag.h \
        searchbydate.h \
        searchdialog.h \
        timelinedialog.h

FORMS += \
        mainwindow.ui \
        searchdialog.ui

# Default rules for deployment.
qnx: target.path = /tmp/$${TARGET}/bin
else: unix:!android: target.path = /opt/$${TARGET}/bin
!isEmpty(target.path): INSTALLS += target
