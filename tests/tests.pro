QT       += widgets core network testlib

TEMPLATE  = app
TARGET    = AjMqttTests

CONFIG   += c++17
CONFIG   += warn_on
CONFIG   += testcase
DEFINES  += QT_MQTT_EMBEDDED

# ── 工程头文件路径 ───────────────────────────────────────────────────
INCLUDEPATH += $$PWD/../src
INCLUDEPATH += $$PWD/../src/network
INCLUDEPATH += $$PWD/../src/network/5.12.8/QtMqtt/private
INCLUDEPATH += $$[QT_INSTALL_HEADERS]/QtCore/$$[QT_VERSION]
INCLUDEPATH += $$[QT_INSTALL_HEADERS]/QtCore/$$[QT_VERSION]/QtCore
INCLUDEPATH += $$PWD

# ── 测试源文件 ──────────────────────────────────────────────────────
SOURCES += \
    main.cpp \
    TestFilterEngine.cpp \
    TestProfileStore.cpp \
    TestMqttSessionAdapter.cpp \
    TestBackgroundLogWriter.cpp \
    TestMessageLogWidget.cpp \
    TestPublishWidget.cpp \
    TestSubscribeWidget.cpp

# ── 被测试的源文件（测试需要链接的实际实现） ────────────────────────
SOURCES += \
    ../src/domain/IMqttSessionAdapter.cpp \
    ../src/domain/MessageRecord.cpp \
    ../src/config/ConnectionProfileStore.cpp \
    ../src/logging/BackgroundLogWriter.cpp \
    ../src/logging/MessageStore.cpp \
    ../src/logging/MessageFilterEngine.cpp \
    ../src/network/qmqttauthenticationproperties.cpp \
    ../src/network/qmqttclient.cpp \
    ../src/network/qmqttconnection.cpp \
    ../src/network/qmqttconnectionproperties.cpp \
    ../src/network/qmqttcontrolpacket.cpp \
    ../src/network/qmqttmessage.cpp \
    ../src/network/qmqttpublishproperties.cpp \
    ../src/network/qmqttsubscription.cpp \
    ../src/network/qmqttsubscriptionproperties.cpp \
    ../src/network/qmqtttopicfilter.cpp \
    ../src/network/qmqtttopicname.cpp \
    ../src/network/qmqtttype.cpp \
    ../src/services/MqttSessionAdapter.cpp \
    ../src/services/MqttWorker.cpp \
    ../src/ui/MessageLogWidget.cpp \
    ../src/ui/PublishWidget.cpp \
    ../src/ui/SaveSubTopicDlg.cpp \
    ../src/ui/SubscribeWidget.cpp \
    ../src/ui/FilterWidget.cpp

FORMS += \
    ../src/ui/PublishWidget.ui \
    ../src/ui/SaveSubTopicDlg.ui \
    ../src/ui/SubscribeWidget.ui \
    ../src/ui/FilterWidget.ui \
    ../src/ui/MessageLogWidget.ui

HEADERS += \
    TestFilterEngine.h \
    TestProfileStore.h \
    TestMqttSessionAdapter.h \
    TestBackgroundLogWriter.h \
    TestMessageLogWidget.h \
    TestPublishWidget.h \
    TestSubscribeWidget.h \
    ../src/domain/IMqttSessionAdapter.h \
    ../src/config/ConnectionProfileStore.h \
    ../src/logging/BackgroundLogWriter.h \
    ../src/logging/MessageStore.h \
    ../src/network/qmqttauthenticationproperties.h \
    ../src/network/qmqttclient.h \
    ../src/network/qmqttclient_p.h \
    ../src/network/qmqttconnection_p.h \
    ../src/network/qmqttconnectionproperties.h \
    ../src/network/qmqttconnectionproperties_p.h \
    ../src/network/qmqttcontrolpacket_p.h \
    ../src/network/qmqttglobal.h \
    ../src/network/qmqttmessage.h \
    ../src/network/qmqttmessage_p.h \
    ../src/network/qmqttpublishproperties.h \
    ../src/network/qmqttpublishproperties_p.h \
    ../src/network/qmqttsubscription.h \
    ../src/network/qmqttsubscription_p.h \
    ../src/network/qmqttsubscriptionproperties.h \
    ../src/network/qmqtttopicfilter.h \
    ../src/network/qmqtttopicname.h \
    ../src/network/qmqtttype.h \
    ../src/network/qtmqttversion.h \
    ../src/services/MqttSessionAdapter.h \
    ../src/services/MqttWorker.h \
    ../src/ui/MessageLogWidget.h \
    ../src/ui/PublishWidget.h \
    ../src/ui/SaveSubTopicDlg.h \
    ../src/ui/SubscribeWidget.h \
    ../src/ui/FilterWidget.h
