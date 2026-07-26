QT       += widgets core
QT       += mqtt

TEMPLATE  = app
TARGET    = AjMqtt

include(project.pri)

CONFIG   += c++17
CONFIG   += warn_on
CONFIG   -= app_bundle

DESTDIR = $$PROJECT_APP_PATH

# ── 工程头文件路径 ───────────────────────────────────────────────────
INCLUDEPATH += $$PWD/src

# ── UI / 资源文件 ───────────────────────────────────────────────────
FORMS += \
    src/ui/SaveSubTopicDlg.ui \
    src/ui/mainwindow.ui \
    src/ui/connectioneditdialog.ui \
    src/ui/publishwidget.ui \
    src/ui/subscribewidget.ui \
    src/ui/filterwidget.ui \
    src/ui/messagelogwidget.ui

RESOURCES += AjMqtt.qrc

win32:RC_ICONS = assets/AjMqtt.ico

# ── 源文件 ───────────────────────────────────────────────────────────
SOURCES += \
    main.cpp \
    src/domain/IMqttSessionAdapter.cpp \
    src/domain/MessageRecord.cpp \
    src/config/ConnectionProfileStore.cpp \
    src/logging/MessageStore.cpp \
    src/logging/MessageFilterEngine.cpp \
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
    src/logging/MessageStore.h \
    src/logging/MessageFilterEngine.h \
    src/services/MqttSessionAdapter.h \
    src/services/MqttWorker.h \
    src/ui/MainWindow.h \
    src/ui/ConnectionEditDialog.h \
    src/ui/PublishWidget.h \
    src/ui/SaveSubTopicDlg.h \
    src/ui/SubscribeWidget.h \
    src/ui/MessageLogWidget.h \
    src/ui/FilterWidget.h
