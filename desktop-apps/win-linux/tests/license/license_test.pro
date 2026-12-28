# Kiem thu phan kich hoat cua Revotek Office, chay rieng khong can CEF.
QT += widgets testlib
CONFIG += c++17 console
CONFIG -= debug_and_release app_bundle
TARGET = license_test
SRC = $$PWD/../../src/license
CORE = $$PWD/../../../../core/Common/3dParty/openssl/build/win_64
INCLUDEPATH += $$SRC $$CORE/include
HEADERS += $$SRC/clicense.h $$SRC/license_text.h $$SRC/cactivationdialog.h
SOURCES += main.cpp $$SRC/clicense.cpp $$SRC/license_text.cpp $$SRC/clicenseclient_win.cpp $$SRC/cactivationdialog.cpp
RESOURCES += license_test.qrc
LIBS += $$CORE/lib/libcrypto.lib -lwinhttp -lcrypt32 -lws2_32 -ladvapi32 -luser32
