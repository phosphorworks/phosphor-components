// SPDX-FileCopyrightText: 2026 Phosphor Works Team
// SPDX-License-Identifier: LGPL-2.1-or-later

// An empty CheckBox and an empty RadioButton have an edge that shows on each
// ground, with a contrast of 3 to 1 at least. A marked one has no other edge
// than its fill.

#include "QmlScene.h"

#include <QtQml/QQmlExtensionPlugin>

Q_IMPORT_QML_PLUGIN(Phosphor_StylePlugin)
Q_IMPORT_QML_PLUGIN(Phosphor_DesignPlugin)

class TestMarkEdge : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void edge_data()
    {
        QTest::addColumn<QString>("scheme");
        QTest::addColumn<QString>("type");
        for (const char* type : {"CheckBox", "RadioButton"}) {
            for (const char* scheme : {"dark", "light"}) {
                QTest::addRow("%s-%s", type, scheme) << QString::fromLatin1(scheme) << QString::fromLatin1(type);
            }
        }
    }

    void edge()
    {
        QFETCH(QString, scheme);
        QFETCH(QString, type);
        QmlScene s;
        QVERIFY(s.load(QStringLiteral(R"(
import QtQuick
import Phosphor.Design
import Phosphor.Style as Style

Window {
    width: 200
    height: 100
    Component.onCompleted: Theme.scheme = "%1"
    Component.onDestruction: Theme.scheme = "dark"
    readonly property var box: control.indicator
    readonly property color edge: box.border.color
    readonly property real edgeWidth: box.border.width
    readonly property color fill: box.color
    readonly property color accent: Theme.accent
    readonly property real lowest: Math.min(...[Theme.desktop, Theme.sidebar, Theme.surface, Theme.card].map(
        ground => Theme.contrast(box.border.color, ground)))

    Style.%2 {
        id: control
        objectName: "control"
        text: "A choice"
    }
}
)")
                           .arg(scheme, type)
                           .toUtf8()));
        QQuickItem* control = s.item(QStringLiteral("control"));
        QVERIFY(control);
        QVERIFY(s.value("edgeWidth").toReal() >= 1);
        QTRY_VERIFY2(s.value("lowest").toReal() >= 3, qPrintable(s.value("lowest").toString()));
        control->setProperty("checked", true);
        QTRY_COMPARE(s.value("edge").value<QColor>(), s.value("accent").value<QColor>());
        QTRY_COMPARE(s.value("fill").value<QColor>(), s.value("accent").value<QColor>());
    }
};

QTEST_MAIN(TestMarkEdge)

#include "test_mark_edge.moc"
