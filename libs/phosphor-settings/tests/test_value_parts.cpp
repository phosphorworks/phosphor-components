// SPDX-FileCopyrightText: 2026 Phosphor Works Team
// SPDX-License-Identifier: LGPL-2.1-or-later

// The parts for a value of the user: OwnValueList, ChipList and PairList. Each of them shows the
// value as it is, changes nothing itself, and sends `edited` only after an action of the user.

#include "QmlScene.h"

#include <QContextMenuEvent>
#include <QQuickStyle>
#include <QTest>
#include <QtQml/QQmlExtensionPlugin>

#include <algorithm>

Q_IMPORT_QML_PLUGIN(Phosphor_SettingsPlugin)
Q_IMPORT_QML_PLUGIN(Phosphor_DesignPlugin)
Q_IMPORT_QML_PLUGIN(Phosphor_StylePlugin)
Q_IMPORT_QML_PLUGIN(org_phosphor_controlPlugin)

using namespace Qt::StringLiterals;

namespace {

// The owner keeps the value, as a page does it. `sent` counts the edits.
QByteArray scene(const char* part)
{
    return QByteArray(R"(
import QtQuick
import Phosphor.Design
import Phosphor.Settings

Window {
    id: win
    width: 700
    height: 500
    property int sent: 0
    property string own: "firefox"
    property bool trims: false
    property var options: [{ value: "", text: "Follow desktop" }, { value: "firefox", text: "Firefox" }]
    property var words: ["http", "https", "file"]
    property var pairs: ({ "PAGER": "less", "EDITOR": "nano" })

    SettingGroup {
        width: 640
)") + part
        + "\n    }\n}\n";
}

constexpr auto list = R"(
        SettingRow {
            text: "Open links in"
            OwnValueList {
                objectName: "part"
                label: "Open links in"
                options: win.options
                ownText: "Command…"
                value: win.own
                problem: text => text.startsWith("-") ? "Start with a program" : ""
                onEdited: value => { win.sent++; win.own = win.trims ? value.trim() : value; }
            }
        })";
constexpr auto chips = R"(
        SettingRow {
            objectName: "row"
            text: "Link types"
            ChipList {
                objectName: "part"
                label: "Link types"
                values: win.words
                problem: text => /^[a-z]+$/.test(text) ? "" : "Use letters"
                onEdited: values => { win.sent++; win.words = values; }
            }
        })";
constexpr auto pairList = R"(
        PairList {
            objectName: "part"
            pairs: win.pairs
            addText: "Add variable"
            problem: (name, value) => !/^\w+$/.test(name) ? "Use letters" : value === "?" ? "Use a value" : ""
            onEdited: pairs => { win.sent++; win.pairs = pairs; }
        })";

void type(const QmlScene& s, const char* text)
{
    for (const char* c = text; *c; ++c) {
        QTest::keyClick(s.window(), *c);
    }
}

QString error(const QmlScene& s, const QString& field)
{
    return s.item(field)->property("errorText").toString();
}

QVariantMap option(const char* value, const char* text)
{
    return {{u"value"_s, QString::fromLatin1(value)}, {u"text"_s, QString::fromLatin1(text)}};
}

QString shown(const QmlScene& s)
{
    return s.item(u"ownValueOptions"_s)->property("displayText").toString();
}

// A menu, and not the box with the reason of an error.
bool menuOpen(const QmlScene& s)
{
    return std::ranges::any_of(s.openPopups(), [](const QObject* popup) {
        return popup->objectName() != u"completions"_s;
    });
}

void openMenu(const QmlScene& s, QQuickItem* field)
{
    s.settle();
    const QPoint at = s.center(field);
    QContextMenuEvent event(QContextMenuEvent::Keyboard, at, s.window()->mapToGlobal(at));
    QCoreApplication::sendEvent(s.window(), &event);
}

// Selects "Command…" with the keys, so the field has the focus.
void openField(const QmlScene& s)
{
    s.item(u"ownValueOptions"_s)->forceActiveFocus();
    s.key(Qt::Key_End);
    s.key(Qt::Key_Down);
}

} // namespace

class TestValueParts : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void initTestCase()
    {
        QQuickStyle::setStyle(u"Phosphor.Style"_s);
    }

    void aKnownValueShowsNoField()
    {
        QmlScene s;
        QVERIFY(s.load(scene(list)));
        QCOMPARE(s.item(u"ownValueOptions"_s)->property("displayText").toString(), u"Firefox"_s);
        QVERIFY(!s.item(u"ownValueField"_s)->isVisible());
        QCOMPARE(s.value("sent").toInt(), 0);
    }

    // The file holds a value that is not in the list: the row shows it and sends nothing.
    void anUnknownValueStays()
    {
        QmlScene s;
        QVERIFY(s.load(scene(list)));
        s.root()->setProperty("own", u"  my browser --new "_s);
        QCOMPARE(s.item(u"ownValueOptions"_s)->property("displayText").toString(), u"Command…"_s);
        QQuickItem* field = s.item(u"ownValueField"_s);
        QVERIFY(field->isVisible());
        QCOMPARE(field->property("text").toString(), u"  my browser --new "_s);
        // The focus comes and goes without a change of the text.
        field->forceActiveFocus();
        s.item(u"ownValueOptions"_s)->forceActiveFocus();
        QCOMPARE(s.value("sent").toInt(), 0);
        QCOMPARE(s.value("own").toString(), u"  my browser --new "_s);
    }

    // Each valid text counts at once. An empty field and a text that is not valid change nothing.
    void theUserGivesAValue()
    {
        QmlScene s;
        QVERIFY(s.load(scene(list)));
        QQuickItem* options = s.item(u"ownValueOptions"_s);
        QQuickItem* field = s.item(u"ownValueField"_s);
        openField(s);
        QVERIFY(field->isVisible());
        QVERIFY(field->hasActiveFocus());
        QCOMPARE(field->property("text").toString(), QString());

        type(s, "-x");
        QCOMPARE(error(s, u"ownValueField"_s), u"Start with a program"_s);
        QCOMPARE(s.value("sent").toInt(), 0);
        // The text stays with its reason when the focus goes.
        options->forceActiveFocus();
        QCOMPARE(field->property("text").toString(), u"-x"_s);
        QVERIFY(!error(s, u"ownValueField"_s).isEmpty());
        field->forceActiveFocus();

        // Escape closes the field, and the list has the value of the owner.
        s.key(Qt::Key_Escape);
        QVERIFY(!field->isVisible());
        QVERIFY(options->hasActiveFocus());
        QCOMPARE(shown(s), u"Firefox"_s);
        QCOMPARE(s.value("sent").toInt(), 0);

        // The name of an item is the start of a longer text, and the field stays.
        openField(s);
        type(s, "firefox -p");
        QCOMPARE(s.value("own").toString(), u"firefox -p"_s);
        QCOMPARE(shown(s), u"Command…"_s);
        QVERIFY(field->hasActiveFocus());
        const int sent = s.value("sent").toInt();
        s.key(Qt::Key_Return);
        options->forceActiveFocus();
        QCOMPARE(s.value("sent").toInt(), sent);
        QCOMPARE(field->property("text").toString(), u"firefox -p"_s);

        // Back to an item of the list.
        s.key(Qt::Key_Up);
        QCOMPARE(s.value("own").toString(), u"firefox"_s);
        QVERIFY(!field->isVisible());
        QCOMPARE(s.value("sent").toInt(), sent + 1);
    }

    // The list of programs can come later, and its texts can change.
    void newOptionsKeepTheValue()
    {
        QmlScene s;
        QVERIFY(s.load(scene(list)));
        const QVariantMap desktop = option("", "Follow desktop");
        const QVariantMap firefox = option("firefox", "Firefox");
        const QVariantMap brave = option("brave", "Brave");
        const QList<QVariantList> lists{{desktop, option("firefox", "Fire Fox")},
                                        {desktop, firefox, brave},
                                        {desktop, brave, firefox},
                                        {},
                                        {desktop, firefox},
                                        {firefox, desktop}};
        for (const QVariantList& options : lists) {
            s.root()->setProperty("options", options);
            s.settle();
            const auto held = std::ranges::find_if(options, [](const QVariant& o) {
                return o.toMap().value(u"value"_s) == u"firefox"_s;
            });
            QCOMPARE(shown(s), held == options.end() ? u"Command…"_s : held->toMap().value(u"text"_s).toString());
        }
        QCOMPARE(s.value("sent").toInt(), 0);
    }

    // A hidden field with the focus would take keys that nobody sees.
    void aFieldWithTheFocusShows()
    {
        QmlScene s;
        QVERIFY(s.load(scene(list)));
        QQuickItem* options = s.item(u"ownValueOptions"_s);
        QQuickItem* field = s.item(u"ownValueField"_s);
        // Return with no text closes the field.
        openField(s);
        s.key(Qt::Key_Return);
        QVERIFY(!field->isVisible());
        QVERIFY(options->hasActiveFocus());
        // An item of the list comes from outside.
        s.root()->setProperty("own", u"mine"_s);
        field->forceActiveFocus();
        s.root()->setProperty("own", u"firefox"_s);
        QVERIFY(field->isVisible());
        options->forceActiveFocus();
        QVERIFY(!field->isVisible());
        QCOMPARE(shown(s), u"Firefox"_s);
        QCOMPARE(s.value("sent").toInt(), 0);
    }

    // The owner or another program has a new value while the field is open.
    void onlyTheUserSends()
    {
        QmlScene s;
        QVERIFY(s.load(scene(list)));
        QQuickItem* options = s.item(u"ownValueOptions"_s);
        QQuickItem* field = s.item(u"ownValueField"_s);
        openField(s);
        s.root()->setProperty("own", u"mine"_s);
        options->forceActiveFocus();
        QCOMPARE(field->property("text").toString(), u"mine"_s);
        // The last item again, and another own value.
        s.key(Qt::Key_End);
        field->forceActiveFocus();
        s.root()->setProperty("own", u"theirs"_s);
        options->forceActiveFocus();
        QCOMPARE(field->property("text").toString(), u"theirs"_s);
        // The options go.
        s.root()->setProperty("own", u"firefox"_s);
        openField(s);
        s.root()->setProperty("options", QVariantList{});
        options->forceActiveFocus();
        QCOMPARE(field->property("text").toString(), u"firefox"_s);
        QCOMPARE(s.value("sent").toInt(), 0);
        QCOMPARE(s.value("own").toString(), u"firefox"_s);
    }

    // The owner stores another text than the user typed. The field shows it when the user is ready.
    void theOwnerChangesTheText()
    {
        QmlScene s;
        QVERIFY(s.load(scene(list)));
        QQuickItem* field = s.item(u"ownValueField"_s);
        s.root()->setProperty("trims", true);
        openField(s);
        type(s, "a b ");
        QCOMPARE(field->property("text").toString(), u"a b "_s);
        QCOMPARE(s.value("own").toString(), u"a b"_s);
        const int sent = s.value("sent").toInt();
        s.item(u"ownValueOptions"_s)->forceActiveFocus();
        QCOMPARE(field->property("text").toString(), u"a b"_s);
        s.root()->setProperty("own", u"zzz"_s);
        QCOMPARE(field->property("text").toString(), u"zzz"_s);
        QCOMPARE(s.value("sent").toInt(), sent);
    }

    void theMenuAndAnotherWindowKeepTheField()
    {
        QmlScene s;
        QVERIFY(s.load(scene(list)));
        QQuickItem* field = s.item(u"ownValueField"_s);
        for (const char* text : {"", "-a"}) {
            openField(s);
            type(s, text);
            openMenu(s, field);
            QTRY_VERIFY(menuOpen(s));
            QVERIFY(field->isVisible());
            QCOMPARE(field->property("text").toString(), QString::fromLatin1(text));
            s.key(Qt::Key_Escape);
            QTRY_VERIFY(!menuOpen(s));
            QTRY_VERIFY(field->hasActiveFocus());

            QWindow other;
            other.setTransientParent(s.window());
            other.show();
            other.requestActivate();
            QTRY_COMPARE(QGuiApplication::focusWindow(), &other);
            QVERIFY(field->isVisible());
            s.window()->requestActivate();
            QTRY_VERIFY(field->hasActiveFocus());
            s.key(Qt::Key_Escape);
            QVERIFY(!field->isVisible());
        }
        QCOMPARE(s.value("sent").toInt(), 0);
        QCOMPARE(s.value("own").toString(), u"firefox"_s);
    }

    // The menu takes the focus for a time, but the user is still in the field.
    void theMenuSendsNothing()
    {
        QmlScene s;
        QVERIFY(s.load(scene(list)));
        QQuickItem* field = s.item(u"ownValueField"_s);
        // Another value came while the field had the focus.
        s.root()->setProperty("own", u"mine"_s);
        field->forceActiveFocus();
        s.root()->setProperty("own", u"theirs"_s);
        openMenu(s, field);
        QTRY_VERIFY(menuOpen(s));
        // An item of the list comes while the menu is open.
        s.root()->setProperty("own", u"firefox"_s);
        QVERIFY(field->isVisible());
        s.key(Qt::Key_Escape);
        QTRY_VERIFY(!menuOpen(s));
        QTRY_VERIFY(field->hasActiveFocus());
        QVERIFY(field->isVisible());
        QCOMPARE(s.value("own").toString(), u"firefox"_s);
        QCOMPARE(s.value("sent").toInt(), 0);
        s.item(u"ownValueOptions"_s)->forceActiveFocus();
        QVERIFY(!field->isVisible());

        // The user types the name of an item and opens the menu.
        s.root()->setProperty("own", u"mine"_s);
        field->forceActiveFocus();
        s.key(Qt::Key_A, Qt::ControlModifier);
        type(s, "firefox");
        const int sent = s.value("sent").toInt();
        openMenu(s, field);
        QTRY_VERIFY(menuOpen(s));
        QVERIFY(field->isVisible());
        s.key(Qt::Key_Escape);
        QTRY_VERIFY(!menuOpen(s));
        QTRY_VERIFY(field->hasActiveFocus());
        QVERIFY(field->isVisible());
        QCOMPARE(s.value("sent").toInt(), sent);
    }

    void aTextThatIsNotValidStays()
    {
        QmlScene s;
        QVERIFY(s.load(scene(list)));
        QQuickItem* options = s.item(u"ownValueOptions"_s);
        QQuickItem* field = s.item(u"ownValueField"_s);
        s.root()->setProperty("own", u"mine"_s);
        field->forceActiveFocus();
        s.key(Qt::Key_Home);
        type(s, "-");
        options->forceActiveFocus();
        s.root()->setProperty("own", u"firefox"_s);
        QVERIFY(field->isVisible());
        QCOMPARE(field->property("text").toString(), u"-mine"_s);
        QCOMPARE(error(s, u"ownValueField"_s), u"Start with a program"_s);
        field->forceActiveFocus();
        s.key(Qt::Key_Escape);
        QVERIFY(!field->isVisible());
        QCOMPARE(shown(s), u"Firefox"_s);
        QCOMPARE(s.value("sent").toInt(), 0);
    }

    void aChipGoes()
    {
        QmlScene s;
        QVERIFY(s.load(scene(chips)));
        s.click(s.item(u"chipRemove_https"_s));
        QCOMPARE(s.value("words").toStringList(), (QStringList{u"http"_s, u"file"_s}));
        QCOMPARE(s.value("sent").toInt(), 1);
    }

    void aChipComes()
    {
        QmlScene s;
        QVERIFY(s.load(scene(chips)));
        QQuickItem* add = s.item(u"chipAdd"_s);
        QQuickItem* field = s.item(u"chipField"_s);
        QVERIFY(!field->isVisible());
        s.click(add);
        QVERIFY(field->hasActiveFocus());
        // A word that the list has, and one that is not valid.
        type(s, "file");
        s.key(Qt::Key_Return);
        QCOMPARE(error(s, u"chipField"_s), u"file is in the list"_s);
        type(s, "7");
        QVERIFY(error(s, u"chipField"_s).isEmpty());
        s.key(Qt::Key_Return);
        QCOMPARE(error(s, u"chipField"_s), u"Use letters"_s);
        QCOMPARE(s.value("sent").toInt(), 0);
        s.key(Qt::Key_Backspace);
        type(s, "s");
        // The button takes the word too.
        s.click(add);
        QCOMPARE(s.value("words").toStringList(), (QStringList{u"http"_s, u"https"_s, u"file"_s, u"files"_s}));
        QCOMPARE(s.value("sent").toInt(), 1);
        QVERIFY(!field->isVisible());
        QVERIFY(add->hasActiveFocus());

        // Escape and a field with no text change nothing.
        s.click(add);
        type(s, "x");
        s.key(Qt::Key_Escape);
        QVERIFY(!field->isVisible());
        s.click(add);
        type(s, "x");
        s.click(s.item(u"chipCancel"_s));
        QVERIFY(!field->isVisible());
        QVERIFY(add->hasActiveFocus());
        s.click(add);
        QCOMPARE(field->property("text").toString(), QString());
        s.key(Qt::Key_Return);
        QVERIFY(!field->isVisible());
        QCOMPARE(s.value("sent").toInt(), 1);
    }

    // Many chips go on below, and stay in the row beside its name.
    void theChipsStayInTheRow()
    {
        QmlScene s;
        QVERIFY(s.load(scene(chips)));
        const qreal oneLine = s.item(u"row"_s)->height();
        s.root()->setProperty("words",
                              QStringList{u"alpha"_s, u"bravo"_s, u"charlie"_s, u"delta"_s, u"echo"_s, u"foxtrot"_s,
                                          u"golf"_s, u"hotel"_s});
        s.settle();
        QQuickItem* row = s.item(u"row"_s);
        QQuickItem* add = s.item(u"chipAdd"_s);
        QCOMPARE_GT(row->height(), oneLine);
        QVERIFY(add->mapToItem(row, QPointF(add->width(), 0)).x() <= row->width());
        QVERIFY(add->mapToItem(row, QPointF(0, add->height())).y() <= row->height());
        QVERIFY(s.item(u"chipRemove_alpha"_s)->mapToItem(row, QPointF()).x() >= row->width() * 0.4);
    }

    void aLongWordStaysInTheRow()
    {
        QmlScene s;
        QVERIFY(s.load(scene(chips)));
        s.root()->setProperty("words", QStringList{QString(100, u'w')});
        s.settle();
        QQuickItem* row = s.item(u"row"_s);
        QQuickItem* remove = s.item(u"chipRemove_"_s + QString(100, u'w'));
        QCOMPARE_GE(remove->parentItem()->mapToItem(row, QPointF()).x(), row->width() * 0.4 - 1);
        QCOMPARE_LE(remove->mapToItem(row, QPointF(remove->width(), 0)).x(), row->width());
    }

    // The buttons go with their items, also when the change comes from outside.
    void theFocusStaysInThePart()
    {
        QmlScene s;
        QVERIFY(s.load(scene(chips)));
        s.item(u"chipRemove_https"_s)->forceActiveFocus();
        s.root()->setProperty("words", QStringList{u"http"_s});
        QVERIFY(s.item(u"chipAdd"_s)->hasActiveFocus());

        QmlScene p;
        QVERIFY(p.load(scene(pairList)));
        p.item(u"pairRemove_PAGER"_s)->forceActiveFocus();
        p.root()->setProperty("pairs", QVariantMap{{u"EDITOR"_s, u"vi"_s}});
        QVERIFY(p.item(u"pairAdd"_s)->hasActiveFocus());
    }

    // The first row has no line above it, also when it is the row that adds.
    void anEmptyPairListHasNoLine()
    {
        QmlScene s;
        QVERIFY(s.load(scene(pairList)));
        QQuickItem* add = s.item(u"pairAdd"_s);
        while (!add->property("modified").isValid()) {
            add = add->parentItem();
        }
        QQuickItem* line = add->childItems().constFirst();
        QVERIFY(line->isVisible());
        QVERIFY(!s.item(u"pair_EDITOR"_s)->childItems().constFirst()->isVisible());
        QVERIFY(s.item(u"pair_PAGER"_s)->childItems().constFirst()->isVisible());
        s.root()->setProperty("pairs", QVariantMap{});
        s.settle();
        QVERIFY(!line->isVisible());
        s.root()->setProperty("pairs", QVariantMap{{u"EDITOR"_s, u"vi"_s}});
        s.settle();
        QVERIFY(line->isVisible());
    }

    void anErrorAboutTheValueGoes()
    {
        QmlScene s;
        QVERIFY(s.load(scene(pairList)));
        s.click(s.item(u"pairAdd"_s));
        type(s, "LESS");
        s.key(Qt::Key_Tab);
        type(s, "?");
        s.key(Qt::Key_Return);
        QCOMPARE(error(s, u"pairName"_s), u"Use a value"_s);
        s.item(u"pairValue"_s)->forceActiveFocus();
        type(s, "R");
        QVERIFY(error(s, u"pairName"_s).isEmpty());
    }

    void thePairsHaveRows()
    {
        QmlScene s;
        QVERIFY(s.load(scene(pairList)));
        QQuickItem* editor = s.item(u"pair_EDITOR"_s);
        QCOMPARE(editor->property("text").toString(), u"EDITOR = nano"_s);
        QVERIFY(editor->mapToScene({}).y() < s.item(u"pair_PAGER"_s)->mapToScene({}).y());
        s.click(s.item(u"pairRemove_EDITOR"_s));
        QCOMPARE(s.value("pairs").toMap(), (QVariantMap{{u"PAGER"_s, u"less"_s}}));
        QCOMPARE(s.value("sent").toInt(), 1);
    }

    void aPairComes()
    {
        QmlScene s;
        QVERIFY(s.load(scene(pairList)));
        QQuickItem* add = s.item(u"pairAdd"_s);
        s.click(add);
        QVERIFY(s.item(u"pairName"_s)->hasActiveFocus());
        s.key(Qt::Key_Return);
        QCOMPARE(error(s, u"pairName"_s), u"Type a name"_s);
        type(s, "PAGER");
        s.key(Qt::Key_Return);
        QCOMPARE(error(s, u"pairName"_s), u"PAGER is in the list"_s);
        type(s, "-");
        s.key(Qt::Key_Return);
        QCOMPARE(error(s, u"pairName"_s), u"Use letters"_s);
        QCOMPARE(s.value("sent").toInt(), 0);
        s.key(Qt::Key_Backspace);
        type(s, "2");
        s.key(Qt::Key_Tab);
        QVERIFY(s.item(u"pairValue"_s)->hasActiveFocus());
        type(s, "more -s");
        s.key(Qt::Key_Return);
        QCOMPARE(s.value("pairs").toMap(),
                 (QVariantMap{{u"EDITOR"_s, u"nano"_s}, {u"PAGER"_s, u"less"_s}, {u"PAGER2"_s, u"more -s"_s}}));
        QCOMPARE(s.value("sent").toInt(), 1);
        QVERIFY(!s.item(u"pairName"_s)->isVisible());
        QVERIFY(add->hasActiveFocus());

        s.click(add);
        QCOMPARE(s.item(u"pairValue"_s)->property("text").toString(), QString());
        type(s, "x");
        s.key(Qt::Key_Escape);
        QVERIFY(!s.item(u"pairName"_s)->isVisible());
        s.click(add);
        s.click(s.item(u"pairCancel"_s));
        QVERIFY(!s.item(u"pairName"_s)->isVisible());
        QCOMPARE(s.value("sent").toInt(), 1);
    }
};

QTEST_MAIN(TestValueParts)
#include "test_value_parts.moc"
