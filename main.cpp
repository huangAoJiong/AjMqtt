#include <QApplication>
#include <QFile>
#include <QIODevice>
#include <QIcon>

#include "ui/MainWindow.h"

/**
 * @brief 从资源文件加载应用样式表
 *
 * @return 读取到的样式表内容，失败则返回空字符串。
 */
static QString loadStyleSheet()
{
    QFile file(QStringLiteral(":/styles/src/ui/AjMqtt.qss"));
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text))
    {
        return QString();
    }

    return QString::fromUtf8(file.readAll());
}

/**
 * @brief 应用程序入口
 */
int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    app.setWindowIcon(QIcon(QStringLiteral(":/icons/assets/AjMqtt-icon.png")));
    app.setStyleSheet(loadStyleSheet());

    // 设置应用信息（用于 QSettings）
    app.setOrganizationName(QStringLiteral("AjMqtt"));
    app.setApplicationName(QStringLiteral("AjMqttTool"));

    MainWindow window;
    window.show();

    return app.exec();
}
