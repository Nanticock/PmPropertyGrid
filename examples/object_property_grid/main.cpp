#include "MainWindow.h"

#include <QApplication>
#include <QDir>
#include <QFontDatabase>
#include <QTimer>

void setDefaultFont()
{
    const QString fontName = "Fira Code";
    const QStringList fonts = {
        ":/firacode_regular",  //
        ":/firacode_light",    //
        ":/firacode_medium",   //
        ":/firacode_retina",   //
        ":/firacode_semibold", //
    };

    for (const QString &font : fonts)
    {
        if (QFontDatabase::addApplicationFont(font) < 0)
            qFatal("Failed to load font: %s", qPrintable(font));
    }

    QFont font(fontName);
    font.setPointSize(10);

    QGuiApplication::setFont(font);
}

QString artifactName()
{
    // OS
#if defined(Q_OS_WIN)
    constexpr char OS[] = "windows";
#elif defined(Q_OS_MACOS)
    constexpr char OS[] = "macos";
#elif defined(Q_OS_LINUX)
    constexpr char OS[] = "linux";
#else
    constexpr char OS[] = "unknown";
#endif

    // Compiler
#if defined(Q_CC_GNU)
    constexpr char COMPILER[] = "gcc";
#elif defined(Q_CC_MSVC)
    constexpr char COMPILER[] = "msvc";
#elif defined(Q_CC_CLANG)
    constexpr char COMPILER[] = "clang";
#else
    constexpr char COMPILER[] = "unknown";
#endif

    return QString("%1-%2-qt%3").arg(OS, COMPILER, qVersion());
}

int main(int argc, char **argv)
{
    QApplication app(argc, argv);
    setDefaultFont();

    MainWindow mainWindow;
    mainWindow.show();

    QTimer::singleShot(500, &app,
                       [&app, &mainWindow]()
                       {
                           const QString artifactFileName = app.applicationDisplayName() + artifactName() + ".png";

                           const bool savingResult = mainWindow.grab().save(artifactFileName);
                           qInfo() << "Saved artifact to:" << artifactFileName << "Result:" << savingResult;

                           app.quit();
                       });

    return app.exec();
}
