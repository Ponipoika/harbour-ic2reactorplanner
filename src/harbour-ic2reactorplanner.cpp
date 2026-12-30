#ifdef QT_QML_DEBUG
#include <QtQuick>
#endif

#include <QCoreApplication>
#include <QGuiApplication>
#include <QQmlContext>
#include <QQmlEngine>
#include <QQuickView>
#include <QScopedPointer>
#include <QTimer>
#include <QTranslator>
#include <sailfishapp.h>

#include "core/reactorbridge.h"

int main(int argc, char *argv[])
{
    QScopedPointer<QGuiApplication> app(SailfishApp::application(argc, argv));
    QCoreApplication::setOrganizationName(QStringLiteral("fi.ponipoika"));
    QCoreApplication::setApplicationName(QStringLiteral("harbour-ic2reactorplanner"));
    QScopedPointer<QQuickView> view(SailfishApp::createView());

    ReactorBridge bridge;
    QTranslator translator;
    const QString translationDir = SailfishApp::pathTo("translations").toLocalFile();
    auto applyLanguage = [&](const QString &languageCode) {
        app->removeTranslator(&translator);
        const QString code = languageCode.isEmpty() ? QStringLiteral("en_US") : languageCode;
        bool loaded = translator.load(QString("harbour-ic2reactorplanner-%1").arg(code), translationDir);
        if (!loaded && code != QStringLiteral("en_US")) {
            loaded = translator.load(QStringLiteral("harbour-ic2reactorplanner-en_US"), translationDir);
        }
        if (loaded) app->installTranslator(&translator);
    };
    applyLanguage(bridge.effectiveLanguage());
    bridge.retranslate();

    QQuickView *viewPtr = view.data();
    QObject::connect(&bridge, &ReactorBridge::languageChanged, viewPtr,
                     [&bridge, &translator, viewPtr, translationDir, applyLanguage]() {
        applyLanguage(bridge.effectiveLanguage());
        bridge.retranslate();
        QTimer::singleShot(0, viewPtr, [viewPtr]() {
            if (viewPtr->engine()) viewPtr->engine()->clearComponentCache();
            viewPtr->setSource(SailfishApp::pathToMainQml());
            viewPtr->show();
        });
    });

    view->rootContext()->setContextProperty("reactorBridge", &bridge);

    view->setSource(SailfishApp::pathToMainQml());
    view->show();
    return app->exec();
}
