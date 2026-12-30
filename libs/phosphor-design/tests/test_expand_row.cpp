// SPDX-FileCopyrightText: 2026 Phosphor Works Team
// SPDX-License-Identifier: LGPL-2.1-or-later

// ExpandRow cuts its rows off while it opens and closes. When it is open, the
// focus ring of a control at its edge shows whole.

#include "QmlScene.h"

#include <QtQml/QQmlExtensionPlugin>

Q_IMPORT_QML_PLUGIN(Phosphor_DesignPlugin)

namespace {

const QByteArray kScene = R"QML(
import QtQuick
import Phosphor.Design

Window {
    width: 400
    height: 300

    ExpandRow {
        objectName: "row"
        width: 300
        text: "Custom hours"

        Rectangle {
            objectName: "content"
            width: 100
            height: 80
        }
    }
}
)QML";

// An item between \a item and \a row cuts \a item off.
bool isCutOff(const QQuickItem* item, const QQuickItem* row)
{
    for (const QQuickItem* above = item->parentItem(); above && above != row; above = above->parentItem()) {
        if (above->clip()) {
            return true;
        }
    }
    return false;
}

} // namespace

class TestExpandRow : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void cutsOffOnlyWhileItMoves()
    {
        QmlScene scene;
        QVERIFY(scene.load(kScene));
        scene.settle();
        QQuickItem* const row = scene.item(QStringLiteral("row"));
        QQuickItem* const content = scene.item(QStringLiteral("content"));
        QVERIFY(row && content);
        const qreal closed = row->height();

        // Each step of the way: the rows are cut off while the row has less than their height.
        int steps = 0;
        bool isRight = true;
        connect(row, &QQuickItem::heightChanged, this, [&] {
            const qreal open = row->height() - closed;
            if (open > 0 && open < content->height()) {
                ++steps;
                isRight = isRight && isCutOff(content, row);
            }
        });

        QVERIFY(row->setProperty("expanded", true));
        QTRY_COMPARE(row->height(), closed + content->height());
        scene.settle();
        QVERIFY(!isCutOff(content, row));
        QVERIFY(steps > 0);
        QVERIFY(isRight);

        // More rows come into an open row.
        steps = 0;
        content->setHeight(160);
        QTRY_COMPARE(row->height(), closed + 160);
        scene.settle();
        QVERIFY(!isCutOff(content, row));
        QVERIFY(steps > 0);
        QVERIFY(isRight);

        // Fewer rows: the spring goes below the new height and comes back.
        content->setHeight(80);
        QTRY_COMPARE(row->height(), closed + 80);
        scene.settle();
        QVERIFY(!isCutOff(content, row));
        QVERIFY(isRight);

        steps = 0;
        QVERIFY(row->setProperty("expanded", false));
        QTRY_COMPARE(row->height(), closed);
        QVERIFY(steps > 0);
        QVERIFY(isRight);
    }
};

QTEST_MAIN(TestExpandRow)

#include "test_expand_row.moc"
