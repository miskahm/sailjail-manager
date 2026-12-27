#include "activity.h"
#include "manager.h"
#include <QGuiApplication>
#include <QQmlContext>
#include <QQuickView>
#include <QThreadPool>
#ifdef PHONE
#include <sailfishapp.h>
#else
#include "../tests/fixture.h"
#endif

int main(int argc, char **argv)
{
#ifdef PHONE
    QScopedPointer<QGuiApplication> app(SailfishApp::application(argc, argv));
    Manager manager(systemCall, true);
    Activity activity;
    QScopedPointer<QQuickView> view(SailfishApp::createView());
    const QString file = "Phone";
#else
    QScopedPointer<QGuiApplication> app(new QGuiApplication(argc, argv));
    Fixture fixture;
    Manager manager(fixture.backend(), true);
    Activity activity(true);
    QScopedPointer<QQuickView> view(new QQuickView);
    view->setTitle("SailJail Manager · Demo");
    view->resize(390, 780);
    view->setResizeMode(QQuickView::SizeRootObjectToView);
    const QString file = "Main";
#endif
    view->rootContext()->setContextProperty("manager", &manager);
    view->rootContext()->setContextProperty("activity", &activity);
    view->setSource(QUrl("qrc:/qml/" + file + ".qml"));
    if (view->status() == QQuickView::Error) return 1;
#ifdef PHONE
    view->showFullScreen();
#else
    view->show();
#endif
    int status = app->exec();
    QThreadPool::globalInstance()->waitForDone();
    return status;
}
