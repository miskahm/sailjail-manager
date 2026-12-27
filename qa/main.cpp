#include "observations.h"
#include <QTcpServer>
#include <QTcpSocket>
#include <QNetworkInterface>
#include "activity.h"
#include "manager.h"
#include "gallery.h"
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
                wait(400);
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
        if (name == "back") {
            check(QMetaObject::invokeMethod(root, "goBack"), "Native page back");
            wait(400);
            ready();
            return;
        }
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
        const bool headerOnly = name == "unsandboxed" || name == "detail";
        check(labels >= (headerOnly ? 3 : 4), "Missing labels");
        auto image = view.grabWindow();
        // Capture the active page only for publication, excluding the compositor strip.
        if (name.startsWith("gallery-") && !image.isNull()) {
            auto bounds = root->mapRectToScene(root->boundingRect()).toAlignedRect();
            image = image.copy(bounds.intersected(image.rect()));
        }
        bool varied = false;
        for (int y = 0; y < image.height() && !varied; y += 12)
            for (int x = 0; x < image.width(); x += 12)
                if (image.pixel(x, y) != image.pixel(0, 0)) { varied = true; break; }
        check(varied, "Blank image " + name);
        check(!image.isNull() && image.save(name + ".png"), "Failed capture " + name);
        qInfo() << "QA CAPTURE" << name << image.size() << "labels" << labels << "icons" << icons;
        ++shots;
    }

    void coverAction(QString icon)
    {
        auto cover = view.rootObject()->property("_coverObject").value<QObject*>();
        if (!cover) throw QString("No Silica cover object");
        for (auto action : cover->findChildren<QObject*>()) {
            if (!action->property("iconSource").toString().endsWith("icon-cover-" + icon)) continue;
            check(QMetaObject::invokeMethod(action, "triggered"), "Trigger action " + icon);
            ready();
            qInfo() << "QA COVER action" << icon;
            return;
        }
        throw "Missing cover action " + icon;
    }

    void descriptors()
    {
        QTemporaryDir home;
        if (!home.isValid() || !QDir(home.path()).mkdir("Documents")) throw QString("Temporary home");
        QFile document(home.path()+"/Documents/example");
        if (!document.open(QIODevice::WriteOnly)) throw QString("Temporary document");
        QTcpServer server;
        QTcpSocket socket;
        // Connect only to this device, with no external traffic or payload.
        for (const auto &ip : QNetworkInterface::allAddresses()) {
            if (ip.protocol() != QAbstractSocket::IPv4Protocol || ip.isLoopback()) continue;
            if (server.listen(ip, 0)) break;
        }
        if (!server.isListening()) throw QString("No device IPv4 address");
        socket.connectToHost(server.serverAddress(), server.serverPort());
        if (!socket.waitForConnected(2000)) throw QString("Local test socket");
        auto events = Observations::inspect(QCoreApplication::applicationPid(), QFile::encodeName(home.path()));
        check(events.contains("Internet") && events.contains("Documents"), "TCP and document observations");
        qInfo() << "QA descriptor checks" << events.contains("Internet") << events.contains("Documents");
    }

    void cover(int expected = 3)
    {
        QQmlComponent component(view.engine(), QUrl::fromLocalFile(
            QDir::current().absoluteFilePath("qml/CoverSummary.qml")));
        QScopedPointer<QObject> object(component.create());
        auto item = qobject_cast<QQuickItem *>(object.data());
        if (!item) throw QString("Cover failed to load");
        item->setParentItem(root);
        item->setSize(QSizeF(root->width()*0.4, root->width()*0.48));
        wait(150);
        labels = 0;
        inspect(item);
        check(labels == expected, "Cover text");
        for (auto line : item->childItems().first()->childItems())
            check(!line->isVisible() || item->boundingRect().contains(line->mapRectToItem(item, line->boundingRect())),
                  "Cover overflow");
        qInfo() << "QA COVER labels" << labels;
    }

    void waitForApply()
    {
        tap("apply");
        check(get("remorse")->property("active").toBool(), "Undo countdown");
        for (int i = 0; i < 80 && manager.state().value("dirty").toBool(); ++i)
            wait(100);
        ready();
        check(!manager.state().value("dirty").toBool(), "Countdown finished");
    }

    void gallery()
    {
        ready();
        capture("gallery-apps");
        check(icons >= 6, "Gallery icons");
        tap("tab-1");
        capture("gallery-permissions");
        tap("tab-2");
        capture("gallery-risk");
        tap("tab-0");
        tap("row-harbour-advanced-camera");
        tap("row-Location");
        check(manager.state().value("dirty").toBool(), "Gallery draft");
        capture("gallery-review");
        tap("apply");
        capture("gallery-undo");
        tap("remorse");
        check(!manager.state().value("dirty").toBool(), "Cancel preview");
        tap("back");
        tap("history");
        tap("monitor");
        tap("extended");
        capture("gallery-activity");
        tap("back");
        tap("row-CameraApp");
        capture("gallery-observations");
    }

    void run(bool demo)
    {
        ready();
        if (demo) {
            descriptors();
            coverAction("subview");
            get("monitor");
            tap("monitor");
            tap("extended");
            capture("activity");
            cover(4);
            coverAction("pause");
            check(!get("monitor")->property("checked").toBool(), "Pause from cover");
            coverAction("play");
            check(get("monitor")->property("checked").toBool(), "Resume from cover");
            tap("showCover");
            cover();
            tap("back");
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
            check(!get("row-Location")->isEnabled(), "Draft locked during countdown");
            tap("remorse");
            wait(4300);
            check(!manager.state().value("dirty").toBool() &&
                  !manager.state().value("granted").toStringList().contains("Location"),
                  "Cancel before authorization");
            tap("row-Location");
            waitForApply();
            check(manager.state().contains("undo"), "Save");
            capture("saved");
            tap("undo");
            waitForApply();
            check(!manager.state().value("granted").toStringList().contains("Location"), "Restore");
            cover();
            return;
        }
        capture("apps");
        check(icons > 0, "No launcher icons");
        tap("tab-1");
        check(get("sort")->property("currentIndex").toInt() == 1, "Default sort");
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
        check(get("sort")->property("currentIndex").toInt() == 1, "Reset sort");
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
    bool preview = app->arguments().contains("--gallery");
    Gallery samples;
    Call backend = demo ? fixture.backend() : readOnly;
    if (preview) backend = [&samples](QString m, QVariantList a) { return samples.call(m,a); };
    Manager manager(backend, demo || preview);
    Activity activity(true);
    QScopedPointer<QQuickView> view(SailfishApp::createView());
    view->rootContext()->setContextProperty("manager", &manager);
    view->rootContext()->setContextProperty("activity", &activity);
    view->setSource(QUrl::fromLocalFile(QDir::current().absoluteFilePath("qml/Phone.qml")));
    if (view->status() == QQuickView::Error) return 2;
    // Wayland normally composites the ambience in another window.
    if (preview) view->setColor(QColor("#122938"));
    view->showFullScreen();
    Walk walk{*view, manager};
    try { if (preview) walk.gallery(); else walk.run(demo); }
    catch (const QString &e) { walk.check(false, e); }
    if (demo) walk.check(fixture.writes == 2, "Only save and restore may write");
    QThreadPool::globalInstance()->waitForDone();
    qInfo() << "QA SUMMARY shots" << walk.shots << "failures" << walk.failures;
    return walk.failures ? 1 : 0;
}
