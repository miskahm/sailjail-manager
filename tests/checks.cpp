#include "observations.h"
#include "activity.h"
#include "fixture.h"
#include <QtTest>
#ifdef GUI_TEST
#include <QQuickView>
#include <QJSEngine>
#include <QQuickItem>
#include <QQmlContext>
#endif

#define READY QTRY_VERIFY(!m.state().value("busy").toBool())
#define OPEN_APP m.refresh(); READY; m.open("CameraApp"); READY; QVERIFY(m.state().contains("granted"))

class Checks : public QObject {
    Q_OBJECT
private slots:
    void observations()
    {
        QTemporaryDir home;
        QVERIFY(home.isValid());
        QDir dir(home.path());
        QVERIFY(dir.mkdir("Pictures"));
        auto base = QFile::encodeName(home.path());
        QFile f(dir.filePath("Pictures/test.jpg"));
        QVERIFY(f.open(QIODevice::WriteOnly));
        QVERIFY(Observations::inspect(QCoreApplication::applicationPid(), base).contains("Pictures"));
        f.close();
        QVERIFY(!Observations::inspect(QCoreApplication::applicationPid(), base).contains("Pictures"));
        QVERIFY(Observations::fileKind(base+"/PicturesOther/x",base).isEmpty());
        QVERIFY(Observations::fileKind(base+"/.config/x",base).isEmpty());
        QByteArray tcp = "0: 00000000:0033 0101A8C0:01BB 01 0:0 00:0 0 100000 0 12345";
        QCOMPARE(Observations::connection(tcp), QByteArray("12345"));
        QVERIFY(Observations::connection(QByteArray(tcp).replace(" 01 "," 0A ")).isEmpty());
        QVERIFY(Observations::connection(QByteArray(tcp).replace("0101A8C0","0100007F")).isEmpty());
        QVERIFY(Observations::connection(QByteArray(tcp).replace("0101A8C0","00000000000000000000000001000000")).isEmpty());
        Activity demo(true);
        demo.enable(true);
        QVERIFY(!demo.state()["extended"].toBool());
        demo.extend(true);
        QCOMPARE(demo.state()["rows"].toList().size(),6);
    }
    void activitySignals()
    {
        QVariantMap stream{{"corked", false}, {"source", 4}};
        QVariantMap hardware{{"index", 4}, {"properties", QVariantMap{{"device.class","sound"}}}};
        QCOMPARE(History::streamKind(false, stream, {}), QString("Audio"));
        QCOMPARE(History::streamKind(true, stream, {hardware}), QString("Microphone"));
        QVERIFY(History::streamKind(true, stream, {}).isEmpty());
        hardware["monitor_source"] = "output";
        QVERIFY(History::streamKind(true, stream, {hardware}).isEmpty());
        stream["corked"] = true;
        QVERIFY(History::streamKind(false, stream, {}).isEmpty());
        stream["corked"] = false;
        stream["mute"] = true;
        QVERIFY(History::streamKind(false, stream, {}).isEmpty());
        QByteArray call = "mc\t1.2\t5\t:1.55\torg.freedesktop.Geoclue.Master\t/client\torg.freedesktop.Geoclue.";
        QCOMPARE(History::locationSender(call+"MasterClient\tPositionStart\n"), QString(":1.55"));
        QCOMPARE(History::locationSender(call+"Position\tGetPosition"), QString(":1.55"));
        QVERIFY(History::locationSender(call+"Master\tCreate").isEmpty());
        QVERIFY(History::locationSender("#header").isEmpty());
    }
    void activityHistory()
    {
        const qint64 day = 86400000;
        QVariantList rows{QVariantMap{{"start", 39*day+1}}, QVariantMap{{"start",10*day},{"end",35*day}},
                          QVariantMap{{"start",30*day}}, QVariantMap{{"start",10*day}}};
        QCOMPARE(History::prune(rows,40*day,1,0).size(),1);
        QCOMPARE(History::prune(rows,40*day,7,0).size(),2);
        QCOMPARE(History::prune(rows,40*day,30,0).size(),3);
        QVERIFY(History::prune(rows,40*day,30,40*day).isEmpty());
        Activity demo(true);
        QVERIFY(!demo.state()["enabled"].toBool());
        demo.enable(true);
        QVERIFY(demo.state()["running"].toBool());
        QCOMPARE(demo.state()["rows"].toList().size(),3);
        demo.showCover(false);
        QVERIFY(!demo.state()["cover"].toBool());
        demo.clear();
        QVERIFY(demo.state()["rows"].toList().isEmpty());
        demo.enable(false);
        QVERIFY(!demo.state()["running"].toBool());
    }
    void editorValidation()
    {
        const QStringList requested{"Camera", "Location"};
        const QStringList current{"Camera", "Unknown"};
        QVERIFY(validEdit(requested, current, current, {"Location", "Unknown"}));
        QVERIFY(!validEdit(requested, current, current, {"Location"}));
        QVERIFY(!validEdit(requested, current, current, {"Unknown", "Microphone"}));
        QVERIFY(!validEdit(requested, current, {}, {"Location"}));
        QVERIFY(!validEdit(requested, current, current, current));
        QVERIFY(!validEdit(requested, current, current, {"Unknown", "Unknown"}));
    }
    void roundTrip()
    {
        Fixture f;
        Manager m(f.backend(), true);
        OPEN_APP;
        const auto initial = f.grants;
        m.toggle("Camera");
        m.discard();
        m.apply();
        QCOMPARE(f.writes, 0);
        m.toggle("Unlisted");
        m.toggle("Camera");
        m.toggle("Location");
        m.apply();
        m.apply();
        READY;
        QCOMPARE(f.writes, 1);
        QCOMPARE(f.grants, QStringList({"Location", "Unlisted"}));
        m.undo();
        m.discard();
        QVERIFY(m.state().contains("undo"));
        m.undo();
        QCOMPARE(m.state().value("draft").toStringList(), initial);
        QCOMPARE(f.writes, 1);
        m.apply();
        READY;
        QCOMPARE(f.grants, initial);
    }
    void restricted()
    {
        Fixture f;
        Manager m(f.backend(), false);
        OPEN_APP;
        m.toggle("Location");
        m.apply();
        QVERIFY(!m.state().value("dirty").toBool());
        QCOMPARE(f.writes, 0);
    }
    void unsupported()
    {
        Fixture f;
        Manager m(f.backend(), true);
        OPEN_APP;
        for (auto id : {"Legacy", "Unsandboxed"}) {
            m.open(id);
            READY;
            QCOMPARE(m.state().contains("granted"), QString(id) == "Legacy");
            QVERIFY(!m.state().value("editable").toBool());
            QVERIFY(!m.state().contains("error"));
        }
    }
    void failures()
    {
        Fixture f;
        Manager m(f.backend(), true);
        f.fail = "GetApplications";
        m.refresh();
        READY;
        QVERIFY(m.state().contains("error"));
        f.fail.clear();
        OPEN_APP;
        f.fail = "Apply";
        m.toggle("Location");
        m.apply();
        READY;
        QCOMPARE(m.state().value("error").toString(), QString("Access denied"));
        QVERIFY(!m.state().contains("granted"));
        QCOMPARE(f.writes, 0);
    }
    void conflict()
    {
        Fixture f;
        Manager m(f.backend(), true);
        OPEN_APP;
        m.toggle("Location");
        f.grants.clear();
        m.apply();
        READY;
        QCOMPARE(f.writes, 0);
        QVERIFY(m.state().value("granted").toStringList().isEmpty());
        QVERIFY(m.state().contains("message"));
    }
    void verification()
    {
        Fixture f;
        Manager m(f.backend(), true);
        OPEN_APP;
        f.ignore = true;
        m.toggle("Location");
        m.apply();
        READY;
        QVERIFY(m.state().value("message").toString().contains("different"));
        f.ignore = false;
        f.loseReply = true;
        m.toggle("Location");
        m.apply();
        READY;
        QVERIFY(m.state().contains("error"));
        QVERIFY(!m.state().contains("editable"));
    }
#ifdef GUI_TEST
    void permissionIndex()
    {
        QFile script(":/qml/Catalog.js");
        QVERIFY(script.open(QIODevice::ReadOnly));
        script.readLine(); // Skip the QML library pragma.
        QJSEngine engine;
        const auto loaded = engine.evaluate(QString::fromUtf8(script.readAll()));
        QVERIFY2(!loaded.isError(), qPrintable(loaded.toString()));
        const auto result = engine.evaluate(R"JS(
            var apps = [
                {id:"a", name:"Atlas", requested:["Location","Music"], granted:["Music"]},
                {id:"b", name:"Beacon", requested:["Location","Camera"], granted:["Location","Camera"]},
                {id:"c", name:"Cloud", mode:"Unknown"}
            ];
            var ranked = browse(apps, 1, "", 0, 1, "");
            var risk = browse(apps, 2, "", 0, 1, "");
            [ranked.rows[0].id, ranked.rows[0].count, risk.sensitive, risk.affected,
             browse(apps, 0, "", 0, 2, "").rows[0].id,
             browse(apps, 1, "Location", 2, 0, "").rows[0].id,
             browse(apps, 1, "Location", 1, 0, "").rows[0].id,
             risk.excluded].join("|")
        )JS");
        QCOMPARE(result.toString(), QString("Location|2|2|1|b|a|b|1 unknown"));
    }
    static QQuickItem *findItem(QQuickItem *item, const QString &name)
    {
        if (item->objectName() == name && item->isVisible()) return item;
        for (auto child : item->childItems())
            if (auto match = findItem(child, name)) return match;
        return nullptr;
    }
    void gui()
    {
        Fixture f;
        Manager m(f.backend(), true);
        QQuickView view;
        view.resize(390, 780);
        view.setResizeMode(QQuickView::SizeRootObjectToView);
        view.rootContext()->setContextProperty("manager", &m);
        view.setSource(QUrl("qrc:/qml/Main.qml"));
        QCOMPARE(view.status(), QQuickView::Ready);
        view.show();
        QVERIFY(QTest::qWaitForWindowExposed(&view));
        auto click = [&](QString name) {
            READY;
            QTRY_VERIFY(findItem(view.rootObject(), name));
            QTest::qWait(40); // Allow the newly visible picker column to lay out.
            auto item = findItem(view.rootObject(), name);
            auto center = item->mapToScene(item->boundingRect().center());
            QTest::mouseClick(&view, Qt::LeftButton, Qt::NoModifier, center.toPoint());
            READY;
        };
        READY;
        auto search = findItem(view.rootObject(), "search");
        QVERIFY(search);
        click("tab-1");
        QTRY_VERIFY(findItem(view.rootObject(), "row-Location"));
        click("sort");
        click("sort-2");
        QCOMPARE(view.rootObject()->property("order").toInt(), 2);
        click("scope");
        click("scope-1");
        QTRY_VERIFY(!findItem(view.rootObject(), "row-Location"));
        QVERIFY(findItem(view.rootObject(), "row-Camera"));
        click("scope");
        click("scope-2");
        QTRY_VERIFY(findItem(view.rootObject(), "row-Location"));
        QVERIFY(!findItem(view.rootObject(), "row-Camera"));
        click("tab-2");
        QTRY_VERIFY(findItem(view.rootObject(), "row-Camera"));
        QVERIFY(!findItem(view.rootObject(), "row-Location"));
        QVERIFY(!findItem(view.rootObject(), "row-Unlisted"));
        search->setProperty("text", "photo");
        click("row-Camera");
        QTRY_VERIFY(findItem(view.rootObject(), "row-CameraApp"));
        QVERIFY(!findItem(view.rootObject(), "row-Legacy"));
        click("row-CameraApp");
        QCOMPARE(m.state().value("id").toString(), QString("CameraApp"));
        click("back");
        click("back");
        QCOMPARE(search->property("text").toString(), QString("photo"));
        click("tab-0");
        search->setProperty("text", "LOCaTION");
        QTRY_VERIFY(!findItem(view.rootObject(), "row-Legacy"));
        QVERIFY(findItem(view.rootObject(), "row-CameraApp"));
        search->setProperty("text", "CAM");
        QTRY_VERIFY(!findItem(view.rootObject(), "row-Legacy"));
        click("row-CameraApp");
        click("row-Camera");
        QVERIFY(m.state().value("dirty").toBool());
        click("apply");
        QCOMPARE(f.grants, QStringList{"Unlisted"});
        click("undo");
        QVERIFY(m.state().value("dirty").toBool());
        click("back"); // Discard the pending undo
        QVERIFY(!m.state().value("dirty").toBool());
        click("back");
        click("row-CameraApp");
        click("row-Camera");
        click("apply");
        QCOMPARE(f.grants, QStringList({"Camera", "Unlisted"}));
        QCOMPARE(f.writes, 2);
    }
#endif
};
QTEST_MAIN(Checks)
#include "checks.moc"
