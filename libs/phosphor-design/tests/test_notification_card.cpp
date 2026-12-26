// SPDX-FileCopyrightText: 2026 Phosphor Works Team
// SPDX-License-Identifier: LGPL-2.1-or-later

// A press opens a NotificationCard, so the card shows the pointer. A closed card shows as many
// lines of its text as its owner sets.

#include "QmlScene.h"

#include <QtQml/QQmlExtensionPlugin>

Q_IMPORT_QML_PLUGIN(Phosphor_DesignPlugin)

namespace {

const char* const kCard = R"(
import QtQuick
import Phosphor.Design

Window {
    width: 400
    height: 200

    property int pressed: 0
    readonly property color hover: Theme.hover

    NotificationCard {
        objectName: "card"
        x: 20
        y: 20
        title: "Files copied"
        body: "Pictures"
        time: "now"
        onPressed: parent.Window.window.pressed++

        Item {
            objectName: "action"
            width: 40
            height: 20
        }
    }
}
)";

} // namespace

class TestNotificationCard : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void showsThePointer()
    {
        QmlScene s;
        QVERIFY(s.load(kCard));
        s.settle();
        QQuickItem* card = s.item(QStringLiteral("card"));
        QQuickItem* cover = s.item(QStringLiteral("hoverCover"));
        QVERIFY(card && cover);

        const auto color = [cover] {
            return cover->property("color").value<QColor>();
        };
        QTest::mouseMove(s.window(), QPoint(395, 195));
        QTRY_COMPARE(color().alpha(), 0);
        QTest::mouseMove(s.window(), s.center(card));
        QTRY_COMPARE(color(), s.value("hover").value<QColor>());
        s.click(card);
        QCOMPARE(s.value("pressed").toInt(), 1);

        card->setProperty("opens", false);
        QTRY_COMPARE(color().alpha(), 0);
        card->setProperty("opens", true);
        QTRY_VERIFY(color().alpha() > 0);
        card->setEnabled(false);
        QTRY_COMPARE(color().alpha(), 0);
    }

    void aClosedCardShowsItsActionsWhenTheOwnerSetsIt()
    {
        QmlScene s;
        QVERIFY(s.load(kCard));
        s.settle();
        QQuickItem* card = s.item(QStringLiteral("card"));
        QQuickItem* action = s.item(QStringLiteral("action"));
        QVERIFY(card && action);
        const qreal low = card->implicitHeight();
        QVERIFY(!action->isVisible());

        card->setProperty("showsActions", true);
        s.settle();
        QVERIFY(action->isVisible());
        QVERIFY(card->implicitHeight() >= low + action->height());
        QVERIFY(!card->property("expanded").toBool());
        card->setProperty("showsActions", false);
        s.settle();
        QCOMPARE(card->implicitHeight(), low);
    }

    void anOpenCardShowsItsActions()
    {
        QmlScene s;
        QVERIFY(s.load(kCard));
        s.settle();
        QQuickItem* card = s.item(QStringLiteral("card"));
        QQuickItem* action = s.item(QStringLiteral("action"));
        QVERIFY(card && action);
        card->setProperty("expanded", true);
        s.settle();
        QVERIFY(action->isVisible());
    }

    void aClosedCardShowsTheLinesThatTheOwnerSets()
    {
        QmlScene s;
        QVERIFY(s.load(kCard));
        s.settle();
        QQuickItem* card = s.item(QStringLiteral("card"));
        QQuickItem* body = s.item(QStringLiteral("notificationBody"));
        QVERIFY(card && body);
        const auto lines = [body] {
            return body->property("lineCount").toInt();
        };
        const auto cut = [body] {
            return body->property("truncated").toBool();
        };
        const QString sentence = QStringLiteral("appearance.json, line 4: a comma is missing. ");
        const qreal low = card->implicitHeight();

        // The default is one line, also for a text with line breaks.
        card->setProperty("body", sentence.repeated(2));
        s.settle();
        QCOMPARE(lines(), 1);
        QVERIFY(cut());
        QCOMPARE(card->implicitHeight(), low);
        // A text that is cut at a line break has no "…", so a closed card joins the lines.
        const QString broken = QStringLiteral("One\nTwo \n\n Three");
        card->setProperty("body", broken);
        s.settle();
        QCOMPARE(body->property("text").toString(), QStringLiteral("One Two Three"));
        QCOMPARE(card->implicitHeight(), low);
        card->setProperty("expanded", true);
        QCOMPARE(body->property("text").toString(), broken);
        card->setProperty("expanded", false);

        // The fonts of each machine have a different width, so words come to the text until it has three lines.
        card->setProperty("bodyLines", 3);
        QStringList words;
        const auto addWordsUntil = [&](const auto& isDone) {
            for (int i = 0; i < 200 && !isDone(); ++i) {
                words.append(QStringLiteral("comma"));
                card->setProperty("body", words.join(u' '));
                s.settle();
            }
            return isDone();
        };
        card->setProperty("body", QString());
        s.settle();
        QVERIFY(addWordsUntil([&lines] {
            return lines() == 3;
        }));
        QVERIFY(!cut());
        QVERIFY(!card->property("textCut").toBool());
        const qreal high = card->implicitHeight();
        QVERIFY(high > low);
        // A longer text ends with "…" and does not make the card higher.
        QVERIFY(addWordsUntil(cut));
        QCOMPARE(lines(), 3);
        QCOMPARE(card->implicitHeight(), high);
        QVERIFY(card->property("textCut").toBool());
        // A short text keeps the height.
        card->setProperty("body", QStringLiteral("Pictures"));
        s.settle();
        QCOMPARE(card->implicitHeight(), low);
        // An open card shows all of the text.
        card->setProperty("body", sentence.repeated(8));
        card->setProperty("expanded", true);
        s.settle();
        QVERIFY(lines() > 3);
        QVERIFY(!card->property("textCut").toBool());
        // The title has one line also in an open card.
        const QVariant title = card->property("title");
        card->setProperty("title", sentence.repeated(8));
        s.settle();
        QVERIFY(card->property("textCut").toBool());
        card->setProperty("title", title);
        s.settle();
        QVERIFY(!card->property("textCut").toBool());
        QVERIFY(!cut());
    }
};

QTEST_MAIN(TestNotificationCard)
#include "test_notification_card.moc"
