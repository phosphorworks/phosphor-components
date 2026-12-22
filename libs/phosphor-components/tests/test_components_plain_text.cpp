// SPDX-FileCopyrightText: 2026 Phosphor Works Team
// SPDX-License-Identifier: LGPL-2.1-or-later

// A component shows the text of its caller as plain text. Such a text is often
// user data or the data of a pack, for example the name of a layout or a
// shader error log, and can contain "<" and "&". A label
// of "<b>x</b>" shows those 8 characters and not a bold "x".

#include "QmlScene.h"

#include <QFontMetricsF>
#include <QtQml/QQmlExtensionPlugin>

Q_IMPORT_QML_PLUGIN(Phosphor_ComponentsPlugin)
Q_IMPORT_QML_PLUGIN(Phosphor_DesignPlugin)
Q_IMPORT_QML_PLUGIN(org_phosphor_animationPlugin)

namespace {

const QString kMarkup = QStringLiteral("<b>x</b>");

// The number of visible texts at `top` and below it that show `markup`, or -1
// when such a text shows it as markup. A hidden control of the host style,
// such as the check box of a row that is not a bool, does not count.
int plainTexts(QQuickItem* top, const QString& markup = kMarkup)
{
    int shown = 0;
    for (QQuickItem* item : QList<QQuickItem*>{top} + QmlScene::descendants(top)) {
        if (!item->isVisible() || !item->inherits("QQuickText") || item->property("text").toString() != markup) {
            continue;
        }
        if (item->property("truncated").toBool()) {
            qWarning("the scene is too narrow for the text");
            return -1;
        }
        const QFontMetricsF metrics(item->property("font").value<QFont>());
        const qreal plain = metrics.horizontalAdvance(markup);
        // As markup, the text is a bold "x", which is far narrower.
        if (item->property("contentWidth").toReal() < plain * 0.9) {
            qWarning().noquote() << markup << "is" << plain << "wide as plain text, but shows"
                                 << item->property("contentWidth").toReal();
            return -1;
        }
        ++shown;
    }
    return shown;
}

} // namespace

class TestComponentsPlainText : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void showsMarkupAsText_data()
    {
        QTest::addColumn<QByteArray>("component");
        QTest::addColumn<int>("labels");

        QTest::newRow("DecorationPreviewCard")
            << QByteArray(R"(DecorationPreviewCard { width: 400; height: 300; title: "<b>x</b>" })") << 1;
        QTest::newRow("LayoutCard") << QByteArray(R"(LayoutCard {
            width: 300
            previewWidth: 200
            previewHeight: 120
            layoutData: ({ displayName: "<b>x</b>", zones: [] })
        })") << 1;
        QTest::newRow("ShaderErrorBanner")
            << QByteArray(R"(ShaderErrorBanner { width: 500; height: 300; errorLog: "<b>x</b>" })") << 1;
        QTest::newRow("StripEmptyState") << QByteArray(
            R"(StripEmptyState { width: 400; height: 200; caption: "<b>x</b>" })")
                                         << 1;
        QTest::newRow("ShaderPreviewPlaceholder")
            << QByteArray(R"(ShaderPreviewPlaceholder { width: 400; height: 200; text: "<b>x</b>" })") << 1;
        // The name of a group, the name of a parameter in the layout that
        // shows, and its description.
        QTest::newRow("ParameterEditor") << QByteArray(R"(ParameterEditor {
            width: 900
            parameters: [
                { id: "a", name: "<b>x</b>", type: "float", min: 0, max: 1, default: 0.5,
                  description: "<b>x</b>", group: "<b>x</b>" }
            ]
            currentValues: ({})
        })") << 2;
        QTest::newRow("LayoutThumbnail") << QByteArray(R"(LayoutThumbnail {
            layout: ({ displayName: "<b>x</b>", zones: [] })
        })") << 1;
        QTest::newRow("LayoutPicker") << QByteArray(R"(LayoutPicker {
            width: 300
            currentLayoutId: "a"
            layouts: [{ id: "a", name: "<b>x</b>", zones: [] }]
        })") << 1;
        QTest::newRow("DisplayMap") << QByteArray(R"(DisplayMap {
            width: 700
            allLabel: "<b>x</b>"
            screens: [{ name: "<b>x</b>", x: 0, y: 0, width: 1920, height: 1080 }]
        })") << 2;
        QTest::newRow("CurveEditorPanel") << QByteArray(R"(CurveEditorPanel {
            width: 500
            title: "<b>x</b>"
        })") << 1;
        QTest::newRow("PackPreview-decoration") << QByteArray(R"(PackPreview {
            width: 400
            height: 240
            previewKind: "decoration"
            cardTitle: "<b>x</b>"
        })") << 1;
        QTest::newRow("PackPreview-error") << QByteArray(R"(PackPreview {
            width: 400
            height: 240
            errorText: "<b>x</b>"
        })") << 1;
        QTest::newRow("PackPreview-placeholder") << QByteArray(R"(PackPreview {
            width: 400
            height: 240
            active: false
            placeholderText: "<b>x</b>"
        })") << 1;
        QTest::newRow("AlgorithmPreviewCard") << QByteArray(R"(AlgorithmPreviewCard {
            width: 340
            title: "<b>x</b>"
            description: "<b>x</b>"
            captionText: "<b>x</b>"
            zones: []
        })") << 3;
        QTest::newRow("ProfileDiffView") << QByteArray(R"(ProfileDiffView {
            width: 700
            rows: [{ section: "<b>x</b>", label: "<b>x</b>", oldValue: "<b>x</b>", newValue: "<b>x</b>" }]
        })") << 4;
        QTest::newRow("ProfileDiffView-empty") << QByteArray(R"(ProfileDiffView {
            width: 500
            rows: []
            emptyText: "<b>x</b>"
        })") << 1;
    }

    void showsMarkupAsText()
    {
        QFETCH(QByteArray, component);
        QFETCH(int, labels);

        QmlScene s;
        QVERIFY(s.load(QByteArray(R"(
import QtQuick
import Phosphor.Components

Window {
    width: 1000
    height: 800

    Item {
        objectName: "host"
        anchors.fill: parent

)") + component + QByteArray(R"(
    }
}
)")));
        s.settle();
        const int shown = plainTexts(s.item(QStringLiteral("host")));
        QVERIFY2(shown >= labels, qPrintable(QStringLiteral("%1 texts show the label, not %2").arg(shown).arg(labels)));
    }

    // The items of the menu of a CategoryMenuButton.
    void categoryMenu()
    {
        QmlScene s;
        QVERIFY(s.load(R"(
import QtQuick
import Phosphor.Components

Window {
    width: 600
    height: 600

    CategoryMenuButton {
        objectName: "picker"
        width: 300
        items: [{ id: "a", name: "<b>x</b>" }, { id: "b", name: "<b>x</b>" }]
    }
}
)"));
        QQuickItem* picker = s.item(QStringLiteral("picker"));
        QVERIFY(picker);
        // The menu makes its items before it adds them, as it always did.
        QTest::ignoreMessage(QtWarningMsg, QRegularExpression(QStringLiteral("not placed in the graphics scene")));
        QTest::ignoreMessage(QtWarningMsg, QRegularExpression(QStringLiteral("not placed in the graphics scene")));
        s.click(picker);
        QTRY_VERIFY(!s.openPopups().isEmpty());
        s.settle();
        int shown = 0;
        for (QObject* popup : s.openPopups()) {
            auto* content = popup->property("contentItem").value<QQuickItem*>();
            QVERIFY(content);
            const int texts = plainTexts(content);
            QVERIFY(texts >= 0);
            shown += texts;
        }
        QCOMPARE(shown, 2);
    }

    // The popup rows and category headers of a LayoutPicker.
    void layoutPickerPopup()
    {
        QmlScene s;
        QVERIFY(s.load(R"(
import QtQuick
import Phosphor.Components

Window {
    width: 600
    height: 600

    LayoutPicker {
        objectName: "picker"
        width: 300
        showNoneOption: false
        categoryLabels: ({ "0": "<b>x</b>" })
        layouts: [
            { id: "a", name: "<b>x</b>", category: 0, zones: [] },
            { id: "b", name: "<b>x</b>", category: 0, zones: [] }
        ]
    }
}
)"));
        QQuickItem* trigger = s.item(QStringLiteral("layoutPickerTrigger"));
        QVERIFY(trigger);
        s.click(trigger);
        QTRY_VERIFY(!s.openPopups().isEmpty());
        s.settle();
        int shown = 0;
        for (QObject* popup : s.openPopups()) {
            auto* content = popup->property("contentItem").value<QQuickItem*>();
            QVERIFY(content);
            const int texts = plainTexts(content);
            QVERIFY(texts >= 0);
            shown += texts;
        }
        QCOMPARE(shown, 3);
    }
};

QTEST_MAIN(TestComponentsPlainText)
#include "test_components_plain_text.moc"
