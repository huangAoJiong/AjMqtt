QT       += widgets core network

TEMPLATE  = app
TARGET    = AjMqtt
VERSION   = 5.0.0

include(../../project.pri)

CONFIG   += c++17
CONFIG   += warn_on
CONFIG   -= app_bundle
DEFINES  += QT_MQTT_EMBEDDED

DESTDIR = $$PROJECT_APP_PATH

# ── 工程头文件路径 ───────────────────────────────────────────────────
INCLUDEPATH += $$PWD/src
INCLUDEPATH += $$PWD/src/network
INCLUDEPATH += $$PROJECT_SOURCE_TREE/dlls/LaThemeManager
INCLUDEPATH += $$[QT_INSTALL_HEADERS]/QtCore/$$[QT_VERSION]
INCLUDEPATH += $$[QT_INSTALL_HEADERS]/QtCore/$$[QT_VERSION]/QtCore
# ── UI / 资源文件 ───────────────────────────────────────────────────
FORMS += \
    src/ui/SaveSubTopicDlg.ui \
    src/ui/MainWindow.ui \
    src/ui/ConnectionEditDialog.ui \
    src/ui/PublishWidget.ui \
    src/ui/SubscribeWidget.ui \
    src/ui/FilterWidget.ui \
    src/ui/MessageLogWidget.ui

RESOURCES += AjMqtt.qrc

win32:RC_ICONS = assets/AjMqtt.ico

LIBS += -L$$PROJECT_BIN_PATH -lLaThemeManager

win32 {
    THEME_SOURCE = $$shell_path($$_PRO_FILE_PWD_/themes)
    THEME_TARGET = $$shell_path($$DESTDIR/themes)
    QMAKE_POST_LINK += xcopy /E /I /Y "$$THEME_SOURCE" "$$THEME_TARGET"
}

# ── 源文件 ───────────────────────────────────────────────────────────
SOURCES += \
    main.cpp \
    src/domain/IMqttSessionAdapter.cpp \
    src/domain/MessageRecord.cpp \
    src/config/ConnectionProfileStore.cpp \
    src/logging/BackgroundLogWriter.cpp \
    src/logging/MessageStore.cpp \
    src/logging/MessageFilterEngine.cpp \
    src/network/qmqttauthenticationproperties.cpp \
    src/network/qmqttclient.cpp \
    src/network/qmqttconnection.cpp \
    src/network/qmqttconnectionproperties.cpp \
    src/network/qmqttcontrolpacket.cpp \
    src/network/qmqttmessage.cpp \
    src/network/qmqttpublishproperties.cpp \
    src/network/qmqttsubscription.cpp \
    src/network/qmqttsubscriptionproperties.cpp \
    src/network/qmqtttopicfilter.cpp \
    src/network/qmqtttopicname.cpp \
    src/network/qmqtttype.cpp \
    src/services/MqttSessionAdapter.cpp \
    src/services/MqttWorker.cpp \
    src/ui/MainWindow.cpp \
    src/ui/ConnectionEditDialog.cpp \
    src/ui/PublishWidget.cpp \
    src/ui/SaveSubTopicDlg.cpp \
    src/ui/SubscribeWidget.cpp \
    src/ui/MessageLogWidget.cpp \
    src/ui/FilterWidget.cpp

HEADERS += \
    src/domain/ConnectionProfile.h \
    src/domain/MessageRecord.h \
    src/domain/FilterRule.h \
    src/domain/MqttError.h \
    src/domain/IMqttSessionAdapter.h \
    src/config/ConfigConstants.h \
    src/config/ConnectionProfileStore.h \
    src/logging/BackgroundLogWriter.h \
    src/logging/MessageStore.h \
    src/logging/MessageFilterEngine.h \
    src/network/qmqttauthenticationproperties.h \
    src/network/qmqttclient.h \
    src/network/qmqttclient_p.h \
    src/network/qmqttconnection_p.h \
    src/network/qmqttconnectionproperties.h \
    src/network/qmqttconnectionproperties_p.h \
    src/network/qmqttcontrolpacket_p.h \
    src/network/qmqttglobal.h \
    src/network/qmqttmessage.h \
    src/network/qmqttmessage_p.h \
    src/network/qmqttpublishproperties.h \
    src/network/qmqttpublishproperties_p.h \
    src/network/qmqttsubscription.h \
    src/network/qmqttsubscription_p.h \
    src/network/qmqttsubscriptionproperties.h \
    src/network/qmqtttopicfilter.h \
    src/network/qmqtttopicname.h \
    src/network/qmqtttype.h \
    src/network/qtmqttversion.h \
    src/services/MqttSessionAdapter.h \
    src/services/MqttWorker.h \
    src/ui/MainWindow.h \
    src/ui/ConnectionEditDialog.h \
    src/ui/PublishWidget.h \
    src/ui/SaveSubTopicDlg.h \
    src/ui/SubscribeWidget.h \
    src/ui/MessageLogWidget.h \
    src/ui/FilterWidget.h
