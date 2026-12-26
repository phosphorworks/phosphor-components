// SPDX-FileCopyrightText: 2026 Phosphor Works Team
// SPDX-License-Identifier: LGPL-2.1-or-later

// ListRow, LayoutPreview and WindowFrame show the icon of an app in the place of
// their line icon, and a list with a cursor of its own keeps its rows out of the Tab chain.

#include "QmlScene.h"

#include <QAccessible>
#include <QColor>
#include <QtQml/QQmlExtensionPlugin>

#include <algorithm>

Q_IMPORT_QML_PLUGIN(Phosphor_DesignPlugin)

namespace {

const char* const kScene = R"(
import QtQuick
import Phosphor.Design

Window {
    id: win

    width: 480
    height: 320

    property bool art: true
    property bool focused: false
    property real previewWidth: 160

    Component {
        id: drawing

        Rectangle {
            objectName: "art"
            readonly property string app: parent.window?.app ?? ""
        }
    }

    Chip {
        objectName: "chip"
        y: 240
        iconName: "edit"
        text: "A chip with a long text"
    }

    ListRow {
        objectName: "plain"
        width: 200
        text: "Plain"
    }

    ListRow {
        objectName: "row"
        y: 60
        width: 200
        icon: "window"
        art: win.art ? drawing : null
        text: "Notes"
        value: "1"
        description: "Minimized"
        tabStop: false
    }

    LayoutPreview {
        objectName: "preview"
        y: 120
        width: win.previewWidth
        height: 100
        art: win.art ? drawing : null
        windows: [
            { x: 0, y: 0, w: 0.9, h: 1, app: "editor", icon: "edit", focused: win.focused },
            { x: 0.9, y: 0, w: 0.1, h: 1, app: "small", icon: "edit" }
        ]
    }

    LayoutPreview {
        objectName: "zones"
        x: 240
        width: 160
        height: 100
        art: drawing
        windows: [{ x: 0, y: 0, w: 0.5, h: 1, label: "1", icon: "edit" }, { x: 0.5, y: 0, w: 0.5, h: 1, app: "editor" }]
    }

    WindowFrame {
        objectName: "frame"
        x: 240
        y: 120
        width: 200
        height: 120
        icon: "window"
        art: win.art ? drawing : null
        title: "Letter"
        buttons: false
    }
}
)";

QList<QQuickItem*> arts(QQuickItem* top)
{
    QList<QQuickItem*> out;
    for (QQuickItem* item : QmlScene::descendants(top)) {
        if (item->objectName() == QLatin1String("art")) {
            out.append(item);
        }
    }
    return out;
}

// The line icons that show, by their names.
QStringList lineIcons(QQuickItem* top)
{
    QStringList out;
    for (QQuickItem* item : QmlScene::descendants(top)) {
        if (item->isVisible() && QByteArray(item->metaObject()->className()).startsWith("Icon_")) {
            out.append(item->property("name").toString());
        }
    }
    return out;
}

// Also the line icons that do not show.
qsizetype madeLineIcons(QQuickItem* top)
{
    return std::ranges::count_if(QmlScene::descendants(top), [](const QQuickItem* item) {
        return QByteArray(item->metaObject()->className()).startsWith("Icon_");
    });
}

QQuickItem* textOf(QQuickItem* row, const QString& text)
{
    for (QQuickItem* item : QmlScene::descendants(row)) {
        if (QByteArray(item->metaObject()->className()).startsWith("QQuickText")
            && item->property("text").toString() == text) {
            return item;
        }
    }
    return nullptr;
}

} // namespace

class TestAppArt : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void aRowShowsTheIconOfTheApp()
    {
        QmlScene s;
        QVERIFY(s.load(kScene));
        QQuickItem* row = s.item(QStringLiteral("row"));
        QCOMPARE(arts(row).size(), 1);
        QQuickItem* art = arts(row).constFirst();
        QCOMPARE(art->size(), QSizeF(18, 18));
        QVERIFY(!lineIcons(row).contains(QStringLiteral("window")));
        // The text is after the icon, and a row with no icon has it at the start.
        QQuickItem* text = textOf(row, QStringLiteral("Notes"));
        QVERIFY(text);
        const qreal end = art->mapToItem(row, QPointF(art->width(), 0)).x();
        QCOMPARE(text->mapToItem(row, QPointF()).x(), end + 12);
        QQuickItem* plain = s.item(QStringLiteral("plain"));
        QVERIFY(arts(plain).isEmpty());
        QCOMPARE(textOf(plain, QStringLiteral("Plain"))->mapToItem(plain, QPointF()).x(), 10);

        s.window()->setProperty("art", false);
        QVERIFY(arts(row).isEmpty());
        QVERIFY(lineIcons(row).contains(QStringLiteral("window")));
        QCOMPARE(text->mapToItem(row, QPointF()).x(), end + 12);
    }

    void aPreviewShowsTheIconsOfTheApps()
    {
        QmlScene s;
        QVERIFY(s.load(kScene));
        QQuickItem* preview = s.item(QStringLiteral("preview"));
        // The second window is smaller than an icon.
        QCOMPARE(arts(preview).size(), 1);
        QQuickItem* art = arts(preview).constFirst();
        QCOMPARE(art->property("app").toString(), QStringLiteral("editor"));
        QCOMPARE(art->size(), QSizeF(16, 16));
        // A line icon takes the most time of a window, so only a window that shows one has it.
        QCOMPARE(madeLineIcons(preview), 0);

        s.window()->setProperty("art", false);
        QVERIFY(arts(preview).isEmpty());
        QCOMPARE(lineIcons(preview), QStringList{QStringLiteral("edit")});
        QCOMPARE(madeLineIcons(preview), 1);
        for (QQuickItem* item : QmlScene::descendants(preview)) {
            if (QByteArray(item->metaObject()->className()).startsWith("Icon_")) {
                const QQuickItem* const pane = item->parentItem()->parentItem();
                QCOMPARE(item->mapToItem(pane, QPointF(8, 8)), QPointF(pane->width() / 2, pane->height() / 2));
            }
        }

        // The color of the icon follows the focus of the window.
        const auto colorOf = [preview] {
            for (const QQuickItem* item : QmlScene::descendants(preview)) {
                if (QByteArray(item->metaObject()->className()).startsWith("Icon_")) {
                    return item->property("color").value<QColor>();
                }
            }
            return QColor();
        };
        const QColor quiet = colorOf();
        QVERIFY(quiet.isValid());
        s.window()->setProperty("focused", true);
        const QColor focused = colorOf();
        QVERIFY(focused.isValid());
        QVERIFY(focused != quiet);
        s.window()->setProperty("focused", false);
        QCOMPARE(colorOf(), quiet);

        // The icon goes when the window is too small for it, and comes back.
        s.window()->setProperty("previewWidth", 40);
        QTRY_COMPARE(madeLineIcons(preview), 0);
        s.window()->setProperty("previewWidth", 160);
        QTRY_COMPARE(lineIcons(preview), QStringList{QStringLiteral("edit")});

        // The picture in the bar has no icons.
        s.window()->setProperty("art", true);
        s.window()->setProperty("previewWidth", 40);
        QTRY_VERIFY(arts(preview).isEmpty());
        QVERIFY(lineIcons(preview).isEmpty());
    }

    // A text takes more time than all else in a window, so only a zone with a number that shows has one.
    void aPreviewShowsTheNumberOfAZone()
    {
        QmlScene s;
        QVERIFY(s.load(kScene));
        const auto texts = [](QQuickItem* top) {
            QList<QQuickItem*> out;
            for (QQuickItem* item : QmlScene::descendants(top)) {
                if (QByteArray(item->metaObject()->className()).startsWith("QQuickText")) {
                    out.append(item);
                }
            }
            return out;
        };
        QCOMPARE(texts(s.item(QStringLiteral("preview"))).size(), 0);
        QQuickItem* zones = s.item(QStringLiteral("zones"));
        QCOMPARE(texts(zones).size(), 1);
        QQuickItem* number = texts(zones).constFirst();
        QVERIFY(number->isVisible());
        QCOMPARE(number->property("text").toString(), QStringLiteral("1"));
        const QQuickItem* const pane = number->parentItem()->parentItem();
        const QPointF center = number->mapToItem(pane, QPointF(number->width() / 2, number->height() / 2));
        QVERIFY(qAbs(center.x() - pane->width() / 2) <= 0.5);
        QVERIFY(qAbs(center.y() - pane->height() / 2) <= 0.5);
        zones->setWidth(40);
        QTRY_COMPARE(texts(zones).size(), 0);
    }

    // A chip has the width of its text, and it cuts the text when it has less.
    void aChipCutsItsTextToItsWidth()
    {
        QmlScene s;
        QVERIFY(s.load(kScene));
        QQuickItem* chip = s.item(QStringLiteral("chip"));
        QVERIFY(chip);
        QQuickItem* label = nullptr;
        const auto rows = chip->childItems();
        for (QQuickItem* row : rows) {
            const auto items = row->childItems();
            for (QQuickItem* item : items) {
                if (item->property("elide").isValid()) {
                    label = item;
                }
            }
        }
        QVERIFY(label);
        QVERIFY(!label->property("truncated").toBool());
        const qreal full = chip->implicitWidth();
        chip->setWidth(80);
        s.settle();
        QVERIFY(label->property("truncated").toBool());
        const qreal end = label->mapToItem(chip, QPointF(label->width(), 0)).x();
        QVERIFY2(end <= 80 - 7, qPrintable(QString::number(end)));
        QCOMPARE(chip->implicitWidth(), full);
    }

    void aFrameShowsTheIconOfTheApp()
    {
        QmlScene s;
        QVERIFY(s.load(kScene));
        QQuickItem* frame = s.item(QStringLiteral("frame"));
        QCOMPARE(arts(frame).size(), 1);
        QQuickItem* art = arts(frame).constFirst();
        QCOMPARE(art->size(), QSizeF(16, 16));
        QVERIFY(lineIcons(frame).isEmpty());
        // The title is after the icon, and stays there with the line icon.
        QQuickItem* title = textOf(frame, QStringLiteral("Letter"));
        QVERIFY(title);
        const qreal end = art->mapToItem(frame, QPointF(art->width(), 0)).x();
        QCOMPARE(title->mapToItem(frame, QPointF()).x(), end + 10);

        s.window()->setProperty("art", false);
        QVERIFY(arts(frame).isEmpty());
        QCOMPARE(lineIcons(frame), QStringList{QStringLiteral("window")});
        QCOMPARE(title->mapToItem(frame, QPointF()).x(), end + 10);
    }

    // The number of a zone and an icon do not cover each other.
    void aZoneShowsItsNumberAndNoIcon()
    {
        QmlScene s;
        QVERIFY(s.load(kScene));
        QQuickItem* zones = s.item(QStringLiteral("zones"));
        QCOMPARE(arts(zones).size(), 1);
        QCOMPARE(arts(zones).constFirst()->property("app").toString(), QStringLiteral("editor"));
        QVERIFY(textOf(zones, QStringLiteral("1"))->isVisible());
    }

    void aRowCanStayOutOfTheTabChain()
    {
        QmlScene s;
        QVERIFY(s.load(kScene));
        const auto button = [&s](const QString& name) {
            return s.item(name)->childItems().constFirst();
        };
        QVERIFY(!button(QStringLiteral("row"))->activeFocusOnTab());
        QVERIFY(button(QStringLiteral("plain"))->activeFocusOnTab());
    }

    void aRowTellsWhatItDoesNotShow()
    {
        QmlScene s;
        QVERIFY(s.load(kScene));
        auto* face = QAccessible::queryAccessibleInterface(s.item(QStringLiteral("row"))->childItems().constFirst());
        QVERIFY(face);
        QCOMPARE(face->text(QAccessible::Description), QStringLiteral("1, Minimized"));
    }
};

QTEST_MAIN(TestAppArt)
#include "test_app_art.moc"
