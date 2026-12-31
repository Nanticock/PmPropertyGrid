#include "MainWindow.h"

#include <QApplication>
#include <QDir>
#include <QTimer>

int main(int argc, char **argv)
{
    qInfo() << "*** starting object property grid ***";

    QApplication app(argc, argv);

    MainWindow mainWindow;
    mainWindow.show();

    QTimer::singleShot(500, &app,
                       [&app, &mainWindow]()
                       {
                           const QString artifactsDir = app.applicationDirPath();
                           const QString artifactFileName = app.applicationDisplayName() + ".window.png";

                           const QString artifactFilePath = artifactsDir + "/" + artifactFileName;

                           const bool savingResult = mainWindow.grab().save(artifactFilePath);
                           qInfo() << "Saved artifact to:" << artifactFilePath << "Result:" << savingResult;

                           app.quit();
                       });

    return app.exec();
}
