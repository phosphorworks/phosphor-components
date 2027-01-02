// SPDX-FileCopyrightText: 2026 Phosphor Works Team
// SPDX-License-Identifier: LGPL-2.1-or-later

// ReleaseNotes parses string and object highlights and renders single or
// multiple issue links. It groups entries by the fixed suite kinds and filters
// by search query or kind. It also checks unseen badges, the Earlier divider,
// error and empty states, plain-text safety, vertical scrolling, the keys,
// the filter bar in a narrow view and the words of each catalog.

#include "QmlScene.h"

#include <QFont>
#include <QFontMetricsF>
#include <QMetaObject>
#include <QSet>
#include <QTranslator>
#include <QVariantList>
#include <QVariantMap>
#include <QtQml/QQmlExtensionPlugin>

#include <algorithm>
#include <cmath>

Q_IMPORT_QML_PLUGIN(Phosphor_DesignPlugin)

namespace {

QList<QQuickItem*> visibleTexts(QQuickItem* root)
{
    QList<QQuickItem*> out;
    for (QQuickItem* item : QmlScene::descendants(root)) {
        if (item->isVisible() && item->inherits("QQuickText")) {
            out << item;
        }
    }
    return out;
}

QQuickItem* findText(QQuickItem* root, const QString& text)
{
    for (QQuickItem* item : visibleTexts(root)) {
        if (item->property("text").toString() == text) {
            return item;
        }
    }
    return nullptr;
}

QList<QQuickItem*> findIssueLinks(QQuickItem* root)
{
    QList<QQuickItem*> out;
    for (QQuickItem* item : QmlScene::descendants(root)) {
        if (item->isVisible() && item->objectName() == QLatin1String("issueLink")) {
            out << item;
        }
    }
    return out;
}

QString buttonText(QQuickItem* button)
{
    auto* content = button->property("contentItem").value<QQuickItem*>();
    return content ? content->property("text").toString() : QString();
}

// A view with 15 releases. Each has one link, from #115 down to #101, and the
// release in the middle is longer than the view.
constexpr auto kLongHistory = R"(
import QtQuick
import Phosphor.Design

Window {
    width: 640
    height: 340

    ReleaseNotes {
        objectName: "view"
        width: 600
        height: 300
        releases: {
            const list = [];
            for (let i = 15; i >= 1; --i) {
                const highlights = ['New: Feature number ' + i + ' (#' + (100 + i) + ')'];
                for (let k = 0; k < (i === 8 ? 40 : 1); ++k)
                    highlights.push('Fixed: Bug number ' + k);
                list.push({
                    version: "1.0." + i,
                    date: "2026-10-10",
                    highlights: highlights
                });
            }
            return list;
        }
    }
}
)";

} // namespace

class TestReleaseNotes : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void stringAndObjectHighlights()
    {
        QmlScene s;
        const QByteArray qml = R"(
import QtQuick
import Phosphor.Design

Window {
    width: 640
    height: 480

    ReleaseNotes {
        id: view
        objectName: "view"
        width: 600
        height: 440
        releases: [
            {
                version: "2.0.0",
                date: "2026-11-20",
                highlights: [
                    'New: Keyboard zoom works (#42)',
                    'fixed: Lowercase prefix parses (#12)',
                    'Highlight without kind',
                    { kind: "changed", text: "Object with single issue", issue: 77 },
                    { kind: "Fixed", text: "Object with issue list", issues: ["101", "#102"] }
                ]
            }
        ]
    }
}
)";
        QVERIFY(s.load(qml));
        s.settle();

        QQuickItem* view = s.item(QStringLiteral("view"));
        QVERIFY(view);

        // Verify highlight() helper return shapes.
        QVariant result;
        QVERIFY(QMetaObject::invokeMethod(view, "highlight", Q_RETURN_ARG(QVariant, result),
                                          Q_ARG(QVariant, QStringLiteral("New: Added view (#42)"))));
        QVariantMap map = result.toMap();
        QCOMPARE(map.value(QStringLiteral("kind")).toString(), QStringLiteral("new"));
        QCOMPARE(map.value(QStringLiteral("text")).toString(), QStringLiteral("Added view"));
        QCOMPARE(map.value(QStringLiteral("issue")).toString(), QStringLiteral("42"));
        QCOMPARE(map.value(QStringLiteral("issues")).toStringList(), QStringList({QStringLiteral("42")}));

        QVERIFY(QMetaObject::invokeMethod(view, "highlight", Q_RETURN_ARG(QVariant, result),
                                          Q_ARG(QVariant, QStringLiteral("Fixed: Multi fix (#137, #143, #145)"))));
        map = result.toMap();
        QCOMPARE(map.value(QStringLiteral("kind")).toString(), QStringLiteral("fixed"));
        QCOMPARE(map.value(QStringLiteral("text")).toString(), QStringLiteral("Multi fix"));
        QCOMPARE(map.value(QStringLiteral("issue")).toString(), QStringLiteral("137"));
        QCOMPARE(map.value(QStringLiteral("issues")).toStringList(),
                 QStringList({QStringLiteral("137"), QStringLiteral("143"), QStringLiteral("145")}));

        // Verify rendered labels appear without trailing issue suffixes.
        QVERIFY(findText(view, QStringLiteral("Keyboard zoom works")));
        QVERIFY(findText(view, QStringLiteral("Lowercase prefix parses")));
        QVERIFY(findText(view, QStringLiteral("Highlight without kind")));
        QVERIFY(findText(view, QStringLiteral("Object with single issue")));
        QVERIFY(findText(view, QStringLiteral("Object with issue list")));

        // Verify all issue links exist and categorized objects sort before uncategorized rows.
        QStringList renderedLinks;
        for (QQuickItem* link : findIssueLinks(view)) {
            renderedLinks << buttonText(link);
        }
        QCOMPARE(renderedLinks.size(), 5);
        QVERIFY(renderedLinks.contains(QStringLiteral("#42")));
        QVERIFY(renderedLinks.contains(QStringLiteral("#12")));
        QVERIFY(renderedLinks.contains(QStringLiteral("#77")));
        QVERIFY(renderedLinks.contains(QStringLiteral("#101")));
        QVERIFY(renderedLinks.contains(QStringLiteral("#102")));

        QQuickItem* objectFixed = findText(view, QStringLiteral("Object with issue list"));
        QQuickItem* uncategorized = findText(view, QStringLiteral("Highlight without kind"));
        QVERIFY(objectFixed && uncategorized);
        QVERIFY(objectFixed->mapToScene({}).y() < uncategorized->mapToScene({}).y());
    }

    void cppStringListIssues()
    {
        QmlScene s;
        const QByteArray qml = R"(
import QtQuick
import Phosphor.Design

Window {
    id: win

    width: 640
    height: 400

    property var activated: []

    ReleaseNotes {
        objectName: "view"
        width: 600
        height: 360
        onIssueActivated: (number, name) => {
            win.activated = win.activated.concat([number + "@" + name]);
        }
    }
}
)";
        QVERIFY(s.load(qml));

        QQuickItem* view = s.item(QStringLiteral("view"));
        QVERIFY(view);

        // Pass C++ QStringList (a QV4::Sequence, not a JS Array) and whitespace-padded issue values.
        const QVariantList highlights{
            QVariantMap{
                {QStringLiteral("kind"), QStringLiteral("fixed")},
                {QStringLiteral("text"), QStringLiteral("Sequence issue list")},
                {QStringLiteral("issues"),
                 QStringList{QStringLiteral("101"), QStringLiteral(" #102 "), QStringLiteral("  103")}},
            },
            QVariantMap{
                {QStringLiteral("kind"), QStringLiteral("changed")},
                {QStringLiteral("text"), QStringLiteral("Padded single issue")},
                {QStringLiteral("issue"), QStringLiteral(" #204 ")},
            },
        };
        const QVariantList releases{QVariantMap{
            {QStringLiteral("name"), QStringLiteral("Cpp")},
            {QStringLiteral("version"), QStringLiteral("1.0.0")},
            {QStringLiteral("date"), QStringLiteral("2026-11-20")},
            {QStringLiteral("highlights"), highlights},
        }};
        view->setProperty("releases", releases);
        s.settle();

        const QList<QQuickItem*> links = findIssueLinks(view);
        QCOMPARE(links.size(), 4);

        QStringList labels;
        for (QQuickItem* link : links) {
            labels << buttonText(link);
            s.click(link);
        }
        QCOMPARE(labels,
                 QStringList(
                     {QStringLiteral("#204"), QStringLiteral("#101"), QStringLiteral("#102"), QStringLiteral("#103")}));
        QCOMPARE(s.value("activated").toStringList(),
                 QStringList({QStringLiteral("204@Cpp"), QStringLiteral("101@Cpp"), QStringLiteral("102@Cpp"),
                              QStringLiteral("103@Cpp")}));
    }

    void singleAndMultiIssueLinks()
    {
        QmlScene s;
        const QByteArray qml = R"(
import QtQuick
import Phosphor.Design

Window {
    id: win

    width: 640
    height: 480

    property var activated: []

    ReleaseNotes {
        objectName: "view"
        width: 600
        height: 440
        releases: [
            {
                name: "Alpha",
                version: "1.4.0",
                date: "2026-11-18",
                highlights: [
                    'New: Single issue change (#42)',
                    'Fixed: Several crashes resolved (#137, #143, #145)',
                    'Changed: Tight list format (#10,#20)',
                    'Changed: Regular parens stay (see docs)',
                    'Fixed: Mixed parens stay (#12, docs)'
                ]
            }
        ]
        onIssueActivated: (number, name) => {
            win.activated = win.activated.concat([number + "@" + name]);
        }
    }
}
)";
        QVERIFY(s.load(qml));
        s.settle();

        QQuickItem* view = s.item(QStringLiteral("view"));
        QVERIFY(view);

        // Stripped vs preserved text.
        QVERIFY(findText(view, QStringLiteral("Single issue change")));
        QVERIFY(findText(view, QStringLiteral("Several crashes resolved")));
        QVERIFY(findText(view, QStringLiteral("Tight list format")));
        QVERIFY(findText(view, QStringLiteral("Regular parens stay (see docs)")));
        QVERIFY(findText(view, QStringLiteral("Mixed parens stay (#12, docs)")));

        // Click each single and multi-issue link and verify emitted (number, name).
        const QList<QQuickItem*> links = findIssueLinks(view);
        QCOMPARE(links.size(), 6);

        QStringList clickedLabels;
        for (QQuickItem* link : links) {
            clickedLabels << buttonText(link);
            s.click(link);
        }
        QCOMPARE(clickedLabels,
                 QStringList({QStringLiteral("#42"), QStringLiteral("#10"), QStringLiteral("#20"),
                              QStringLiteral("#137"), QStringLiteral("#143"), QStringLiteral("#145")}));

        QCOMPARE(s.value("activated").toStringList(),
                 QStringList({QStringLiteral("42@Alpha"), QStringLiteral("10@Alpha"), QStringLiteral("20@Alpha"),
                              QStringLiteral("137@Alpha"), QStringLiteral("143@Alpha"), QStringLiteral("145@Alpha")}));

        // Keyboard Return activation on a focused issue link emits issueActivated.
        links.at(4)->forceActiveFocus();
        QVERIFY(links.at(4)->hasActiveFocus());
        s.key(Qt::Key_Return);
        const QStringList afterReturn = s.value("activated").toStringList();
        QCOMPARE(afterReturn.size(), 7);
        QCOMPARE(afterReturn.last(), QStringLiteral("143@Alpha"));
    }

    void kindsAndGroupingOrder()
    {
        QmlScene s;
        const QByteArray qml = R"(
import QtQuick
import Phosphor.Design

Window {
    width: 640
    height: 480

    ReleaseNotes {
        objectName: "view"
        width: 600
        height: 440
        releases: [
            {
                version: "3.0.0",
                date: "2026-11-01",
                highlights: [
                    "Fixed: First fix",
                    "Uncategorized note",
                    "Changed: First change",
                    "New: First feature",
                    "Fixed: Second fix",
                    "New: Second feature"
                ]
            }
        ]
    }
}
)";
        QVERIFY(s.load(qml));
        s.settle();

        QQuickItem* view = s.item(QStringLiteral("view"));
        QVERIFY(view);

        // Fixed suite kinds are New, Changed, Fixed in that order.
        const QVariantList kinds = view->property("kinds").toList();
        QCOMPARE(kinds.size(), 3);
        QCOMPARE(kinds.at(0).toMap().value(QStringLiteral("id")).toString(), QStringLiteral("new"));
        QCOMPARE(kinds.at(1).toMap().value(QStringLiteral("id")).toString(), QStringLiteral("changed"));
        QCOMPARE(kinds.at(2).toMap().value(QStringLiteral("id")).toString(), QStringLiteral("fixed"));

        // Verify y ordering: New items < Changed items < Fixed items < Uncategorized.
        QQuickItem* new1 = findText(view, QStringLiteral("First feature"));
        QQuickItem* new2 = findText(view, QStringLiteral("Second feature"));
        QQuickItem* chg1 = findText(view, QStringLiteral("First change"));
        QQuickItem* fix1 = findText(view, QStringLiteral("First fix"));
        QQuickItem* fix2 = findText(view, QStringLiteral("Second fix"));
        QQuickItem* uncat = findText(view, QStringLiteral("Uncategorized note"));
        QVERIFY(new1 && new2 && chg1 && fix1 && fix2 && uncat);

        const qreal yNew1 = new1->mapToScene({}).y();
        const qreal yNew2 = new2->mapToScene({}).y();
        const qreal yChg1 = chg1->mapToScene({}).y();
        const qreal yFix1 = fix1->mapToScene({}).y();
        const qreal yFix2 = fix2->mapToScene({}).y();
        const qreal yUncat = uncat->mapToScene({}).y();

        QVERIFY(yNew1 < yNew2);
        QVERIFY(yNew2 < yChg1);
        QVERIFY(yChg1 < yFix1);
        QVERIFY(yFix1 < yFix2);
        QVERIFY(yFix2 < yUncat);

        // Each kind label inside the release card appears once (not repeated per row).
        QQuickItem* list = s.item(QStringLiteral("releaseList"));
        QVERIFY(list);
        int newLabels = 0;
        int changedLabels = 0;
        int fixedLabels = 0;
        for (QQuickItem* t : visibleTexts(list)) {
            const QString txt = t->property("text").toString();
            if (txt == QLatin1String("New")) {
                ++newLabels;
            } else if (txt == QLatin1String("Changed")) {
                ++changedLabels;
            } else if (txt == QLatin1String("Fixed")) {
                ++fixedLabels;
            }
        }
        QCOMPARE(newLabels, 1);
        QCOMPARE(changedLabels, 1);
        QCOMPARE(fixedLabels, 1);
    }

    void searchFiltering()
    {
        QmlScene s;
        const QByteArray qml = R"(
import QtQuick
import Phosphor.Design

Window {
    width: 640
    height: 520

    ReleaseNotes {
        objectName: "view"
        width: 600
        height: 480
        releases: [
            {
                name: "Alpha",
                version: "2.1.0",
                date: "2026-11-20",
                notes: [
                    { kind: "note", title: "Migration hint", paragraphs: ["Backup your presets first."] },
                    { kind: "announcement", title: "Major update", paragraphs: ["New rendering backend."] }
                ],
                highlights: [
                    'New: Opacity slider (#161)',
                    'Fixed: Layout crash (#172, #173)'
                ]
            },
            {
                name: "Beta",
                version: "1.9.4",
                date: "2026-10-05",
                highlights: [
                    'Changed: Socket location (#90)'
                ]
            }
        ]
    }
}
)";
        QVERIFY(s.load(qml));
        s.settle();

        QQuickItem* view = s.item(QStringLiteral("view"));
        QQuickItem* list = s.item(QStringLiteral("releaseList"));
        QVERIFY(view && list);

        // Announcements render before plain notes.
        QQuickItem* ann = findText(list, QStringLiteral("Major update"));
        QQuickItem* note = findText(list, QStringLiteral("Migration hint"));
        QVERIFY(ann && note);
        QVERIFY(ann->mapToScene({}).y() < note->mapToScene({}).y());

        // Search by highlight text (case-insensitive with surrounding whitespace).
        view->setProperty("query", QStringLiteral("  SLIDER  "));
        s.settle();
        QVERIFY(findText(list, QStringLiteral("Opacity slider")));
        QVERIFY(!findText(list, QStringLiteral("Layout crash")));
        QVERIFY(!findText(list, QStringLiteral("Socket location")));

        // Search by version string shows the whole release.
        view->setProperty("query", QStringLiteral("1.9.4"));
        s.settle();
        QVERIFY(findText(list, QStringLiteral("Socket location")));
        QVERIFY(!findText(list, QStringLiteral("Opacity slider")));

        // Search by app/entry name shows the whole release including notes.
        view->setProperty("query", QStringLiteral("alpha"));
        s.settle();
        QVERIFY(findText(list, QStringLiteral("Opacity slider")));
        QVERIFY(findText(list, QStringLiteral("Layout crash")));
        QVERIFY(findText(list, QStringLiteral("Major update")));
        QVERIFY(!findText(list, QStringLiteral("Socket location")));

        // Search by note title or paragraph.
        view->setProperty("query", QStringLiteral("presets"));
        s.settle();
        QVERIFY(findText(list, QStringLiteral("Migration hint")));
        QVERIFY(!findText(list, QStringLiteral("Major update")));
        QVERIFY(!findText(list, QStringLiteral("Opacity slider")));

        // Search by issue number finds the matching highlight.
        view->setProperty("query", QStringLiteral("#173"));
        s.settle();
        QVERIFY(findText(list, QStringLiteral("Layout crash")));
        QVERIFY(!findText(list, QStringLiteral("Opacity slider")));
    }

    void kindFilterChipsAndNotes()
    {
        QmlScene s;
        const QByteArray qml = R"(
import QtQuick
import Phosphor.Design

Window {
    width: 640
    height: 520

    ReleaseNotes {
        objectName: "view"
        width: 600
        height: 480
        releases: [
            {
                version: "2.1.0",
                date: "2026-11-20",
                notes: [
                    { kind: "announcement", title: "Heads up", paragraphs: ["Read before upgrading."] }
                ],
                highlights: [
                    "New: Added feature",
                    "Changed: Updated defaults",
                    "Fixed: Resolved bug"
                ]
            }
        ]
    }
}
)";
        QVERIFY(s.load(qml));
        s.settle();

        QQuickItem* view = s.item(QStringLiteral("view"));
        QQuickItem* filter = s.item(QStringLiteral("kindFilter"));
        QQuickItem* list = s.item(QStringLiteral("releaseList"));
        QVERIFY(view && filter && list);

        // Initially all highlights and notes show.
        QVERIFY(findText(list, QStringLiteral("Heads up")));
        QVERIFY(findText(list, QStringLiteral("Added feature")));
        QVERIFY(findText(list, QStringLiteral("Updated defaults")));
        QVERIFY(findText(list, QStringLiteral("Resolved bug")));

        // Click "Fixed" in the Segmented filter.
        QQuickItem* fixedChip = findText(filter, QStringLiteral("Fixed"));
        QVERIFY(fixedChip);
        s.click(fixedChip);
        s.settle();

        QCOMPARE(view->property("kind").toString(), QStringLiteral("fixed"));
        QVERIFY(findText(list, QStringLiteral("Resolved bug")));
        QVERIFY(!findText(list, QStringLiteral("Added feature")));
        QVERIFY(!findText(list, QStringLiteral("Updated defaults")));
        // A kind filter hides notes.
        QVERIFY(!findText(list, QStringLiteral("Heads up")));

        // Setting kind from code keeps Segmented synced after user interaction.
        view->setProperty("kind", QString());
        s.settle();
        QCOMPARE(filter->property("value").toString(), QString());
        QVERIFY(findText(list, QStringLiteral("Heads up")));

        // Click "Fixed" then "All" to confirm both user actions toggle notes.
        s.click(fixedChip);
        s.settle();
        QCOMPARE(view->property("kind").toString(), QStringLiteral("fixed"));
        QVERIFY(!findText(list, QStringLiteral("Heads up")));

        QQuickItem* allChip = findText(filter, QStringLiteral("All"));
        QVERIFY(allChip);
        s.click(allChip);
        s.settle();

        QCOMPARE(view->property("kind").toString(), QString());
        QCOMPARE(filter->property("value").toString(), QString());
        QVERIFY(findText(list, QStringLiteral("Heads up")));
        QVERIFY(findText(list, QStringLiteral("Added feature")));
        QVERIFY(findText(list, QStringLiteral("Resolved bug")));
    }

    void unseenBadgeAndEarlierDivider()
    {
        QmlScene s;
        const QByteArray qml = R"(
import QtQuick
import Phosphor.Design

Window {
    width: 640
    height: 600

    ReleaseNotes {
        objectName: "view"
        width: 600
        height: 560
        releases: [
            { version: "2.2.0", date: "2026-11-22", unseen: true, highlights: ["New: Unseen one"] },
            { version: "2.1.0", date: "2026-11-15", unseen: true, highlights: ["New: Unseen two"] },
            { version: "2.0.0", date: "2026-10-01", unseen: false, highlights: ["Fixed: Seen one"] },
            { version: "1.9.0", date: "2026-09-01", highlights: ["Fixed: Seen two"] }
        ]
    }
}
)";
        QVERIFY(s.load(qml));
        s.settle();

        QQuickItem* view = s.item(QStringLiteral("view"));
        QQuickItem* list = s.item(QStringLiteral("releaseList"));
        QVERIFY(view && list);

        // Two unseen badges are visible (the two unseen releases).
        int visibleBadges = 0;
        for (QQuickItem* item : QmlScene::descendants(list)) {
            if (item->isVisible() && item->objectName() == QLatin1String("unseenBadge")) {
                ++visibleBadges;
            }
        }
        QCOMPARE(visibleBadges, 2);

        // Exactly one "Earlier" divider, placed between 2.1.0 and 2.0.0.
        QList<QQuickItem*> earlierTexts;
        for (QQuickItem* t : visibleTexts(list)) {
            if (t->property("text").toString() == QLatin1String("Earlier")) {
                earlierTexts << t;
            }
        }
        QCOMPARE(earlierTexts.size(), 1);
        QQuickItem* v210 = findText(list, QStringLiteral("2.1.0"));
        QQuickItem* v200 = findText(list, QStringLiteral("2.0.0"));
        QVERIFY(v210 && v200);
        QVERIFY(earlierTexts.first()->mapToScene({}).y() > v210->mapToScene({}).y());
        QVERIFY(earlierTexts.first()->mapToScene({}).y() < v200->mapToScene({}).y());

        // Filtering hides the "Earlier" divider.
        view->setProperty("kind", QStringLiteral("new"));
        s.settle();
        QVERIFY(!findText(list, QStringLiteral("Earlier")));

        view->setProperty("kind", QString());
        view->setProperty("query", QStringLiteral("one"));
        s.settle();
        QVERIFY(!findText(list, QStringLiteral("Earlier")));

        // Clearing filters restores the divider.
        view->setProperty("query", QString());
        s.settle();
        QVERIFY(findText(list, QStringLiteral("Earlier")));
    }

    void failedAndEmptyStates()
    {
        QmlScene s;
        const QByteArray qml = R"(
import QtQuick
import Phosphor.Design

Window {
    width: 640
    height: 400

    ReleaseNotes {
        objectName: "view"
        width: 600
        height: 360
        releases: []
    }
}
)";
        QVERIFY(s.load(qml));
        s.settle();

        QQuickItem* view = s.item(QStringLiteral("view"));
        QQuickItem* filterBar = s.item(QStringLiteral("filterBar"));
        QQuickItem* failedBanner = s.item(QStringLiteral("failedBanner"));
        QQuickItem* releaseList = s.item(QStringLiteral("releaseList"));
        QQuickItem* emptyState = s.item(QStringLiteral("emptyState"));
        QVERIFY(view && filterBar && failedBanner && releaseList && emptyState);

        // Empty release list shows the file icon.
        QVERIFY(!failedBanner->isVisible());
        QVERIFY(filterBar->isVisible());
        QVERIFY(emptyState->isVisible());
        QCOMPARE(emptyState->property("name").toString(), QStringLiteral("file"));

        // Non-matching search shows the search icon.
        view->setProperty("releases",
                          QVariantList({QVariantMap{{QStringLiteral("version"), QStringLiteral("1.0.0")},
                                                    {QStringLiteral("highlights"),
                                                     QVariantList({QStringLiteral("New: Initial release")})}}}));
        s.settle();
        QVERIFY(!emptyState->isVisible());

        view->setProperty("query", QStringLiteral("no-such-term"));
        s.settle();
        QVERIFY(emptyState->isVisible());
        QCOMPARE(emptyState->property("name").toString(), QStringLiteral("search"));

        // Failed state shows the error banner and hides list, bar, and empty icon.
        view->setProperty("failed", true);
        s.settle();
        QVERIFY(failedBanner->isVisible());
        QVERIFY(!filterBar->isVisible());
        QVERIFY(!releaseList->isVisible());
        QVERIFY(!emptyState->isVisible());
    }

    void filterHiddenAndNarrowPanel()
    {
        QmlScene s;
        const QByteArray qml = R"(
import QtQuick
import Phosphor.Design

Window {
    id: win

    width: 340
    height: 420

    property var activated: []

    ReleaseNotes {
        objectName: "view"
        width: 316
        height: 396
        filterVisible: false
        releases: [
            {
                name: "Long Panel Component Heading",
                version: "0.9.2",
                date: "2026-11-20",
                unseen: true,
                highlights: [
                    'Fixed: Several narrow layout edge cases (#137, #143, #145, #148, #150, #152)'
                ]
            }
        ]
        onIssueActivated: (number, name) => {
            win.activated = win.activated.concat([number + "@" + name]);
        }
    }
}
)";
        QVERIFY(s.load(qml));
        s.settle();

        QQuickItem* view = s.item(QStringLiteral("view"));
        QQuickItem* filterBar = s.item(QStringLiteral("filterBar"));
        QQuickItem* releaseList = s.item(QStringLiteral("releaseList"));
        QQuickItem* title = s.item(QStringLiteral("releaseTitle"));
        QQuickItem* badge = s.item(QStringLiteral("unseenBadge"));
        QQuickItem* dateLabel = s.item(QStringLiteral("releaseDate"));
        QVERIFY(view && filterBar && releaseList && title && badge && dateLabel);

        QVERIFY(!filterBar->isVisible());
        QCOMPARE(filterBar->height(), 0.0);
        QCOMPARE(releaseList->y(), 0.0);
        QCOMPARE(releaseList->height(), view->height());

        // Long release heading and unseen badge stay strictly left of the date label.
        const qreal titleRight = title->mapToScene(QPointF(title->width(), 0)).x();
        const qreal badgeLeft = badge->mapToScene({}).x();
        const qreal badgeRight = badge->mapToScene(QPointF(badge->width(), 0)).x();
        const qreal dateLeft = dateLabel->mapToScene({}).x();
        QVERIFY(titleRight <= badgeLeft);
        QVERIFY(badgeRight < dateLeft);

        // Highlight text stays comfortably wide (not crushed by multi-issue links).
        QQuickItem* label = findText(view, QStringLiteral("Several narrow layout edge cases"));
        QVERIFY(label);
        QVERIFY(label->width() >= 180.0);

        // All six issue links stack below the label, wrap onto multiple lines, and stay within width.
        const QList<QQuickItem*> links = findIssueLinks(view);
        QCOMPARE(links.size(), 6);
        const qreal labelBottom = label->mapToScene(QPointF(0, label->height())).y();
        const qreal viewRight = view->mapToScene(QPointF(view->width(), 0)).x();
        QVERIFY(links.first()->mapToScene({}).y() >= labelBottom);
        QVERIFY(links.last()->mapToScene({}).y() > links.first()->mapToScene({}).y());
        for (QQuickItem* link : links) {
            QVERIFY(link->mapToScene(QPointF(link->width(), 0)).x() <= viewRight);
            s.click(link);
        }
        QCOMPARE(s.value("activated").toStringList(),
                 QStringList({QStringLiteral("137@Long Panel Component Heading"),
                              QStringLiteral("143@Long Panel Component Heading"),
                              QStringLiteral("145@Long Panel Component Heading"),
                              QStringLiteral("148@Long Panel Component Heading"),
                              QStringLiteral("150@Long Panel Component Heading"),
                              QStringLiteral("152@Long Panel Component Heading")}));
    }

    void htmlSpecialCharactersSafe()
    {
        QmlScene s;
        const QByteArray qml = R"(
import QtQuick
import Phosphor.Design

Window {
    id: win

    width: 640
    height: 400

    property var activated: []

    ReleaseNotes {
        objectName: "view"
        width: 600
        height: 360
        releases: [
            {
                name: "Core",
                version: "1.2.3",
                date: "2026-11-10",
                highlights: [
                    'Changed: Compare a < b & c > d with <b>tags</b> (#77, #88)'
                ]
            }
        ]
        onIssueActivated: (number, name) => {
            win.activated = win.activated.concat([number + "@" + name]);
        }
    }
}
)";
        QVERIFY(s.load(qml));
        s.settle();

        QQuickItem* view = s.item(QStringLiteral("view"));
        QVERIFY(view);

        const QString expected = QStringLiteral("Compare a < b & c > d with <b>tags</b>");
        QQuickItem* label = findText(view, expected);
        QVERIFY(label);
        // PlainText format guarantees literal rendering with zero HTML parsing.
        QCOMPARE(label->property("textFormat").toInt(), static_cast<int>(Qt::PlainText));

        const QFontMetricsF metrics(label->property("font").value<QFont>());
        QVERIFY(label->property("contentWidth").toReal() >= metrics.horizontalAdvance(expected) * 0.85);

        const QList<QQuickItem*> links = findIssueLinks(view);
        QCOMPARE(links.size(), 2);
        s.click(links.at(0));
        s.click(links.at(1));
        QCOMPARE(s.value("activated").toStringList(),
                 QStringList({QStringLiteral("77@Core"), QStringLiteral("88@Core")}));
    }

    void verticalScrollBarOnLongHistory()
    {
        QmlScene s;
        const QByteArray qml = R"(
import QtQuick
import Phosphor.Design

Window {
    width: 640
    height: 340

    ReleaseNotes {
        objectName: "view"
        width: 600
        height: 300
        releases: {
            const list = [];
            for (let i = 15; i >= 1; --i) {
                list.push({
                    version: "1.0." + i,
                    date: "2026-10-" + (i < 10 ? "0" + i : String(i)),
                    highlights: [
                        'New: Feature number ' + i + ' (#' + (100 + i) + ')',
                        'Fixed: Bug number ' + i
                    ]
                });
            }
            return list;
        }
    }
}
)";
        QVERIFY(s.load(qml));
        s.settle();

        QQuickItem* view = s.item(QStringLiteral("view"));
        QQuickItem* list = s.item(QStringLiteral("releaseList"));
        QQuickItem* scrollBar = s.item(QStringLiteral("verticalScrollBar"));
        QVERIFY(view && list && scrollBar);

        QVERIFY(scrollBar->isVisible());
        QVERIFY(list->property("contentHeight").toReal() > list->height());
        QVERIFY(scrollBar->property("size").toReal() > 0.0);
        QVERIFY(scrollBar->property("size").toReal() < 1.0);

        // Scroll down and verify filtering to an overflowing subset resets scroll to top.
        list->setProperty("contentY", 150.0);
        s.settle();
        QVERIFY(list->property("contentY").toReal() >= 100.0);
        QVERIFY(scrollBar->property("position").toReal() > 0.0);

        view->setProperty("query", QStringLiteral("1.0.1"));
        s.settle();
        QVERIFY(list->property("contentHeight").toReal() > list->height());
        QCOMPARE(list->property("contentY").toReal(), 0.0);
        QCOMPARE(scrollBar->property("position").toReal(), 0.0);
    }

    void theKeysScrollTheReleases()
    {
        QmlScene s;
        QVERIFY(s.load(kLongHistory));
        s.settle();
        QQuickItem* view = s.item(QStringLiteral("view"));
        QQuickItem* list = s.item(QStringLiteral("releaseList"));
        QVERIFY(view && list);
        const auto position = [list] {
            return list->property("contentY").toReal();
        };

        // The app gives the focus to the view, and the user goes to the field, the filter and a link.
        const QList<QQuickItem*> links = findIssueLinks(view);
        QVERIFY(!links.isEmpty());
        const QList<QQuickItem*> places{view, s.item(QStringLiteral("searchField")),
                                        s.item(QStringLiteral("kindFilter")), links.first()};
        for (QQuickItem* place : places) {
            QVERIFY(place);
            place->forceActiveFocus();
            QCOMPARE(position(), 0.0);
            s.key(Qt::Key_Down);
            const qreal line = position();
            QVERIFY(line > 0.0);
            s.key(Qt::Key_PageDown);
            QVERIFY(position() > line + list->height() / 2);
            QVERIFY(position() < line + list->height());
            s.key(Qt::Key_PageUp);
            QCOMPARE(position(), line);
            s.key(Qt::Key_Up);
            QCOMPARE(position(), 0.0);
            // Nothing is above the newest release.
            s.key(Qt::Key_Up);
            QCOMPARE(position(), 0.0);
        }

        for (int i = 0; i < 60; ++i) {
            s.key(Qt::Key_PageDown);
        }
        QVERIFY(list->property("atYEnd").toBool());
        QCOMPARE(position(),
                 list->property("originY").toReal() + list->property("contentHeight").toReal() - list->height());
    }

    // Tab and Shift+Tab stop at each link in the order of the releases, and the link shows.
    void tabShowsEachLink()
    {
        QmlScene s;
        QVERIFY(s.load(kLongHistory));
        s.settle();
        QQuickItem* view = s.item(QStringLiteral("view"));
        QQuickItem* list = s.item(QStringLiteral("releaseList"));
        QQuickItem* filter = s.item(QStringLiteral("kindFilter"));
        QVERIFY(view && list && filter);
        // The view makes the releases that do not show between two frames.
        QTRY_COMPARE(findIssueLinks(view).size(), 15);

        const auto stop = [&s, list]() -> QString {
            QQuickItem* link = s.window()->activeFocusItem();
            if (!link || link->objectName() != QLatin1String("issueLink")) {
                return QStringLiteral("no link");
            }
            const QRectF place = link->mapRectToItem(list, link->boundingRect());
            return QRectF(QPointF(), list->size()).contains(place) ? buttonText(link) : QStringLiteral("hidden");
        };
        filter->forceActiveFocus(Qt::TabFocusReason);
        for (int issue = 115; issue >= 101; --issue) {
            s.key(Qt::Key_Tab);
            QCOMPARE(stop(), QStringLiteral("#%1").arg(issue));
        }
        for (int issue = 102; issue <= 115; ++issue) {
            s.key(Qt::Key_Backtab, Qt::ShiftModifier);
            QCOMPARE(stop(), QStringLiteral("#%1").arg(issue));
        }
    }

    // The field and the filter are side by side where they fit. In a narrow view the filter is below the field.
    void theFilterBarFitsInANarrowView()
    {
        QmlScene s;
        QVERIFY(s.load(kLongHistory));
        s.settle();
        QQuickItem* view = s.item(QStringLiteral("view"));
        QQuickItem* list = s.item(QStringLiteral("releaseList"));
        QQuickItem* bar = s.item(QStringLiteral("filterBar"));
        QQuickItem* field = s.item(QStringLiteral("searchField"));
        QQuickItem* filter = s.item(QStringLiteral("kindFilter"));
        QVERIFY(view && list && bar && field && filter);
        QVERIFY(filter->x() >= field->x() + field->width());
        QCOMPARE(field->width(), 240.0);
        const qreal top = list->y();

        // The field gets narrower first.
        view->setWidth(filter->width() + 180);
        s.settle();
        QVERIFY(filter->x() >= field->x() + field->width());
        QVERIFY(field->width() >= 140.0 && field->width() < 180.0);
        QVERIFY(bar->width() <= view->width());
        QCOMPARE(list->y(), top);

        view->setWidth(filter->width() + 100);
        s.settle();
        QVERIFY(filter->y() >= field->y() + field->height());
        QCOMPARE(filter->x(), 0.0);
        QVERIFY(field->width() >= 140.0);
        QVERIFY(bar->width() <= view->width());
        QVERIFY(list->y() >= bar->y() + filter->y() + filter->height());
    }

    void noKindIsCut_data()
    {
#ifndef PHOSPHOR_DESIGN_QM_DIR
        QSKIP("The build has no Qt Linguist tools");
#endif
        QTest::addColumn<QString>("language");
        for (const char* language : {"de", "en", "ka", "nl", "pl", "pt_BR", "ru", "sv"}) {
            QTest::newRow(language) << QString::fromLatin1(language);
        }
    }

    // The words at the left of the highlights show in full in the smallest window, and the column is the same in each
    // release and with each filter.
    void noKindIsCut()
    {
#ifdef PHOSPHOR_DESIGN_QM_DIR
        QFETCH(const QString, language);
        QTranslator catalog;
        QVERIFY(catalog.load(QStringLiteral(PHOSPHOR_DESIGN_QM_DIR "/phosphor-design_%1.qm").arg(language)));
        QVERIFY(QCoreApplication::installTranslator(&catalog));

        QmlScene s;
        const QByteArray qml = R"(
import QtQuick
import Phosphor.Design

Window {
    width: 520
    height: 420

    ReleaseNotes {
        objectName: "view"
        width: 411
        height: 330
        releases: [
            { version: "2.0.0", date: "2026-11-20", highlights: ["New: One", "Changed: Two", "Fixed: Three"] },
            { version: "1.0.0", date: "2026-10-20", highlights: ["New: Four"] }
        ]
    }
}
)";
        QVERIFY(s.load(qml));
        s.settle();
        QQuickItem* view = s.item(QStringLiteral("view"));
        QVERIFY(view);
        const auto kinds = [view] {
            QList<QQuickItem*> out = visibleTexts(view);
            out.removeIf([](const QQuickItem* text) {
                return text->objectName() != QLatin1String("kindName");
            });
            return out;
        };
        QCOMPARE(kinds().size(), 4);
        QSet<qreal> widths;
        qreal longest = 0.0;
        for (const QQuickItem* kind : kinds()) {
            QVERIFY2(!kind->property("truncated").toBool(), qPrintable(kind->property("text").toString()));
            QVERIFY(kind->implicitWidth() <= kind->width());
            widths.insert(kind->width());
            longest = std::max(longest, kind->implicitWidth());
        }
        QCOMPARE(widths.size(), 1);
        const qreal column = view->property("_kindWidth").toReal();
        // 12 is the space after the word. The width of a word depends on the font and on its hinting, so the test
        // measures it. A word that leaves room in 76, as each one in English does, gives exactly 76.
        QCOMPARE(column, std::max(76.0, std::ceil(longest) + 12.0));
        QVERIFY(column <= 0.3 * view->width());

        view->setProperty("kind", QStringLiteral("new"));
        s.settle();
        QCOMPARE(kinds().size(), 2);
        QCOMPARE(view->property("_kindWidth").toReal(), column);
#endif
    }
};

QTEST_MAIN(TestReleaseNotes)
#include "test_release_notes.moc"
