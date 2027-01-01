// SPDX-FileCopyrightText: 2026 Phosphor Works Team
// SPDX-License-Identifier: LGPL-2.1-or-later

// DialogCard puts the accent on the safe answer, and that button is the last
// one, on the screen and for Tab, and takes Return. Return on a button with the
// keyboard takes that button. Escape rejects, or accepts a close-only card. A
// third action is at the left, and an empty text removes its button. Content
// goes below the sentence, and the tools are at the left of the answers.
// acceptEnabled turns the accept button off, and the card then keeps the keyboard.
// A click on the card does not reach the scrim below it.
// Buttons that do not fit side by side go below each other, with the safe answer
// still last. textScale changes the size of each text.
// PushButton keeps the minimum press size in the compact density.

#include "QmlScene.h"

#include <QAccessible>
#include <QColor>
#include <QFont>
#include <QHash>
#include <QKeyEvent>
#include <QSet>
#include <QtQml/QQmlExtensionPlugin>

#include <algorithm>

Q_IMPORT_QML_PLUGIN(Phosphor_DesignPlugin)

namespace {

QByteArray scene(const char* answer, const char* extra)
{
    return QByteArray(R"(
import QtQuick
import Phosphor.Design

Window {
    id: win

    width: 520
    height: 320

    property int accepted: 0
    property int rejected: 0
    property int extra: 0
    readonly property real gap: Metrics.gap

    DialogCard {
        objectName: "card"
        width: 460
        focus: true
        title: "Save report.pdf?"
        text: "ssh in the tab deploy sends this file."
        acceptText: "Save to Downloads"
        rejectText: "Deny"
        extraText: ")")
        + extra + R"("
        defaultAnswer: ")"
        + answer + R"("
        onAccepted: win.accepted++
        onRejected: win.rejected++
        onExtraClicked: win.extra++
    }
}
)";
}

// The place of an item in the card.
QRectF place(const QQuickItem* card, const QQuickItem* item)
{
    return item->mapRectToItem(card, item->boundingRect());
}

// The buttons that show, in the order of Tab: the third action first and the safe answer last.
QList<QQuickItem*> shownButtons(QQuickItem* card)
{
    return QmlScene::withProperty(card, "flat");
}

} // namespace

class TestDialogCard : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void acceptIsTheSafeAnswer()
    {
        QmlScene s;
        QVERIFY(s.load(scene("accept", "")));
        QQuickItem* accept = s.item(QStringLiteral("accept"));
        QQuickItem* reject = s.item(QStringLiteral("reject"));
        QVERIFY(accept && reject);
        QVERIFY(accept->property("highlighted").toBool());
        QVERIFY(reject->property("flat").toBool());
        QVERIFY(accept->mapToScene({}).x() > reject->mapToScene({}).x());
        QVERIFY(s.item(QStringLiteral("card"))->hasActiveFocus());

        s.key(Qt::Key_Return);
        QCOMPARE(s.value("accepted").toInt(), 1);
        s.key(Qt::Key_Escape);
        QCOMPARE(s.value("rejected").toInt(), 1);
        s.click(accept);
        QCOMPARE(s.value("accepted").toInt(), 2);
    }

    void rejectIsTheSafeAnswerWhenAProgramAsks()
    {
        QmlScene s;
        QVERIFY(s.load(scene("reject", "Save as")));
        QQuickItem* accept = s.item(QStringLiteral("accept"));
        QQuickItem* reject = s.item(QStringLiteral("reject"));
        QVERIFY(reject->property("highlighted").toBool());
        QVERIFY(accept->property("flat").toBool());
        QVERIFY(!accept->property("highlighted").toBool());
        // The safe answer is the last button.
        QVERIFY(reject->mapToScene({}).x() > accept->mapToScene({}).x());

        // A Return that the user typed for the program does not allow it.
        s.key(Qt::Key_Return);
        QCOMPARE(s.value("rejected").toInt(), 1);
        QCOMPARE(s.value("accepted").toInt(), 0);
        s.click(accept);
        QCOMPARE(s.value("accepted").toInt(), 1);
    }

    void thirdActionAtTheLeft()
    {
        QmlScene s;
        QVERIFY(s.load(scene("reject", "Save as")));
        QQuickItem* extra = nullptr;
        for (QQuickItem* item : QmlScene::withProperty(s.item(QStringLiteral("card")), "flat")) {
            if (item->property("text").toString() == QLatin1String("Save as")) {
                extra = item;
            }
        }
        QVERIFY(extra);
        QVERIFY(extra->mapToScene({}).x() < s.item(QStringLiteral("accept"))->mapToScene({}).x());
        s.click(extra);
        QCOMPARE(s.value("extra").toInt(), 1);
        // An empty text removes the button.
        s.item(QStringLiteral("card"))->setProperty("extraText", QString());
        QVERIFY(!extra->isVisible());
    }

    void controlsAtTheRightOfTheTitle()
    {
        QmlScene s;
        QVERIFY(s.load(QByteArrayLiteral(R"(
import QtQuick
import Phosphor.Design

Window {
    width: 520
    height: 320

    DialogCard {
        objectName: "card"
        width: 300
        title: "A title that is longer than the room that the control leaves"
        titleTools: Rectangle { objectName: "tool"; width: 120; height: 32 }
    }
}
)")));
        s.settle();
        const QQuickItem* card = s.item(QStringLiteral("card"));
        QQuickItem* tool = s.item(QStringLiteral("tool"));
        const QRectF title = place(card, s.item(QStringLiteral("title")));
        QCOMPARE(place(card, tool).right(), 280.0);
        QVERIFY(title.right() < place(card, tool).left());
        // Without the control, the title has all the room.
        tool->setVisible(false);
        s.settle();
        // The rectangle of place() is only as wide as the text.
        QCOMPARE(s.item(QStringLiteral("title"))->width(), 260.0);
    }

    void aTextThatComesLaterShows()
    {
        QmlScene s;
        QVERIFY(s.load(QByteArrayLiteral(R"(
import QtQuick
import Phosphor.Design

Window {
    width: 520
    height: 320

    DialogCard {
        objectName: "card"
        title: "Could not restart"
    }
}
)")));
        QQuickItem* card = s.item(QStringLiteral("card"));
        QVERIFY(card);
        const qreal withoutText = card->implicitHeight();
        card->setProperty("text", QStringLiteral("The system refused it."));
        QTRY_VERIFY(card->implicitHeight() > withoutText);
        const auto texts = QmlScene::withProperty(card, "lineHeight");
        QVERIFY(std::ranges::any_of(texts, [](const QQuickItem* item) {
            return item->isVisible() && item->property("text").toString() == QLatin1String("The system refused it.");
        }));
        card->setProperty("text", QString());
        QTRY_COMPARE(card->implicitHeight(), withoutText);
    }

    void tabOrderAndReturnOnAButton()
    {
        QmlScene s;
        QVERIFY(s.load(scene("reject", "")));
        QQuickItem* accept = s.item(QStringLiteral("accept"));
        QQuickItem* reject = s.item(QStringLiteral("reject"));
        QVERIFY(accept && reject);
        // Tab goes from the card to the buttons in the order of the screen: the
        // safe answer last.
        s.key(Qt::Key_Tab);
        QVERIFY(accept->hasActiveFocus());
        s.key(Qt::Key_Tab);
        QVERIFY(reject->hasActiveFocus());
        // Return takes the button that has the keyboard, not the safe answer.
        s.key(Qt::Key_Backtab);
        QVERIFY(accept->hasActiveFocus());
        s.key(Qt::Key_Return);
        QCOMPARE(s.value("accepted").toInt(), 1);
        QCOMPARE(s.value("rejected").toInt(), 0);
    }

    void shortButtonsKeepTheirPlace_data()
    {
        QTest::addColumn<QString>("accept");
        QTest::addColumn<QString>("reject");
        QTest::addColumn<QString>("extra");
        QTest::newRow("two answers") << "Allow" << "Deny" << "";
        QTest::newRow("two answers and a third action") << "Allow" << "Deny" << "Save as";
        QTest::newRow("only accept") << "Close" << "" << "";
        QTest::newRow("only reject") << "" << "Deny" << "Save as";
    }

    // One line, with the last button at the edge of the content and one gap before it.
    void shortButtonsKeepTheirPlace()
    {
        QFETCH(QString, accept);
        QFETCH(QString, reject);
        QFETCH(QString, extra);
        QmlScene s;
        QVERIFY(s.load(scene("reject", "")));
        QQuickItem* card = s.item(QStringLiteral("card"));
        QQuickItem* title = s.item(QStringLiteral("title"));
        const qreal height = card->implicitHeight();
        card->setProperty("acceptText", accept);
        card->setProperty("rejectText", reject);
        card->setProperty("extraText", extra);
        s.settle();
        const auto buttons = shownButtons(card);
        QCOMPARE(buttons.size(), (accept.isEmpty() ? 0 : 1) + (reject.isEmpty() ? 0 : 1) + (extra.isEmpty() ? 0 : 1));
        const QRectF content = title->mapRectToItem(card, title->boundingRect());
        const QRectF last = place(card, buttons.last());
        QCOMPARE(last.right(), card->width() - content.left());
        QCOMPARE(last.bottom(), card->height() - content.left());
        for (const QQuickItem* button : buttons) {
            QCOMPARE(place(card, button).top(), last.top());
            QCOMPARE(button->width(), button->implicitWidth());
        }
        if (!accept.isEmpty() && !reject.isEmpty()) {
            const QRectF before = place(card, s.item(QStringLiteral("accept")));
            QCOMPARE(last.left() - before.right(), s.value("gap").toReal());
        }
        if (!extra.isEmpty()) {
            QCOMPARE(place(card, buttons.first()).left(), content.left());
        }
        QCOMPARE(card->implicitHeight(), height);
    }

    void longAnswersGoBelowEachOther()
    {
        for (const char* safe : {"reject", "accept"}) {
            QmlScene s;
            QVERIFY(s.load(scene(safe, "")));
            QQuickItem* card = s.item(QStringLiteral("card"));
            const qreal oneLine = card->implicitHeight();
            card->setWidth(260);
            card->setProperty("acceptText", QStringLiteral("Shut down anyway, longer"));
            card->setProperty("rejectText", QStringLiteral("Cancel the shutdown"));
            s.settle();
            QVERIFY(card->implicitHeight() > oneLine);
            const QString other =
                QLatin1String(safe) == QLatin1String("reject") ? QStringLiteral("accept") : QStringLiteral("reject");
            const QRectF last = place(card, s.item(QLatin1String(safe)));
            const QRectF first = place(card, s.item(other));
            QCOMPARE(last.top() - first.bottom(), s.value("gap").toReal());
            QCOMPARE(last.right(), first.right());
            QVERIFY(first.left() >= 0);
            // Tab follows the screen: the safe answer last.
            s.key(Qt::Key_Tab);
            QVERIFY(s.item(other)->hasActiveFocus());
            s.key(Qt::Key_Tab);
            QVERIFY(s.item(QLatin1String(safe))->hasActiveFocus());
        }
    }

    void aLongThirdActionGoesAboveTheAnswers()
    {
        QmlScene s;
        QVERIFY(s.load(scene("reject", "Save it in another folder")));
        QQuickItem* card = s.item(QStringLiteral("card"));
        card->setWidth(320);
        s.settle();
        const auto buttons = shownButtons(card);
        QCOMPARE(buttons.size(), 3);
        const QRectF extra = place(card, buttons.at(0));
        const QRectF accept = place(card, buttons.at(1));
        const QRectF reject = place(card, buttons.at(2));
        QCOMPARE(accept.top() - extra.bottom(), s.value("gap").toReal());
        // The answers still fit side by side.
        QCOMPARE(reject.top(), accept.top());
        QVERIFY(reject.left() > accept.right());
        s.click(buttons.at(0));
        QCOMPARE(s.value("extra").toInt(), 1);
    }

    // A pane that the user resizes: each width gives the same places again.
    void eachWidthGivesTheSamePlaces()
    {
        QmlScene s;
        QVERIFY(s.load(scene("reject", "Save it in another folder")));
        QQuickItem* card = s.item(QStringLiteral("card"));
        const qreal padding = s.item(QStringLiteral("title"))->mapToItem(card, QPointF()).x();
        QHash<int, QList<QRectF>> seen;
        for (const int width : {460, 320, 460, 320, 200, 460, 200, 320, 460}) {
            card->setWidth(width);
            s.settle();
            QList<QRectF> places;
            for (const QQuickItem* button : shownButtons(card)) {
                const QRectF rect = place(card, button);
                for (const QRectF& other : std::as_const(places)) {
                    QVERIFY(!rect.intersects(other));
                }
                places << rect;
            }
            QCOMPARE(places.size(), 3);
            QCOMPARE(places.last().bottom(), card->height() - padding);
            QCOMPARE(places.last().right(), card->width() - padding);
            if (seen.contains(width)) {
                QCOMPARE(places, seen.value(width));
            }
            seen.insert(width, places);
        }
        // One line, then the third action above, then each button on its own line.
        const auto lines = [&](int width) {
            QSet<qreal> tops;
            for (const QRectF& rect : seen.value(width)) {
                tops.insert(rect.top());
            }
            return tops.size();
        };
        QCOMPARE(lines(460), 1);
        QCOMPARE(lines(320), 2);
        QCOMPARE(lines(200), 3);
    }

    void aHiddenCardHasTheHeightThatItShows()
    {
        QmlScene s;
        QVERIFY(s.load(scene("reject", "")));
        QQuickItem* card = s.item(QStringLiteral("card"));
        const qreal oneLine = card->implicitHeight();
        card->setVisible(false);
        card->setWidth(260);
        card->setProperty("acceptText", QStringLiteral("Shut down anyway, longer"));
        card->setProperty("rejectText", QStringLiteral("Cancel the shutdown"));
        s.settle();
        const qreal hidden = card->implicitHeight();
        QVERIFY(hidden > oneLine);
        card->setVisible(true);
        s.settle();
        QCOMPARE(card->implicitHeight(), hidden);
    }

    void toolsStayInTheLineOrGoAbove()
    {
        QmlScene s;
        QVERIFY(s.load(R"(
import QtQuick
import Phosphor.Design

Window {
    width: 520
    height: 320
    readonly property real gap: Metrics.gap

    DialogCard {
        objectName: "card"
        width: 460
        title: "New folder"
        acceptText: "Create"
        extraText: "Browse"

        tools: Rectangle {
            objectName: "tool"
            width: 60
            height: 25
        }
    }
}
)"));
        QQuickItem* card = s.item(QStringLiteral("card"));
        QQuickItem* tool = s.item(QStringLiteral("tool"));
        s.settle();
        const qreal gap = s.value("gap").toReal();
        const auto buttons = shownButtons(card);
        QCOMPARE(buttons.size(), 3);
        QRectF extra = place(card, buttons.first());
        QRectF at = place(card, tool);
        QCOMPARE(at.left() - extra.right(), gap);
        // A tool of an odd height stays on a whole pixel.
        QCOMPARE(at.top(), extra.top() + qRound(extra.height() / 2) - qRound(at.height() / 2));
        QCOMPARE(place(card, buttons.last()).top(), extra.top());

        // The third action and the tool above the answers.
        card->setWidth(240);
        s.settle();
        extra = place(card, buttons.first());
        at = place(card, tool);
        QCOMPARE(at.left() - extra.right(), gap);
        QCOMPARE(place(card, buttons.last()).top() - extra.bottom(), gap);

        // Too narrow for both: the tool below the third action.
        card->setWidth(150);
        s.settle();
        extra = place(card, buttons.first());
        at = place(card, tool);
        QCOMPARE(at.top() - extra.bottom(), gap);
        QCOMPARE(at.left(), extra.left());
        QCOMPARE(place(card, buttons.at(1)).top() - at.bottom(), gap);
    }

    void aButtonIsNotWiderThanTheCard()
    {
        QmlScene s;
        QVERIFY(s.load(scene("reject", "")));
        QQuickItem* card = s.item(QStringLiteral("card"));
        card->setWidth(200);
        card->setProperty("acceptText", QStringLiteral("A text that is much longer than this small card"));
        s.settle();
        const qreal padding = s.item(QStringLiteral("title"))->mapToItem(card, QPointF()).x();
        const QRectF accept = place(card, s.item(QStringLiteral("accept")));
        QCOMPARE(accept.left(), padding);
        QCOMPARE(accept.right(), card->width() - padding);
    }

    void textScaleChangesEachText()
    {
        QmlScene s;
        QVERIFY(s.load(scene("reject", "Save as")));
        QQuickItem* card = s.item(QStringLiteral("card"));
        const auto sizes = [&] {
            QList<int> out;
            for (const QQuickItem* item : QmlScene::withProperty(card, "font")) {
                out << item->property("font").value<QFont>().pixelSize();
            }
            return out;
        };
        const auto sentences = QmlScene::withProperty(card, "lineHeight");
        const auto sentence = std::ranges::find_if(sentences, [&](const QQuickItem* item) {
            return item->property("text") == card->property("text");
        });
        QVERIFY(sentence != sentences.end());
        const qreal line = (*sentence)->property("lineHeight").toReal();
        const QList<int> normal = sizes();
        QVERIFY(normal.size() >= 5);
        for (const qreal scale : {0.9, 1.15}) {
            card->setProperty("textScale", scale);
            QList<int> expected;
            for (const int size : normal) {
                expected << qRound(size * scale);
            }
            QCOMPARE(sizes(), expected);
            QCOMPARE((*sentence)->property("lineHeight").toReal(), qreal(qRound(line * scale)));
        }
        card->setProperty("textScale", 1.0);
        QCOMPARE(sizes(), normal);
    }

    void noRejectButtonInRejectMode()
    {
        QmlScene s;
        QVERIFY(s.load(scene("reject", "")));
        s.item(QStringLiteral("card"))->setProperty("rejectText", QString());
        // With no safe button, Return and Escape do nothing.
        s.key(Qt::Key_Return);
        s.key(Qt::Key_Escape);
        QCOMPARE(s.value("accepted").toInt(), 0);
        QCOMPARE(s.value("rejected").toInt(), 0);
        // The keys reach the card: with the button again, Return takes it.
        s.item(QStringLiteral("card"))->setProperty("rejectText", QStringLiteral("Deny"));
        s.key(Qt::Key_Return);
        QCOMPARE(s.value("rejected").toInt(), 1);
    }

    // The user cannot accept yet, for example because nothing is selected in the content.
    void acceptIsOff()
    {
        QmlScene s;
        QVERIFY(s.load(scene("accept", "")));
        QQuickItem* card = s.item(QStringLiteral("card"));
        QQuickItem* accept = s.item(QStringLiteral("accept"));
        QCOMPARE(accept->opacity(), 1.0);
        card->setProperty("acceptEnabled", false);
        QVERIFY(accept->isVisible());
        QVERIFY(accept->property("highlighted").toBool());
        QVERIFY(accept->opacity() < 1);

        s.key(Qt::Key_Return);
        s.key(Qt::Key_Enter);
        s.click(accept);
        QCOMPARE(s.value("accepted").toInt(), 0);
        s.key(Qt::Key_Escape);
        QCOMPARE(s.value("rejected").toInt(), 1);
        // Tab goes past the button.
        s.key(Qt::Key_Tab);
        QVERIFY(s.item(QStringLiteral("reject"))->hasActiveFocus());
        s.key(Qt::Key_Tab);
        QVERIFY(!accept->hasActiveFocus());

        card->setProperty("acceptEnabled", true);
        card->forceActiveFocus();
        s.key(Qt::Key_Return);
        QCOMPARE(s.value("accepted").toInt(), 1);
    }

    void acceptIsOffForAScreenReader()
    {
        QmlScene s;
        QVERIFY(s.load(scene("reject", "")));
        QQuickItem* card = s.item(QStringLiteral("card"));
        QAccessibleInterface* accept = QAccessible::queryAccessibleInterface(s.item(QStringLiteral("accept")));
        QAccessibleInterface* reject = QAccessible::queryAccessibleInterface(s.item(QStringLiteral("reject")));
        QVERIFY(accept && reject);
        QVERIFY(!accept->state().disabled);
        card->setProperty("acceptEnabled", false);
        QVERIFY(accept->state().disabled);
        QVERIFY(!reject->state().disabled);
        QCOMPARE(accept->text(QAccessible::Name), QStringLiteral("Save to Downloads"));
        QVERIFY(accept->actionInterface());
        accept->actionInterface()->doAction(QAccessibleActionInterface::pressAction());
        QCOMPARE(s.value("accepted").toInt(), 0);
    }

    // The ring tells where the focus is to a user who moves it with the keys. A card that opens shows none.
    void theRingShowsOnlyForTheKeyboard()
    {
        QmlScene s;
        QVERIFY(s.load(scene("accept", "")));
        QQuickItem* card = s.item(QStringLiteral("card"));
        QQuickItem* accept = s.item(QStringLiteral("accept"));
        const auto rings = [card] {
            return QmlScene::withProperty(card, "around").size();
        };
        QVERIFY(card->hasActiveFocus());
        QCOMPARE(rings(), 0);
        for (const Qt::FocusReason reason : {Qt::OtherFocusReason, Qt::PopupFocusReason}) {
            accept->forceActiveFocus(reason);
            card->forceActiveFocus(reason);
            QVERIFY(card->hasActiveFocus());
            QCOMPARE(rings(), 0);
        }
        s.key(Qt::Key_Return);
        QCOMPARE(s.value("accepted").toInt(), 1);
        s.key(Qt::Key_Escape);
        QCOMPARE(s.value("rejected").toInt(), 1);

        // Backtab goes from the first button to the card.
        s.key(Qt::Key_Tab);
        QVERIFY(s.item(QStringLiteral("reject"))->hasActiveFocus());
        QCOMPARE(rings(), 1);
        s.key(Qt::Key_Backtab);
        QVERIFY(card->hasActiveFocus());
        QCOMPARE(rings(), 1);
        QVERIFY(card->property("visualFocus").toBool());

        // The card takes the focus of an accept button that goes off, with the ring that the button had.
        for (const Qt::FocusReason reason : {Qt::TabFocusReason, Qt::MouseFocusReason}) {
            accept->forceActiveFocus(reason);
            card->setProperty("acceptEnabled", false);
            QVERIFY(card->hasActiveFocus());
            QCOMPARE(card->property("visualFocus").toBool(), reason == Qt::TabFocusReason);
            card->setProperty("acceptEnabled", true);
        }
    }

    // A disabled item gets no keys. So the card takes the keyboard from its button, and Escape still works.
    void theCardTakesTheKeyboardOfAnAcceptThatGoesOff()
    {
        QmlScene s;
        QVERIFY(s.load(scene("accept", "")));
        QQuickItem* card = s.item(QStringLiteral("card"));
        QQuickItem* accept = s.item(QStringLiteral("accept"));
        accept->forceActiveFocus(Qt::TabFocusReason);
        QVERIFY(accept->hasActiveFocus());
        card->setProperty("acceptEnabled", false);
        QVERIFY(card->hasActiveFocus());
        s.key(Qt::Key_Return);
        QCOMPARE(s.value("accepted").toInt(), 0);
        s.key(Qt::Key_Escape);
        QCOMPARE(s.value("rejected").toInt(), 1);

        // The other button keeps the keyboard.
        QQuickItem* reject = s.item(QStringLiteral("reject"));
        card->setProperty("acceptEnabled", true);
        reject->forceActiveFocus(Qt::TabFocusReason);
        card->setProperty("acceptEnabled", false);
        QVERIFY(reject->hasActiveFocus());

        // A card that is off as a whole, for example during a fade, gives the keyboard back to the button.
        card->setProperty("acceptEnabled", true);
        accept->forceActiveFocus(Qt::TabFocusReason);
        card->setEnabled(false);
        QVERIFY(!accept->hasActiveFocus());
        card->setEnabled(true);
        QVERIFY(accept->hasActiveFocus());
        // The button went off during that time.
        card->setEnabled(false);
        card->setProperty("acceptEnabled", false);
        card->setEnabled(true);
        QVERIFY(card->hasActiveFocus());
    }

    // The app turns accept off when the work starts. The key that the user still holds is no other answer.
    void aHeldReturnIsOneAnswer()
    {
        for (const Qt::Key key : {Qt::Key_Return, Qt::Key_Enter}) {
            QmlScene s;
            QVERIFY(s.load(scene("reject", "")));
            QQuickItem* card = s.item(QStringLiteral("card"));
            QQuickItem* accept = s.item(QStringLiteral("accept"));
            accept->forceActiveFocus(Qt::TabFocusReason);
            s.key(key);
            QCOMPARE(s.value("accepted").toInt(), 1);
            card->setProperty("acceptEnabled", false);
            QVERIFY(card->hasActiveFocus());
            QKeyEvent repeat(QEvent::KeyPress, key, Qt::NoModifier, QStringLiteral("\r"), true);
            QCoreApplication::sendEvent(s.window(), &repeat);
            QCOMPARE(s.value("rejected").toInt(), 0);
            // A new press answers, and accept off changes nothing for reject.
            s.key(key);
            QCOMPARE(s.value("rejected").toInt(), 1);
        }
    }

    void aHeldKeyOnAButtonIsOneAnswer_data()
    {
        QTest::addColumn<QString>("button");
        QTest::addColumn<Qt::Key>("key");
        for (const char* button : {"accept", "reject", "extra"}) {
            QTest::addRow("%s, Return", button) << QString::fromLatin1(button) << Qt::Key_Return;
            QTest::addRow("%s, Enter", button) << QString::fromLatin1(button) << Qt::Key_Enter;
            QTest::addRow("%s, Space", button) << QString::fromLatin1(button) << Qt::Key_Space;
        }
    }

    // The app can keep the card open, for example while a third action shows a list of folders.
    void aHeldKeyOnAButtonIsOneAnswer()
    {
        QFETCH(const QString, button);
        QFETCH(const Qt::Key, key);
        QmlScene s;
        QVERIFY(s.load(scene("accept", "Save as")));
        QQuickItem* item = shownButtons(s.item(QStringLiteral("card"))).first();
        if (button != QLatin1String("extra")) {
            item = s.item(button);
        }
        QCOMPARE(item->property("text").toString(),
                 button == QLatin1String("extra")        ? QStringLiteral("Save as")
                     : button == QLatin1String("accept") ? QStringLiteral("Save to Downloads")
                                                         : QStringLiteral("Deny"));
        item->forceActiveFocus(Qt::TabFocusReason);
        QVERIFY(item->hasActiveFocus());
        const auto answers = [&] {
            return QList<int>{s.value("accepted").toInt(), s.value("rejected").toInt(), s.value("extra").toInt()};
        };
        const auto times = [&](int count) {
            return QList<int>{button == QLatin1String("accept") ? count : 0,
                              button == QLatin1String("reject") ? count : 0,
                              button == QLatin1String("extra") ? count : 0};
        };
        const QString text = key == Qt::Key_Space ? QStringLiteral(" ") : QStringLiteral("\r");
        const auto send = [&](QEvent::Type type, bool isRepeat) {
            QKeyEvent event(type, key, Qt::NoModifier, text, isRepeat);
            QCoreApplication::sendEvent(s.window(), &event);
        };
        for (const int press : {1, 2}) {
            // Qt sends a release and a press for each repeat of a held key.
            send(QEvent::KeyPress, false);
            for (int i = 0; i < 3; ++i) {
                send(QEvent::KeyRelease, true);
                send(QEvent::KeyPress, true);
            }
            send(QEvent::KeyRelease, false);
            QCOMPARE(answers(), times(press));
            QVERIFY(!item->property("down").toBool());
        }
        // A key that the user holds since before the button had the keyboard is no answer.
        send(QEvent::KeyRelease, true);
        send(QEvent::KeyPress, true);
        send(QEvent::KeyRelease, false);
        QCOMPARE(answers(), times(2));
    }

    void acceptIsOffFromTheStart()
    {
        QmlScene s;
        QVERIFY(s.load(R"(
import QtQuick
import Phosphor.Design

Window {
    id: win

    width: 520
    height: 320

    property int accepted: 0

    DialogCard {
        objectName: "card"
        width: 460
        focus: true
        title: "Close the tab?"
        acceptEnabled: false
        onAccepted: win.accepted++
    }
}
)"));
        QQuickItem* card = s.item(QStringLiteral("card"));
        QVERIFY(card->hasActiveFocus());
        s.key(Qt::Key_Return);
        QCOMPARE(s.value("accepted").toInt(), 0);
        const qreal dim = s.item(QStringLiteral("accept"))->opacity();
        QVERIFY(dim < 1);
        // It does not look available while the card fades out.
        card->setEnabled(false);
        card->setOpacity(0.9);
        QCOMPARE(s.item(QStringLiteral("accept"))->opacity(), dim);
        QCOMPARE(s.item(QStringLiteral("reject"))->opacity(), 1.0);
    }

    // The keyboard is in another part of the window, and the button only has its turn in the scope of the card.
    void anAcceptThatGoesOffTakesNoKeyboard()
    {
        QmlScene s;
        QVERIFY(s.load(R"(
import QtQuick
import Phosphor.Design

Window {
    width: 520
    height: 320

    FocusScope {
        DialogCard {
            objectName: "card"
            width: 460
            title: "Close the tab?"
        }
    }

    TextInput {
        objectName: "other"
    }
}
)"));
        QQuickItem* card = s.item(QStringLiteral("card"));
        QQuickItem* other = s.item(QStringLiteral("other"));
        s.item(QStringLiteral("accept"))->forceActiveFocus(Qt::TabFocusReason);
        other->forceActiveFocus(Qt::TabFocusReason);
        card->setProperty("acceptEnabled", false);
        QVERIFY(other->hasActiveFocus());
        // The card has the turn now.
        card->parentItem()->forceActiveFocus(Qt::TabFocusReason);
        QVERIFY(card->hasActiveFocus());
    }

    void emptyTextRemovesTheButton()
    {
        QmlScene s;
        QVERIFY(s.load(scene("accept", "")));
        QQuickItem* card = s.item(QStringLiteral("card"));
        card->setProperty("rejectText", QString());
        QVERIFY(!s.item(QStringLiteral("reject"))->isVisible());
        // With no reject button, Return and Escape both take the accept button.
        s.key(Qt::Key_Return);
        QCOMPARE(s.value("accepted").toInt(), 1);
        s.key(Qt::Key_Escape);
        QCOMPARE(s.value("accepted").toInt(), 2);
        QCOMPARE(s.value("rejected").toInt(), 0);
    }

    void escapeAcceptsCloseOnlyCard()
    {
        QmlScene s;
        QVERIFY(s.load(R"(
import QtQuick
import Phosphor.Design

Window {
    id: win

    width: 520
    height: 320

    property int accepted: 0
    property int rejected: 0
    property int parentEscaped: 0

    Item {
        anchors.fill: parent
        Keys.onEscapePressed: win.parentEscaped++

        DialogCard {
            objectName: "card"
            width: 460
            focus: true
            title: "What is new"
            acceptText: "Close"
            rejectText: ""
            onAccepted: win.accepted++
            onRejected: win.rejected++
        }
    }
}
)"));
        QQuickItem* card = s.item(QStringLiteral("card"));
        QVERIFY(card);

        // On a close-only card, Escape accepts and stops propagation.
        s.key(Qt::Key_Escape);
        QCOMPARE(s.value("accepted").toInt(), 1);
        QCOMPARE(s.value("rejected").toInt(), 0);
        QCOMPARE(s.value("parentEscaped").toInt(), 0);

        // In reject mode without a reject button, Escape does not accept and propagates.
        card->setProperty("defaultAnswer", QStringLiteral("reject"));
        card->setProperty("acceptText", QStringLiteral("Allow"));
        s.key(Qt::Key_Escape);
        QCOMPARE(s.value("accepted").toInt(), 1);
        QCOMPARE(s.value("rejected").toInt(), 0);
        QCOMPARE(s.value("parentEscaped").toInt(), 1);

        // With accept off, Escape accepts nothing and propagates.
        card->setProperty("defaultAnswer", QStringLiteral("accept"));
        card->setProperty("acceptEnabled", false);
        s.key(Qt::Key_Escape);
        QCOMPARE(s.value("accepted").toInt(), 1);
        QCOMPARE(s.value("parentEscaped").toInt(), 2);
        card->setProperty("acceptEnabled", true);

        // With neither accept nor reject button, Escape emits nothing and propagates.
        card->setProperty("acceptText", QString());
        s.key(Qt::Key_Escape);
        QCOMPARE(s.value("accepted").toInt(), 1);
        QCOMPARE(s.value("rejected").toInt(), 0);
        QCOMPARE(s.value("parentEscaped").toInt(), 3);
    }

    void contentBelowAndToolsAtTheLeft()
    {
        QmlScene s;
        QVERIFY(s.load(R"(
import QtQuick
import Phosphor.Design

Window {
    width: 520
    height: 320

    DialogCard {
        objectName: "card"
        width: 460
        title: "New folder in Projects"
        acceptText: "Create"

        Rectangle {
            objectName: "content"
            width: parent.width
            height: 30
        }

        tools: Rectangle {
            objectName: "tool"
            width: 60
            height: 20
        }
    }
}
)"));
        QQuickItem* card = s.item(QStringLiteral("card"));
        QQuickItem* content = s.item(QStringLiteral("content"));
        QQuickItem* tool = s.item(QStringLiteral("tool"));
        QQuickItem* reject = s.item(QStringLiteral("reject"));
        QQuickItem* title = s.item(QStringLiteral("title"));
        QVERIFY(card && content && tool && reject && title);
        s.settle();
        const QPointF contentAt = content->mapToItem(card, QPointF());
        const QPointF toolAt = tool->mapToItem(card, QPointF());
        // The content is below the title and above the buttons.
        QVERIFY(contentAt.y() >= title->mapToItem(card, QPointF(0, title->height())).y());
        QVERIFY(contentAt.y() + content->height() <= reject->mapToItem(card, QPointF()).y());
        // It fills the width inside the padding.
        QVERIFY(contentAt.x() > 0);
        QCOMPARE(content->width(), card->width() - 2 * contentAt.x());
        // The tool is at the left of the answers, in the same row.
        QVERIFY(toolAt.x() + tool->width() < reject->mapToItem(card, QPointF()).x());
        QVERIFY(toolAt.y() > contentAt.y());
    }

    void titleShowsAsAHeadingOrAMutedLabel()
    {
        QmlScene s;
        QVERIFY(s.load(R"(
import QtQuick
import Phosphor.Design

Window {
    width: 520
    height: 320
    readonly property color text: Theme.text
    readonly property color muted: Theme.muted
    readonly property int heading: Metrics.textHeading
    readonly property int label: Metrics.textLabel

    DialogCard {
        objectName: "card"
        width: 460
        title: "Name of the change set"
    }
}
)"));
        QQuickItem* card = s.item(QStringLiteral("card"));
        QQuickItem* title = s.item(QStringLiteral("title"));
        QVERIFY(card && title);
        // A heading by default: the text color, the heading size and the strong weight.
        QCOMPARE(title->property("color").value<QColor>(), s.value("text").value<QColor>());
        QCOMPARE(title->property("font").value<QFont>().pixelSize(), s.value("heading").toInt());
        QCOMPARE(title->property("font").value<QFont>().weight(), QFont::DemiBold);
        // A label: muted, at the label size, in the body weight. It is still the heading for assistive technology.
        card->setProperty("titleStyle", QStringLiteral("label"));
        QCOMPARE(title->property("color").value<QColor>(), s.value("muted").value<QColor>());
        QCOMPARE(title->property("font").value<QFont>().pixelSize(), s.value("label").toInt());
        QCOMPARE(title->property("font").value<QFont>().weight(), QFont::Medium);
        QCOMPARE(title->property("text").toString(), QStringLiteral("Name of the change set"));
    }

    void clickOnTheCardStopsThere()
    {
        QmlScene s;
        QVERIFY(s.load(R"(
import QtQuick
import Phosphor.Design

Window {
    id: win

    width: 520
    height: 320

    property int dismissed: 0
    property int accepted: 0

    Scrim {
        objectName: "scrim"
        anchors.fill: parent
        shown: true
        onDismissed: win.dismissed++
    }

    DialogCard {
        objectName: "card"
        x: 200
        width: 300
        title: "Close the tab?"
        onAccepted: win.accepted++
    }
}
)"));
        QQuickItem* title = s.item(QStringLiteral("title"));
        QVERIFY(title);
        for (const Qt::MouseButton button : {Qt::LeftButton, Qt::RightButton, Qt::MiddleButton}) {
            s.click(title, button);
            QCOMPARE(s.value("dismissed").toInt(), 0);
        }
        // A press on the card with its release beside it is no click on the scrim.
        const QPoint onCard = title->mapToScene(QPointF(4, 4)).toPoint();
        const QPoint beside(20, 300);
        QTest::mousePress(title->window(), Qt::LeftButton, {}, onCard);
        QTest::mouseRelease(title->window(), Qt::LeftButton, {}, beside);
        QCOMPARE(s.value("dismissed").toInt(), 0);
        // The buttons and the scrim still take their clicks.
        s.click(s.item(QStringLiteral("accept")));
        QCOMPARE(s.value("accepted").toInt(), 1);
        QTest::mouseClick(title->window(), Qt::LeftButton, {}, beside);
        QCOMPARE(s.value("dismissed").toInt(), 1);
    }

    void pushButtonKeepsTheMinimumPressSize()
    {
        QmlScene s;
        QVERIFY(s.load(R"(
import QtQuick
import Phosphor.Design

Window {
    width: 200
    height: 100
    readonly property real targetMin: Metrics.targetMin
    readonly property real controlHeight: Metrics.controlHeight
    Component.onCompleted: Metrics.density = "compact"

    PushButton {
        objectName: "button"
        text: "Save"
    }
}
)"));
        QQuickItem* button = s.item(QStringLiteral("button"));
        QVERIFY(button);
        QQuickItem* ground = button->property("background").value<QQuickItem*>();
        QVERIFY(ground);
        // The compact ground is lower than the press size, and the button keeps
        // that size.
        QVERIFY(s.value("controlHeight").toReal() < s.value("targetMin").toReal());
        QVERIFY(button->height() >= s.value("targetMin").toReal());
        QCOMPARE(ground->height(), s.value("controlHeight").toReal());
    }
};

QTEST_MAIN(TestDialogCard)
#include "test_dialog_card.moc"
