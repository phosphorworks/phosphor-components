// SPDX-FileCopyrightText: 2026 Phosphor Works Team
// SPDX-License-Identifier: LGPL-2.1-or-later

// Behavioral tests for the shared placement components in Phosphor.Components:
// LayoutThumbnail, LayoutPicker, DisplayMap, CurveThumbnail, CurveEditorPanel,
// PackPreview, AlgorithmPreview, AlgorithmPreviewCard, and ProfileDiffView.

#include "QmlScene.h"

#include <QColor>
#include <QMetaObject>
#include <QVariantList>
#include <QVariantMap>
#include <QtQml/QQmlExtensionPlugin>
#include <QtQml/QQmlProperty>

#include <algorithm>
#include <cmath>
#include <limits>

Q_IMPORT_QML_PLUGIN(Phosphor_ComponentsPlugin)
Q_IMPORT_QML_PLUGIN(Phosphor_DesignPlugin)
Q_IMPORT_QML_PLUGIN(org_phosphor_animationPlugin)

class TestPlacementComponents : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void layoutThumbnailAspectFixedGeometryAndGuards()
    {
        QmlScene s;
        QVERIFY(s.load(R"QML(
import QtQuick
import Phosphor.Components

Window {
    width: 800
    height: 600

    QtObject {
        id: minimalSettings
        // Provides ZoneColorDefaults' color contract while omitting activeOpacity
        // and inactiveOpacity so LayoutThumbnail's undefined guards are exercised.
        property color highlightColor: "#336699"
        property color inactiveColor: "#223344"
        property color borderColor: "#445566"
    }

    Component.onCompleted: ZoneColorDefaults.settingsSource = minimalSettings
    Component.onDestruction: ZoneColorDefaults.settingsSource = null

    LayoutThumbnail {
        id: ultrawide
        objectName: "ultrawide"
        fitWidth: 260
        fitHeight: 160
        layout: ({
            displayName: "Ultrawide Three",
            aspectRatioClass: "ultrawide",
            zones: [
                { x: 0, y: 0, width: 0.33, height: 1, zoneNumber: 1 },
                { x: 0.33, y: 0, width: 0.34, height: 1, zoneNumber: 2 },
                { x: 0.67, y: 0, width: 0.33, height: 1, zoneNumber: 3 }
            ]
        })
    }

    LayoutThumbnail {
        id: fixedThumb
        objectName: "fixedThumb"
        showLabel: false
        useFixedGeometry: true
        fixedGeometry: ({ width: 2560, height: 1440 })
        layout: ({
            displayName: "Fixed Pixel Layout",
            zones: [
                null,
                { fixedGeometry: { x: 0, y: 0, width: 1280, height: 1440 }, zoneNumber: 1 },
                { fixedGeometry: { x: 1280, y: 0, width: 1280, height: 1440 }, zoneNumber: 2 }
            ]
        })
    }
}
)QML"));
        s.settle();

        QQuickItem* ultrawide = s.item(QStringLiteral("ultrawide"));
        QVERIFY(ultrawide);
        const qreal uwRatio = ultrawide->property("layoutAspectRatio").toReal();
        QVERIFY(std::abs(uwRatio - (21.0 / 9.0)) < 0.01);
        QVERIFY(ultrawide->implicitWidth() <= 260);
        QVERIFY(ultrawide->implicitHeight() <= 160);

        QQuickItem* fixedThumb = s.item(QStringLiteral("fixedThumb"));
        QVERIFY(fixedThumb);
        const qreal fixedRatio = fixedThumb->property("layoutAspectRatio").toReal();
        QVERIFY(std::abs(fixedRatio - (2560.0 / 1440.0)) < 0.01);
        const QVariantList normalized = fixedThumb->property("_normalizedZones").toList();
        // Null zone entry is skipped without warning.
        QCOMPARE(normalized.size(), 2);
        const QVariantMap firstZone = normalized[0].toMap();
        QVERIFY(std::abs(firstZone.value(QStringLiteral("width")).toReal() - 0.5) < 0.001);
        QVERIFY(std::abs(firstZone.value(QStringLiteral("height")).toReal() - 1.0) < 0.001);

        // Portrait aspect ratio and stripEmptyCaption switch the well cleanly.
        ultrawide->setProperty("layout",
                               QVariantMap{{QStringLiteral("displayName"), QStringLiteral("Portrait")},
                                           {QStringLiteral("aspectRatioClass"), QStringLiteral("portrait")},
                                           {QStringLiteral("zones"), QVariantList{}}});
        ultrawide->setProperty("stripEmptyCaption", QStringLiteral("Empty strip"));
        s.settle();
        QVERIFY(std::abs(ultrawide->property("layoutAspectRatio").toReal() - (9.0 / 16.0)) < 0.01);
        QQuickItem* stripEmpty = nullptr;
        for (QQuickItem* item : QmlScene::descendants(ultrawide)) {
            if (item->objectName() == QLatin1String("layoutThumbnailStripEmpty")) {
                stripEmpty = item;
                break;
            }
        }
        QVERIFY(stripEmpty && stripEmpty->isVisible());
    }

    /// The card is opaque until its host draws a blur behind it.
    void popupFrameIsGlassOnlyOverABlur()
    {
        QmlScene s;
        QVERIFY(s.load(R"QML(
import QtQuick
import Phosphor.Components
import Phosphor.Design

Window {
    width: 400
    height: 300

    PopupFrame {
        objectName: "card"
        readonly property color glass: Theme.shellSurface
        readonly property color solid: Theme.surface
        anchors.centerIn: parent
        width: 200
        height: 100
    }
}
)QML"));
        auto* const card = s.item(QStringLiteral("card"));
        QVERIFY(card);
        const auto* const anchor = s.item(QStringLiteral("shaderAnchor"));
        QVERIFY(anchor);
        const QObject* const body = anchor->childItems().constFirst();
        const auto color = [](const QObject* object, const char* name) {
            return object->property(name).value<QColor>();
        };
        QVERIFY(color(card, "glass").alphaF() < 1.0f);
        QCOMPARE(card->property("backdropBlurred"), QVariant(false));
        QCOMPARE(color(body, "color"), color(card, "solid"));
        QCOMPARE(color(body, "color").alphaF(), 1.0f);
        QVERIFY(card->property("backdropRadius").toReal() > 0);

        QVERIFY(card->setProperty("backdropBlurred", true));
        QCOMPARE(color(body, "color"), color(card, "glass"));
        QVERIFY(card->setProperty("backdropBlurred", false));
        QCOMPARE(color(body, "color").alphaF(), 1.0f);
    }

    void selectedZoneHasAnEdgeInTheHighlightColor()
    {
        QmlScene s;
        QVERIFY(s.load(R"QML(
import QtQuick
import Phosphor.Components

Window {
    width: 200
    height: 120

    ZonePreview {
        objectName: "preview"
        anchors.fill: parent
        animationDuration: 0
        highlightColor: "#80336699"
        borderColor: "#445566"
        selectedZoneIndex: 1
        zones: [
            { relativeGeometry: { x: 0, y: 0, width: 0.5, height: 1 }, zoneNumber: 1 },
            { relativeGeometry: { x: 0.5, y: 0, width: 0.5, height: 1 }, zoneNumber: 2 }
        ]
    }
}
)QML"));
        s.settle();

        QList<QQuickItem*> zones;
        for (QQuickItem* item : QmlScene::descendants(s.item(QStringLiteral("preview")))) {
            if (item->objectName() == QLatin1String("zonePreviewZone")) {
                zones.append(item);
            }
        }
        QCOMPARE(zones.size(), 2);
        const auto edge = [](QQuickItem* zone) {
            return QQmlProperty(zone, QStringLiteral("border.color")).read().value<QColor>();
        };
        QCOMPARE(edge(zones[0]), QColor(0x44, 0x55, 0x66));
        QTRY_COMPARE(edge(zones[1]), QColor(0x33, 0x66, 0x99));
    }

    // The numbers have the sizes of LayoutPreview, also in a small and in a large zone.
    void zoneNumbersHaveTheSizesOfTheDesign()
    {
        QmlScene s;
        QVERIFY(s.load(R"QML(
import QtQuick
import Phosphor.Components

Window {
    width: 400
    height: 200

    ZonePreview {
        objectName: "preview"
        width: 400
        height: 200
        zonePadding: 0
        edgeGap: 0
        zones: [
            { relativeGeometry: { x: 0, y: 0, width: 0.5, height: 1 }, zoneNumber: 1 },
            { relativeGeometry: { x: 0.5, y: 0, width: 0.125, height: 1 }, zoneNumber: 2 },
            { relativeGeometry: { x: 0.625, y: 0, width: 0.05, height: 1 }, zoneNumber: 3 }
        ]
    }
}
)QML"));
        s.settle();
        const auto sizesNow = [&s]() {
            QHash<QString, int> sizes;
            for (QQuickItem* item : QmlScene::descendants(s.item(QStringLiteral("preview")))) {
                const QQuickItem* const zone = item->parentItem();
                if (zone && zone->objectName() == QLatin1String("zonePreviewZone")
                    && item->property("text").isValid()) {
                    sizes.insert(item->property("text").toString(),
                                 QQmlProperty(item, QStringLiteral("font.pixelSize")).read().toInt());
                }
            }
            return sizes;
        };
        QHash<QString, int> sizes = sizesNow();
        QCOMPARE(sizes.value(QStringLiteral("1")), 22);
        QCOMPARE(sizes.value(QStringLiteral("2")), 18);
        QCOMPARE(sizes.value(QStringLiteral("3")), 11);

        // The scale of the user makes them larger, and a digit stays inside its zone.
        s.item(QStringLiteral("preview"))->setProperty("fontSizeScale", 3.0);
        sizes = sizesNow();
        QCOMPARE(sizes.value(QStringLiteral("1")), 66);
        QCOMPARE(sizes.value(QStringLiteral("2")), 30);
        QCOMPARE(sizes.value(QStringLiteral("3")), 12);
    }

    // The numbers are quiet, and a user can read them in both schemes.
    void zoneNumbersHaveContrastInBothSchemes()
    {
        for (const char* scheme : {"dark", "light"}) {
            QmlScene s;
            QVERIFY(s.load(QByteArray(R"QML(
import QtQuick
import Phosphor.Components
import Phosphor.Design as Design

Window {
    width: 200
    height: 200
    Component.onCompleted: Design.Theme.scheme = "SCHEME"

    ZonePreview {
        objectName: "preview"
        anchors.fill: parent
        animationDuration: 0
        zones: [{ relativeGeometry: { x: 0, y: 0, width: 1, height: 1 }, zoneNumber: 1 }]
    }
}
)QML")
                               .replace("SCHEME", scheme)));
            s.settle();
            QQuickItem* number = nullptr;
            for (QQuickItem* item : QmlScene::descendants(s.item(QStringLiteral("preview")))) {
                if (item->property("text").toString() == QLatin1String("1")) {
                    number = item;
                }
            }
            QVERIFY(number);
            const auto colorOf = [](QQuickItem* item) {
                return item->property("color").value<QColor>();
            };
            // The colors of the scheme fade in.
            const bool light = qstrcmp(scheme, "light") == 0;
            QTRY_VERIFY(light ? colorOf(number).lightness() < 60 && colorOf(number->parentItem()).lightness() > 220
                              : colorOf(number).lightness() > 220 && colorOf(number->parentItem()).lightness() < 60);
            const auto contrast = [&] {
                const QColor text = colorOf(number);
                const QColor tile = colorOf(number->parentItem());
                const qreal a = number->opacity();
                const auto luminance = [](qreal r, qreal g, qreal b) {
                    const auto linear = [](qreal c) {
                        return c <= 0.04045 ? c / 12.92 : std::pow((c + 0.055) / 1.055, 2.4);
                    };
                    return 0.2126 * linear(r) + 0.7152 * linear(g) + 0.0722 * linear(b);
                };
                const qreal one =
                    luminance(text.redF() * a + tile.redF() * (1 - a), text.greenF() * a + tile.greenF() * (1 - a),
                              text.blueF() * a + tile.blueF() * (1 - a));
                const qreal two = luminance(tile.redF(), tile.greenF(), tile.blueF());
                return (std::max(one, two) + 0.05) / (std::min(one, two) + 0.05);
            };
            QCOMPARE_GT(contrast(), 5.0);
            QCOMPARE(number->opacity(), light ? 0.72 : 0.6);
        }
    }

    void layoutPickerSelectionFilteringKeyboardAndEmpty()
    {
        QmlScene s;
        QVERIFY(s.load(R"QML(
import QtQuick
import Phosphor.Components

Window {
    id: win

    property string hostLayoutId: ""
    property string pickedId: "<unset>"
    property int pickCount: 0
    property bool acceptPicks: true

    width: 600
    height: 600

    LayoutPicker {
        id: picker
        objectName: "picker"
        width: 280
        currentLayoutId: win.hostLayoutId
        showPreview: true
        showNoneOption: true
        noneText: "Default"
        showExplicitNoneOption: true
        explicitNoneText: "Disabled"
        explicitNoneValue: "none"
        categoryOrder: [1, 0]
        categoryLabels: ({ "0": "Manual", "1": "Dynamic" })
        layouts: [
            { id: "halves", name: "Halves", category: 0, zones: [{ x: 0, y: 0, width: 0.5, height: 1 }] },
            { id: "columns", name: "Columns", category: 1, zones: [{ x: 0, y: 0, width: 1, height: 1 }] },
            { id: "strip", name: "Strip", category: 2, zones: [{ x: 0, y: 0, width: 0.5, height: 1 }] }
        ]
        onLayoutSelected: layoutId => {
            win.pickedId = layoutId;
            win.pickCount += 1;
            if (win.acceptPicks)
                win.hostLayoutId = layoutId;
        }
    }

    LayoutPicker {
        id: emptyPicker
        objectName: "emptyPicker"
        y: 120
        width: 280
        showNoneOption: false
        layouts: []
    }
}
)QML"));
        s.settle();

        QQuickItem* picker = s.item(QStringLiteral("picker"));
        QVERIFY(picker);

        // Entries order: Default (""), explicit none ("none"), category 1 ("columns"),
        // category 0 ("halves"), category 2 ("strip").
        const QVariantList entries = picker->property("entries").toList();
        QCOMPARE(entries.size(), 5);
        QCOMPARE(entries[0].toMap().value(QStringLiteral("id")).toString(), QString());
        QCOMPARE(entries[1].toMap().value(QStringLiteral("id")).toString(), QStringLiteral("none"));
        QCOMPARE(entries[2].toMap().value(QStringLiteral("id")).toString(), QStringLiteral("columns"));
        QCOMPARE(entries[3].toMap().value(QStringLiteral("id")).toString(), QStringLiteral("halves"));
        QCOMPARE(entries[4].toMap().value(QStringLiteral("id")).toString(), QStringLiteral("strip"));

        // Open the popup and click the "Columns" entry.
        QQuickItem* trigger = nullptr;
        for (QQuickItem* item : QmlScene::descendants(picker)) {
            if (item->objectName() == QLatin1String("layoutPickerTrigger")) {
                trigger = item;
                break;
            }
        }
        QVERIFY(trigger);
        s.click(trigger);
        QTRY_VERIFY(!s.openPopups().isEmpty());
        s.settle();

        QQuickItem* columnsEntry = nullptr;
        for (QObject* popup : s.openPopups()) {
            auto* content = popup->property("contentItem").value<QQuickItem*>();
            QVERIFY(content);
            for (QQuickItem* item : QmlScene::descendants(content)) {
                if (item->objectName() == QLatin1String("layoutPickerEntry")
                    && item->property("entryId").toString() == QLatin1String("columns")) {
                    columnsEntry = item;
                    break;
                }
            }
        }
        QVERIFY(columnsEntry);
        s.click(columnsEntry);
        QTRY_COMPARE(s.value("pickCount").toInt(), 1);
        QCOMPARE(s.value("pickedId").toString(), QStringLiteral("columns"));
        QCOMPARE(picker->property("currentLayoutId").toString(), QStringLiteral("columns"));
        QCOMPARE(picker->property("displayText").toString(), QStringLiteral("Columns"));

        // Host binding survives picks: changing win.hostLayoutId still updates picker.currentLayoutId.
        s.root()->setProperty("hostLayoutId", QStringLiteral("halves"));
        s.settle();
        QCOMPARE(picker->property("currentLayoutId").toString(), QStringLiteral("halves"));
        QCOMPARE(picker->property("displayText").toString(), QStringLiteral("Halves"));

        // Vetoing a pick leaves currentLayoutId untouched (data in, signals out).
        s.root()->setProperty("acceptPicks", false);
        s.click(trigger);
        QTRY_VERIFY(!s.openPopups().isEmpty());
        s.settle();
        // Navigate Down (from "halves" index 3 -> "strip" index 4) and press Space.
        s.key(Qt::Key_Down);
        s.key(Qt::Key_Space);
        QTRY_COMPARE(s.value("pickCount").toInt(), 2);
        QCOMPARE(s.value("pickedId").toString(), QStringLiteral("strip"));
        QCOMPARE(picker->property("currentLayoutId").toString(), QStringLiteral("halves"));

        // Filtering to category 0 keeps leading options plus manual layouts only.
        picker->setProperty("layoutFilter", 0);
        s.settle();
        const QVariantList filtered = picker->property("entries").toList();
        QCOMPARE(filtered.size(), 3);
        QCOMPARE(filtered[2].toMap().value(QStringLiteral("id")).toString(), QStringLiteral("halves"));

        // Empty picker opens with a readable placeholder instead of a tiny sliver.
        QQuickItem* emptyPicker = s.item(QStringLiteral("emptyPicker"));
        QVERIFY(emptyPicker);
        QVERIFY(QMetaObject::invokeMethod(emptyPicker, "open"));
        QTRY_VERIFY(!s.openPopups().isEmpty());
        s.settle();
        QQuickItem* emptyLabel = nullptr;
        for (QObject* popup : s.openPopups()) {
            auto* content = popup->property("contentItem").value<QQuickItem*>();
            QVERIFY(content);
            for (QQuickItem* item : QmlScene::descendants(content)) {
                if (item->objectName() == QLatin1String("layoutPickerEmptyLabel")) {
                    emptyLabel = item;
                    break;
                }
            }
        }
        QVERIFY(emptyLabel && emptyLabel->isVisible());
        QVERIFY(QMetaObject::invokeMethod(emptyPicker, "close"));
    }

    void displayMapAllScreenPickBindingsAndSanitization()
    {
        QmlScene s;
        QVERIFY(s.load(R"QML(
import QtQuick
import Phosphor.Components

Window {
    id: win

    property string hostScreen: "DP-1"
    property var pickedNames: []
    property bool acceptPicks: true

    width: 720
    height: 400

    DisplayMap {
        id: map
        objectName: "displayMap"
        width: 680
        selectedScreenName: win.hostScreen
        showAll: true
        allLabel: "All displays"
        physicalOnly: true
        screens: [
            { name: "DP-1", x: 0, y: 0, width: 2560, height: 1440, label: "Left", overrideCount: 2, hasOverrides: true },
            { name: "DP-1/vs:0", x: 0, y: 0, width: 1280, height: 1440, label: "Virtual 1", isVirtual: true },
            { name: "DP-2", x: 2560, y: 180, width: 1920, height: 1080, label: "Right", overrideCount: 0, hasOverrides: false }
        ]
        onScreenPicked: name => {
            const next = win.pickedNames.slice();
            next.push(name);
            win.pickedNames = next;
            if (win.acceptPicks)
                win.hostScreen = name;
        }
    }
}
)QML"));
        s.settle();

        QQuickItem* map = s.item(QStringLiteral("displayMap"));
        QVERIFY(map);
        // Virtual child is collapsed when physicalOnly is true.
        QCOMPARE(map->property("visibleScreens").toList().size(), 2);

        // Clicking "All displays" emits screenPicked("") and host updates selectedScreenName.
        QQuickItem* allButton = s.item(QStringLiteral("displayMapAllButton"));
        QVERIFY(allButton);
        s.click(allButton);
        QCOMPARE(map->property("selectedScreenName").toString(), QString());
        QCOMPARE(s.value("pickedNames").toStringList(), QStringList{QString()});

        // Clicking the DP-2 tile inside the embedded ScreenMap emits "DP-2".
        QQuickItem* screenMap = s.item(QStringLiteral("displayMapScreenMap"));
        QVERIFY(screenMap);
        QQuickItem* dp2Tile = nullptr;
        for (QQuickItem* item : QmlScene::descendants(screenMap)) {
            if (item->property("modelData").toMap().value(QStringLiteral("name")).toString() == QLatin1String("DP-2")) {
                dp2Tile = item;
                break;
            }
        }
        QVERIFY(dp2Tile);
        s.click(dp2Tile);
        QCOMPARE(map->property("selectedScreenName").toString(), QStringLiteral("DP-2"));
        QCOMPARE(screenMap->property("current").toString(), QStringLiteral("DP-2"));
        QCOMPARE(s.value("pickedNames").toStringList(), (QStringList{QString(), QStringLiteral("DP-2")}));

        // Clicking the DP-1 override pill switches selection back to DP-1.
        QQuickItem* pill = s.item(QStringLiteral("displayMapOverridePill"));
        QVERIFY(pill);
        s.click(pill);
        QCOMPARE(map->property("selectedScreenName").toString(), QStringLiteral("DP-1"));
        QCOMPARE(screenMap->property("current").toString(), QStringLiteral("DP-1"));

        // Vetoed pick keeps host binding intact and restores ScreenMap.current.
        s.root()->setProperty("acceptPicks", false);
        s.click(dp2Tile);
        QCOMPARE(map->property("selectedScreenName").toString(), QStringLiteral("DP-1"));
        QCOMPARE(screenMap->property("current").toString(), QStringLiteral("DP-1"));

        // External host change still updates DisplayMap and ScreenMap.
        s.root()->setProperty("hostScreen", QStringLiteral("DP-2"));
        s.settle();
        QCOMPARE(map->property("selectedScreenName").toString(), QStringLiteral("DP-2"));
        QCOMPARE(screenMap->property("current").toString(), QStringLiteral("DP-2"));

        // Disabling physicalOnly exposes the virtual screen. Hiding showAll hides the All button.
        map->setProperty("physicalOnly", false);
        map->setProperty("showAll", false);
        s.settle();
        QCOMPARE(map->property("visibleScreens").toList().size(), 3);
        QCOMPARE(allButton->isVisible(), false);

        // Non-finite geometry and non-finite overrideCount sanitize cleanly to fallback 16:9 tiles.
        const QVariantList badScreens{QVariantMap{{QStringLiteral("name"), QStringLiteral("DP-3")},
                                                  {QStringLiteral("x"), std::nan("")},
                                                  {QStringLiteral("y"), std::numeric_limits<double>::infinity()},
                                                  {QStringLiteral("width"), std::nan("")},
                                                  {QStringLiteral("height"), 1080},
                                                  {QStringLiteral("overrideCount"), std::nan("")}},
                                      QVariantMap{{QStringLiteral("name"), QStringLiteral("DP-4")},
                                                  {QStringLiteral("x"), 0},
                                                  {QStringLiteral("y"), 0},
                                                  {QStringLiteral("width"), 1920},
                                                  {QStringLiteral("height"), 1080},
                                                  {QStringLiteral("overrideCount"), 2.9}}};
        map->setProperty("screens", badScreens);
        s.settle();
        const QVariantList sanitized = map->property("visibleScreens").toList();
        QCOMPARE(sanitized.size(), 2);
        QCOMPARE(sanitized[0].toMap().value(QStringLiteral("width")).toReal(), 1920.0);
        QCOMPARE(sanitized[0].toMap().value(QStringLiteral("overrideCount")).toInt(), 0);
        QCOMPARE(sanitized[1].toMap().value(QStringLiteral("overrideCount")).toInt(), 2);
    }

    void curveMathAndThumbnailSampling()
    {
        QmlScene s;
        QVERIFY(s.load(R"QML(
import QtQuick
import Phosphor.Components
import "qrc:/qt/qml/Phosphor/Components/CurveMath.js" as CurveMath

Window {
    property int clicks: 0

    width: 400
    height: 300

    function evalBezier(t, x1, y1, x2, y2) {
        return CurveMath.evaluateBezier(t, x1, y1, x2, y2);
    }

    function evalSpring(t, omega, zeta, v0) {
        return CurveMath.evaluateSpring(t, omega, zeta, v0);
    }

    CurveThumbnail {
        id: bezierThumb
        objectName: "bezierThumb"
        x: 20
        y: 20
        timingMode: 0
        curve: "cubic-bezier(0.00, 0.00, 1.00, 1.00)"
        onClicked: clicks += 1
    }

    CurveThumbnail {
        id: springThumb
        objectName: "springThumb"
        x: 140
        y: 20
        timingMode: 1
        omega: 12
        zeta: 0.4
    }
}
)QML"));
        s.settle();

        QQuickItem* bezierThumb = s.item(QStringLiteral("bezierThumb"));
        QQuickItem* springThumb = s.item(QStringLiteral("springThumb"));
        QVERIFY(bezierThumb);
        QVERIFY(springThumb);

        auto sampleAt = [](QQuickItem* item, qreal t, qreal& out) {
            QVariant result;
            if (!QMetaObject::invokeMethod(item, "sample", Q_RETURN_ARG(QVariant, result), Q_ARG(QVariant, t)))
                return false;
            out = result.toReal();
            return true;
        };

        auto evalBezier = [&](qreal t, qreal x1, qreal y1, qreal x2, qreal y2, qreal& out) {
            QVariant result;
            if (!QMetaObject::invokeMethod(s.root(), "evalBezier", Q_RETURN_ARG(QVariant, result), Q_ARG(QVariant, t),
                                           Q_ARG(QVariant, x1), Q_ARG(QVariant, y1), Q_ARG(QVariant, x2),
                                           Q_ARG(QVariant, y2)))
                return false;
            out = result.toReal();
            return true;
        };

        auto evalSpring = [&](qreal t, qreal omega, qreal zeta, qreal v0, qreal& out) {
            QVariant result;
            if (!QMetaObject::invokeMethod(s.root(), "evalSpring", Q_RETURN_ARG(QVariant, result), Q_ARG(QVariant, t),
                                           Q_ARG(QVariant, omega), Q_ARG(QVariant, zeta), Q_ARG(QVariant, v0)))
                return false;
            out = result.toReal();
            return true;
        };

        // Linear cubic-bezier evaluates to identity.
        qreal v = 0;
        QVERIFY(sampleAt(bezierThumb, 0.0, v));
        QVERIFY(std::abs(v - 0.0) < 0.001);
        QVERIFY(sampleAt(bezierThumb, 0.5, v));
        QVERIFY(std::abs(v - 0.5) < 0.001);
        QVERIFY(sampleAt(bezierThumb, 1.0, v));
        QVERIFY(std::abs(v - 1.0) < 0.001);

        // Steep valid cubic-beziers converge accurately without diverging.
        qreal steep1 = 0;
        qreal steep2 = 0;
        qreal steep3 = 0;
        qreal steep4 = 0;
        QVERIFY(evalBezier(0.99, 1.0, 0.0, 1.0, 1.0, steep1));
        QVERIFY(evalBezier(0.01, 0.0, 0.0, 0.0, 1.0, steep2));
        QVERIFY(evalBezier(0.49, 1.0, 0.0, 0.0, 1.0, steep3));
        QVERIFY(evalBezier(0.51, 1.0, 0.0, 0.0, 1.0, steep4));
        QVERIFY(std::isfinite(steep1) && steep1 > 0.7 && steep1 <= 1.0);
        QVERIFY(std::isfinite(steep2) && steep2 >= 0.0 && steep2 < 0.3);
        QVERIFY(std::isfinite(steep3) && steep3 > 0.0 && steep3 < 0.5);
        QVERIFY(steep3 < steep4);

        // Initial velocity sign matches +v0 across underdamped, critical, and overdamped springs.
        const qreal dt = 1e-4;
        const qreal v0 = 5.0;
        for (const qreal zeta : {0.5, 1.0, 1.5}) {
            qreal s0 = 0;
            qreal s1 = 0;
            QVERIFY(evalSpring(0.0, 10.0, zeta, v0, s0));
            QVERIFY(evalSpring(dt, 10.0, zeta, v0, s1));
            const qreal deriv = (s1 - s0) / dt;
            QVERIFY2(std::abs(deriv - v0) < 0.1,
                     qPrintable(QStringLiteral("zeta=%1 gave x'(0)=%2, expected %3").arg(zeta).arg(deriv).arg(v0)));
        }

        // CSS keywords, bounce curves, elastic curves, and "spring:omega,zeta" wire format.
        bezierThumb->setProperty("curve", QStringLiteral("ease-in-out"));
        s.settle();
        QVERIFY(sampleAt(bezierThumb, 0.5, v));
        QVERIFY(std::abs(v - 0.5) < 0.01);

        bezierThumb->setProperty("curve", QStringLiteral("bounce-out:1.00,3"));
        s.settle();
        qreal bounceMid = 0;
        qreal bounceEnd = 0;
        QVERIFY(sampleAt(bezierThumb, 0.5, bounceMid));
        QVERIFY(sampleAt(bezierThumb, 1.0, bounceEnd));
        QVERIFY(bounceMid > 0.5 && bounceEnd == 1.0);

        bezierThumb->setProperty("curve", QStringLiteral("elastic-out:1.40,0.30"));
        s.settle();
        qreal elasticMax = 0;
        for (int i = 0; i <= 40; ++i) {
            QVERIFY(sampleAt(bezierThumb, i / 40.0, v));
            elasticMax = std::max(elasticMax, v);
        }
        QVERIFY(elasticMax > 1.15);

        bezierThumb->setProperty("curve", QStringLiteral("spring:12,0.5"));
        s.settle();
        qreal parsedSpringMax = 0;
        for (int i = 0; i <= 40; ++i) {
            QVERIFY(sampleAt(bezierThumb, i / 40.0, v));
            parsedSpringMax = std::max(parsedSpringMax, v);
        }
        QVERIFY(parsedSpringMax > 1.1);

        // Underdamped spring (zeta = 0.4) starts at 0, overshoots > 1.0, and settles near 1.0.
        QVERIFY(sampleAt(springThumb, 0.0, v));
        QVERIFY(std::abs(v) < 0.001);
        qreal springMax = 0;
        for (int i = 0; i <= 40; ++i) {
            QVERIFY(sampleAt(springThumb, i / 40.0, v));
            springMax = std::max(springMax, v);
        }
        QVERIFY(springMax > 1.1);
        QVERIFY(sampleAt(springThumb, 1.0, v));
        QVERIFY(std::abs(v - 1.0) < 0.05);

        // Clicking CurveThumbnail emits clicked().
        s.click(bezierThumb);
        QCOMPARE(s.value("clicks").toInt(), 1);
    }

    void curveEditorPanelWorkflow()
    {
        QmlScene s;
        QVERIFY(s.load(R"QML(
import QtQuick
import Phosphor.Components

Window {
    property string appliedCurve: ""
    property real appliedOmega: 0
    property real appliedZeta: 0
    property int appliedDuration: 0
    property int resetCount: 0

    width: 600
    height: 700

    CurveEditorPanel {
        id: panel
        objectName: "panel"
        width: 480
        timingMode: 0
        curve: "cubic-bezier(0.33, 1.00, 0.68, 1.00)"
        omega: 12
        zeta: 0.8
        duration: 150
        showDuration: true
        onCurveApplied: c => appliedCurve = c
        onSpringApplied: (w, z) => {
            appliedOmega = w;
            appliedZeta = z;
        }
        onDurationApplied: d => appliedDuration = d
        onResetRequested: resetCount += 1
    }
}
)QML"));
        s.settle();

        QQuickItem* panel = s.item(QStringLiteral("panel"));
        QVERIFY(panel);
        QCOMPARE(panel->property("dirty").toBool(), false);

        // Move duration slider while focused then Reset: binding stays alive and updates the thumb.
        QQuickItem* durSlider = s.item(QStringLiteral("curveDurationSlider"));
        QVERIFY(durSlider);
        durSlider->forceActiveFocus();
        durSlider->setProperty("value", 300.0);
        QVERIFY(QMetaObject::invokeMethod(durSlider, "moved"));
        s.settle();
        QCOMPARE(panel->property("workingDuration").toInt(), 300);
        QCOMPARE(panel->property("dirty").toBool(), true);

        QQuickItem* resetButton = s.item(QStringLiteral("curveEditorResetButton"));
        QVERIFY(resetButton);
        s.click(resetButton);
        s.settle();
        QCOMPARE(panel->property("workingDuration").toInt(), 150);
        QCOMPARE(durSlider->property("value").toInt(), 150);
        QCOMPARE(s.value("resetCount").toInt(), 1);

        // Edit PointField's InputField while focused, then click a preset and verify it updates.
        QQuickItem* fieldX1 = s.item(QStringLiteral("curveFieldX1"));
        QVERIFY(fieldX1);
        QQuickItem* inputX1 = nullptr;
        for (QQuickItem* item : QmlScene::descendants(fieldX1)) {
            if (item->objectName() == QLatin1String("curvePointInput")) {
                inputX1 = item;
                break;
            }
        }
        QVERIFY(inputX1);
        inputX1->forceActiveFocus();
        inputX1->setProperty("text", QStringLiteral("0.20"));
        QVERIFY(QMetaObject::invokeMethod(inputX1, "editingFinished"));
        s.settle();
        QCOMPARE(panel->property("workingCurve").toString(), QStringLiteral("cubic-bezier(0.20, 1.00, 0.68, 1.00)"));
        QCOMPARE(inputX1->hasActiveFocus(), true);

        // Click the "Linear" preset -> InputField must update to "0.00" (binding not severed).
        QQuickItem* linearPreset = nullptr;
        for (QQuickItem* item : QmlScene::descendants(panel)) {
            if (item->objectName() == QLatin1String("curveEditorPresetButton")
                && item->property("modelData").toMap().value(QStringLiteral("label")).toString()
                    == QLatin1String("Linear")) {
                linearPreset = item;
                break;
            }
        }
        QVERIFY(linearPreset);
        s.click(linearPreset);
        s.settle();
        QCOMPARE(panel->property("dirty").toBool(), true);
        QCOMPARE(panel->property("workingCurve").toString(), QStringLiteral("cubic-bezier(0.00, 0.00, 1.00, 1.00)"));
        QCOMPARE(inputX1->property("text").toString(), QStringLiteral("0.00"));

        // Click Apply -> emits curveApplied and durationApplied, clears dirty.
        QQuickItem* applyButton = s.item(QStringLiteral("curveEditorApplyButton"));
        QVERIFY(applyButton);
        s.click(applyButton);
        QCOMPARE(s.value("appliedCurve").toString(), QStringLiteral("cubic-bezier(0.00, 0.00, 1.00, 1.00)"));
        QCOMPARE(s.value("appliedDuration").toInt(), 150);
        QCOMPARE(panel->property("dirty").toBool(), false);

        // Switch to Spring mode, move omega/zeta sliders, then click Bouncy preset -> sliders follow.
        QQuickItem* seg = s.item(QStringLiteral("curveEditorModeSegmented"));
        QVERIFY(seg);
        QVERIFY(QMetaObject::invokeMethod(seg, "picked", Q_ARG(QVariant, 1)));
        s.settle();
        QCOMPARE(panel->property("workingMode").toInt(), 1);
        QCOMPARE(panel->property("dirty").toBool(), true);

        QQuickItem* omegaSlider = s.item(QStringLiteral("curveOmegaSlider"));
        QQuickItem* zetaSlider = s.item(QStringLiteral("curveZetaSlider"));
        QVERIFY(omegaSlider && zetaSlider);
        omegaSlider->forceActiveFocus();
        omegaSlider->setProperty("value", 25.0);
        QVERIFY(QMetaObject::invokeMethod(omegaSlider, "moved"));
        zetaSlider->setProperty("value", 1.4);
        QVERIFY(QMetaObject::invokeMethod(zetaSlider, "moved"));
        s.settle();
        QCOMPARE(omegaSlider->hasActiveFocus(), true);

        QQuickItem* bouncyPreset = nullptr;
        for (QQuickItem* item : QmlScene::descendants(panel)) {
            if (item->objectName() == QLatin1String("curveEditorPresetButton")
                && item->property("modelData").toMap().value(QStringLiteral("label")).toString()
                    == QLatin1String("Bouncy")) {
                bouncyPreset = item;
                break;
            }
        }
        QVERIFY(bouncyPreset);
        s.click(bouncyPreset);
        s.settle();
        QVERIFY(std::abs(omegaSlider->property("value").toReal() - 10.0) < 0.01);
        QVERIFY(std::abs(zetaSlider->property("value").toReal() - 0.5) < 0.01);
        s.click(applyButton);
        QVERIFY(std::abs(s.value("appliedOmega").toReal() - 10.0) < 0.01);
        QVERIFY(std::abs(s.value("appliedZeta").toReal() - 0.5) < 0.01);

        // Reset restores external timingMode (0) and syncs modeSegmented.value via Binding.
        s.click(resetButton);
        s.settle();
        QCOMPARE(s.value("resetCount").toInt(), 2);
        QCOMPARE(panel->property("workingMode").toInt(), 0);
        QCOMPARE(seg->property("value").toInt(), 0);
        QCOMPARE(panel->property("dirty").toBool(), false);

        // Simulated handle drag on CurveEditor clamps y to [-2, 2] without runaway Y-bound zoom.
        QQuickItem* graph = s.item(QStringLiteral("curveEditorGraph"));
        QVERIFY(graph);
        const qreal highBefore = graph->property("high").toReal();
        graph->setProperty("x2", 0.75);
        graph->setProperty("y2", 5.0);
        QVERIFY(QMetaObject::invokeMethod(graph, "edited"));
        s.settle();
        QCOMPARE(panel->property("workingCurve").toString(), QStringLiteral("cubic-bezier(0.33, 1.00, 0.75, 2.00)"));
        QCOMPARE(graph->property("high").toReal(), highBefore);
    }

    void packPreviewStatesAndCustomSlot()
    {
        QmlScene s;
        QVERIFY(s.load(R"QML(
import QtQuick
import Phosphor.Components

Window {
    width: 600
    height: 400

    PackPreview {
        id: builtIn
        objectName: "builtIn"
        width: 320
        height: 180
        previewKind: "zone"
        active: true
        loading: false
        errorText: ""
    }

    PackPreview {
        id: custom
        objectName: "custom"
        y: 200
        width: 320
        height: 180
        active: true
        loading: false

        Rectangle {
            objectName: "injectedCanvas"
            anchors.fill: parent
            color: "#112233"
        }
    }
}
)QML"));
        s.settle();

        QQuickItem* builtIn = s.item(QStringLiteral("builtIn"));
        QVERIFY(builtIn);
        QCOMPARE(builtIn->property("effectiveStatus").toString(), QStringLiteral("ready"));
        QQuickItem* stage = s.item(QStringLiteral("packPreviewBuiltInStage"));
        QVERIFY(stage && stage->isVisible());

        // Switching previewKind toggles the built-in samples.
        for (const QString& kind : {QStringLiteral("zone"), QStringLiteral("decoration"), QStringLiteral("animation"),
                                    QStringLiteral("pointer")}) {
            builtIn->setProperty("previewKind", kind);
            s.settle();
            QCOMPARE(builtIn->property("effectiveStatus").toString(), QStringLiteral("ready"));
        }

        // NaN aspectRatio falls back cleanly to a finite implicitHeight.
        builtIn->setProperty("aspectRatio", std::nan(""));
        s.settle();
        QVERIFY(std::isfinite(builtIn->implicitHeight()) && builtIn->implicitHeight() > 0);

        // Loading state on built-in preview delegates to PreviewFrame status="loading".
        builtIn->setProperty("loading", true);
        s.settle();
        QCOMPARE(builtIn->property("effectiveStatus").toString(), QStringLiteral("loading"));
        QQuickItem* frame = nullptr;
        for (QQuickItem* item : QmlScene::descendants(builtIn)) {
            if (item->objectName() == QLatin1String("packPreviewFrame")) {
                frame = item;
                break;
            }
        }
        QVERIFY(frame);
        QCOMPARE(frame->property("status").toString(), QStringLiteral("loading"));

        // Inactive state shows ShaderPreviewPlaceholder.
        builtIn->setProperty("loading", false);
        builtIn->setProperty("active", false);
        s.settle();
        QCOMPARE(builtIn->property("effectiveStatus").toString(), QStringLiteral("unavailable"));
        QQuickItem* placeholder = s.item(QStringLiteral("packPreviewPlaceholder"));
        QVERIFY(placeholder && placeholder->isVisible());

        // Error state takes precedence and shows ShaderErrorBanner.
        builtIn->setProperty("errorText", QStringLiteral("compile failed"));
        s.settle();
        QCOMPARE(builtIn->property("effectiveStatus").toString(), QStringLiteral("error"));
        QQuickItem* banner = s.item(QStringLiteral("packPreviewErrorBanner"));
        QVERIFY(banner && banner->isVisible());

        // Custom injected slot stays visible while loading (under an opaque cover) so FBO chains stay active.
        QQuickItem* custom = s.item(QStringLiteral("custom"));
        QVERIFY(custom);
        QCOMPARE(custom->property("hasCustomPreview").toBool(), true);
        QQuickItem* canvas = s.item(QStringLiteral("injectedCanvas"));
        QVERIFY(canvas && canvas->isVisible());
        custom->setProperty("loading", true);
        s.settle();
        QCOMPARE(custom->property("effectiveStatus").toString(), QStringLiteral("loading"));
        QVERIFY(canvas->isVisible());
        QQuickItem* cover = nullptr;
        for (QQuickItem* item : QmlScene::descendants(custom)) {
            if (item->objectName() == QLatin1String("packPreviewCustomLoadingCover")) {
                cover = item;
                break;
            }
        }
        QVERIFY(cover && cover->isVisible());
    }

    void algorithmPreviewAndCard()
    {
        QmlScene s;
        QVERIFY(s.load(R"QML(
import QtQuick
import Phosphor.Components

Window {
    property int activations: 0

    width: 500
    height: 400

    AlgorithmPreviewCard {
        id: card
        objectName: "card"
        title: "Master and Stack"
        description: "One primary column beside stacked windows"
        captionText: "4 windows · 60%"
        selected: true
        windowCount: 4
        splitRatio: 0.6
        masterCount: 1
        capabilities: ({
            supportsMasterCount: true,
            supportsMemory: true,
            reflowsOnResize: true
        })
        zones: [
            { x: 0, y: 0, width: 0.6, height: 1, zoneNumber: 1 },
            { x: 0.6, y: 0, width: 0.4, height: 0.33, zoneNumber: 2 },
            { x: 0.6, y: 0.33, width: 0.4, height: 0.34, zoneNumber: 3 },
            { x: 0.6, y: 0.67, width: 0.4, height: 0.33, zoneNumber: 4 }
        ]
        onActivated: activations += 1
    }
}
)QML"));
        s.settle();

        QQuickItem* card = s.item(QStringLiteral("card"));
        QVERIFY(card);
        QQuickItem* zonePreview = s.item(QStringLiteral("algorithmPreviewZones"));
        QVERIFY(zonePreview);
        QCOMPARE(zonePreview->property("showMasterDot").toBool(), true);
        QCOMPARE(zonePreview->property("masterCount").toInt(), 1);

        s.click(card);
        QCOMPARE(s.value("activations").toInt(), 1);
    }

    void profileDiffViewGroupingColorsAndRevert()
    {
        QmlScene s;
        QVERIFY(s.load(R"QML(
import QtQuick
import Phosphor.Components

Window {
    property var revertedSource: null
    property int revertCount: 0

    width: 720
    height: 500

    ProfileDiffView {
        id: diff
        objectName: "diff"
        width: 400
        revertable: true
        rows: [
            { section: "Colors", label: "Accent", oldValue: "#3B82F6", newValue: "#80A855F7", isColor: true, source: ({ key: "accent" }) },
            { section: "Layout", label: "Very long setting name", oldValue: "previous-very-long-value", newValue: "updated-very-long-value", source: ({ key: "gap" }) },
            { section: "Colors", label: "Invalid", oldValue: "not-a-color", newValue: "#xyz", isColor: true, source: ({ key: "bad" }) }
        ]
        onRevertRequested: src => {
            revertedSource = src;
            revertCount += 1;
        }
    }
}
)QML"));
        s.settle();

        QQuickItem* diff = s.item(QStringLiteral("diff"));
        QVERIFY(diff);

        // Groups rows into 2 sections ("Colors" with 2 items, "Layout" with 1 item).
        const QVariantList sections = diff->property("groupedSections").toList();
        QCOMPARE(sections.size(), 2);
        QCOMPARE(sections[0].toMap().value(QStringLiteral("section")).toString(), QStringLiteral("Colors"));
        QCOMPARE(sections[0].toMap().value(QStringLiteral("items")).toList().size(), 2);
        QCOMPARE(sections[1].toMap().value(QStringLiteral("section")).toString(), QStringLiteral("Layout"));
        QCOMPARE(sections[1].toMap().value(QStringLiteral("items")).toList().size(), 1);

        // At narrow 400px width, revert buttons stay inside the diff width without overflowing.
        for (QQuickItem* item : QmlScene::descendants(diff)) {
            if (item->objectName() == QLatin1String("profileDiffRevertButton") && item->isVisible()) {
                const QPointF rightEdge = item->mapToItem(diff, QPointF(item->width(), 0));
                QVERIFY2(
                    rightEdge.x() <= diff->width() + 1.0,
                    qPrintable(
                        QStringLiteral("revert button overflowed: %1 > %2").arg(rightEdge.x()).arg(diff->width())));
            }
        }

        // Only valid #RRGGBB / #AARRGGBB values render visible swatches (row 0 old + new = 2).
        int visibleSwatches = 0;
        for (QQuickItem* item : QmlScene::descendants(diff)) {
            if ((item->objectName() == QLatin1String("profileDiffOldSwatch")
                 || item->objectName() == QLatin1String("profileDiffNewSwatch"))
                && item->isVisible()) {
                ++visibleSwatches;
            }
        }
        QCOMPARE(visibleSwatches, 2);

        // Click the first revert button -> emits revertRequested with { key: "accent" }.
        QQuickItem* revertBtn = s.item(QStringLiteral("profileDiffRevertButton"));
        QVERIFY(revertBtn && revertBtn->isVisible());
        s.click(revertBtn);
        QCOMPARE(s.value("revertCount").toInt(), 1);
        QCOMPARE(s.value("revertedSource").toMap().value(QStringLiteral("key")).toString(), QStringLiteral("accent"));

        // Empty rows switches to EmptyState.
        diff->setProperty("rows", QVariantList{});
        s.settle();
        QQuickItem* empty = s.item(QStringLiteral("profileDiffEmptyState"));
        QVERIFY(empty && empty->isVisible());
    }
};

QTEST_MAIN(TestPlacementComponents)
#include "test_placement_components.moc"
