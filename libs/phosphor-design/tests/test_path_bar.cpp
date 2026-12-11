// SPDX-FileCopyrightText: 2026 Phosphor Works Team
// SPDX-License-Identifier: LGPL-2.1-or-later

// PathBar: each part goes to its folder, the arrow before a part lists the
// folders of the part before it, a long path folds its middle parts into the
// button with three dots, also when the bar is narrow, and a press on the empty
// part of the bar shows the field with all of the path selected. The field
// completes the path, shows the cause of an error and gives the text back with
// Return. Files that the user drags over a part light it, and a drop on it
// gives the part. A drag of a different kind does not light a part. InputField
// and ListPopup are the parts of the field.

#include "QmlScene.h"

#include <QtQml/QQmlExtensionPlugin>

Q_IMPORT_QML_PLUGIN(Phosphor_DesignPlugin)

namespace {

const char* const kBar = R"(
import QtQuick
import Phosphor.Design

Window {
    id: win

    width: 900
    height: 400

    property var log: []

    readonly property color danger: Theme.danger

    function note(entry) {
        log = log.concat([entry]);
    }

    // Moves a drag of `kind` to the point x, y of the window.
    function dragTo(kind, x, y) {
        files.Drag.keys = [kind];
        files.x = x;
        files.y = y;
        files.Drag.active = true;
    }

    function dropNow() {
        files.Drag.drop();
        files.Drag.active = false;
    }

    Item {
        id: files

        width: 1
        height: 1
    }

    PathBar {
        objectName: "bar"
        x: 10
        y: 10
        width: 860
        parts: ["home", "sam", "src", "phosphor", "libs", "design"]
        text: "/home/sam/src/phosphor/libs/design"
        limit: 4
        onPicked: index => win.note("picked " + index)
        onPlacesRequested: win.note("places")
        onFoldersRequested: index => win.note("folders " + index)
        onFolderPicked: (index, name) => win.note("folder " + index + " " + name)
        onAccepted: text => win.note("accepted " + text)
        onCanceled: win.note("canceled")
        onCompletionPicked: index => win.note("completion " + index)
        onDropEntered: index => win.note("entered " + index)
        onDropped: index => win.note("dropped " + index)
    }
}
)";

// The visible items of the bar that have `marker`, in their order.
QList<QQuickItem*> visibleWith(QmlScene& s, const char* marker)
{
    s.settle();
    return QmlScene::withProperty(s.item(QStringLiteral("bar")), marker);
}

// The signals of the bar since the last call, in their order.
QStringList takeLog(QmlScene& s)
{
    const QStringList log = s.value("log").toStringList();
    s.root()->setProperty("log", QVariantList{});
    return log;
}

QStringList texts(const QList<QQuickItem*>& items)
{
    QStringList out;
    for (QQuickItem* item : items) {
        out << item->property("text").toString();
    }
    return out;
}

} // namespace

class TestPathBar : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void partsAndFold()
    {
        QmlScene s;
        QVERIFY(s.load(kBar));
        // The first part and the last parts stay.
        const auto steps = visibleWith(s, "lit");
        QCOMPARE(texts(steps),
                 (QStringList{QStringLiteral("home"), QStringLiteral("phosphor"), QStringLiteral("libs"),
                              QStringLiteral("design")}));
        QCOMPARE(steps.size(), 4);
        s.click(steps[2]);
        QCOMPARE(takeLog(s), QStringList{QStringLiteral("picked 4")});

        // The dots list the hidden parts, and a part there goes to its folder.
        QQuickItem* fold = s.item(QStringLiteral("fold"));
        QVERIFY(fold);
        s.click(fold);
        QQuickItem* bar = s.item(QStringLiteral("bar"));
        QVERIFY(bar->property("foldOpen").toBool());
        QTRY_COMPARE(s.openPopups().size(), 1);
        QObject* list = s.openPopups().first();
        const auto hidden = QmlScene::rows(list);
        QCOMPARE(texts(hidden), (QStringList{QStringLiteral("sam"), QStringLiteral("src")}));
        s.click(hidden[1]);
        QCOMPARE(takeLog(s), QStringList{QStringLiteral("picked 2")});
        QVERIFY(!bar->property("foldOpen").toBool());

        // A short path does not fold.
        bar->setProperty("limit", 8);
        QCOMPARE(visibleWith(s, "lit").size(), 6);

        // A narrow bar folds more parts, down to the first part and the last
        // part.
        bar->setProperty("width", 300);
        auto fits = [&] {
            const auto parts = visibleWith(s, "lit");
            return !parts.isEmpty()
                && parts.last()->mapToItem(bar, QPointF(parts.last()->width(), 0)).x() <= bar->width();
        };
        QTRY_VERIFY(fits());
        const auto narrow = visibleWith(s, "lit");
        QVERIFY(narrow.size() < 6);
        QVERIFY(narrow.size() >= 2);
        QCOMPARE(narrow.first()->property("text").toString(), QStringLiteral("home"));
        QCOMPARE(narrow.last()->property("text").toString(), QStringLiteral("design"));
        // The bar folds no part more than it must: with one part more, the parts do not fit.
        QQuickItem* row = s.item(QStringLiteral("steps"));
        QVERIFY(row);
        const int limit = bar->property("_limit").toInt();
        QVERIFY(limit < 6);
        bar->setProperty("_fit", limit + 1);
        QVERIFY(QMetaObject::invokeMethod(row, "forceLayout"));
        QVERIFY(row->implicitWidth() > bar->property("_room").toReal());
        // A wide bar shows all of the parts again.
        bar->setProperty("width", 860);
        QTRY_COMPARE(visibleWith(s, "lit").size(), 6);
    }

    void folderLists()
    {
        QmlScene s;
        QVERIFY(s.load(kBar));
        QQuickItem* bar = s.item(QStringLiteral("bar"));
        // The arrow before "libs" lists the folders in "phosphor".
        QQuickItem* arrow = nullptr;
        for (QQuickItem* item : visibleWith(s, "owner")) {
            if (item->property("owner").toInt() == 3) {
                arrow = item;
            }
        }
        QVERIFY(arrow);
        QCOMPARE(arrow->property("text").toString(), QStringLiteral("Folders in phosphor"));
        s.click(arrow);
        QCOMPARE(bar->property("foldersOf").toInt(), 3);
        QCOMPARE(takeLog(s), QStringList{QStringLiteral("folders 3")});
        bar->setProperty("folders", QStringList{QStringLiteral("apps"), QStringLiteral("libs")});
        QTRY_COMPARE(s.openPopups().size(), 1);
        QObject* list = s.openPopups().first();
        // The check is on the folder of the path.
        const QVariantList model = list->property("model").toList();
        QVERIFY(!model[0].toMap().value(QStringLiteral("checked")).toBool());
        QVERIFY(model[1].toMap().value(QStringLiteral("checked")).toBool());
        const auto folders = QmlScene::rows(list);
        QCOMPARE(folders.size(), 2);
        s.click(folders[0]);
        QCOMPARE(takeLog(s), QStringList{QStringLiteral("folder 3 apps")});
        QCOMPARE(bar->property("foldersOf").toInt(), -2);
        QTRY_COMPARE(s.openPopups().size(), 0);

        s.click(s.item(QStringLiteral("place")));
        QCOMPARE(takeLog(s), QStringList{QStringLiteral("places")});
    }

    void field()
    {
        QmlScene s;
        QVERIFY(s.load(kBar));
        QQuickItem* bar = s.item(QStringLiteral("bar"));
        QQuickItem* field = s.item(QStringLiteral("field"));
        QVERIFY(!field->isVisible());

        // A press on the empty part of the bar shows the field, with all of the
        // path selected.
        s.click(s.item(QStringLiteral("empty")));
        QVERIFY(bar->property("editing").toBool());
        QVERIFY(field->isVisible());
        QVERIFY(field->hasActiveFocus());
        QCOMPARE(field->property("selectedText").toString(), QStringLiteral("/home/sam/src/phosphor/libs/design"));
        QCOMPARE(visibleWith(s, "lit").size(), 0);

        // The first key replaces the path. Return gives the text.
        for (const char key : {'/', 'e', 't', 'c'}) {
            QTest::keyClick(s.window(), key);
        }
        s.key(Qt::Key_Return);
        QCOMPARE(takeLog(s), QStringList{QStringLiteral("accepted /etc")});

        // Escape shows the parts again, with the path of the bar.
        s.key(Qt::Key_Escape);
        QCOMPARE(takeLog(s), QStringList{QStringLiteral("canceled")});
        QVERIFY(!bar->property("editing").toBool());
        QVERIFY(!field->isVisible());
        QCOMPARE(field->property("text").toString(), QStringLiteral("/home/sam/src/phosphor/libs/design"));

        // The setting shows the field always.
        bar->setProperty("alwaysText", true);
        QVERIFY(field->isVisible());
    }

    void completionAndError()
    {
        QmlScene s;
        QVERIFY(s.load(kBar));
        QQuickItem* bar = s.item(QStringLiteral("bar"));
        QQuickItem* field = s.item(QStringLiteral("field"));
        bar->setProperty("editing", true);
        bar->setProperty("completions", QStringList{QStringLiteral("design"), QStringLiteral("docs")});
        QObject* popup = field->findChild<QObject*>(QStringLiteral("completions"));
        QVERIFY(popup);
        QTRY_VERIFY(popup->property("opened").toBool());
        s.key(Qt::Key_Down);
        s.key(Qt::Key_Down);
        QCOMPARE(bar->property("completionIndex").toInt(), 1);
        s.key(Qt::Key_Tab);
        QCOMPARE(takeLog(s), QStringList{QStringLiteral("completion 1")});
        QVERIFY(field->hasActiveFocus());

        // The owner sets the current completion, also after the keys moved it.
        bar->setProperty("completionIndex", -1);
        QCOMPARE(field->property("completionIndex").toInt(), -1);
        s.key(Qt::Key_Return);
        QCOMPARE(takeLog(s), QStringList{QStringLiteral("accepted /home/sam/src/phosphor/libs/design")});

        // A path that the app cannot open: the field keeps the text and shows
        // the cause.
        bar->setProperty("completions", QStringList{});
        bar->setProperty("errorText", QStringLiteral("No folder has this path."));
        QTRY_VERIFY(popup->property("opened").toBool());
        QCOMPARE(popup->property("message").toString(), QStringLiteral("No folder has this path."));
        auto* background = field->property("background").value<QQuickItem*>();
        QVERIFY(background);
        QTRY_COMPARE(background->property("border").value<QObject*>()->property("color").value<QColor>(),
                     s.value("danger").value<QColor>());

        // Escape shows the parts again, and the cause does not stay below them.
        s.key(Qt::Key_Escape);
        QVERIFY(!field->isVisible());
        QTRY_VERIFY(!popup->property("opened").toBool());
        bar->setProperty("errorText", QString());
    }

    void drop()
    {
        QmlScene s;
        QVERIFY(s.load(kBar));
        QQuickItem* bar = s.item(QStringLiteral("bar"));
        bar->setProperty("dropText", QStringLiteral("Copy 3 items to libs"));
        const auto steps = visibleWith(s, "lit");
        QCOMPARE(steps.size(), 4);
        const QPoint over = s.center(steps[2]);

        // A drag of a different kind, for example a tab, does not light a part.
        QVERIFY(QMetaObject::invokeMethod(s.root(), "dragTo", Q_ARG(QVariant, QStringLiteral("tabs")),
                                          Q_ARG(QVariant, over.x()), Q_ARG(QVariant, over.y())));
        QCOMPARE(bar->property("dropIndex").toInt(), -1);
        QVERIFY(QMetaObject::invokeMethod(s.root(), "dropNow"));
        QVERIFY(takeLog(s).isEmpty());

        // Files light the part, and the chip tells what a drop does.
        QVERIFY(QMetaObject::invokeMethod(s.root(), "dragTo", Q_ARG(QVariant, QStringLiteral("text/uri-list")),
                                          Q_ARG(QVariant, over.x()), Q_ARG(QVariant, over.y())));
        QTRY_COMPARE(bar->property("dropIndex").toInt(), 4);
        QVERIFY(steps[2]->property("lit").toBool());
        QVERIFY(!steps[3]->property("lit").toBool());
        QStringList chips;
        for (QQuickItem* chip : visibleWith(s, "tone")) {
            chips << chip->property("text").toString();
        }
        QCOMPARE(chips, QStringList{QStringLiteral("Copy 3 items to libs")});
        QVERIFY(QMetaObject::invokeMethod(s.root(), "dropNow"));
        QCOMPARE(takeLog(s), (QStringList{QStringLiteral("entered 4"), QStringLiteral("dropped 4")}));
        QCOMPARE(bar->property("dropIndex").toInt(), -1);
    }
};

QTEST_MAIN(TestPathBar)
#include "test_path_bar.moc"
