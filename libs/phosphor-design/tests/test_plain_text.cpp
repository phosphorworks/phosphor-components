// SPDX-FileCopyrightText: 2026 Phosphor Works Team
// SPDX-License-Identifier: LGPL-2.1-or-later

// A component shows the text of its caller as plain text. Such a text is often
// user data, for example the name of a folder or the title of a window, and
// can contain "<" and "&". A label of "<b>x</b>" shows those 8 characters and
// not a bold "x".

#include "QmlScene.h"

#include <QFont>
#include <QFontMetricsF>
#include <QtQml/QQmlExtensionPlugin>

Q_IMPORT_QML_PLUGIN(Phosphor_DesignPlugin)

namespace {

const QString kMarkup = QStringLiteral("<b>x</b>");
// The label as a button shows it: StyledText with the markup escaped, so that
// the button can underline its mnemonic.
const QString kEscaped = QStringLiteral("&lt;b&gt;x&lt;/b&gt;");

} // namespace

class TestPlainText : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void showsEachHyphen_data()
    {
        QTest::addColumn<QByteArray>("component");
        QTest::addColumn<int>("labels");

        QTest::newRow("DialogCard") << QByteArray(R"(DialogCard { width: 400; title: "--"; text: "--" })") << 2;
        QTest::newRow("FileConflict") << QByteArray(
            R"(FileConflict { width: 400; files: [{ place: "--", size: "1 B", time: "now" }] })")
                                      << 1;
        QTest::newRow("ListRow") << QByteArray(R"(ListRow { width: 400; text: "--"; value: "--" })") << 2;
        QTest::newRow("NotificationCard")
            << QByteArray(R"(NotificationCard { width: 400; title: "--"; body: "--"; time: "now" })") << 2;
        QTest::newRow("WindowThumb") << QByteArray(R"(WindowThumb { width: 300; text: "--" })") << 1;
        QTest::newRow("WindowFrame") << QByteArray(R"(WindowFrame { width: 400; height: 200; title: "--" })") << 1;
        QTest::newRow("WindowTab") << QByteArray(R"(WindowTab { text: "--" })") << 1;
        QTest::newRow("TaskRow") << QByteArray(R"(TaskRow { width: 500; text: "--" })") << 1;
        QTest::newRow("ConfigFilesList") << QByteArray(R"(ConfigFilesList {
            width: 560
            files: [{ ownerId: "a", ownerName: "b", filePath: "--", error: "", hasError: false, canOpen: false }]
        })") << 1;
        QTest::newRow("PathList") << QByteArray(R"(PathList { width: 400; model: [{ path: "--", target: "--" }] })")
                                  << 2;
        QTest::newRow("PathBar") << QByteArray(R"(PathBar { width: 500; parts: ["--"]; text: "--" })") << 2;
        // The list and the text that measures it.
        QTest::newRow("ListPopup") << QByteArray(R"(ListPopup { visible: true; model: ["--"] })") << 2;
        QTest::newRow("ShortcutTable") << QByteArray(R"(ShortcutTable {
            width: 560
            model: [{ text: "a", sequence: "Meta+K", subject: "b", source: "", command: "--", expanded: true }]
        })") << 1;
        // The name of the folder and the one of the file.
        for (const char* const mode : {"list", "grid"}) {
            QTest::addRow("FilePicker, %s", mode) << QByteArray(R"(FilePicker {
                viewMode: ")")
                                                         .append(mode)
                                                         .append(R"("
                breadcrumbs: [{ name: "--", path: "/a" }]
                entries: [{ name: "--", path: "/a/b", isDir: false, size: "1 B", selectable: true }]
            })") << 2;
        }
        QTest::newRow("FilePicker, save") << QByteArray(R"(FilePicker {
            mode: "saveFiles"
            saveFiles: ["--"]
        })") << 1;
    }

    // The ligature of the font shows "--" as one dash, and a command or a name then looks wrong.
    void showsEachHyphen()
    {
        QFETCH(QByteArray, component);
        QFETCH(int, labels);

        QmlScene s;
        QVERIFY(s.load(QByteArray(R"(
import QtQuick
import Phosphor.Design

Window {
    width: 600
    height: 400

    Item {
        objectName: "host"
        anchors.fill: parent

)") + component + QByteArray(R"(
    }
}
)")));
        s.settle();

        int shown = 0;
        for (QQuickItem* item : QmlScene::descendants(s.window()->contentItem())) {
            if ((!item->inherits("QQuickText") && !item->inherits("QQuickTextInput"))
                || item->property("text").toString() != QLatin1String("--")) {
                continue;
            }
            const QFont font = item->property("font").value<QFont>();
            QVERIFY2(font.isFeatureSet("liga") && font.featureValue("liga") == 0, item->metaObject()->className());
            if (font.family().contains(QLatin1String("Mono"))) {
                // Here the dash is as wide as two hyphens, so the width tells nothing.
                QVERIFY2(font.isFeatureSet("calt") && font.featureValue("calt") == 0, item->metaObject()->className());
            } else {
                const qreal two = item->property("contentWidth").toReal();
                item->setProperty("text", QStringLiteral("-"));
                const qreal one = item->property("contentWidth").toReal();
                QVERIFY(one > 0);
                QVERIFY2(two > 1.8 * one, qPrintable(QStringLiteral("%1 for two, %2 for one").arg(two).arg(one)));
            }
            ++shown;
        }
        // A component can also hold a hidden text.
        QVERIFY2(shown >= labels,
                 qPrintable(QStringLiteral("%1 texts show the hyphens, not %2").arg(shown).arg(labels)));
    }

    void showsMarkupAsText_data()
    {
        QTest::addColumn<QByteArray>("component");
        QTest::addColumn<int>("labels");

        QTest::newRow("Segmented") << QByteArray(R"(Segmented {
            options: [{ value: "a", text: "<b>x</b>" }, { value: "b", text: "<b>x</b>" }]
            value: "a"
        })") << 2;
        QTest::newRow("ListRow") << QByteArray(R"(ListRow { width: 400; text: "<b>x</b>"; value: "<b>x</b>" })") << 2;
        QTest::newRow("SettingRow") << QByteArray(R"(SettingRow { width: 400; text: "<b>x</b>" })") << 1;
        QTest::newRow("PanelHeader") << QByteArray(R"(PanelHeader { width: 400; text: "<b>x</b>" })") << 1;
        QTest::newRow("ExpandRow") << QByteArray(R"(ExpandRow { width: 400; text: "<b>x</b>" })") << 1;
        QTest::newRow("Tile") << QByteArray(R"(Tile { width: 300; text: "<b>x</b>" })") << 1;
        QTest::newRow("Keycap") << QByteArray(R"(Keycap { text: "<b>x</b>" })") << 1;
        QTest::newRow("Toast") << QByteArray(R"(Toast { width: 400; text: "<b>x</b>"; shown: true })") << 1;
        QTest::newRow("EmptyState") << QByteArray(R"(EmptyState { width: 400; height: 200; text: "<b>x</b>" })") << 1;
        QTest::newRow("WindowFrame") << QByteArray(R"(WindowFrame { width: 400; height: 200; title: "<b>x</b>" })")
                                     << 1;
        QTest::newRow("ZoneFrame") << QByteArray(
            R"(ZoneFrame { width: 400; height: 200; label: "<b>x</b>"; text: "<b>x</b>" })")
                                   << 2;
        QTest::newRow("Stepper") << QByteArray(R"(Stepper { width: 400; steps: ["<b>x</b>"] })") << 1;
        QTest::newRow("DropZone") << QByteArray(R"(DropZone { width: 400; height: 200; text: "<b>x</b>" })") << 1;
        QTest::newRow("LayoutCard") << QByteArray(R"(LayoutCard { text: "<b>x</b>" })") << 1;
        QTest::newRow("LayoutPreview") << QByteArray(R"(LayoutPreview {
            width: 400
            height: 200
            windows: [{ x: 0, y: 0, w: 1, h: 1, label: "<b>x</b>" }]
        })") << 1;
        QTest::newRow("FileConflict") << QByteArray(
            R"(FileConflict { width: 400; files: [{ place: "<b>x</b>", size: "<b>x</b>", time: "<b>x</b>" }] })")
                                      << 3;
        QTest::newRow("Osd") << QByteArray(R"(Osd { text: "<b>x</b>" })") << 1;
        QTest::newRow("PathList") << QByteArray(R"(PathList { width: 400; more: 2; moreText: "<b>x</b>" })") << 1;
        QTest::newRow("PickerStrip") << QByteArray(R"(PickerStrip {
            width: 400
            model: [{ text: "<b>x</b>" }]
            delegate: Item {}
        })") << 1;
        QTest::newRow("PreviewFrame") << QByteArray(
            R"(PreviewFrame { width: 400; height: 200; status: "error"; text: "<b>x</b>" })")
                                      << 1;
        QTest::newRow("ReleaseNotes") << QByteArray(R"(ReleaseNotes {
            width: 600
            height: 400
            releases: [{ version: "<b>x</b>", date: "2026-01-01", highlights: ["<b>x</b>"],
                         notes: [{ kind: "note", title: "<b>x</b>", paragraphs: ["<b>x</b>"] }] }]
        })") << 4;
        QTest::newRow("ReorderList") << QByteArray(
            R"(ReorderList { width: 400; model: [{ id: "a", text: "<b>x</b>" }] })")
                                     << 1;
        QTest::newRow("ScreenMap") << QByteArray(R"(ScreenMap {
            width: 400
            height: 200
            screens: [{ name: "<b>x</b>", caption: "<b>x</b>", x: 0, y: 0, width: 2560, height: 1440 }]
        })") << 2;
        QTest::newRow("SettingSection") << QByteArray(R"(SettingSection { width: 400; text: "<b>x</b>" })") << 1;
        QTest::newRow("TaskRow") << QByteArray(R"(TaskRow { width: 500; text: "<b>x</b>"; rate: "<b>x</b>" })") << 2;
        QTest::newRow("WindowTab") << QByteArray(R"(WindowTab { text: "<b>x</b>" })") << 1;
        QTest::newRow("BigSlider") << QByteArray(R"(BigSlider { width: 400; label: "<b>x</b>" })") << 1;
        QTest::newRow("NotificationCard")
            << QByteArray(R"(NotificationCard { width: 400; title: "t"; time: "<b>x</b>" })") << 1;
        QTest::newRow("PushButton") << QByteArray(R"(PushButton { text: "<b>x</b>" })") << 1;
        QTest::newRow("SummaryTree") << QByteArray(R"(SummaryTree {
            width: 400
            model: [{ text: "<b>x</b>", pairs: [{ caption: "<b>x</b>", value: "<b>x</b>" }] }]
        })") << 3;
        QTest::newRow("ScreenBar") << QByteArray(R"(ScreenBar {
            screens: [{ id: "dp1", label: "<b>x</b>" }]
            currentScreen: "dp1"
        })") << 1;
        QTest::newRow("SettingColumnsRow") << QByteArray(R"(SettingColumnsRow {
            width: 560
            text: "<b>x</b>"
            description: "<b>x</b>"
            columns: [
                { id: "a", label: "<b>x</b>", modified: false },
                { id: "b", label: "<b>x</b>", modified: false }
            ]
        })") << 4;
        QTest::newRow("ShortcutTable") << QByteArray(R"(ShortcutTable {
            width: 560
            model: [{ text: "<b>x</b>", sequence: "Meta+K", subject: "<b>x</b>", source: "" }]
        })") << 2;
        QTest::newRow("ConfigFilesList") << QByteArray(R"(ConfigFilesList {
            width: 560
            title: "<b>x</b>"
            files: [{ ownerId: "a", ownerName: "<b>x</b>", filePath: "<b>x</b>", error: "<b>x</b>", hasError: true, canOpen: false }]
        })") << 4;
    }

    void showsMarkupAsText()
    {
        QFETCH(QByteArray, component);
        QFETCH(int, labels);

        QmlScene s;
        QVERIFY(s.load(QByteArray(R"(
import QtQuick
import Phosphor.Design

Window {
    width: 600
    height: 400

    Item {
        objectName: "host"
        anchors.fill: parent

)") + component + QByteArray(R"(
    }
}
)")));
        s.settle();

        int shown = 0;
        for (QQuickItem* item : QmlScene::descendants(s.item(QStringLiteral("host")))) {
            if (!item->inherits("QQuickText")
                || (item->property("text").toString() != kMarkup && item->property("text").toString() != kEscaped)) {
                continue;
            }
            // An elided text is narrower than its advance for a reason of its own.
            QVERIFY2(!item->property("truncated").toBool(), "the scene is too narrow for the text");
            const QFontMetricsF metrics(item->property("font").value<QFont>());
            const qreal plain = metrics.horizontalAdvance(kMarkup);
            // As markup, the text is a bold "x", which is far narrower.
            QVERIFY2(item->property("contentWidth").toReal() >= plain * 0.9,
                     qPrintable(QStringLiteral("%1 is %2 wide as plain text, but shows %3")
                                    .arg(kMarkup)
                                    .arg(plain)
                                    .arg(item->property("contentWidth").toReal())));
            ++shown;
        }
        // A component can also hold a hidden text, such as the Chip of a group row.
        QVERIFY2(shown >= labels, qPrintable(QStringLiteral("%1 texts show the label, not %2").arg(shown).arg(labels)));
    }
};

QTEST_MAIN(TestPlainText)
#include "test_plain_text.moc"
