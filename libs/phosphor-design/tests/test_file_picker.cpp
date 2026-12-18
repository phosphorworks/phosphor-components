// SPDX-FileCopyrightText: 2026 Phosphor Works Team
// SPDX-License-Identifier: LGPL-2.1-or-later

// Behavior tests for Phosphor.Design FilePicker.
// Covers open, save and folder modes, multi-select, Replace and unselectable files.
// Also tests auto-grid, search, filters, places, new folders, keyboard and plain text.

#include "QmlScene.h"

#include <QStringList>
#include <QtQml/QQmlExtensionPlugin>

#include <cmath>

Q_IMPORT_QML_PLUGIN(Phosphor_DesignPlugin)

namespace {

const QByteArray kDefaultPlaces = R"QML(
        places: [
            { heading: true, text: "Places" },
            { id: "home", text: "Home", icon: "home", path: "/home/user" },
            { id: "docs", text: "Documents", icon: "file", path: "/home/user/Documents" },
            { id: "pics", text: "<b>Pictures</b>", icon: "image", path: "/home/user/Pictures" }
        ]
)QML";

const QByteArray kDefaultBreadcrumbs = R"QML(
        breadcrumbs: [
            { name: "Home", path: "/home/user" },
            { name: "Documents", path: "/home/user/Documents" }
        ]
)QML";

const QByteArray kDefaultEntries = R"QML(
        entries: [
            { name: "Projects", path: "/home/user/Documents/Projects", isDir: true, selectable: true },
            { name: "report.pdf", path: "/home/user/Documents/report.pdf", isDir: false, size: "2.4 MB", modified: "Today", selectable: true },
            { name: "notes.txt", path: "/home/user/Documents/notes.txt", isDir: false, size: "12 KB", modified: "Yesterday", selectable: true },
            { name: "locked.bin", path: "/home/user/Documents/locked.bin", isDir: false, size: "4 KB", selectable: false }
        ]
)QML";

QByteArray makeScene(const QByteArray& pickerProps, const QByteArray& breadcrumbs = kDefaultBreadcrumbs,
                     const QByteArray& entries = kDefaultEntries, const QByteArray& places = kDefaultPlaces)
{
    return QByteArray(R"QML(
import QtQuick
import Phosphor.Design

Window {
    id: win

    width: 820
    height: 560

    readonly property real disabledOpacity: Theme.disabled

    property var navigatedPaths: []
    property var selectedFiles: []
    property string savedName: ""
    property bool savedReplace: false
    property int saveCount: 0
    property string chosenFolder: ""
    property int folderCount: 0
    property var createdFolders: []
    property int lastFilter: -1
    property int filterCount: 0
    property var searchQueries: []
    property int cancelCount: 0

    FilePicker {
        id: picker

        objectName: "picker"
        anchors.centerIn: parent
        focus: true
)QML") + places
        + breadcrumbs + entries + QByteArray(R"QML(
        filters: [
            { label: "All files (*)", patterns: ["*"] },
            { label: "Documents (*.pdf *.txt)", patterns: ["*.pdf", "*.txt"] }
        ]
        onNavigateRequested: path => win.navigatedPaths = win.navigatedPaths.concat([path])
        onFileSelected: paths => win.selectedFiles = Array.from(paths)
        onSaveRequested: (name, replace) => {
            win.savedName = name;
            win.savedReplace = replace;
            win.saveCount++;
        }
        onFolderSelected: path => {
            win.chosenFolder = path;
            win.folderCount++;
        }
        onNewFolderRequested: name => win.createdFolders = win.createdFolders.concat([name])
        onFilterChanged: index => {
            win.lastFilter = index;
            win.filterCount++;
        }
        onSearchChanged: query => win.searchQueries = win.searchQueries.concat([query])
        onCancelled: win.cancelCount++
)QML") + pickerProps
        + QByteArray(R"QML(
    }
}
)QML");
}

void typeText(QQuickWindow* window, const QString& text)
{
    for (const QChar ch : text) {
        QTest::keyClick(window, ch.toLatin1());
    }
}

QQuickItem* findButtonWithText(QQuickItem* root, const QString& text)
{
    for (QQuickItem* item : QmlScene::descendants(root)) {
        if (item->isVisible() && item->property("text").toString() == text
            && item->metaObject()->indexOfSignal("clicked()") >= 0) {
            return item;
        }
    }
    return nullptr;
}

} // namespace

class TestFilePicker : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void openModeSingleSelection()
    {
        QmlScene s;
        QVERIFY(s.load(makeScene("mode: \"open\"")));
        s.settle();

        QQuickItem* accept = s.item(QStringLiteral("acceptButton"));
        QQuickItem* rowDir = s.item(QStringLiteral("entryRow_0"));
        QQuickItem* rowReport = s.item(QStringLiteral("entryRow_1"));
        QQuickItem* rowNotes = s.item(QStringLiteral("entryRow_2"));
        QVERIFY(accept && rowDir && rowReport && rowNotes);

        QCOMPARE(accept->property("text").toString(), QStringLiteral("Open"));
        QVERIFY(!accept->isEnabled());

        // Single-clicking a file enables Open and sets selectedPaths.
        s.click(rowReport);
        QVERIFY(accept->isEnabled());
        QCOMPARE(accept->property("text").toString(), QStringLiteral("Open"));

        // Clicking a second file replaces selection in single mode.
        s.click(rowNotes);
        s.click(accept);
        QCOMPARE(s.value("selectedFiles").toStringList(),
                 QStringList{QStringLiteral("/home/user/Documents/notes.txt")});

        // Double-clicking a directory emits navigateRequested.
        QTest::mouseDClick(s.window(), Qt::LeftButton, {}, s.center(rowDir));
        QCOMPARE(s.value("navigatedPaths").toStringList(),
                 QStringList{QStringLiteral("/home/user/Documents/Projects")});
    }

    void openModeMultipleSelectionAndShiftRange()
    {
        QmlScene s;
        QVERIFY(s.load(makeScene("mode: \"open\"\nmultiple: true", kDefaultBreadcrumbs, R"QML(
        entries: [
            { name: "a.txt", path: "/home/user/Documents/a.txt", isDir: false, selectable: true },
            { name: "b.txt", path: "/home/user/Documents/b.txt", isDir: false, selectable: true },
            { name: "c.txt", path: "/home/user/Documents/c.txt", isDir: false, selectable: true }
        ]
)QML")));
        s.settle();

        QQuickItem* picker = s.item(QStringLiteral("picker"));
        QQuickItem* accept = s.item(QStringLiteral("acceptButton"));
        QQuickItem* listView = s.item(QStringLiteral("listView"));
        QQuickItem* rowA = s.item(QStringLiteral("entryRow_0"));
        QQuickItem* rowB = s.item(QStringLiteral("entryRow_1"));
        QQuickItem* rowC = s.item(QStringLiteral("entryRow_2"));
        QVERIFY(picker && accept && listView && rowA && rowB && rowC);

        s.click(rowA);
        QCOMPARE(accept->property("text").toString(), QStringLiteral("Open"));
        QVERIFY(accept->isEnabled());

        // Shift-click selects the contiguous range a..c.
        QTest::mouseClick(s.window(), Qt::LeftButton, Qt::ShiftModifier, s.center(rowC));
        QCOMPARE(accept->property("text").toString(), QStringLiteral("Open 3"));

        // Plain click after Shift-click toggles one row rather than staying stuck in range mode.
        s.click(rowB);
        QCOMPARE(accept->property("text").toString(), QStringLiteral("Open 2"));
        s.click(accept);
        QCOMPARE(
            s.value("selectedFiles").toStringList(),
            (QStringList{QStringLiteral("/home/user/Documents/a.txt"), QStringLiteral("/home/user/Documents/c.txt")}));

        // Pressing Return on a selected item confirms the entire multi-selection.
        listView->forceActiveFocus();
        s.key(Qt::Key_Home);
        s.key(Qt::Key_Return);
        QCOMPARE(
            s.value("selectedFiles").toStringList(),
            (QStringList{QStringLiteral("/home/user/Documents/a.txt"), QStringLiteral("/home/user/Documents/c.txt")}));

        // Disabling multiple trims selectedPaths to a single item.
        picker->setProperty("multiple", false);
        QCOMPARE(accept->property("text").toString(), QStringLiteral("Open"));
        QCOMPARE(picker->property("selectedPaths").toStringList(),
                 QStringList{QStringLiteral("/home/user/Documents/a.txt")});

        // Changing mode clears selectedPaths.
        picker->setProperty("mode", QStringLiteral("save"));
        QVERIFY(picker->property("selectedPaths").toStringList().isEmpty());
    }

    void unselectableFilesRenderDimAndCannotBeChosen()
    {
        QmlScene s;
        QVERIFY(s.load(makeScene("mode: \"open\"")));
        s.settle();

        QQuickItem* accept = s.item(QStringLiteral("acceptButton"));
        QQuickItem* rowLocked = s.item(QStringLiteral("entryRow_3"));
        QVERIFY(accept && rowLocked);

        QVERIFY(!rowLocked->isEnabled());
        QCOMPARE(rowLocked->opacity(), s.value("disabledOpacity").toReal());

        s.click(rowLocked);
        QVERIFY(!accept->isEnabled());
        QVERIFY(s.value("selectedFiles").toStringList().isEmpty());
    }

    void saveModeAndReplaceButton()
    {
        QmlScene s;
        QVERIFY(s.load(makeScene("mode: \"save\"")));
        s.settle();

        QQuickItem* picker = s.item(QStringLiteral("picker"));
        QQuickItem* field = s.item(QStringLiteral("fileNameField"));
        QQuickItem* accept = s.item(QStringLiteral("acceptButton"));
        QQuickItem* rowReport = s.item(QStringLiteral("entryRow_1"));
        QVERIFY(picker && field && accept && rowReport);

        QVERIFY(field->isVisible());
        QCOMPARE(accept->property("text").toString(), QStringLiteral("Save"));
        QVERIFY(!accept->isEnabled());

        // Typing a new filename and pressing Return emits saveRequested with replace = false.
        s.click(field);
        typeText(s.window(), QStringLiteral("draft.txt"));
        QVERIFY(accept->isEnabled());
        QCOMPARE(accept->property("text").toString(), QStringLiteral("Save"));
        s.key(Qt::Key_Return);
        QCOMPARE(s.value("saveCount").toInt(), 1);
        QCOMPARE(s.value("savedName").toString(), QStringLiteral("draft.txt"));
        QCOMPARE(s.value("savedReplace").toBool(), false);

        // Clicking an existing file sets fileName and turns the primary button into "Replace".
        s.click(rowReport);
        QCOMPARE(picker->property("fileName").toString(), QStringLiteral("report.pdf"));
        QCOMPARE(accept->property("text").toString(), QStringLiteral("Replace"));
        s.click(accept);
        QCOMPARE(s.value("saveCount").toInt(), 2);
        QCOMPARE(s.value("savedName").toString(), QStringLiteral("report.pdf"));
        QCOMPARE(s.value("savedReplace").toBool(), true);

        // Replacing field text via Ctrl+A + typing and setting fileExists tests explicit replace.
        s.click(field);
        s.key(Qt::Key_A, Qt::ControlModifier);
        typeText(s.window(), QStringLiteral("hidden.conf"));
        QCOMPARE(accept->property("text").toString(), QStringLiteral("Save"));
        picker->setProperty("fileExists", true);
        QCOMPARE(accept->property("text").toString(), QStringLiteral("Replace"));
        s.click(accept);
        QCOMPARE(s.value("saveCount").toInt(), 3);
        QCOMPARE(s.value("savedName").toString(), QStringLiteral("hidden.conf"));
        QCOMPARE(s.value("savedReplace").toBool(), true);
    }

    void folderMode()
    {
        QmlScene s;
        QVERIFY(s.load(makeScene("mode: \"folder\"")));
        s.settle();

        QQuickItem* picker = s.item(QStringLiteral("picker"));
        QQuickItem* accept = s.item(QStringLiteral("acceptButton"));
        QQuickItem* filterBtn = s.item(QStringLiteral("filterButton"));
        QQuickItem* rowDir = s.item(QStringLiteral("entryRow_0"));
        QQuickItem* rowFile = s.item(QStringLiteral("entryRow_1"));
        QVERIFY(picker && accept && filterBtn && rowDir && rowFile);

        QCOMPARE(accept->property("text").toString(), QStringLiteral("Select"));
        QVERIFY(accept->isEnabled());
        QVERIFY(!filterBtn->isVisible());
        QVERIFY(rowDir->isEnabled());
        QVERIFY(!rowFile->isEnabled());

        // With no folder selected, Select chooses the current breadcrumb folder.
        s.click(accept);
        QCOMPARE(s.value("folderCount").toInt(), 1);
        QCOMPARE(s.value("chosenFolder").toString(), QStringLiteral("/home/user/Documents"));

        // Selecting a child directory lets Select choose that directory.
        s.click(rowDir);
        s.click(accept);
        QCOMPARE(s.value("folderCount").toInt(), 2);
        QCOMPARE(s.value("chosenFolder").toString(), QStringLiteral("/home/user/Documents/Projects"));

        // With no selection and no current path, Select is disabled.
        picker->setProperty("selectedPaths", QStringList{});
        picker->setProperty("breadcrumbs", QVariantList{});
        picker->setProperty("currentPath", QString());
        QVERIFY(!accept->isEnabled());
    }

    void imageFolderAutoGridAndToggle()
    {
        QmlScene s;
        QVERIFY(s.load(makeScene("mode: \"open\"", kDefaultBreadcrumbs, R"QML(
        entries: [
            { name: "dawn.png", path: "/home/user/Pictures/dawn.png", isDir: false, isImage: true, selectable: true },
            { name: "dusk.jpg", path: "/home/user/Pictures/dusk.jpg", isDir: false, isImage: true, selectable: true },
            { name: "stars.webp", path: "/home/user/Pictures/stars.webp", isDir: false, isImage: true, selectable: true },
            { name: "moon.png", path: "/home/user/Pictures/moon.png", isDir: false, isImage: true, selectable: true }
        ]
)QML")));
        s.settle();

        QQuickItem* picker = s.item(QStringLiteral("picker"));
        QQuickItem* gridView = s.item(QStringLiteral("gridView"));
        QQuickItem* listView = s.item(QStringLiteral("listView"));
        QQuickItem* toggleBtn = s.item(QStringLiteral("viewModeButton"));
        QQuickItem* accept = s.item(QStringLiteral("acceptButton"));
        QVERIFY(picker && gridView && listView && toggleBtn && accept);

        // Auto-grid activates for an image folder with 4 columns.
        QCOMPARE(picker->property("effectiveViewMode").toString(), QStringLiteral("grid"));
        QVERIFY(gridView->isVisible());
        QVERIFY(!listView->isVisible());
        QCOMPARE(gridView->property("cellWidth").toReal(), std::floor(gridView->width() / 4.0));

        // Selecting a tile and accepting emits fileSelected.
        QQuickItem* tile0 = s.item(QStringLiteral("entryTile_0"));
        QVERIFY(tile0);
        s.click(tile0);
        s.click(accept);
        QCOMPARE(s.value("selectedFiles").toStringList(), QStringList{QStringLiteral("/home/user/Pictures/dawn.png")});

        // Toggling switches to list view and back to grid view.
        s.click(toggleBtn);
        s.settle();
        QCOMPARE(picker->property("effectiveViewMode").toString(), QStringLiteral("list"));
        QVERIFY(listView->isVisible());
        QVERIFY(!gridView->isVisible());

        s.click(toggleBtn);
        s.settle();
        QCOMPARE(picker->property("effectiveViewMode").toString(), QStringLiteral("grid"));
        QVERIFY(gridView->isVisible());
    }

    void searchFilterBreadcrumbAndPlaceSignals()
    {
        QmlScene s;
        QVERIFY(s.load(makeScene("mode: \"open\"")));
        s.settle();

        QQuickItem* picker = s.item(QStringLiteral("picker"));
        QQuickItem* searchField = s.item(QStringLiteral("searchField"));
        QQuickItem* listView = s.item(QStringLiteral("listView"));
        QQuickItem* filterBtn = s.item(QStringLiteral("filterButton"));
        QQuickItem* crumb0 = s.item(QStringLiteral("breadcrumb_0"));
        QQuickItem* placesList = s.item(QStringLiteral("placesList"));
        QVERIFY(picker && searchField && listView && filterBtn && crumb0 && placesList);

        // Search emits searchChanged and filters rows.
        s.click(searchField);
        typeText(s.window(), QStringLiteral("notes"));
        s.settle();
        QCOMPARE(picker->property("searchQuery").toString(), QStringLiteral("notes"));
        const QStringList queries = s.value("searchQueries").toStringList();
        QVERIFY(!queries.isEmpty());
        QCOMPARE(queries.last(), QStringLiteral("notes"));
        QCOMPARE(listView->property("count").toInt(), 1);

        // Escape in non-empty search field clears search without canceling the picker.
        s.key(Qt::Key_Escape);
        s.settle();
        QCOMPARE(picker->property("searchQuery").toString(), QString());
        QCOMPARE(s.value("cancelCount").toInt(), 0);
        QCOMPARE(listView->property("count").toInt(), 4);

        // Filter dropdown opens ListPopup and emits filterChanged.
        s.click(filterBtn);
        QTRY_COMPARE(s.openPopups().size(), 1);
        const QList<QObject*> popups = s.openPopups();
        const QList<QQuickItem*> filterRows = QmlScene::rows(popups.first());
        QCOMPARE(filterRows.size(), 2);
        s.click(filterRows.at(1));
        QCOMPARE(s.value("filterCount").toInt(), 1);
        QCOMPARE(s.value("lastFilter").toInt(), 1);
        QCOMPARE(picker->property("activeFilterIndex").toInt(), 1);

        // Clicking a breadcrumb emits navigateRequested.
        s.click(crumb0);
        QCOMPARE(s.value("navigatedPaths").toStringList(), QStringList{QStringLiteral("/home/user")});

        // Clicking a place in the sidebar emits navigateRequested with its path.
        QQuickItem* picturesPlace = findButtonWithText(placesList, QStringLiteral("<b>Pictures</b>"));
        QVERIFY(picturesPlace);
        s.click(picturesPlace);
        QCOMPARE(s.value("navigatedPaths").toStringList(),
                 (QStringList{QStringLiteral("/home/user"), QStringLiteral("/home/user/Pictures")}));

        // Navigating to a non-place folder clears the active highlight pill in NavList.
        QVERIFY(placesList->property("currentItem").value<QQuickItem*>() != nullptr);
        picker->setProperty("currentPath", QStringLiteral("/home/user/Documents/Projects"));
        s.settle();
        QVERIFY(placesList->property("currentItem").value<QQuickItem*>() == nullptr);
    }

    void newFolderCreationAndValidation()
    {
        QmlScene s;
        QVERIFY(s.load(makeScene("mode: \"save\"")));
        s.settle();

        QQuickItem* newBtn = s.item(QStringLiteral("newFolderButton"));
        QQuickItem* newBar = s.item(QStringLiteral("newFolderBar"));
        QQuickItem* newField = s.item(QStringLiteral("newFolderField"));
        QVERIFY(newBtn && newBar && newField);

        QVERIFY(newBtn->isVisible());
        QVERIFY(!newBar->isVisible());

        s.click(newBtn);
        s.settle();
        QVERIFY(newBar->isVisible());

        // Path separators are rejected with an inline error.
        typeText(s.window(), QStringLiteral("bad/name"));
        s.key(Qt::Key_Return);
        QVERIFY(newBar->isVisible());
        QVERIFY(!newField->property("errorText").toString().isEmpty());
        QVERIFY(s.value("createdFolders").toStringList().isEmpty());

        // Editing the field clears errorText, and pressing Return emits newFolderRequested.
        s.key(Qt::Key_A, Qt::ControlModifier);
        typeText(s.window(), QStringLiteral("Archive"));
        QCOMPARE(newField->property("errorText").toString(), QString());
        s.key(Qt::Key_Return);
        QVERIFY(!newBar->isVisible());
        QCOMPARE(s.value("createdFolders").toStringList(), QStringList{QStringLiteral("Archive")});

        // Pressing Escape in the new-folder bar closes it without canceling the picker.
        s.click(newBtn);
        s.settle();
        QVERIFY(newBar->isVisible());
        s.key(Qt::Key_Escape);
        QVERIFY(!newBar->isVisible());
        QCOMPARE(s.value("cancelCount").toInt(), 0);
    }

    void keyboardNavigationAndEscapeCancel()
    {
        QmlScene s;
        QVERIFY(s.load(makeScene("mode: \"open\"")));
        s.settle();

        QQuickItem* listView = s.item(QStringLiteral("listView"));
        QQuickItem* cancelBtn = s.item(QStringLiteral("cancelButton"));
        QVERIFY(listView && cancelBtn);

        // Focus list view, move down to report.pdf, select with Space, accept with Return.
        listView->forceActiveFocus();
        s.key(Qt::Key_Down);
        s.key(Qt::Key_Space);
        s.key(Qt::Key_Return);
        QCOMPARE(s.value("selectedFiles").toStringList(),
                 QStringList{QStringLiteral("/home/user/Documents/report.pdf")});

        // Alt+Up from focused listView bubbles to root and navigates to parent breadcrumb.
        s.key(Qt::Key_Up, Qt::AltModifier);
        QCOMPARE(s.value("navigatedPaths").toStringList(), QStringList{QStringLiteral("/home/user")});

        // Backspace also navigates up to parent breadcrumb.
        s.key(Qt::Key_Backspace);
        QCOMPARE(s.value("navigatedPaths").toStringList(),
                 (QStringList{QStringLiteral("/home/user"), QStringLiteral("/home/user")}));

        // Escape cancels the picker.
        s.key(Qt::Key_Escape);
        QCOMPARE(s.value("cancelCount").toInt(), 1);

        // Clicking Cancel also cancels.
        s.click(cancelBtn);
        QCOMPARE(s.value("cancelCount").toInt(), 2);
    }

    void plainTextForUntrustedLabels()
    {
        QmlScene s;
        QVERIFY(s.load(makeScene("mode: \"open\"\ntitle: \"<b>Open</b>\"",
                                 R"QML(
        breadcrumbs: [{ name: "<i>Home</i>", path: "/home/user" }]
)QML",
                                 R"QML(
        entries: [
            { name: "<b>malicious.txt</b>", path: "/home/user/<b>malicious.txt</b>", isDir: false, selectable: true }
        ]
)QML",
                                 R"QML(
        places: [
            { heading: true, text: "<u>Places</u>" },
            { id: "pics", text: "<b>Pictures</b>", icon: "image", path: "/home/user/Pictures" }
        ]
)QML")));
        s.settle();

        QQuickItem* picker = s.item(QStringLiteral("picker"));
        QVERIFY(picker);

        // Every visible Text item rendering untrusted labels must use Text.PlainText (0).
        int checked = 0;
        for (QQuickItem* item : QmlScene::descendants(picker)) {
            if (!item->isVisible() || !item->inherits("QQuickText")) {
                continue;
            }
            const QString text = item->property("text").toString();
            if (text.contains(QLatin1Char('<'))) {
                QCOMPARE(item->property("textFormat").toInt(), static_cast<int>(Qt::PlainText));
                checked++;
            }
        }
        // Title, breadcrumb, place heading, place label, entry row, and search placeholder.
        QCOMPARE(checked, 6);
    }

    void breadcrumbUpdatesAndModalTeardownEmitNoWarnings()
    {
        // QmlScene::load enables QTest::failOnWarning for any *.qml:<line> warning.
        // Changing breadcrumbs and tearing down the modal through a Loader must not
        // evaluate null parent anchors on Repeater delegates.
        QmlScene s;
        QVERIFY(s.load(R"QML(
import QtQuick
import Phosphor.Design

Window {
    id: win

    width: 820
    height: 560

    property bool modalOpen: true
    property var crumbs: [
        { name: "Home", path: "/home/user" },
        { name: "Documents", path: "/home/user/Documents" },
        { name: "Reports", path: "/home/user/Documents/Reports" }
    ]

    Loader {
        id: modalLoader

        anchors.fill: parent
        active: win.modalOpen

        sourceComponent: FilePicker {
            objectName: "picker"
            anchors.centerIn: parent
            mode: "open"
            places: [
                { heading: true, text: "Places" },
                { id: "home", text: "Home", icon: "home", path: "/home/user" }
            ]
            breadcrumbs: win.crumbs
            entries: [
                { name: "report.pdf", path: "/home/user/Documents/Reports/report.pdf", isDir: false, selectable: true }
            ]
        }
    }
}
)QML"));
        s.settle();
        QVERIFY(s.item(QStringLiteral("picker")));
        QVERIFY(s.item(QStringLiteral("breadcrumb_2")));

        // Shrink and clear breadcrumbs so Repeater detaches and destroys delegates.
        s.root()->setProperty("crumbs",
                              QVariantList{QVariantMap{{QStringLiteral("name"), QStringLiteral("Home")},
                                                       {QStringLiteral("path"), QStringLiteral("/home/user")}}});
        s.settle();
        QVERIFY(s.item(QStringLiteral("breadcrumb_0")));
        QVERIFY(!s.item(QStringLiteral("breadcrumb_1")));

        s.root()->setProperty("crumbs", QVariantList{});
        s.settle();
        QVERIFY(!s.item(QStringLiteral("breadcrumb_0")));

        // Repopulate breadcrumbs, then tear down the entire modal.
        s.root()->setProperty("crumbs",
                              QVariantList{QVariantMap{{QStringLiteral("name"), QStringLiteral("Home")},
                                                       {QStringLiteral("path"), QStringLiteral("/home/user")}},
                                           QVariantMap{{QStringLiteral("name"), QStringLiteral("Docs")},
                                                       {QStringLiteral("path"), QStringLiteral("/home/user/Docs")}}});
        s.settle();
        QVERIFY(s.item(QStringLiteral("breadcrumb_1")));

        s.root()->setProperty("modalOpen", false);
        QTRY_VERIFY(!s.item(QStringLiteral("picker")));
        s.settle();
    }
};

QTEST_MAIN(TestFilePicker)
#include "test_file_picker.moc"
