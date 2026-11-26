#include <QApplication>
#include <QDir>
#include <QIcon>

#include "LaThemeManager.h"
#include "ui/MainWindow.h"

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    app.setWindowIcon(QIcon(QStringLiteral(":/icons/assets/AjMqtt-icon.png")));

    app.setOrganizationName(QStringLiteral("AjMqtt"));
    app.setApplicationName(QStringLiteral("AjMqttTool"));
    app.setApplicationVersion(QStringLiteral("5.0.0"));

    LA_THEME_REGISTER_CURRENT_APP();
    LA_THEME_SET_ROOT(QDir(QApplication::applicationDirPath()).filePath(QStringLiteral("themes")));

    MainWindow window;
    window.show();

    return app.exec();
}
