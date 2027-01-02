// SPDX-FileCopyrightText: 2026 Phosphor Works Team
// SPDX-License-Identifier: LGPL-2.1-or-later

// CurveDialog changes the curve of an animation: it shows the value as it is, and sends one only for Apply after a
// change, or for each Apply while the setting has no curve of its own. Curves reads and names the curves.

#include "QmlScene.h"

#ifdef PHOSPHOR_SETTINGS_WITH_ANIMATION
#include <PhosphorAnimation/CurveRegistry.h>
#include <PhosphorAnimation/Easing.h>
#include <PhosphorAnimation/Spring.h>
#endif

#include <QJSValue>
#include <QQuickStyle>
#include <QSignalSpy>
#include <QTest>
#include <QtQml/QQmlExtensionPlugin>

Q_IMPORT_QML_PLUGIN(Phosphor_SettingsPlugin)
Q_IMPORT_QML_PLUGIN(Phosphor_DesignPlugin)
Q_IMPORT_QML_PLUGIN(Phosphor_StylePlugin)
Q_IMPORT_QML_PLUGIN(org_phosphor_controlPlugin)

using namespace Qt::StringLiterals;

namespace {

// `log` has each signal in its order.
QByteArray scene(const char* properties = "", int height = 760)
{
    return QByteArray(R"(
import QtQuick
import Phosphor.Design
import Phosphor.Settings

Window {
    id: win
    width: 700
    height: )")
        + QByteArray::number(height) + R"(
    property var log: []
    property int holds: 0
    property bool savesPreset: true
    property var saved: []
    function add(line) { win.log = win.log.concat([line]); }
    function holdHistoryInput(owner) { win.holds++; }
    function releaseHistoryInput(owner) { win.holds--; }
    function curves() { return Curves; }

    QtObject {
        id: store
        objectName: "store"
        property real springOmegaMin: 1
        property real springOmegaMax: 40
        property real springZetaMin: 0.1
        property real springZetaMax: 4
        function addUserPreset(name, profile) {
            win.saved = win.saved.concat([name + " " + JSON.stringify(profile)]);
            return win.savesPreset;
        }
    }

    PushButton { objectName: "opener"; text: "Curve" }

    CurveDialog {
        id: dialog
        objectName: "dialog"
        overlayParent: win.contentItem
        onApplied: curve => win.add("applied " + curve)
        onCurveApplied: curve => win.add("curve " + curve)
        onSpringApplied: (omega, zeta) => win.add("spring " + omega + " " + zeta)
        onDurationApplied: duration => win.add("duration " + duration)
        onClosed: win.add("closed")
)" + properties
        + "\n    }\n}\n";
}

QObject* dialog(const QmlScene& s)
{
    return s.root()->findChild<QObject*>(u"dialog"_s);
}

void open(const QmlScene& s, const char* curve)
{
    QVERIFY(QMetaObject::invokeMethod(dialog(s), "openCurve", Q_ARG(QString, QString::fromLatin1(curve))));
    QTRY_VERIFY(dialog(s)->property("opened").toBool());
}

void apply(const QmlScene& s)
{
    QMetaObject::invokeMethod(s.item(u"curveDialogCard"_s), "accepted");
    QTRY_VERIFY(!dialog(s)->property("visible").toBool());
}

QStringList log(const QmlScene& s)
{
    return s.value("log").toStringList();
}

bool shows(const QmlScene& s, const char* name)
{
    const QQuickItem* item = s.item(QString::fromLatin1(name));
    return item && item->isVisible();
}

double number(const QmlScene& s, const char* name, const char* property = "value")
{
    return s.item(QString::fromLatin1(name))->property(property).toDouble();
}

int current(const QmlScene& s, const char* strip)
{
    return s.item(QString::fromLatin1(strip))->property("current").toInt();
}

QString formula(const QmlScene& s)
{
    return s.item(u"curveFormula"_s)->property("text").toString();
}

void pickPreset(const QmlScene& s, const char* strip, int index)
{
    const QList<QQuickItem*> cells = QmlScene::withProperty(s.item(QString::fromLatin1(strip)), "caption");
    QVERIFY(index < cells.size());
    s.click(cells.at(index));
}

QStringList captions(const QmlScene& s, const char* strip)
{
    QStringList out;
    for (const QQuickItem* cell : QmlScene::withProperty(s.item(QString::fromLatin1(strip)), "caption"))
        out << cell->property("caption").toString();
    return out;
}

// An object of JavaScript, in either form that QML gives it.
QVariantMap map(const QVariant& object)
{
    return object.metaType() == QMetaType::fromType<QJSValue>() ? object.value<QJSValue>().toVariant().toMap()
                                                                : object.toMap();
}

// A click on the option with this text, as the user does it.
void pickOption(const QmlScene& s, const char* segmented, const QString& text)
{
    for (QQuickItem* option : QmlScene::withProperty(s.item(QString::fromLatin1(segmented)), "lit")) {
        if (map(option->property("modelData")).value(u"text"_s).toString() == text) {
            s.click(option);
            return;
        }
    }
    QFAIL(qPrintable(u"no option "_s + text));
}

QVariant chosen(const QmlScene& s, const char* segmented)
{
    return s.item(QString::fromLatin1(segmented))->property("value");
}

QObject* curves(const QmlScene& s)
{
    QVariant object;
    QMetaObject::invokeMethod(s.root(), "curves", Q_RETURN_ARG(QVariant, object));
    return object.value<QObject*>();
}

double leastPeak(const QmlScene& s, double period)
{
    double peak = 0;
    QMetaObject::invokeMethod(curves(s), "minElasticPeak", Q_RETURN_ARG(double, peak), Q_ARG(double, period));
    return peak;
}

// The texts of the tooltips that are open.
QStringList tips(const QmlScene& s)
{
    QStringList out;
    for (const QObject* popup : s.openPopups()) {
        if (popup->inherits("QQuickToolTip"))
            out << popup->property("text").toString();
    }
    return out;
}

// The handle `index` of the graph.
QQuickItem* handle(const QmlScene& s, int index)
{
    for (QQuickItem* item : QmlScene::withProperty(s.item(u"curveGraph"_s), "time")) {
        if (item->property("index").toInt() == index) {
            return item;
        }
    }
    return nullptr;
}

void step(const QmlScene& s, const char* slider, Qt::Key key)
{
    s.item(QString::fromLatin1(slider))->forceActiveFocus();
    s.key(key);
}

} // namespace

class TestCurveDialog : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void initTestCase()
    {
        QQuickStyle::setStyle(u"Phosphor.Style"_s);
    }

    void aCurveHasAName_data()
    {
        QTest::addColumn<QString>("curve");
        QTest::addColumn<QString>("name");
        QTest::newRow("standard") << u"0.33,1,0.68,1"_s << u"Standard"_s;
        QTest::newRow("standard, in") << u"0.32,0,0.67,0"_s << u"Standard"_s;
        QTest::newRow("linear") << u"0,0,1,1"_s << u"Linear"_s;
        QTest::newRow("a style that the list does not offer") << u"0.16,1.00,0.30,1.00"_s << u"Aggressive"_s;
        QTest::newRow("of the user") << u"0.1,0.2,0.3,0.4"_s << u"Custom"_s;
        QTest::newRow("elastic") << u"elastic-in-out:1.40,0.30"_s << u"Elastic"_s;
        QTest::newRow("elastic of the user") << u"elastic-out:1.60,0.30"_s << u"Custom"_s;
        QTest::newRow("bounce") << u"bounce-out:1.00,3"_s << u"Bounce"_s;
        QTest::newRow("spring") << u"spring:10,0.5"_s << u"Bouncy"_s;
        QTest::newRow("spring of the user") << u"spring:22,1"_s << u"Custom"_s;
        QTest::newRow("no curve") << u"something"_s << u"Standard"_s;
        QTest::newRow("no spring") << u"spring:10"_s << u"Standard"_s;
        QTest::newRow("a name with capital letters") << u"Spring: 10 , 0.5"_s << u"Bouncy"_s;
        QTest::newRow("a bezier curve with its name") << u"cubic-bezier:0.33,1,0.68,1"_s << u"Standard"_s;
    }
    void aCurveHasAName()
    {
        QFETCH(QString, curve);
        QFETCH(QString, name);
        QmlScene s;
        QVERIFY(s.load(scene()));
        QString label;
        QVERIFY(QMetaObject::invokeMethod(curves(s), "label", Q_RETURN_ARG(QString, label), Q_ARG(QString, curve)));
        QCOMPARE(label, name);
    }

#ifdef PHOSPHOR_SETTINGS_WITH_ANIMATION
    // The graph shows the curve that the program plays, also for a text with a mistake.
    void theCurveIsTheOneOfPhosphorAnimation_data()
    {
        QTest::addColumn<QString>("curve");
        for (const char* curve : {"",
                                  "0.33,1,0.68,1",
                                  "0,0,1,1",
                                  " 0.1 , 0.2,0.3,+0.4 ",
                                  "0.18,0.89,0.32,1.28",
                                  "1e-1,.5,3.e-1,1",
                                  "1,0,0,1",
                                  "1,0,1,0",
                                  "0,1,0,1",
                                  "0.95,0.05,0.05,0.95",
                                  "2,5,-1,-5",
                                  "0.1,0.2,0.3",
                                  "0.1,0.2,0.3,0.4,0.5",
                                  "0.1,0.2,0.3,0.4x",
                                  "0.1,,0.3,0.4",
                                  "0.1,nan,0.3,0.4",
                                  "bezier:0.1,0.2,0.3,0.4",
                                  "Cubic-Bezier: 0.1,0.2,0.3,0.4",
                                  "bezier:",
                                  "bezier:elastic-out:1.4,0.3",
                                  "cubic-bezier: bounce-out",
                                  "bezier:Elastic-Out:1.4,0.3",
                                  "bezier:bezier:0.1,0.2,0.3,0.4",
                                  "1e-400,0,1,1",
                                  "0e5,0.0,1,1",
                                  "bounce-out:1,-2147483648",
                                  "bounce-out:1,2147483648",
                                  "elastic-in",
                                  "elastic-out",
                                  "elastic-in-out",
                                  "elastic-out:",
                                  "Elastic-Out",
                                  "Elastic-Out:1.4,0.3",
                                  "elastic-out:1.6",
                                  "elastic-in:1.60,0.50",
                                  "elastic-in-out:9,0.1",
                                  "elastic-out:0,1",
                                  "elastic-out:1.4,0.3,1",
                                  "elastic-out:1.4abc,0.3",
                                  "elastic-out:1.4,",
                                  "bounce-in",
                                  "bounce-out",
                                  "bounce-in-out",
                                  "bounce-out:2,5",
                                  "bounce-in:9,99",
                                  "bounce-in-out:0.1,-4",
                                  "bounce-out:1,2.5",
                                  "bounce-out:1,+-2",
                                  "spring",
                                  "spring:",
                                  "spring:10,0.5",
                                  "Spring: 10 , 1 ",
                                  "spring:10,2.5",
                                  "spring:900,0.8",
                                  "spring:0,-1",
                                  "spring:10",
                                  "spring:10,0.5,1",
                                  "spring:10,x",
                                  "10,0.5",
                                  "something",
                                  "elastic",
                                  "bounce-up:1,2"}) {
            QTest::addRow("'%s'", curve) << QString::fromLatin1(curve);
        }
    }
    void theCurveIsTheOneOfPhosphorAnimation()
    {
        QFETCH(QString, curve);
        QmlScene s;
        QVERIFY(s.load(scene()));
        QObject* const ours = curves(s);
        const PhosphorAnimation::CurveRegistry registry;
        const std::shared_ptr<const PhosphorAnimation::Curve> theirs = registry.create(curve);
        QVERIFY(theirs);

        bool isSpring = false;
        QVERIFY(QMetaObject::invokeMethod(ours, "isSpring", Q_RETURN_ARG(bool, isSpring), Q_ARG(QString, curve)));
        QCOMPARE(isSpring, theirs->typeId() == u"spring"_s);
        constexpr int Steps = 40;
        if (isSpring) {
            const auto& spring = static_cast<const PhosphorAnimation::Spring&>(*theirs);
            QVariant read;
            QVERIFY(
                QMetaObject::invokeMethod(ours, "parseSpring", Q_RETURN_ARG(QVariant, read), Q_ARG(QString, curve)));
            const QVariantMap numbers = map(read);
            QCOMPARE(numbers.value(u"omega"_s).toDouble(), spring.omega);
            QCOMPARE(numbers.value(u"zeta"_s).toDouble(), spring.zeta);
            double seconds = 0;
            QVERIFY(QMetaObject::invokeMethod(ours, "springSettleTime", Q_RETURN_ARG(double, seconds),
                                              Q_ARG(double, spring.omega), Q_ARG(double, spring.zeta)));
            QVERIFY2(qAbs(seconds - spring.settleTime()) < 1e-3 * spring.settleTime(),
                     qPrintable(QString::number(seconds)));
            for (int i = 0; i <= Steps; ++i) {
                const double time = double(i) / Steps;
                double value = 0;
                QVERIFY(QMetaObject::invokeMethod(ours, "springAt", Q_RETURN_ARG(double, value),
                                                  Q_ARG(double, spring.omega), Q_ARG(double, spring.zeta),
                                                  Q_ARG(double, time* spring.settleTime())));
                QVERIFY2(qAbs(value - spring.evaluate(time)) < 1e-6,
                         qPrintable(u"%1: %2, not %3"_s.arg(time).arg(value).arg(spring.evaluate(time))));
            }
            return;
        }
        QVariant parts;
        QVERIFY(QMetaObject::invokeMethod(ours, "parseEasing", Q_RETURN_ARG(QVariant, parts), Q_ARG(QString, curve)));
        QString text;
        QVERIFY(QMetaObject::invokeMethod(ours, "easingText", Q_RETURN_ARG(QString, text), Q_ARG(QVariant, parts)));
        QCOMPARE(text, theirs->toString());
        for (int i = 0; i <= Steps; ++i) {
            const double time = double(i) / Steps;
            double value = 0;
            QVERIFY(QMetaObject::invokeMethod(ours, "easingAt", Q_RETURN_ARG(double, value), Q_ARG(QString, curve),
                                              Q_ARG(double, time)));
            QVERIFY2(qAbs(value - theirs->evaluate(time)) < 1e-6,
                     qPrintable(u"%1: %2, not %3"_s.arg(time).arg(value).arg(theirs->evaluate(time))));
        }
    }
#endif

    // The value shows as it is, and Apply alone changes nothing.
    void aValueStaysWithoutAChange_data()
    {
        QTest::addColumn<QByteArray>("curve");
        QTest::addColumn<QString>("text");
        QTest::addColumn<int>("preset");
        QTest::newRow("overshoot") << "0.18,0.89,0.32,1.28"_ba << u"cubic-bezier(0.18, 0.89, 0.32, 1.28)"_s << 5;
        QTest::newRow("another direction") << "0.32,0,0.67,0"_ba << u"cubic-bezier(0.32, 0.00, 0.67, 0.00)"_s << 2;
        QTest::newRow("custom") << "0.1,-0.9,0.3,1.9"_ba << u"cubic-bezier(0.10, -0.90, 0.30, 1.90)"_s << -1;
        QTest::newRow("elastic") << "elastic-out:1.60,0.50"_ba << u"elastic-out(1.60, 0.50)"_s << 6;
        QTest::newRow("bounce") << "bounce-in:2.00,5"_ba << u"bounce-in(2.00, 5)"_s << -1;
        QTest::newRow("spring") << "spring:8,1"_ba << u"spring(8.0, 1.00)"_s << 1;
        QTest::newRow("a fast spring") << "spring:48,1.25"_ba << u"spring(48.0, 1.25)"_s << -1;
    }
    void aValueStaysWithoutAChange()
    {
        QFETCH(QByteArray, curve);
        QFETCH(QString, text);
        QFETCH(int, preset);
        QmlScene s;
        QVERIFY(s.load(scene()));
        open(s, curve.constData());
        QCOMPARE(formula(s), text);
        QCOMPARE(current(s, curve.startsWith("spring") ? "springPresets" : "easingPresets"), preset);
        QCOMPARE(shows(s, "springPresets"), curve.startsWith("spring"));
        QCOMPARE(shows(s, "curveOvershoot"), curve.startsWith("elastic"));
        QCOMPARE(shows(s, "curveBounces"), curve.startsWith("bounce"));
        apply(s);
        QCOMPARE(log(s), QStringList{u"closed"_s});
    }

    // The curve that shows is not the value of the setting, so Apply alone sends it.
    void applySendsTheCurveOfASettingThatHasNone_data()
    {
        QTest::addColumn<QByteArray>("properties");
        QTest::addColumn<QByteArray>("curve");
        QTest::addColumn<QStringList>("sent");
        const QStringList standard{u"applied 0.33,1.00,0.68,1.00"_s, u"curve 0.33,1.00,0.68,1.00"_s, u"closed"_s};
        QTest::newRow("easing") << "unset: true"_ba << "0.33,1.00,0.68,1.00"_ba << standard;
        QTest::newRow("spring") << "unset: true"_ba << "spring:12,0.8"_ba
                                << QStringList{u"applied spring:12,0.8"_s, u"spring 12 0.8"_s, u"closed"_s};
        QTest::newRow("empty") << ""_ba << ""_ba << standard;
        QTest::newRow("not readable") << ""_ba << "no curve"_ba << standard;
    }
    void applySendsTheCurveOfASettingThatHasNone()
    {
        QFETCH(QByteArray, properties);
        QFETCH(QByteArray, curve);
        QFETCH(QStringList, sent);
        QmlScene s;
        QVERIFY(s.load(scene(properties.constData())));
        open(s, curve.constData());
        apply(s);
        QCOMPARE(log(s), sent);
    }

    // A handler that goes with the dialog still gets the curve.
    void theCurveComesBeforeTheClose()
    {
        QmlScene s;
        QVERIFY(s.load(scene()));
        open(s, "0.33,1.00,0.68,1.00");
        pickPreset(s, "easingPresets", 5);
        QCOMPARE(formula(s), u"cubic-bezier(0.18, 0.89, 0.32, 1.28)"_s);
        QCOMPARE(number(s, "curveGraph", "y2"), 1.28);
        apply(s);
        QCOMPARE(log(s), (QStringList{u"applied 0.18,0.89,0.32,1.28"_s, u"curve 0.18,0.89,0.32,1.28"_s, u"closed"_s}));
    }

    void aDragOfAHandleIsACurveOfTheUser()
    {
        QmlScene s;
        QVERIFY(s.load(scene()));
        open(s, "0.33,1.00,0.68,1.00");
        QCOMPARE(current(s, "easingPresets"), 2);
        QQuickItem* graph = s.item(u"curveGraph"_s);
        QVERIFY(
            QMetaObject::invokeMethod(graph, "_move", Q_ARG(QVariant, 0), Q_ARG(QVariant, 0.5), Q_ARG(QVariant, 0.25)));
        QCOMPARE(current(s, "easingPresets"), -1);
        QVERIFY(!s.item(u"curveDirection"_s)->isEnabled());
        // The next preset is there in the graph too.
        pickPreset(s, "easingPresets", 0);
        QCOMPARE(number(s, "curveGraph", "x1"), 0.0);
        QCOMPARE(number(s, "curveGraph", "y1"), 0.0);
        QMetaObject::invokeMethod(graph, "_move", Q_ARG(QVariant, 1), Q_ARG(QVariant, 0.75), Q_ARG(QVariant, 0.5));
        apply(s);
        QCOMPARE(log(s).first(), u"applied 0.00,0.00,0.75,0.50"_s);
    }

    // The graph shows less than the limits of a curve, and a drag goes on to them. The page stays where it is, also in
    // a window that is too low for it.
    void aDragGoesPastTheGraphAndDoesNotMoveThePage()
    {
        QmlScene s;
        QVERIFY(s.load(scene("", 360)));
        open(s, "0.33,1.00,0.68,1.00");
        s.settle();
        QVERIFY(number(s, "curveDialogBody", "contentHeight") > number(s, "curveDialogBody", "height"));
        const double high = number(s, "curveGraph", "high");
        QVERIFY(high < 2);
        QQuickItem* const last = handle(s, 1);
        QVERIFY(last);
        const QPoint from = s.center(last);
        QTest::mousePress(s.window(), Qt::LeftButton, {}, from);
        for (int y = from.y() - 10; y > 0; y -= 10) {
            QTest::mouseMove(s.window(), QPoint(from.x(), y));
            // The limits stay below the pointer.
            QCOMPARE(number(s, "curveGraph", "high"), high);
        }
        QTest::mouseMove(s.window(), QPoint(from.x(), 0));
        QCOMPARE(number(s, "curveGraph", "y2"), 2.0);
        QCOMPARE(number(s, "curveDialogBody", "contentY"), 0.0);
        QTest::mouseRelease(s.window(), Qt::LeftButton, {}, QPoint(from.x(), 0));
        // Then the graph shows all of the curve again.
        QCOMPARE(number(s, "curveGraph", "high"), 2.0);

        // The keys go to the limit too.
        handle(s, 0)->forceActiveFocus();
        for (int i = 0; i < 25; ++i) {
            s.key(Qt::Key_Down, Qt::ShiftModifier);
        }
        QCOMPARE(number(s, "curveGraph", "y1"), -1.0);
        QCOMPARE(number(s, "curveGraph", "low"), -1.0);
        apply(s);
        QCOMPARE(log(s).first(), u"applied 0.33,-1.00,0.68,2.00"_s);
    }

    void aChangeBackIsNoChange()
    {
        QmlScene s;
        QVERIFY(s.load(scene("hasDuration: true; duration: 240")));
        open(s, "0.33,1,0.68,1");
        pickPreset(s, "easingPresets", 5);
        pickPreset(s, "easingPresets", 2);
        pickOption(s, "curveType", u"Spring"_s);
        pickOption(s, "curveType", u"Easing"_s);
        step(s, "curveDuration", Qt::Key_Right);
        step(s, "curveDuration", Qt::Key_Left);
        apply(s);
        QCOMPARE(log(s), QStringList{u"closed"_s});
        open(s, "spring:12,0.8");
        step(s, "curveDamping", Qt::Key_Right);
        step(s, "curveDamping", Qt::Key_Left);
        apply(s);
        QCOMPARE(log(s), (QStringList{u"closed"_s, u"closed"_s}));
    }

    // A click on an option must not take it away from the curve that comes next.
    void theNextCurveShowsItsTypeAndItsDirection()
    {
        QmlScene s;
        QVERIFY(s.load(scene()));
        open(s, "0.33,1.00,0.68,1.00");
        pickOption(s, "curveDirection", u"In"_s);
        QCOMPARE(chosen(s, "curveDirection").toString(), u"in"_s);
        pickOption(s, "curveType", u"Spring"_s);
        QCOMPARE(chosen(s, "curveType").toBool(), true);
        s.key(Qt::Key_Escape);
        QTRY_VERIFY(!dialog(s)->property("visible").toBool());
        open(s, "0.65,0.00,0.35,1.00");
        QCOMPARE(chosen(s, "curveType").toBool(), false);
        QCOMPARE(chosen(s, "curveDirection").toString(), u"in-out"_s);
        // And a preset in the same dialog.
        pickOption(s, "curveDirection", u"Out"_s);
        pickPreset(s, "easingPresets", 6);
        QCOMPARE(chosen(s, "curveDirection").toString(), u"out"_s);
        // The keys do the same as a click.
        s.item(u"curveDirection"_s)->forceActiveFocus();
        s.key(Qt::Key_Left);
        QCOMPARE(formula(s), u"elastic-in(1.40, 0.30)"_s);
        apply(s);
        open(s, "spring:10,0.5");
        QCOMPARE(chosen(s, "curveType").toBool(), true);
    }

    void theDirectionKeepsTheStyleAndItsNumbers()
    {
        QmlScene s;
        QVERIFY(s.load(scene()));
        open(s, "elastic-out:1.60,0.50");
        QCOMPARE(s.item(u"curveDirection"_s)->property("value").toString(), u"out"_s);
        pickOption(s, "curveDirection", u"In and out"_s);
        QCOMPARE(formula(s), u"elastic-in-out(1.60, 0.50)"_s);
        // Also for a style that the list does not offer.
        apply(s);
        open(s, "0.16,1.00,0.30,1.00");
        QCOMPARE(current(s, "easingPresets"), -1);
        QVERIFY(s.item(u"curveDirection"_s)->isEnabled());
        pickOption(s, "curveDirection", u"In"_s);
        QCOMPARE(formula(s), u"cubic-bezier(0.70, 0.00, 0.84, 0.00)"_s);
    }

    // The limits of the sliders are no limits of the value.
    void aFastSpringKeepsItsSpeed()
    {
        QmlScene s;
        QVERIFY(s.load(scene("animations: store")));
        open(s, "spring:48,1");
        QCOMPARE(number(s, "curveSpeed"), 48.0);
        QCOMPARE(number(s, "curveDamping"), 1.0);
        step(s, "curveDamping", Qt::Key_Right);
        QCOMPARE(number(s, "curveSpeed"), 48.0);
        apply(s);
        QCOMPARE(log(s).first(), u"applied spring:48,1.05"_s);
        // The next spring has the usual limits.
        open(s, "spring:12,0.8");
        QCOMPARE(number(s, "curveSpeed"), 12.0);
        QCOMPARE(number(s, "curveSpeed", "to"), 40.0);
    }

    void elasticSlidersShowTheirValue()
    {
        QmlScene s;
        QVERIFY(s.load(scene()));
        open(s, "elastic-out:1.40,0.30");
        apply(s);
        // An elastic curve has a least peak, which moves with the period. The handle does not go below it.
        open(s, "elastic-out:1.40,0.30");
        QCOMPARE(number(s, "curveOvershoot", "from"), 1.0);
        QCOMPARE(number(s, "curveOvershoot", "to"), 2.0);
        const double least = leastPeak(s, 0.3);
        QVERIFY(least > 1.3 && least < 1.4);
        for (int i = 0; i < 2; ++i) {
            step(s, "curveOvershoot", Qt::Key_Left);
            QCOMPARE(number(s, "curveOvershoot"), least);
            QCOMPARE(formula(s), u"elastic-out(%1, 0.30)"_s.arg(least, 0, 'f', 2));
        }
        step(s, "curveOvershoot", Qt::Key_Right);
        QVERIFY(number(s, "curveOvershoot") > least);
        // The next curve shows its own value.
        open(s, "elastic-out:1.05,0.10");
        QCOMPARE(number(s, "curveOvershoot"), leastPeak(s, 0.1));
        open(s, "elastic-out:1.40,1.00");
        QCOMPARE(number(s, "curveOvershoot"), 1.4);
        QCOMPARE(number(s, "curvePeriod"), 1.0);
    }

    void theTypeChangesTheCurve()
    {
        QmlScene s;
        QVERIFY(s.load(scene()));
        open(s, "0.33,1.00,0.68,1.00");
        QVERIFY(shows(s, "curveType"));
        pickOption(s, "curveType", u"Spring"_s);
        QVERIFY(shows(s, "curveSpeed"));
        QVERIFY(!shows(s, "curveDirection"));
        apply(s);
        QCOMPARE(log(s), (QStringList{u"applied spring:12,0.8"_s, u"spring 12 0.8"_s, u"closed"_s}));
    }

    void partsThatAnAppDoesNotHaveDoNotShow()
    {
        QmlScene plain;
        QVERIFY(plain.load(scene("canSpring: false")));
        open(plain, "0.33,1.00,0.68,1.00");
        QVERIFY(!shows(plain, "curveType"));
        QVERIFY(!shows(plain, "curveDuration"));
        QVERIFY(!shows(plain, "saveAsPresetButton"));

        QmlScene full;
        QVERIFY(full.load(scene("hasDuration: true; duration: 240; animations: store")));
        open(full, "0.33,1.00,0.68,1.00");
        QVERIFY(shows(full, "curveDuration"));
        QVERIFY(shows(full, "saveAsPresetButton"));
        QCOMPARE(number(full, "curveDuration"), 240.0);
        step(full, "curveDuration", Qt::Key_Right);
        apply(full);
        QCOMPARE(log(full), (QStringList{u"duration 250"_s, u"closed"_s}));
    }

    void savesAPreset()
    {
        QmlScene s;
        QVERIFY(s.load(scene("duration: 300; animations: store")));
        open(s, "0.33,1.00,0.68,1.00");
        s.click(s.item(u"saveAsPresetButton"_s));
        QQuickItem* field = s.item(u"presetNameField"_s);
        QVERIFY(field->hasActiveFocus());
        QVERIFY(!s.item(u"confirmPresetButton"_s)->isEnabled());
        // Return in the empty field is no answer to the dialog.
        s.key(Qt::Key_Return);
        QVERIFY(dialog(s)->property("opened").toBool());
        QTest::keyClick(s.window(), 'a');
        // A store that refuses the name keeps the field.
        s.root()->setProperty("savesPreset", false);
        s.key(Qt::Key_Return);
        QVERIFY(field->isVisible());
        s.root()->setProperty("savesPreset", true);
        s.key(Qt::Key_Return);
        QVERIFY(!field->isVisible());
        QCOMPARE(s.value("saved").toStringList().last(), uR"(a {"curve":"0.33,1.00,0.68,1.00","duration":300})"_s);
        // The card shows the ring after a key, and no ring after a click.
        const QQuickItem* card = s.item(u"curveDialogCard"_s);
        QVERIFY(card->property("visualFocus").toBool());
        s.click(s.item(u"saveAsPresetButton"_s));
        s.click(s.item(u"cancelPresetButton"_s));
        QVERIFY(!field->isVisible());
        QVERIFY(card->hasActiveFocus());
        QVERIFY(!card->property("visualFocus").toBool());
        // A button that a key presses is as good as a key in the field. The check button is off while the field is
        // empty.
        s.click(s.item(u"saveAsPresetButton"_s));
        s.key(Qt::Key_Tab);
        QVERIFY(s.item(u"cancelPresetButton"_s)->hasActiveFocus());
        s.key(Qt::Key_Space);
        QVERIFY(!field->isVisible());
        QVERIFY(card->property("visualFocus").toBool());
        s.click(s.item(u"saveAsPresetButton"_s));
        QTest::keyClick(s.window(), 'b');
        s.key(Qt::Key_Tab);
        QVERIFY(s.item(u"confirmPresetButton"_s)->hasActiveFocus());
        s.key(Qt::Key_Space);
        QVERIFY(!field->isVisible());
        QVERIFY(s.value("saved").toStringList().last().startsWith(u"b "_s));
        QVERIFY(card->property("visualFocus").toBool());
        // Escape in the field closes only the field.
        s.click(s.item(u"saveAsPresetButton"_s));
        s.key(Qt::Key_Escape);
        QVERIFY(!field->isVisible());
        QVERIFY(dialog(s)->property("opened").toBool());
    }

    void theCurvesOfTheUserShowBelowThePresets()
    {
        QmlScene s;
        QVERIFY(s.load(scene(R"(hasDuration: true
            userPresets: [
                { name: "Late", curve: "0.68,-0.20,0.27,1.40", duration: 2600 },
                { name: "Broken", curve: "0.1,0.2" },
                null,
                { name: "Loud", curve: "elastic-out:1.80,0.30" },
                { name: "Same as an included one", curve: "0.33,1,0.68,1" },
                { name: "Slow", curve: "spring:0.50,0.90", duration: 900 },
                { name: "Late again", curve: "0.680,-0.20,0.27,1.4", duration: 0 }
            ])")));
        open(s, "0.33,1.00,0.68,1.00");
        // The curves of the type that shows, without the two that are none.
        QCOMPARE(captions(s, "userPresets"),
                 (QStringList{u"Late"_s, u"Loud"_s, u"Same as an included one"_s, u"Late again"_s}));
        QCOMPARE(current(s, "easingPresets"), 2);
        QCOMPARE(current(s, "userPresets"), -1);

        // A pick also takes the duration, past the limit of the slider.
        pickPreset(s, "userPresets", 0);
        QCOMPARE(current(s, "userPresets"), 0);
        QCOMPARE(current(s, "easingPresets"), -1);
        QCOMPARE(formula(s), u"cubic-bezier(0.68, -0.20, 0.27, 1.40)"_s);
        QCOMPARE(number(s, "curveDuration"), 2600.0);
        // The same curve a second time, with no duration of its own.
        pickPreset(s, "userPresets", 3);
        QCOMPARE(current(s, "userPresets"), 3);
        QCOMPARE(number(s, "curveDuration"), 2600.0);
        // One mark for an elastic curve with numbers of the user, and it moves to the included one with its numbers.
        pickPreset(s, "userPresets", 1);
        QCOMPARE(current(s, "userPresets"), 1);
        QCOMPARE(current(s, "easingPresets"), -1);
        QVERIFY(shows(s, "curveOvershoot"));
        pickPreset(s, "easingPresets", 6);
        QCOMPARE(current(s, "userPresets"), -1);
        QCOMPARE(current(s, "easingPresets"), 6);
        // An included preset with the same curve has the mark.
        pickPreset(s, "userPresets", 2);
        QCOMPARE(current(s, "userPresets"), -1);
        QCOMPARE(current(s, "easingPresets"), 2);

        pickOption(s, "curveType", u"Spring"_s);
        QCOMPARE(captions(s, "userPresets"), QStringList{u"Slow"_s});
        // Less than the slider offers. A spring changes no duration, because no row shows it.
        pickPreset(s, "userPresets", 0);
        QCOMPARE(current(s, "userPresets"), 0);
        QCOMPARE(number(s, "curveSpeed"), 0.5);
        apply(s);
        QCOMPARE(log(s),
                 (QStringList{u"applied spring:0.5,0.9"_s, u"spring 0.5 0.9"_s, u"duration 2600"_s, u"closed"_s}));
    }

    void theCurvesOfTheUserChangeWhileTheDialogIsOpen()
    {
        QmlScene s;
        QVERIFY(s.load(scene("canSpring: false")));
        open(s, "0.10,0.20,0.30,0.40");
        QVERIFY(!shows(s, "userPresetGroup"));
        const auto set = [&](const QVariantList& presets) {
            dialog(s)->setProperty("userPresets", presets);
        };
        const QVariantMap other{{u"name"_s, u"Other"_s}, {u"curve"_s, u"0.50,0.00,0.50,1.00"_s}};
        const QVariantMap saved{{u"name"_s, u"A name that is too long for its picture"_s},
                                {u"curve"_s, u"0.10,0.20,0.30,0.40"_s}};
        // No spring for an app that has none.
        set({QVariantMap{{u"name"_s, u"Spring"_s}, {u"curve"_s, u"spring:12,0.8"_s}}});
        QVERIFY(!shows(s, "userPresetGroup"));
        set({other});
        QVERIFY(shows(s, "userPresetGroup"));
        QCOMPARE(current(s, "userPresets"), -1);
        // The preset that the user saves now.
        set({other, saved});
        QCOMPARE(current(s, "userPresets"), 1);
        QCOMPARE(formula(s), u"cubic-bezier(0.10, 0.20, 0.30, 0.40)"_s);
        set({saved, other});
        QCOMPARE(current(s, "userPresets"), 0);

        // A long name ends at the width of its cell, and many curves take more rows.
        s.settle();
        QQuickItem* strip = s.item(u"userPresets"_s);
        QList<QQuickItem*> cells = QmlScene::withProperty(strip, "caption");
        QCOMPARE(cells.at(0)->width(), 96.0);
        const double oneRow = strip->height();
        // The pointer on it shows all of the name.
        QTest::mouseMove(s.window(), s.center(cells.at(0)));
        QTRY_COMPARE(tips(s), QStringList{saved.value(u"name"_s).toString()});
        QTest::mouseMove(s.window(), s.center(cells.at(1)));
        QTRY_COMPARE(tips(s), QStringList());
        // The keyboard focus does it too, while the pointer is on no picture.
        const QList<QQuickItem*> pictures = QmlScene::withProperty(strip, "pointed");
        QCOMPARE(pictures.size(), 2);
        cells.at(0)->forceActiveFocus(Qt::TabFocusReason);
        QVERIFY(cells.at(0)->property("visualFocus").toBool());
        QVERIFY(!pictures.at(0)->property("pointed").toBool());
        QVERIFY(pictures.at(1)->property("pointed").toBool());
        // The empty part of the strip is no picture.
        QTest::mouseMove(s.window(), strip->mapToScene(QPointF(strip->width() - 4, strip->height() / 2)).toPoint());
        QTRY_COMPARE(tips(s), QStringList{saved.value(u"name"_s).toString()});
        QVariantList many;
        for (int i = 0; i < 9; ++i)
            many << other;
        set(many);
        s.settle();
        QVERIFY(strip->height() > oneRow + 40);
        for (const QQuickItem* cell : QmlScene::withProperty(strip, "caption"))
            QVERIFY(cell->x() + cell->width() <= strip->width());
    }

    void aTouchOnAHandleDoesNotMoveThePage()
    {
        QmlScene s;
        QVERIFY(s.load(scene("", 360)));
        open(s, "0.33,1.00,0.68,1.00");
        s.settle();
        const QQuickItem* body = s.item(u"curveDialogBody"_s);
        QVERIFY(number(s, "curveDialogBody", "contentHeight") > body->height());
        QQuickItem* const last = handle(s, 1);
        QVERIFY(last);
        static QPointingDevice* const device = QTest::createTouchDevice();
        const QPoint from = s.center(last);
        QTest::touchEvent(s.window(), device).press(0, from, s.window());
        for (int y = from.y() - 10; y > 0; y -= 10) {
            QTest::touchEvent(s.window(), device).move(0, QPoint(from.x(), y), s.window());
            // Qt Quick makes one move of all that come before the next frame.
            QTest::qWait(16);
            QCOMPARE(body->property("contentY").toDouble(), 0.0);
        }
        QTest::touchEvent(s.window(), device).release(0, QPoint(from.x(), 1), s.window());
        QVERIFY(number(s, "curveGraph", "y2") > 1.5);
        QCOMPARE(body->property("contentY").toDouble(), 0.0);
    }

    void cancelGivesTheFocusBackAndChangesNothing()
    {
        QmlScene s;
        QVERIFY(s.load(scene()));
        s.item(u"opener"_s)->forceActiveFocus();
        open(s, "0.33,1.00,0.68,1.00");
        QCOMPARE(s.value("holds").toInt(), 1);
        pickPreset(s, "easingPresets", 0);
        s.key(Qt::Key_Escape);
        QTRY_VERIFY(!dialog(s)->property("visible").toBool());
        QCOMPARE(log(s), QStringList{u"closed"_s});
        QVERIFY(s.item(u"opener"_s)->hasActiveFocus());
        QCOMPARE(s.value("holds").toInt(), 0);
        // The next time it has the value again, not the one that Cancel left.
        open(s, "0.33,1.00,0.68,1.00");
        QCOMPARE(current(s, "easingPresets"), 2);
    }

    void theButtonsStayInALowWindow()
    {
        QmlScene s;
        QVERIFY(s.load(scene("", 360)));
        open(s, "elastic-out:1.40,0.30");
        const QQuickItem* card = s.item(u"curveDialogCard"_s);
        s.settle();
        // The dialog has a margin of the window above and below.
        const double height = dialog(s)->property("height").toDouble();
        QVERIFY(height < 360);
        QVERIFY2(card->implicitHeight() <= height, qPrintable(QString::number(card->implicitHeight())));
        QVERIFY(number(s, "curveDialogBody", "contentHeight") > number(s, "curveDialogBody", "height"));

        // In a narrow window, the field for the name of a preset has a line of its own.
        QmlScene narrow;
        QVERIFY(narrow.load(scene("animations: store", 360)));
        narrow.window()->resize(400, 360);
        QTRY_COMPARE(narrow.window()->contentItem()->width(), 400.0);
        open(narrow, "elastic-out:1.40,0.30");
        narrow.click(narrow.item(u"saveAsPresetButton"_s));
        narrow.settle();
        QVERIFY(shows(narrow, "presetNameField"));
        QVERIFY(narrow.center(narrow.item(u"presetNameField"_s)).y() + 20
                < narrow.center(narrow.item(u"accept"_s)).y());
        const QQuickItem* narrowCard = narrow.item(u"curveDialogCard"_s);
        QVERIFY2(narrowCard->implicitHeight() <= dialog(narrow)->property("height").toDouble(),
                 qPrintable(QString::number(narrowCard->implicitHeight())));
    }
};

QTEST_MAIN(TestCurveDialog)
#include "test_curve_dialog.moc"
