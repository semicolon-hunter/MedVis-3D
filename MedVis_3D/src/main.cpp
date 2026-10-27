#include "ui/headers/mainwindow.h"
#include <QApplication>
#include <QLocale>
#include <QTranslator>
#include <QWindow>

#include "../src/Vulkan/headers/vulkancontext.h"

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);

    QTranslator translator;
    const QStringList uiLanguages = QLocale::system().uiLanguages();
    for (const QString &locale : uiLanguages) {
        const QString baseName = "MedVis_3D_" + QLocale(locale).name();
        if (translator.load(":/i18n/" + baseName)) {
            app.installTranslator(&translator);
            break;
        }
    }

    try
    {
        MainWindow window;
        window.show();
        app.processEvents();

        window.initializeVulkan();
        window.startRendererLoop();

        return app.exec();

    }
    catch (const std::exception& e)
    {
        qCritical() << "EXCEPTION:" << e.what();
        return -1;
    }
    catch (...)
    {
        qCritical() << "UNKNOWN EXCEPTION";
        return -1;
    }
    return app.exec();
}
