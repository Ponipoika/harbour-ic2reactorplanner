#ifdef QT_QML_DEBUG
#include <QtQuick>
#endif

#include <QCoreApplication>
#include <QGuiApplication>
#include <QQmlContext>
#include <QQuickView>
#include <QScopedPointer>
#include <sailfishapp.h>

#include "core/reactorbridge.h"

int main(int argc, char *argv[])
{
    QScopedPointer<QGuiApplication> app(SailfishApp::application(argc, argv));
    QCoreApplication::setOrganizationName(QStringLiteral("fi.ponipoika"));
    QCoreApplication::setApplicationName(QStringLiteral("harbour-ic2reactorplanner"));
    QScopedPointer<QQuickView> view(SailfishApp::createView());

    ReactorBridge bridge;
    view->rootContext()->setContextProperty("reactorBridge", &bridge);

    view->setSource(SailfishApp::pathToMainQml());
    view->show();
    return app->exec();
}
