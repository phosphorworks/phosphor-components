// SPDX-FileCopyrightText: 2026 Phosphor Works Team
// SPDX-License-Identifier: LGPL-2.1-or-later

// A component shows the text of its caller as plain text. Such a text is often
// user data or the data of a pack, for example the name of a layout, the file
// name of an image or a shader error log, and can contain "<" and "&". A label
// of "<b>x</b>" shows those 8 characters and not a bold "x".

#include "QmlScene.h"

#include <QFontMetricsF>
#include <QtQml/QQmlExtensionPlugin>

Q_IMPORT_QML_PLUGIN(Phosphor_ComponentsPlugin)
Q_IMPORT_QML_PLUGIN(org_phosphor_animationPlugin)

namespace {

const QString kMarkup = QStringLiteral("<b>x</b>");

// The number of texts at `top` and below it that show `markup`, or -1 when a
// text shows it as markup.
int plainTexts(QQuickItem* top, const QString& markup = kMarkup)
{
    int shown = 0;
    for (QQuickItem* item : QList<QQuickItem*>{top} + QmlScene::descendants(top)) {
        if (!item->inherits("QQuickText") || item->property("text").toString() != markup) {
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
        // The name of a group, of a parameter, its description and the label
        // of a check box.
        QTest::newRow("ParameterEditor") << QByteArray(R"(ParameterEditor {
            width: 900
            parameters: [
                { id: "a", name: "<b>x</b>", type: "float", min: 0, max: 1, default: 0.5,
                  description: "<b>x</b>", group: "<b>x</b>" },
                { id: "b", name: "b", type: "bool", default: true, description: "<b>x</b>", group: "<b>x</b>" }
            ]
            currentValues: ({})
        })") << 4;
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

    // The button of an image parameter shows the file name of the image. A
    // file name has no "/", so the label is "<i>x".
    void imageFileName()
    {
        QmlScene s;
        QVERIFY(s.load(R"(
import QtQuick
import Phosphor.Components

Window {
    width: 1000
    height: 800

    ParameterEditor {
        objectName: "editor"
        width: 900
        enableGroups: false
        parameters: [{ id: "c", name: "c", type: "image", default: "/pictures/<i>x" }]
        currentValues: ({})
    }
}
)"));
        s.settle();
        QCOMPARE(plainTexts(s.item(QStringLiteral("editor")), QStringLiteral("<i>x")), 1);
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
};

QTEST_MAIN(TestComponentsPlainText)
#include "test_components_plain_text.moc"
