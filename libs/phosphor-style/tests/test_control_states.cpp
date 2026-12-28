// SPDX-FileCopyrightText: 2026 Phosphor Works Team
// SPDX-License-Identifier: LGPL-2.1-or-later

// The controls show the pointer: Theme.hover covers the ground of a box, a track
// or an accent button. A disabled control is at half opacity as a whole, with
// each of its parts, and only once when the part around it is dim already.

#include "QmlScene.h"

#include <QGuiApplication>
#include <QStyleHints>
#include <QtQml/QQmlExtensionPlugin>
#include <QtQml/QQmlProperty>

#include <algorithm>

Q_IMPORT_QML_PLUGIN(Phosphor_StylePlugin)
Q_IMPORT_QML_PLUGIN(Phosphor_DesignPlugin)

namespace {
const QByteArray scene = R"QML(
import QtQuick
import Phosphor.Design
import Phosphor.Style as Style

Window {
    id: window

    width: 400
    height: 900
    color: Theme.surface

    property bool on: true
    property bool active: true
    readonly property color hover: Theme.hover
    readonly property color selected: Theme.selected
    readonly property color track: Theme.track
    readonly property color field: Theme.field
    readonly property color accent: Theme.accent
    readonly property real disabled: Theme.disabled

    component Controls: Column {
        id: controls

        property string prefix

        spacing: 10

        Style.CheckBox { objectName: controls.prefix + "CheckBox"; text: "A choice" }
        Style.RadioButton { objectName: controls.prefix + "RadioButton"; text: "A choice" }
        Style.Switch { objectName: controls.prefix + "Switch"; text: "A choice" }
        Style.Slider { objectName: controls.prefix + "Slider"; property bool checked; value: checked ? 1 : 0 }
        Style.Button { objectName: controls.prefix + "Button"; text: "Apply"; highlighted: true }
        Style.ComboBox { objectName: controls.prefix + "ComboBox"; model: ["One"] }
        Style.SpinBox { objectName: controls.prefix + "SpinBox"; value: 5 }
        Style.ToolButton { objectName: controls.prefix + "ToolButton"; text: "Tool" }
        Style.TextField { objectName: controls.prefix + "TextField"; text: "Text" }
        Style.MenuItem { objectName: controls.prefix + "MenuItem"; text: "Copy"; iconName: "copy"; keys: ["Ctrl"] }
        Style.ItemDelegate { objectName: controls.prefix + "ItemDelegate"; text: "Row" }
        Style.TabButton { objectName: controls.prefix + "TabButton"; text: "Tab" }
        Style.TabBar { objectName: controls.prefix + "TabBar"; Style.TabButton { text: "One" } }
        IconButton { objectName: controls.prefix + "IconButton"; iconName: "copy"; text: "Copy" }
        SearchField { objectName: controls.prefix + "SearchField"; text: "Text" }
        ShortcutField { objectName: controls.prefix + "ShortcutField" }
        ColorButton { objectName: controls.prefix + "ColorButton" }
        Style.Button { objectName: controls.prefix + "FlatButton"; text: "Cancel"; flat: true }
        Style.Button { objectName: controls.prefix + "PlainButton"; text: "Discard" }
        ListRow { objectName: controls.prefix + "ListRow"; width: 200; text: "Row" }
    }

    Column {
        width: parent.width
        spacing: 10

        Controls { prefix: "plain"; enabled: window.on }
        Controls { prefix: "dimmed"; enabled: window.on; opacity: window.on ? 1 : Theme.disabled }
        SettingSection {
            objectName: "section"
            width: parent.width
            text: "A section"
            active: window.active

            Controls { prefix: "section" }
        }
    }

    Column {
        x: 215
        y: 10
        spacing: 10
        enabled: window.on

        Segmented {
            objectName: "segmented"
            options: [{ value: "a", text: "Dark" }, { value: "b", text: "Light" }]
            value: "a"
        }
        SwatchPicker { objectName: "swatchPicker" }
        Tile { objectName: "tile"; width: 170; icon: "moon"; text: "Wi-Fi"; hasMore: true }
        Tile { objectName: "tileOn"; width: 170; icon: "moon"; text: "Wi-Fi"; checked: true }
        BigSlider { objectName: "bigSlider"; width: 170; iconName: "sun"; value: 0.5 }
        ColorPicker { objectName: "colorPicker"; width: 170; swatches: [] }
    }
    Item {
        y: 880
        enabled: window.on

        SettingSection {
            active: true

            Style.CheckBox { objectName: "activeSectionCheckBox" }
        }
    }
    SettingSection {
        y: 890
        active: window.active

        SettingSection {
            active: window.active

            Style.CheckBox { objectName: "nestedSectionCheckBox" }
        }
    }
    PanelPage {
        objectName: "page"
        y: 860
        active: window.active

        Style.CheckBox { objectName: "pageCheckBox" }
    }
    Scrim {
        objectName: "scrim"
        z: -1
        width: 10
        height: 10
        shown: window.active

        Style.CheckBox { objectName: "scrimCheckBox" }
    }
}
)QML";

// The opacity that the user sees.
qreal seenOpacity(QQuickItem* item)
{
    qreal opacity = 1;
    for (; item; item = item->parentItem()) {
        opacity *= item->opacity();
    }
    return opacity;
}

// `over` on top of `ground`.
QColor covered(const QColor& ground, const QColor& over)
{
    const auto mix = [&over](float a, float b) {
        return a * (1 - over.alphaF()) + b * over.alphaF();
    };
    return QColor::fromRgbF(mix(ground.redF(), over.redF()), mix(ground.greenF(), over.greenF()),
                            mix(ground.blueF(), over.blueF()));
}

bool near(const QColor& a, const QColor& b)
{
    return qAbs(a.red() - b.red()) <= 2 && qAbs(a.green() - b.green()) <= 2 && qAbs(a.blue() - b.blue()) <= 2;
}

// A pixel of the box, the track or the button, beside the edge, the mark, the knob and the text.
QColor ground(const QmlScene& s, QQuickItem* control)
{
    auto* box = control->property("indicator").value<QQuickItem*>();
    if (!box) {
        box = control->property("background").value<QQuickItem*>();
    }
    const QPointF point = box->mapToScene(QPointF(box->width() / 2, 3.5));
    return s.window()->grabWindow().pixelColor(int(point.x()), int(point.y())).toRgb();
}
// Moves the pointer off each control. Qt drops a move to the position where the pointer is already,
// for example from the test before, so there are two moves.
void leave(const QmlScene& s)
{
    QTest::mouseMove(s.window(), QPoint(395, 595));
    QTest::mouseMove(s.window(), QPoint(390, 590));
}
} // namespace

class TestControlStates : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void initTestCase()
    {
        // The offscreen platform has no hover effects of its own.
        QGuiApplication::styleHints()->setUseHoverEffects(true);
    }

    void hover_data()
    {
        QTest::addColumn<QString>("name");
        QTest::addColumn<bool>("checked");
        for (const char* name : {"plainCheckBox", "plainRadioButton", "plainSwitch", "plainSlider"}) {
            QTest::addRow("%s-off", name) << QString::fromLatin1(name) << false;
            QTest::addRow("%s-on", name) << QString::fromLatin1(name) << true;
        }
        QTest::newRow("plainButton-highlighted") << QStringLiteral("plainButton") << true;
    }

    void hover()
    {
        QFETCH(QString, name);
        QFETCH(bool, checked);
        QmlScene s;
        QVERIFY(s.load(scene));
        QQuickItem* control = s.item(name);
        QVERIFY(control);
        leave(s);
        control->setProperty("checked", checked);
        QTRY_VERIFY(near(ground(s, control), s.value(checked ? "accent" : "track").value<QColor>()));
        const QColor rest = ground(s, control);

        // The pointer is on the text, which is a part of the control.
        QTest::mouseMove(s.window(), s.center(control));
        QTRY_VERIFY(control->property("hovered").toBool());
        const QColor lit = covered(rest, s.value("hover").value<QColor>());
        QVERIFY(!near(rest, lit));
        QTRY_VERIFY(near(ground(s, control), lit));

        leave(s);
        QTRY_VERIFY(near(ground(s, control), rest));
    }

    void hoverOnAField_data()
    {
        QTest::addColumn<QString>("name");
        for (const char* name : {"plainTextField", "plainSearchField", "plainSpinBox"}) {
            QTest::newRow(name) << QString::fromLatin1(name);
        }
    }

    void hoverOnAField()
    {
        QFETCH(QString, name);
        QmlScene s;
        QVERIFY(s.load(scene));
        QQuickItem* control = s.item(name);
        QVERIFY(control);
        leave(s);
        QTRY_VERIFY(near(ground(s, control), s.value("field").value<QColor>()));
        QTest::mouseMove(s.window(), s.center(control));
        QTRY_VERIFY(near(ground(s, control), s.value("track").value<QColor>()));
    }

    // Qt gives a hover to a disabled control also. The control does not show it.
    void hoverOnADisabledControl_data()
    {
        QTest::addColumn<QString>("name");
        for (const char* type : {"CheckBox", "RadioButton", "Switch", "Slider", "Button", "FlatButton", "PlainButton",
                                 "ComboBox", "SpinBox", "ToolButton", "TextField", "ItemDelegate", "TabButton",
                                 "IconButton", "SearchField", "ShortcutField", "ColorButton", "ListRow"}) {
            QTest::newRow(type) << QStringLiteral("plain") + QString::fromLatin1(type);
        }
    }

    void hoverOnADisabledControl()
    {
        QFETCH(QString, name);
        QmlScene s;
        QVERIFY(s.load(scene));
        QQuickItem* control = s.item(name);
        QVERIFY(control);
        const auto picture = [&s, control] {
            return s.window()->grabWindow().copy(
                control->mapRectToScene(QRectF(0, 0, control->width(), control->height())).toRect());
        };
        // The colors change in an animation.
        const auto settle = [] {
            QTest::qWait(400);
        };
        leave(s);
        settle();
        const QImage rest = picture();
        QTest::mouseMove(s.window(), s.center(control));
        settle();
        QVERIFY(control->property("hovered").toBool());
        QVERIFY(picture() != rest);

        leave(s);
        QVERIFY(s.root()->setProperty("on", false));
        settle();
        const QImage dim = picture();
        QVERIFY(dim != rest);
        QTest::mouseMove(s.window(), s.center(control));
        settle();
        QVERIFY(control->property("hovered").toBool());
        QCOMPARE(picture(), dim);
    }

    // The parts of the design that are more than one control. `at` is the place of the pointer.
    void hoverOnAPart_data()
    {
        QTest::addColumn<QString>("name");
        QTest::addColumn<QPointF>("at");
        QTest::addColumn<bool>("lit");
        QTest::newRow("Segmented") << QStringLiteral("segmented") << QPointF(0.75, 0.5) << true;
        // The option that is on has the accent, and a click on it changes nothing.
        QTest::newRow("Segmented-on") << QStringLiteral("segmented") << QPointF(0.25, 0.5) << false;
        QTest::newRow("SwatchPicker") << QStringLiteral("swatchPicker") << QPointF(0.4, 0.5) << true;
        QTest::newRow("SwatchPicker-on") << QStringLiteral("swatchPicker") << QPointF(0.08, 0.5) << true;
        QTest::newRow("Tile") << QStringLiteral("tile") << QPointF(0.4, 0.5) << true;
        QTest::newRow("Tile-details") << QStringLiteral("tile") << QPointF(0.87, 0.5) << true;
        QTest::newRow("Tile-on") << QStringLiteral("tileOn") << QPointF(0.4, 0.5) << true;
        QTest::newRow("BigSlider") << QStringLiteral("bigSlider") << QPointF(0.8, 0.5) << true;
        QTest::newRow("ColorPicker-value") << QStringLiteral("colorPicker") << QPointF(0.7, 0.9) << true;
    }

    void hoverOnAPart()
    {
        QFETCH(QString, name);
        QFETCH(QPointF, at);
        QFETCH(bool, lit);
        QmlScene s;
        QVERIFY(s.load(scene));
        QQuickItem* part = s.item(name);
        QVERIFY(part);
        const QPoint point = part->mapToScene(QPointF(at.x() * part->width(), at.y() * part->height())).toPoint();
        const auto picture = [&s, part] {
            // The colors change in an animation.
            QTest::qWait(400);
            return s.window()->grabWindow().copy(
                part->mapRectToScene(QRectF(0, 0, part->width(), part->height())).toRect());
        };
        leave(s);
        const QImage rest = picture();
        QTest::mouseMove(s.window(), point);
        QCOMPARE(picture() != rest, lit);
        leave(s);
        QCOMPARE(picture(), rest);

        QVERIFY(s.root()->setProperty("on", false));
        const QImage off = picture();
        QTest::mouseMove(s.window(), point);
        QCOMPARE(picture(), off);
    }

    // An entry that becomes disabled while it is the current one stays highlighted for the menu.
    void aHighlightedMenuItemThatBecomesDisabled()
    {
        QmlScene s;
        QVERIFY(s.load(scene));
        QQuickItem* control = s.item(QStringLiteral("plainMenuItem"));
        QVERIFY(control);
        const auto color = [control] {
            return control->property("background").value<QQuickItem*>()->property("color").value<QColor>();
        };
        QVERIFY(control->setProperty("highlighted", true));
        QTRY_COMPARE(color(), s.value("selected").value<QColor>());
        QVERIFY(s.root()->setProperty("on", false));
        QTRY_COMPARE(color().alpha(), 0);
    }

    // A part that fades out does not make its controls dim for the first frame.
    void aPartThatFadesOut_data()
    {
        QTest::addColumn<QString>("name");
        QTest::newRow("PanelPage") << QStringLiteral("page");
        QTest::newRow("Scrim") << QStringLiteral("scrim");
    }

    void aPartThatFadesOut()
    {
        QFETCH(QString, name);
        QmlScene s;
        QVERIFY(s.load(scene));
        QQuickItem* part = s.item(name);
        QQuickItem* control = s.item(name + QStringLiteral("CheckBox"));
        QVERIFY(part && control);
        QTRY_COMPARE(part->opacity(), 1.0);
        QVERIFY(s.root()->setProperty("active", false));
        QVERIFY(!control->isEnabled());
        QCOMPARE(control->opacity(), 1.0);
        QTRY_COMPARE(part->opacity(), 0.0);
        QCOMPARE(control->opacity(), 1.0);
    }

    void disabled_data()
    {
        QTest::addColumn<QString>("name");
        for (const char* place : {"plain", "dimmed", "section"}) {
            for (const char* type : {"CheckBox", "RadioButton", "Switch", "Slider", "Button", "ComboBox", "SpinBox",
                                     "ToolButton", "TextField", "MenuItem", "ItemDelegate", "TabButton", "TabBar",
                                     "IconButton", "SearchField", "ShortcutField", "ColorButton", "ListRow"}) {
                QTest::addRow("%s-%s", place, type) << QString::fromLatin1(place) + QString::fromLatin1(type);
            }
        }
    }

    void disabled()
    {
        QFETCH(QString, name);
        QmlScene s;
        QVERIFY(s.load(scene));
        QQuickItem* control = s.item(name);
        QVERIFY(control);
        // The parts of each control that the user sees.
        QList<QQuickItem*> parts{control};
        for (const char* name :
             {"background", "contentItem", "indicator", "handle", "up.indicator", "down.indicator", "currentItem"}) {
            auto* part = QQmlProperty::read(control, QLatin1String(name)).value<QQuickItem*>();
            // The check of a menu item that is not checked has no opacity.
            if (part && part->isVisible() && part->opacity() > 0) {
                parts.append(part);
            }
        }
        // The Row with the number of a slider, and the icon and the keys of a menu item.
        for (QQuickItem* child : control->childItems()) {
            if (child->isVisible() && child->opacity() > 0 && !parts.contains(child)) {
                parts.append(child);
            }
        }
        QVERIFY(parts.size() > 1);
        const auto allAt = [&parts](qreal opacity) {
            return std::all_of(parts.cbegin(), parts.cend(), [opacity](QQuickItem* part) {
                return qFuzzyCompare(seenOpacity(part), opacity);
            });
        };
        QVERIFY(allAt(1));

        QVERIFY(s.root()->setProperty("on", false));
        QVERIFY(s.root()->setProperty("active", false));
        QVERIFY(!control->isEnabled());
        const qreal half = s.value("disabled").toReal();
        // The section fades. The control in it does not become dim for the first frame.
        if (name.startsWith(QLatin1String("section"))) {
            QCOMPARE(control->opacity(), 1.0);
        }
        QTRY_VERIFY(allAt(half));

        QVERIFY(s.root()->setProperty("on", true));
        QVERIFY(s.root()->setProperty("active", true));
        QTRY_VERIFY(allAt(1));
    }

    // A section that is on does not become dim when a part around it is disabled. Its controls do.
    void aSectionThatIsOnInADisabledPart()
    {
        QmlScene s;
        QVERIFY(s.load(scene));
        QQuickItem* control = s.item(QStringLiteral("activeSectionCheckBox"));
        QVERIFY(control);
        QVERIFY(s.root()->setProperty("on", false));
        QVERIFY(!control->isEnabled());
        QCOMPARE(seenOpacity(control), s.value("disabled").toReal());
    }

    void aSectionInASectionIsDimOnce()
    {
        QmlScene s;
        QVERIFY(s.load(scene));
        QQuickItem* control = s.item(QStringLiteral("nestedSectionCheckBox"));
        QVERIFY(control);
        QVERIFY(s.root()->setProperty("active", false));
        // After the fade. At a quarter, the value never comes back to a half.
        QTest::qWait(600);
        QCOMPARE(seenOpacity(control), s.value("disabled").toReal());
    }

    // The buttons of a SpinBox become smaller while they are pressed. A press at their edge counts.
    void spinBoxPressAtTheEdge()
    {
        QmlScene s;
        QVERIFY(s.load(scene));
        QQuickItem* control = s.item(QStringLiteral("plainSpinBox"));
        QVERIFY(control);
        s.settle();
        const int value = control->property("value").toInt();
        const QPoint edge = control->mapToScene(QPointF(control->width() - 1, control->height() / 2)).toPoint();
        QTest::mousePress(s.window(), Qt::LeftButton, {}, edge);
        QCOMPARE(QQmlProperty::read(control, QStringLiteral("up.pressed")).toBool(), true);
        QTest::qWait(150);
        QTest::mouseRelease(s.window(), Qt::LeftButton, {}, edge);
        QCOMPARE(control->property("value").toInt(), value + 1);
    }

    // At an end of its range, a SpinBox that is enabled has one dim button.
    void spinBoxAtTheEndOfItsRange()
    {
        QmlScene s;
        QVERIFY(s.load(scene));
        QQuickItem* control = s.item(QStringLiteral("plainSpinBox"));
        QVERIFY(control);
        const auto button = [control](const char* name) {
            return seenOpacity(QQmlProperty::read(control, QLatin1String(name)).value<QQuickItem*>());
        };
        const qreal half = s.value("disabled").toReal();
        control->setProperty("value", control->property("to"));
        QCOMPARE(button("up.indicator"), half);
        QCOMPARE(button("down.indicator"), 1.0);
        QVERIFY(s.root()->setProperty("on", false));
        QCOMPARE(button("up.indicator"), half);
        QCOMPARE(button("down.indicator"), half);
    }
};

QTEST_MAIN(TestControlStates)
#include "test_control_states.moc"
