#include "manager.h"
#include "../tests/fixture.h"
#include <sailfishapp.h>
#include <QGuiApplication>
#include <QQuickView>
#include <QQuickItem>
#include <QQmlContext>
#include <QQmlComponent>
#include <QMouseEvent>
#include <QDir>
#include <QTimer>
#include <QDebug>
#include <QThreadPool>

static void wait(int ms)
{
    QEventLoop loop;
    QTimer::singleShot(ms, &loop, SLOT(quit()));
    loop.exec();
}

static QQuickItem *find(QQuickItem *item, const QString &name)
{
    if (!item || !item->isVisible()) return nullptr;
    if (item->objectName() == name) return item;
    for (auto child : item->childItems())
        if (auto match = find(child, name)) return match;
    return nullptr;
}

struct Walk {
    QQuickView &view;
    Manager &manager;
    QQuickItem *root = nullptr;
    int failures = 0, shots = 0, icons = 0, labels = 0;

    void check(bool ok, const QString &what)
    {
        if (!ok) {
            qWarning() << "QA FAIL" << what;
            ++failures;
        }
    }

    void ready()
    {
        for (int i = 0; i < 100; ++i) {
            wait(100);
            if (!manager.state().value("busy").toBool() && (root = find(view.rootObject(), "main"))) {
                wait(250);
                check(!manager.state().contains("error"), "Backend error");
                return;
            }
        }
        throw QString("Page or backend timed out");
    }

    QQuickItem *get(QString name)
    {
        auto item = find(root, name);
        if (!item) throw "Missing item " + name;
        return item;
    }

    void tap(QString name)
    {
        auto item = get(name);
        QPointF p = item->mapToScene(item->boundingRect().center());
        if (!view.contentItem()->boundingRect().contains(p)) throw "Offscreen " + name;
        QMouseEvent down(QEvent::MouseButtonPress, p, Qt::LeftButton, Qt::LeftButton, Qt::NoModifier);
        QMouseEvent up(QEvent::MouseButtonRelease, p, Qt::LeftButton, Qt::NoButton, Qt::NoModifier);
        QCoreApplication::sendEvent(&view, &down);
        QCoreApplication::sendEvent(&view, &up);
        ready();
    }

    void inspect(QQuickItem *item)
    {
        if (!item->isVisible() || item->opacity() < 0.01) return;
        auto rect = item->mapRectToItem(root, item->boundingRect());
        if (!root->boundingRect().intersects(rect)) return;
        if (item->objectName() == "appIcon" && item->property("status").toInt() == 1) ++icons;
        auto text = item->property("text").toString();
        if (!text.isEmpty()) {
            ++labels;
            check(!text.contains("undefined") && !text.contains("NaN") &&
                  !text.contains(QChar::ReplacementCharacter), "Bad text in " + item->objectName());
            check(rect.left() >= -1 && rect.right() <= root->width()+1, "Horizontal overflow");
            if (item->parentItem() && (item->parentItem()->property("label").isValid() ||
                item->parentItem()->property("options").isValid() ||
                item->parentItem()->objectName().startsWith("tab-")))
                check(item->implicitWidth() <= item->parentItem()->width()+1, "Truncated action " + text);
        }
        for (auto child : item->childItems()) inspect(child);
    }

    void capture(QString name)
    {
        labels = icons = 0;
        inspect(root);
        check(labels >= 4, "Missing labels");
        auto image = view.grabWindow();
        bool varied = false;
        for (int y = 0; y < image.height() && !varied; y += 12)
            for (int x = 0; x < image.width(); x += 12)
                if (image.pixel(x, y) != image.pixel(0, 0)) { varied = true; break; }
        check(varied, "Blank image " + name);
        check(!image.isNull() && image.save(name + ".png"), "Failed capture " + name);
        qInfo() << "QA CAPTURE" << name << image.size() << "labels" << labels << "icons" << icons;
        ++shots;
    }

    void cover()
    {
        QQmlComponent component(view.engine(), QUrl::fromLocalFile(
            QDir::current().absoluteFilePath("qml/CoverSummary.qml")));
        QScopedPointer<QObject> object(component.create());
        auto item = qobject_cast<QQuickItem *>(object.data());
        if (!item) throw QString("Cover failed to load");
        item->setParentItem(root);
        item->setSize(QSizeF(root->width()*0.4, root->width()*0.65));
        wait(150);
        labels = 0;
        inspect(item);
        check(labels == 2, "Cover text");
        for (auto line : item->childItems().first()->childItems())
            check(item->boundingRect().contains(line->mapRectToItem(item, line->boundingRect())),
                  "Cover overflow");
        qInfo() << "QA COVER labels" << labels;
    }

    void run(bool demo)
    {
        ready();
        if (demo) {
            get("search")->setProperty("text", "zzz");
            ready();
            check(!find(root, "row-CameraApp"), "Empty search");
            capture("empty");
            get("search")->setProperty("text", "");
            ready();
            tap("row-Legacy");
            check(!manager.state().value("editable").toBool() &&
                  manager.state().contains("granted"), "Compatibility read-only");
            capture("compatibility");
            tap("back");
            tap("row-Unsandboxed");
            check(!manager.state().value("editable").toBool(), "Unsandboxed read-only");
            capture("unsandboxed");
            tap("back");
            tap("row-CameraApp");
            tap("row-Location");
            check(manager.state().value("dirty").toBool(), "Draft");
            capture("draft");
            tap("apply");
            check(manager.state().contains("undo"), "Save");
            capture("saved");
            tap("undo");
            tap("apply");
            check(!manager.state().value("granted").toStringList().contains("Location"), "Restore");
            cover();
            return;
        }
        capture("apps");
        check(icons > 0, "No launcher icons");
        tap("tab-1");
        capture("permissions");
        tap("sort");
        capture("sort");
        tap("sort-2");
        check(root->property("order").toInt() == 2, "Risk sort");
        tap("scope");
        tap("scope-1");
        check(root->property("scope").toInt() == 1, "Grant filter");
        capture("granted");
        tap("tab-2");
        check(root->property("tab").toInt() == 2, "Risk view");
        capture("risk");
        tap("tab-1");
        get("search")->setProperty("text", "camera");
        ready();
        capture("search");
        tap("row-Camera");
        check(root->property("filter") == "Camera", "Drill down");
        capture("matches");
        tap("back");
        check(get("search")->property("text") == "camera", "Search restored");
        tap("tab-0");
        get("search")->setProperty("text", "sailjail-manager");
        ready();
        tap("row-sailjail-manager");
        check(manager.state().value("id") == "sailjail-manager", "Details");
        capture("detail");
        cover();
    }
};

int main(int argc, char **argv)
{
    QScopedPointer<QGuiApplication> app(SailfishApp::application(argc, argv));
    bool demo = app->arguments().contains("--fixture");
    Fixture fixture;
    Call readOnly = [](QString method, QVariantList args) -> QVariant {
        if (!method.startsWith("Get")) throw QString("Writes forbidden in QA");
        return systemCall(method, args);
    };
    Manager manager(demo ? fixture.backend() : readOnly, demo);
    QScopedPointer<QQuickView> view(SailfishApp::createView());
    view->rootContext()->setContextProperty("manager", &manager);
    view->setSource(QUrl::fromLocalFile(QDir::current().absoluteFilePath("qml/Phone.qml")));
    if (view->status() == QQuickView::Error) return 2;
    view->showFullScreen();
    Walk walk{*view, manager};
    try { walk.run(demo); }
    catch (const QString &e) { walk.check(false, e); }
    QThreadPool::globalInstance()->waitForDone();
    qInfo() << "QA SUMMARY shots" << walk.shots << "failures" << walk.failures;
    return walk.failures ? 1 : 0;
}
