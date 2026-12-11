// SPDX-FileCopyrightText: 2026 Phosphor Works Team
// SPDX-License-Identifier: LGPL-2.1-or-later

// Palette puts the items in groups while the field is empty: a heading is
// above the first item of each group, and the list is higher by the height of
// the headings. While the user types, the list has no headings.

#include "QmlScene.h"

#include <QtQml/QQmlExtensionPlugin>

Q_IMPORT_QML_PLUGIN(Phosphor_DesignPlugin)

class TestPalette : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void groups()
    {
        QmlScene s;
        QVERIFY(s.load(R"(
import QtQuick
import Phosphor.Design

Window {
    width: 600
    height: 800

    Palette {
        objectName: "palette"
        width: 520
        rows: 12
        model: [
            { text: "New tab", group: "Tabs" },
            { text: "Close the tab", group: "Tabs" },
            { text: "Split to the right", group: "Panes" },
            { text: "Split down", group: "Panes" },
            { text: "Find", group: "Text" }
        ]
    }
}
)"));
        QQuickItem* palette = s.item(QStringLiteral("palette"));
        QVERIFY(palette);
        s.settle();
        auto headings = [&] {
            QStringList out;
            for (QQuickItem* item : QmlScene::descendants(palette)) {
                if (item->objectName() == QLatin1String("heading") && item->isVisible()) {
                    out << item->property("text").toString();
                }
            }
            return out;
        };
        QCOMPARE(headings(), (QStringList{QStringLiteral("Tabs"), QStringLiteral("Panes"), QStringLiteral("Text")}));
        const qreal grouped = palette->implicitHeight();

        // While the user types, the list is in the order of the rank.
        palette->setProperty("query", QStringLiteral("t"));
        s.settle();
        QVERIFY(headings().isEmpty());
        QVERIFY(palette->implicitHeight() < grouped);

        // A list with no groups has no headings.
        palette->setProperty("query", QString());
        palette->setProperty("model", QVariantList{QVariantMap{{QStringLiteral("text"), QStringLiteral("Find")}}});
        s.settle();
        QVERIFY(headings().isEmpty());
    }
};

QTEST_MAIN(TestPalette)
#include "test_palette.moc"
