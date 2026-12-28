// SPDX-FileCopyrightText: 2026 Phosphor Works Team
// SPDX-License-Identifier: LGPL-2.1-or-later

// FileConflict shows the facts of two files with one name. No fact is cut, and
// a long folder name does not cover the chip of the newer file.

#include "QmlScene.h"

#include <QtQml/QQmlExtensionPlugin>

Q_IMPORT_QML_PLUGIN(Phosphor_DesignPlugin)

namespace {

const char* const kConflict = R"(
import QtQuick
import Phosphor.Design

Window {
    property real textScale: 1

    width: 480
    height: 300
    onTextScaleChanged: Metrics.textScale = textScale

    FileConflict {
        objectName: "conflict"
        width: 400
        files: [
            { place: "Desktop", size: "640 B", time: "2026-12-10 08:31" },
            { place: "Minutes of the design review, second draft", size: "702 B", time: "2026-12-10 09:15", newer: true }
        ]
    }
}
)";

} // namespace

class TestFileConflict : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void theChipIsOnTheNewerFile()
    {
        QmlScene s;
        QVERIFY(s.load(kConflict));
        s.settle();
        const QList<QQuickItem*> cards = QmlScene::withProperty(s.item(QStringLiteral("conflict")), "factsHeight");
        QCOMPARE(cards.size(), 2);
        QCOMPARE(cards.at(0)->width(), cards.at(1)->width());
        QVERIFY(!part(cards.at(0), "newer")->isVisible());
        const QQuickItem* const chip = part(cards.at(1), "newer");
        const QQuickItem* const place = part(cards.at(1), "place");
        QVERIFY(chip->isVisible());
        QVERIFY(place->property("truncated").toBool());
        QVERIFY(place->x() + place->width() <= chip->x());
    }

    // Two files of one day differ only at the end of the time.
    void aLargeTextShowsTheFullTime()
    {
        QmlScene s;
        QVERIFY(s.load(kConflict));
        QVERIFY(s.root()->setProperty("textScale", 2));
        s.settle();
        const QList<QQuickItem*> cards = QmlScene::withProperty(s.item(QStringLiteral("conflict")), "factsHeight");
        QCOMPARE(cards.size(), 2);
        QCOMPARE(cards.at(0)->height(), cards.at(1)->height());
        int times = 0;
        for (QQuickItem* const card : cards) {
            for (const QQuickItem* const text : QmlScene::descendants(card)) {
                if (text->property("text").toString().startsWith(QLatin1String("2026-"))) {
                    QVERIFY(!text->property("truncated").toBool());
                    QVERIFY(text->property("lineCount").toInt() > 1);
                    ++times;
                }
            }
        }
        QVERIFY(s.root()->setProperty("textScale", 1));
        QCOMPARE(times, 2);
    }

private:
    static QQuickItem* part(QQuickItem* card, const char* name)
    {
        for (QQuickItem* const item : QmlScene::descendants(card)) {
            if (item->objectName() == QLatin1String(name)) {
                return item;
            }
        }
        return nullptr;
    }
};

QTEST_MAIN(TestFileConflict)
#include "test_file_conflict.moc"
