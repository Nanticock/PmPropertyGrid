#include "MainWindow.h"

#include <QApplication>
#include <QDir>
#include <QTimer>

QString artifactsDirPath()
{
    const QString result = qEnvironmentVariable("TEST_ARTIFACTS_DIR");
    QDir().mkpath(result);

    return result;
}

int main(int argc, char **argv)
{
    QApplication app(argc, argv);

    MainWindow mainWindow;
    mainWindow.show();

    QTimer::singleShot(500, &app,
                       [&app, &mainWindow]()
                       {
                           mainWindow.grab().save(artifactsDirPath() + "/" + app.applicationDisplayName() + "/window.png");
                           app.quit();
                       });

    return app.exec();
}
