QT       += widgets core testlib mqtt

TEMPLATE  = app
TARGET    = AjMqttTests

CONFIG   += c++17
CONFIG   += warn_on
CONFIG   += testcase

# ── 工程头文件路径 ───────────────────────────────────────────────────
INCLUDEPATH += $$PWD/../src
INCLUDEPATH += $$PWD

# ── 测试源文件 ──────────────────────────────────────────────────────
SOURCES += \
    main.cpp \
    TestFilterEngine.cpp \
    TestProfileStore.cpp \
    TestMqttSessionAdapter.cpp \
    TestMessageLogWidget.cpp \
    TestPublishWidget.cpp \
    TestSubscribeWidget.cpp

# ── 被测试的源文件（测试需要链接的实际实现） ────────────────────────
SOURCES += \
    ../src/domain/IMqttSessionAdapter.cpp \
    ../src/domain/MessageRecord.cpp \
    ../src/config/ConnectionProfileStore.cpp \
    ../src/logging/MessageStore.cpp \
    ../src/logging/MessageFilterEngine.cpp \
    ../src/services/MqttSessionAdapter.cpp \
    ../src/services/MqttWorker.cpp \
    ../src/ui/MessageLogWidget.cpp \
    ../src/ui/PublishWidget.cpp \
    ../src/ui/SaveSubTopicDlg.cpp \
    ../src/ui/SubscribeWidget.cpp \
    ../src/ui/FilterWidget.cpp

FORMS += \
    ../src/ui/publishwidget.ui \
    ../src/ui/SaveSubTopicDlg.ui \
    ../src/ui/subscribewidget.ui \
    ../src/ui/filterwidget.ui \
    ../src/ui/messagelogwidget.ui

HEADERS += \
    TestFilterEngine.h \
    TestProfileStore.h \
    TestMqttSessionAdapter.h \
    TestMessageLogWidget.h \
    TestPublishWidget.h \
    TestSubscribeWidget.h \
    ../src/domain/IMqttSessionAdapter.h \
    ../src/config/ConnectionProfileStore.h \
    ../src/logging/MessageStore.h \
    ../src/services/MqttSessionAdapter.h \
    ../src/services/MqttWorker.h \
    ../src/ui/MessageLogWidget.h \
    ../src/ui/PublishWidget.h \
    ../src/ui/SaveSubTopicDlg.h \
    ../src/ui/SubscribeWidget.h \
    ../src/ui/FilterWidget.h
