// SPDX-FileCopyrightText: 2026 Phosphor Works Team
// SPDX-License-Identifier: LGPL-2.1-or-later

// A key that the user holds gives one answer. A second press gives the next one. A key that closes one thing does not
// also close what is behind it.

#include "QmlScene.h"

#include <QDirIterator>
#include <QFile>
#include <QPointer>
#include <QRegularExpression>
#include <QSignalSpy>
#include <QtQml/QQmlExtensionPlugin>

Q_IMPORT_QML_PLUGIN(Phosphor_DesignPlugin)

namespace {

// Each scene has the item "target", which gets the keyboard, and writes each answer in `log`.
QByteArray scene(const QByteArray& body)
{
    return QByteArray(R"QML(
import QtQuick
import Phosphor.Design

Window {
    id: win

    width: 820
    height: 600

    property var log: []

    function note(entry) {
        log = log.concat([entry]);
    }

    Item {
        anchors.fill: parent
        Keys.onEscapePressed: win.note("behind")

)QML") + body
        + "\n    }\n}\n";
}

const QByteArray kCard = R"QML(
        DialogCard {
            objectName: "target"
            title: "Save?"
            onAccepted: win.note("accepted")
            onRejected: win.note("rejected")
        }
)QML";

const QByteArray kCloseCard = R"QML(
        DialogCard {
            objectName: "target"
            title: "Done"
            rejectText: ""
            onAccepted: win.note("accepted")
            onRejected: win.note("rejected")
        }
)QML";

const QByteArray kMenu = R"QML(
        ContextMenu {
            objectName: "target"
            anchors.fill: parent
            // Not below the pointer, which would open the submenu.
            anchorX: 300
            anchorY: 200
            shown: true
            items: [
                { id: "more", label: "More", submenu: [{ id: "delete", label: "Delete" }] },
                { id: "other", label: "Other" }
            ]
            onTriggered: id => win.note(id)
            onClosed: win.note("closed")
        }
)QML";

const QByteArray kPalette = R"QML(
        Palette {
            objectName: "target"
            width: 400
            model: [{ text: "One" }, { text: "Two" }]
            onActivated: index => win.note("activated " + index)
            onDismissed: win.note("dismissed")
        }
)QML";

const QByteArray kFind = R"QML(
        FindBar {
            objectName: "target"
            onNext: win.note("next")
            onClosed: win.note("closed")
        }
)QML";

const QByteArray kScrim = R"QML(
        Scrim {
            objectName: "target"
            anchors.fill: parent
            shown: true
            onDismissed: win.note("dismissed")
        }
)QML";

const QByteArray kSearch = R"QML(
        SearchField {
            objectName: "target"
            text: "abc"
            onTextChanged: win.note("text " + text)
        }
)QML";

const QByteArray kPath = R"QML(
        PathBar {
            objectName: "target"
            width: 600
            parts: ["home", "sam"]
            text: "/home/sam"
            editing: true
            onAccepted: text => win.note("accepted " + text)
            onCanceled: win.note("canceled")
        }
)QML";

const QByteArray kNotes = R"QML(
        ReleaseNotes {
            objectName: "target"
            width: 600
            releases: [{ version: "1.0", name: "One", date: "2026-11-18", highlights: ["Fixed: A fault (#7)"] }]
            onIssueActivated: issue => win.note("issue " + issue)
        }
)QML";

const QByteArray kShortcut = R"QML(
        ShortcutField {
            objectName: "target"
            sequence: "Meta+T"
            onCapturingChanged: win.note(capturing ? "starts" : "stops")
            onCaptured: sequence => win.note("captured " + sequence)
        }
)QML";

const QByteArray kCompletions = R"QML(
        InputField {
            objectName: "target"
            width: 300
            text: "a"
            completions: ["alpha", "beta"]
            completionIndex: 0
            onCompletionPicked: index => {
                win.note("picked " + index);
                completions = [];
            }
            onAccepted: win.note("accepted")
        }
)QML";

const QByteArray kAnswer = R"QML(
        AnswerButton {
            objectName: "target"
            text: "Save"
            onTaken: win.note("taken")
        }
)QML";

QByteArray picker(const QByteArray& properties)
{
    return R"QML(
        FilePicker {
            id: picker

            objectName: "target"
            entries: [
                { name: "Projects", path: "/home/sam/Projects", isDir: true, selectable: true },
                { name: "report.pdf", path: "/home/sam/report.pdf", isDir: false, selectable: true }
            ]
            breadcrumbs: [{ name: "sam", path: "/home/sam" }]
            filters: [{ label: "All files", patterns: ["*"] }, { label: "Text", patterns: ["*.txt"] }]
            // The host shows the folder at once.
            onNavigateRequested: path => {
                win.note("navigate " + path);
                entries = [{ name: "a.txt", path: path + "/a.txt", isDir: false, selectable: true }];
            }
            onFileSelected: paths => win.note("file " + Array.from(paths).join(" "))
            onSaveRequested: name => win.note("save " + name)
            onFolderSelected: path => win.note("folder " + path)
            onNewFolderRequested: name => win.note("new " + name)
            onFilterChanged: index => win.note("filter " + index)
            onCancelled: win.note("cancelled")
)QML" + properties
        + "\n        }\n";
}

} // namespace

class TestHeldKeys : public QObject
{
    Q_OBJECT

private:
    static void send(QmlScene& s, QEvent::Type type, Qt::Key key, bool isRepeat)
    {
        const QString text = key == Qt::Key_Space ? QStringLiteral(" ")
            : key == Qt::Key_Escape               ? QStringLiteral("\x1b")
                                                  : QStringLiteral("\r");
        QKeyEvent event(type, key, Qt::NoModifier, text, isRepeat);
        QCoreApplication::sendEvent(s.window(), &event);
    }

    // Qt sends a release and a press for each repeat. Each repeat comes after the work of the one before.
    static void repeat(QmlScene& s, Qt::Key key)
    {
        for (int i = 0; i < 4; ++i) {
            send(s, QEvent::KeyRelease, key, true);
            send(s, QEvent::KeyPress, key, true);
            QCoreApplication::processEvents();
        }
        send(s, QEvent::KeyRelease, key, false);
        QCoreApplication::processEvents();
    }

    static void hold(QmlScene& s, Qt::Key key)
    {
        send(s, QEvent::KeyPress, key, false);
        QCoreApplication::processEvents();
        repeat(s, key);
    }

    static QStringList log(const QmlScene& s)
    {
        return s.value("log").toStringList();
    }

    // The item with this objectName, or the text field in the target.
    static QQuickItem* focusItem(const QmlScene& s, const QString& name)
    {
        QQuickItem* target = s.item(QStringLiteral("target"));
        if (name != QLatin1String("field")) {
            return s.item(name);
        }
        for (QQuickItem* item : QmlScene::descendants(target)) {
            if (item->isVisible() && item->inherits("QQuickTextField")) {
                return item;
            }
        }
        return nullptr;
    }

private Q_SLOTS:
    void oneAnswer_data()
    {
        QTest::addColumn<QByteArray>("body");
        QTest::addColumn<QString>("focus");
        QTest::addColumn<Qt::Key>("key");
        // The answers after a held key, and the ones that a second held key adds.
        QTest::addColumn<QStringList>("first");
        QTest::addColumn<QStringList>("second");

        const QString target = QStringLiteral("target");
        const QString field = QStringLiteral("field");
        const auto row = [](const char* name, const QByteArray& body, const QString& focus, Qt::Key key,
                            const QStringList& first, const QStringList& second) {
            QTest::newRow(name) << body << focus << key << first << second;
        };
        const auto same = [&row](const char* name, const QByteArray& body, const QString& focus, Qt::Key key,
                                 const QString& answer) {
            row(name, body, focus, key, {answer}, {answer});
        };

        same("card, Escape", kCard, target, Qt::Key_Escape, QStringLiteral("rejected"));
        same("card with one button, Escape", kCloseCard, target, Qt::Key_Escape, QStringLiteral("accepted"));
        same("answer button, Return", kAnswer, target, Qt::Key_Return, QStringLiteral("taken"));
        same("answer button, Space", kAnswer, target, Qt::Key_Space, QStringLiteral("taken"));

        // The first key opens the submenu, and the second one takes its entry.
        for (const Qt::Key key : {Qt::Key_Return, Qt::Key_Enter, Qt::Key_Space}) {
            QTest::addRow("menu, %d", int(key)) << kMenu << target << key << QStringList{}
                                                << QStringList{QStringLiteral("closed"), QStringLiteral("delete")};
        }
        // The closed menu gives the keyboard back, so nothing gets the second key.
        row("menu, Escape", kMenu, target, Qt::Key_Escape, {QStringLiteral("closed")}, {});

        same("palette, Return", kPalette, field, Qt::Key_Return, QStringLiteral("activated 0"));
        same("palette, Enter", kPalette, field, Qt::Key_Enter, QStringLiteral("activated 0"));
        // The empty field gives a press of Escape also to the item behind.
        row("palette, Escape", kPalette, field, Qt::Key_Escape, {QStringLiteral("dismissed"), QStringLiteral("behind")},
            {QStringLiteral("dismissed"), QStringLiteral("behind")});
        same("scrim, Escape", kScrim, target, Qt::Key_Escape, QStringLiteral("dismissed"));
        row("search field, Escape", kSearch, target, Qt::Key_Escape, {QStringLiteral("text ")},
            {QStringLiteral("behind")});

        same("path, Return", kPath, field, Qt::Key_Return, QStringLiteral("accepted /home/sam"));
        same("path, Enter", kPath, field, Qt::Key_Enter, QStringLiteral("accepted /home/sam"));
        same("link, Return", kNotes, QStringLiteral("issueLink"), Qt::Key_Return, QStringLiteral("issue 7"));
        same("link, Enter", kNotes, QStringLiteral("issueLink"), Qt::Key_Enter, QStringLiteral("issue 7"));
        same("link, Space", kNotes, QStringLiteral("issueLink"), Qt::Key_Space, QStringLiteral("issue 7"));

        row("shortcut, Return", kShortcut, target, Qt::Key_Return, {QStringLiteral("starts")},
            {QStringLiteral("stops"), QStringLiteral("captured Return")});
        row("shortcut, Space", kShortcut, target, Qt::Key_Space, {QStringLiteral("starts")},
            {QStringLiteral("stops"), QStringLiteral("captured Space")});
        row("completion, Return", kCompletions, target, Qt::Key_Return, {QStringLiteral("picked 0")},
            {QStringLiteral("accepted")});
        for (const char* const type : {"InputField", "SearchField"}) {
            const QByteArray text = "        " + QByteArray(type)
                + R"QML( { objectName: "target"; text: "a"; onAccepted: win.note("accepted") })QML";
            same(qPrintable(QLatin1String(type) + QStringLiteral(", Return")), text, target, Qt::Key_Return,
                 QStringLiteral("accepted"));
            same(qPrintable(QLatin1String(type) + QStringLiteral(", Enter")), text, target, Qt::Key_Enter,
                 QStringLiteral("accepted"));
        }
        // The click opens the picker, which gets the second key.
        for (const Qt::Key key : {Qt::Key_Space, Qt::Key_Return, Qt::Key_Enter}) {
            QTest::addRow("ColorButton, %d", int(key))
                << QByteArray(R"QML(        ColorButton { objectName: "target"; onClicked: win.note("clicked") })QML")
                << target << key << QStringList{QStringLiteral("clicked")} << QStringList{};
        }
        const QByteArray click = R"QML(objectName: "target"; text: "a"; onClicked: win.note("clicked") })QML";
        for (const char* const type : {"PushButton", "IconButton", "BarChip", "AppButton", "LayoutCard", "WindowTab",
                                       "WindowThumb", "MenuEntry"}) {
            const QByteArray extra =
                qstrcmp(type, "LayoutCard") == 0 || qstrcmp(type, "AppButton") == 0 || qstrcmp(type, "WindowTab") == 0
                ? QByteArray(R"QML(objectName: "target"; onClicked: win.note("clicked") })QML")
                : click;
            for (const Qt::Key key : {Qt::Key_Space, Qt::Key_Return, Qt::Key_Enter}) {
                QTest::addRow("%s, %d", type, int(key))
                    << QByteArray("        " + QByteArray(type) + " { " + extra) << target << key
                    << QStringList{QStringLiteral("clicked")} << QStringList{QStringLiteral("clicked")};
            }
        }
        // With no list, each key goes on to the item behind, and that one counts the repeats too.
        row("completion, Escape", kCompletions, target, Qt::Key_Escape, {}, QStringList(5, QStringLiteral("behind")));

        const QByteArray list = R"QML(viewMode: "list")QML";
        const QByteArray grid = R"QML(viewMode: "grid")QML";
        const QByteArray save = R"QML(mode: "save"; fileName: "a.txt")QML";
        const QByteArray folder = R"QML(mode: "folder")QML";
        const QStringList opened{QStringLiteral("navigate /home/sam/Projects")};
        row("files, Return", picker(list), QStringLiteral("listView"), Qt::Key_Return, opened, {});
        row("files, Enter", picker(list), QStringLiteral("listView"), Qt::Key_Enter, opened, {});
        row("files in a grid, Return", picker(grid), QStringLiteral("gridView"), Qt::Key_Return, opened, {});
        same("files, Escape", picker(list), QStringLiteral("listView"), Qt::Key_Escape, QStringLiteral("cancelled"));
        // The first key opens the folder, and only the second one chooses it.
        row("folders, Return", picker(folder + "; " + list), QStringLiteral("listView"), Qt::Key_Return, opened,
            {QStringLiteral("folder /home/sam")});
        same("folder, Return", picker(folder), target, Qt::Key_Return, QStringLiteral("folder /home/sam"));
        for (const Qt::Key key : {Qt::Key_Return, Qt::Key_Enter, Qt::Key_Space}) {
            QTest::addRow("files, cancel, %d", int(key))
                << picker(list) << QStringLiteral("cancelButton") << key << QStringList{QStringLiteral("cancelled")}
                << QStringList{QStringLiteral("cancelled")};
            QTest::addRow("files, save, %d", int(key))
                << picker(save) << QStringLiteral("acceptButton") << key << QStringList{QStringLiteral("save a.txt")}
                << QStringList{QStringLiteral("save a.txt")};
        }
        same("file name, Return", picker(save), QStringLiteral("fileNameField"), Qt::Key_Return,
             QStringLiteral("save a.txt"));
        same("file name, Enter", picker(save), QStringLiteral("fileNameField"), Qt::Key_Enter,
             QStringLiteral("save a.txt"));
    }

    void oneAnswer()
    {
        QFETCH(const QByteArray, body);
        QFETCH(const QString, focus);
        QFETCH(const Qt::Key, key);
        QFETCH(const QStringList, first);
        QFETCH(const QStringList, second);
        QmlScene s;
        QVERIFY(s.load(scene(body)));
        s.settle();
        QQuickItem* item = focusItem(s, focus);
        QVERIFY(item);
        item->forceActiveFocus(Qt::TabFocusReason);
        QVERIFY(item->hasActiveFocus());
        if (body == kMenu) {
            s.key(Qt::Key_Down);
        }
        QCOMPARE(log(s), QStringList{});

        // A key that the user holds since before the item got the keyboard.
        repeat(s, key);
        QCOMPARE(log(s).join(u' '), QString());
        hold(s, key);
        QCOMPARE(log(s).join(u' '), first.join(u' '));
        hold(s, key);
        QCOMPARE(log(s).join(u' '), (first + second).join(u' '));
        const QVariant down = item->property("down");
        QVERIFY(!down.isValid() || !down.toBool());
    }

    void aStepGoesOn()
    {
        QmlScene s;
        QVERIFY(s.load(scene(kFind)));
        QVERIFY(QMetaObject::invokeMethod(s.item(QStringLiteral("target")), "takeFocus"));
        hold(s, Qt::Key_Return);
        QCOMPARE(log(s), QStringList(5, QStringLiteral("next")));
    }

    /// Qt repeats the click of a button with autoRepeat by a timer, for a key and for the pointer.
    void aButtonWithAutoRepeatGoesOn_data()
    {
        QTest::addColumn<bool>("isMouse");
        QTest::addColumn<Qt::Key>("key");
        QTest::newRow("Space") << false << Qt::Key_Space;
        QTest::newRow("Return") << false << Qt::Key_Return;
        QTest::newRow("Enter") << false << Qt::Key_Enter;
        QTest::newRow("mouse") << true << Qt::Key_Space;
    }

    void aButtonWithAutoRepeatGoesOn()
    {
        QFETCH(const bool, isMouse);
        QFETCH(const Qt::Key, key);
        QmlScene s;
        QVERIFY(s.load(scene(R"QML(
        IconButton {
            objectName: "target"
            iconName: "plus"
            text: "More"
            autoRepeat: true
            autoRepeatDelay: 40
            autoRepeatInterval: 20
            onClicked: win.note("clicked")
        }
)QML")));
        QQuickItem* const button = s.item(QStringLiteral("target"));
        button->forceActiveFocus(Qt::TabFocusReason);
        s.click(button);
        QCOMPARE(log(s).size(), 1);
        s.key(key);
        QCOMPARE(log(s).size(), 2);

        if (isMouse) {
            QTest::mousePress(s.window(), Qt::LeftButton, {}, s.center(button));
        } else {
            send(s, QEvent::KeyPress, key, false);
        }
        // The repeats of the key come faster than the timer. Alone they are no clicks, and they do not stop the timer.
        while (log(s).size() < 6) {
            const int before = log(s).size();
            if (!isMouse) {
                send(s, QEvent::KeyRelease, key, true);
                send(s, QEvent::KeyPress, key, true);
                QCOMPARE(log(s).size(), before);
            }
            QVERIFY(button->property("down").toBool());
            QTest::qWait(5);
        }
        if (isMouse) {
            QTest::mouseRelease(s.window(), Qt::LeftButton, {}, s.center(button));
        } else {
            send(s, QEvent::KeyRelease, key, false);
        }
        QVERIFY(!button->property("down").toBool());
        const int after = log(s).size();
        QTest::qWait(100);
        QCOMPARE(log(s).size(), after);
    }

    /// The buttons of the bar that step through the matches go on.
    void findButtonsGoOn()
    {
        QmlScene s;
        QVERIFY(s.load(scene(R"QML(
        FindBar {
            objectName: "target"
            query: "a"
            count: 9
            index: 1
            onNext: win.note("next")
        }
)QML")));
        QQuickItem* next = nullptr;
        for (QQuickItem* item : QmlScene::descendants(s.item(QStringLiteral("target")))) {
            if (item->property("iconName").toString() == QLatin1String("chevronRight")) {
                next = item;
            }
        }
        QVERIFY(next);
        next->forceActiveFocus(Qt::TabFocusReason);
        QVERIFY(next->hasActiveFocus());
        send(s, QEvent::KeyPress, Qt::Key_Space, false);
        QTRY_VERIFY(log(s).size() >= 3);
        send(s, QEvent::KeyRelease, Qt::Key_Space, false);
    }

    /// A button takes its own keys and their repeats. All other keys go on.
    void otherKeysArrive()
    {
        QmlScene s;
        QVERIFY(s.load(scene(R"QML(
        Item {
            Keys.onPressed: event => win.note("behind " + event.key)

            PushButton {
                objectName: "target"
                text: "a"
                Keys.onLeftPressed: win.note("left")
            }
        }
)QML")));
        s.item(QStringLiteral("target"))->forceActiveFocus(Qt::TabFocusReason);
        send(s, QEvent::KeyPress, Qt::Key_Left, false);
        send(s, QEvent::KeyPress, Qt::Key_Left, true);
        send(s, QEvent::KeyPress, Qt::Key_Down, true);
        send(s, QEvent::KeyPress, Qt::Key_Return, false);
        send(s, QEvent::KeyPress, Qt::Key_Return, true);
        QCOMPARE(log(s),
                 (QStringList{QStringLiteral("left"), QStringLiteral("left"),
                              QStringLiteral("behind %1").arg(int(Qt::Key_Down))}));
    }

    /// The first four buttons of each part take Return and Enter as they take Space.
    void eachPartTakesReturn_data()
    {
        QTest::addColumn<QByteArray>("body");
        // The number of buttons that can get the keyboard, or more.
        QTest::addColumn<int>("least");
        const auto row = [](const char* type, int least, const QByteArray& properties) {
            QTest::newRow(type) << QByteArray("        " + QByteArray(type) + " { objectName: \"target\"; width: 600; "
                                              + properties + " }")
                                << least;
        };
        row("Tile", 2, R"QML(icon: "wifi"; text: "a"; hasMore: true)QML");
        row("Toast", 1, R"QML(text: "a"; actionText: "Undo"; shown: true)QML");
        row("MonthGrid", 28, "height: 300");
        row("SwatchPicker", 2, "");
        row("PickerStrip", 2, R"QML(model: [{ text: "a" }, { text: "b" }])QML");
        row("WorkspaceStrip", 2, "count: 3");
        row("TriggerList", 2, R"QML(triggers: [["Meta", "Left"]])QML");
        row("PathBar", 2, R"QML(parts: ["home", "sam"]; text: "/home/sam")QML");
        row("ScreenMap", 2,
            R"QML(height: 200; screens: [{ name: "A", x: 0, y: 0, width: 10, height: 10 }, { name: "B", x: 10, y: 0, width: 10, height: 10 }])QML");
        row("ExpandRow", 1, R"QML(text: "a")QML");
        row("NavList", 2, R"QML(height: 400; model: [{ id: "a", text: "a" }, { id: "b", text: "b" }])QML");
        row("NotificationCard", 1, R"QML(title: "a"; body: "b")QML");
        row("PanelHeader", 1, R"QML(text: "a"; canGoBack: true)QML");
        row("FindBar", 3, R"QML(query: "a"; count: 3)QML");
    }

    void eachPartTakesReturn()
    {
        QFETCH(const QByteArray, body);
        QFETCH(const int, least);
        const auto buttons = [](const QmlScene& s) {
            QList<QQuickItem*> found;
            for (QQuickItem* const item : QmlScene::descendants(s.window()->contentItem())) {
                if (item->isVisible() && item->isEnabled() && item->inherits("QQuickAbstractButton")
                    && (item->property("focusPolicy").toInt() & Qt::TabFocus)) {
                    found << item;
                }
            }
            return found;
        };
        // A click can change the part, so each button gets a new scene.
        for (int i = 0, count = 1; i < count; ++i) {
            for (const Qt::Key key : {Qt::Key_Space, Qt::Key_Return, Qt::Key_Enter}) {
                QmlScene s;
                QVERIFY(s.load(scene(body)));
                s.settle();
                const QList<QQuickItem*> found = buttons(s);
                count = int(std::min(found.size(), qsizetype(4)));
                QVERIFY2(found.size() >= least, qPrintable(QString::number(found.size())));
                QPointer<QQuickItem> button = found[i];
                QSignalSpy clicks(button, SIGNAL(clicked()));
                button->forceActiveFocus(Qt::TabFocusReason);
                QVERIFY(button->hasActiveFocus());
                send(s, QEvent::KeyPress, key, false);
                QVERIFY(button->property("down").toBool());
                if (button->property("autoRepeat").toBool()) {
                    send(s, QEvent::KeyRelease, key, false);
                } else {
                    repeat(s, key);
                }
                QCOMPARE(clicks.count(), 1);
            }
        }
    }

    /// A button in a dialog takes Return. The dialog does not also take it as its answer.
    void aDialogGetsNoReturnOfItsButton()
    {
        QmlScene s;
        QVERIFY(s.load(scene(R"QML(
        DialogCard {
            title: "Save?"
            onAccepted: win.note("accepted")

            IconButton {
                objectName: "target"
                iconName: "plus"
                text: "More"
                onClicked: win.note("clicked")
            }
        }
)QML")));
        s.item(QStringLiteral("target"))->forceActiveFocus(Qt::TabFocusReason);
        hold(s, Qt::Key_Return);
        QCOMPARE(log(s), QStringList{QStringLiteral("clicked")});
    }

    /// A text field passes Return on. The row around it does not take that as a press.
    void aFieldInARowKeepsItsReturn()
    {
        QmlScene s;
        QVERIFY(s.load(scene(R"QML(
        ListRow {
            width: 300
            text: "a"
            onClicked: win.note("clicked")

            TextInput {
                objectName: "target"
                width: 100
                onAccepted: win.note("accepted")
            }
        }
)QML")));
        s.item(QStringLiteral("target"))->forceActiveFocus(Qt::TabFocusReason);
        s.key(Qt::Key_Return);
        QCOMPARE(log(s), QStringList{QStringLiteral("accepted")});
    }

    /// The button that gets the keyboard while the user holds Return does not take the end of that press.
    void aPressOnADifferentButtonIsNoClick()
    {
        QmlScene s;
        QVERIFY(s.load(scene(R"QML(
        Row {
            PushButton { objectName: "target"; text: "a"; onClicked: win.note("a") }
            PushButton { objectName: "other"; text: "b"; onClicked: win.note("b") }
        }
)QML")));
        QQuickItem* const first = s.item(QStringLiteral("target"));
        first->forceActiveFocus(Qt::TabFocusReason);
        send(s, QEvent::KeyPress, Qt::Key_Return, false);
        QVERIFY(first->property("down").toBool());
        s.item(QStringLiteral("other"))->forceActiveFocus(Qt::TabFocusReason);
        send(s, QEvent::KeyRelease, Qt::Key_Return, false);
        QVERIFY(!first->property("down").toBool());
        QCOMPARE(log(s), QStringList{});
    }

    /// Each button of the four modules that can get the keyboard has the rule. Qt has it for a ComboBox.
    void eachButtonHasTheRule()
    {
        // An AbstractButton of QtQuick.Controls gets nothing from a style.
        static const QRegularExpression button(QStringLiteral(
            R"(^( *)(?:component \w+: |delegate: )?T\.(?:Abstract|Tool|Tab|Radio|Round|Delay)?(?:Button|CheckBox|Switch|MenuItem|\w*Delegate) \{$|^( *)(?:component \w+: |delegate: )?(?:QQC2?\.)?AbstractButton \{$)"));
        QStringList without;
        int count = 0;
        QDirIterator files(QStringLiteral(PHOSPHOR_LIBS_DIR), {QStringLiteral("*.qml")}, QDir::Files,
                           QDirIterator::Subdirectories);
        while (files.hasNext()) {
            QFile file(files.next());
            if (!file.fileName().contains(QLatin1String("/qml/Phosphor/"))) {
                continue;
            }
            QVERIFY(file.open(QIODevice::ReadOnly));
            const QStringList lines = QString::fromUtf8(file.readAll()).split(u'\n');
            for (qsizetype i = 0; i < lines.size(); ++i) {
                const auto match = button.match(lines[i]);
                if (!match.hasMatch()) {
                    continue;
                }
                ++count;
                // The properties of the button itself, not the ones of its children.
                const QString outer = match.captured(1) + match.captured(2);
                const QString indent(outer.size() + 4, u' ');
                const QString end = outer + u'}';
                bool isFine = false;
                for (qsizetype k = i + 1; k < lines.size() && lines[k] != end; ++k) {
                    isFine = isFine
                        || (lines[k].startsWith(indent + QStringLiteral("Keys.forwardTo: "))
                            && lines[k].endsWith(QLatin1String("HeldKeys")))
                        || lines[k] == indent + QStringLiteral("focusPolicy: Qt.NoFocus");
                }
                if (!isFine) {
                    without << QStringLiteral("%1:%2").arg(file.fileName()).arg(i + 1);
                }
            }
        }
        QCOMPARE(without, QStringList{});
        QVERIFY(count > 40);
    }

    /// The empty field gives Escape also to the item behind the bar.
    void findBarClosesOnce()
    {
        QmlScene s;
        QVERIFY(s.load(scene(kFind)));
        QVERIFY(QMetaObject::invokeMethod(s.item(QStringLiteral("target")), "takeFocus"));
        for (const int times : {1, 2}) {
            hold(s, Qt::Key_Escape);
            QCOMPARE(log(s).count(QStringLiteral("closed")), times);
            QCOMPARE(log(s).count(QStringLiteral("behind")), times);
        }
    }

    void aPathStopsOnce()
    {
        QmlScene s;
        QVERIFY(s.load(scene(kPath)));
        focusItem(s, QStringLiteral("field"))->forceActiveFocus();
        repeat(s, Qt::Key_Escape);
        QCOMPARE(log(s), QStringList{});
        hold(s, Qt::Key_Escape);
        QCOMPARE(log(s), QStringList{QStringLiteral("canceled")});
    }

    void escapeStopsOnlyTheCapture()
    {
        QmlScene s;
        QVERIFY(s.load(scene(kShortcut)));
        s.item(QStringLiteral("target"))->forceActiveFocus();
        s.key(Qt::Key_Return);
        hold(s, Qt::Key_Escape);
        QCOMPARE(log(s), QStringList({QStringLiteral("starts"), QStringLiteral("stops")}));
    }

    /// Escape closes the bar for a new folder. Return in its field makes the folder.
    void newFolder_data()
    {
        QTest::addColumn<QString>("focus");
        QTest::addColumn<Qt::Key>("key");
        QTest::addColumn<QStringList>("answers");
        const QStringList made{QStringLiteral("new b")};
        QTest::newRow("Escape") << QStringLiteral("newFolderField") << Qt::Key_Escape << QStringList{};
        QTest::newRow("Return") << QStringLiteral("newFolderField") << Qt::Key_Return << made;
        QTest::newRow("create, Return") << QStringLiteral("newFolderCreate") << Qt::Key_Return << made;
        QTest::newRow("create, Space") << QStringLiteral("newFolderCreate") << Qt::Key_Space << made;
        QTest::newRow("cancel, Return") << QStringLiteral("newFolderCancel") << Qt::Key_Return << QStringList{};
        QTest::newRow("cancel, Space") << QStringLiteral("newFolderCancel") << Qt::Key_Space << QStringList{};
    }

    void newFolder()
    {
        QFETCH(const QString, focus);
        QFETCH(const Qt::Key, key);
        QFETCH(const QStringList, answers);
        QmlScene s;
        QVERIFY(s.load(scene(picker(R"QML(mode: "save"; fileName: "a.txt"; viewMode: "list")QML"))));
        s.click(s.item(QStringLiteral("newFolderButton")));
        QQuickItem* bar = s.item(QStringLiteral("newFolderBar"));
        QTRY_VERIFY(bar->isVisible());
        s.item(QStringLiteral("newFolderField"))->setProperty("text", QStringLiteral("b"));
        QQuickItem* item = s.item(focus);
        item->forceActiveFocus(Qt::TabFocusReason);
        QVERIFY(item->hasActiveFocus());
        repeat(s, key);
        QVERIFY(bar->isVisible());
        hold(s, key);
        QVERIFY(!bar->isVisible());
        QCOMPARE(log(s), answers);
    }

    /// The field passes Return on. In an empty folder the picker has the focus by then.
    void newFolderInAnEmptyFolder()
    {
        for (const Qt::Key key : {Qt::Key_Return, Qt::Key_Enter}) {
            QmlScene s;
            QVERIFY(s.load(scene(picker(R"QML(mode: "folder"; Component.onCompleted: entries = [])QML"))));
            s.click(s.item(QStringLiteral("newFolderButton")));
            QQuickItem* field = s.item(QStringLiteral("newFolderField"));
            QTRY_VERIFY(field->hasActiveFocus());
            field->setProperty("text", QStringLiteral("b"));
            hold(s, key);
            QCOMPARE(log(s), QStringList{QStringLiteral("new b")});
        }
    }

    /// Space in the list selects a file or takes it out of the selection.
    void aSelectionChangesOnce()
    {
        QmlScene s;
        QVERIFY(s.load(scene(picker(R"QML(viewMode: "list"; multiple: true)QML"))));
        QQuickItem* list = s.item(QStringLiteral("listView"));
        list->forceActiveFocus();
        s.key(Qt::Key_Down);
        const auto selected = [&] {
            return s.item(QStringLiteral("target"))->property("selectedPaths").toStringList();
        };
        hold(s, Qt::Key_Space);
        QCOMPARE(selected(), QStringList{QStringLiteral("/home/sam/report.pdf")});
        hold(s, Qt::Key_Space);
        QCOMPARE(selected(), QStringList{});
    }

    /// The key that opens a list does not close it or pick an entry. The second key picks one.
    void aListOpensAndPicksOnce_data()
    {
        QTest::addColumn<QByteArray>("body");
        QTest::addColumn<QString>("button");
        QTest::addColumn<QString>("answer");
        const QByteArray bar = R"QML(
        ScreenBar {
            objectName: "target"
            screens: [{ id: "A", label: "A" }, { id: "B", label: "B" }]
            onScreenPicked: id => win.note("screen " + id)
        }
)QML";
        const QByteArray table = R"QML(
        ShortcutTable {
            objectName: "target"
            width: 640
            model: [{ text: "One", sequence: "A", subject: "S" }, { text: "Two", sequence: "B", subject: "T" }]
        }
)QML";
        const QByteArray choice = picker(R"QML(
            choices: [{ id: "enc", label: "Encoding", options: [{ id: "u", label: "U" }, { id: "l", label: "L" }], value: "u" }]
            onChoiceChanged: (id, value) => win.note("choice " + value)
)QML");
        QTest::newRow("screens") << bar << QStringLiteral("screenPickerButton") << QStringLiteral("screen A");
        QTest::newRow("subjects") << table << QStringLiteral("subjectButton") << QString();
        QTest::newRow("filters") << picker("") << QStringLiteral("filterButton") << QStringLiteral("filter 1");
        QTest::newRow("choices") << choice << QStringLiteral("choiceMenu_enc") << QStringLiteral("choice l");
    }

    void aListOpensAndPicksOnce()
    {
        QFETCH(const QByteArray, body);
        QFETCH(const QString, button);
        QFETCH(const QString, answer);
        for (const Qt::Key key : {Qt::Key_Return, Qt::Key_Enter}) {
            QmlScene s;
            QVERIFY(s.load(scene(body)));
            s.settle();
            QQuickItem* opener = s.item(button);
            QVERIFY(opener);
            opener->forceActiveFocus(Qt::TabFocusReason);
            QVERIFY(opener->hasActiveFocus());
            QObject* popup = nullptr;
            for (QObject* child : opener->findChildren<QObject*>()) {
                if (child->inherits("QQuickPopup")) {
                    popup = child;
                }
            }
            QVERIFY(popup);
            repeat(s, key);
            QVERIFY(!popup->property("visible").toBool());
            hold(s, key);
            QTRY_VERIFY(popup->property("opened").toBool());
            repeat(s, key);
            QVERIFY(popup->property("opened").toBool());
            QCOMPARE(log(s), QStringList{});
            s.key(Qt::Key_Down);
            hold(s, key);
            QTRY_VERIFY(!popup->property("visible").toBool());
            QCOMPARE(log(s), answer.isEmpty() ? QStringList{} : QStringList{answer});
        }
    }
};

QTEST_MAIN(TestHeldKeys)
#include "test_held_keys.moc"
