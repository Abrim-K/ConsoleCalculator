QT -= gui
QT += core

CONFIG += c++17 cmdline
CONFIG -= app_bundle

TARGET = ConsoleCalculator
TEMPLATE = app

SOURCES += \
        calculator.cpp \
        main.cpp \
        parser.cpp

HEADERS += \
        calculator.h \
        parser.h

DISTFILES += \
    .gitignore \
    README.md