// SPDX-FileCopyrightText: 2026 Phosphor Works Team
// SPDX-License-Identifier: LGPL-2.1-or-later

// A control shows the text of its caller as plain text. Such a text is often
// user data, for example the name of a folder in the options of a ComboBox,
// and can contain "<" and "&". A label of "<b>x</b>" shows those 8 characters
// and not a bold "x".

#include "QmlScene.h"

#include <QFontMetricsF>
#include <QtQml/QQmlExtensionPlugin>

Q_IMPORT_QML_PLUGIN(Phosphor_StylePlugin)
Q_IMPORT_QML_PLUGIN(Phosphor_DesignPlugin)

namespace {

const QString kMarkup = QStringLiteral("<b>x</b>");
// The label as a button or a menu item shows it: StyledText with the markup
// escaped, so that the control can underline its mnemonic.
const QString kEscaped = QStringLiteral("&lt;b&gt;x&lt;/b&gt;");

// The number of texts at `top` and below it that show kMarkup, or -1 when a
// text shows it as markup.
int plainTexts(QQuickItem* top)
{
    int shown = 0;
    for (QQuickItem* item : QList<QQuickItem*>{top} + QmlScene::descendants(top)) {
        if (!item->inherits("QQuickText")
            || (item->property("text").toString() != kMarkup && item->property("text").toString() != kEscaped)) {
            continue;
        }
        if (item->property("truncated").toBool()) {
            qWarning("the scene is too narrow for the text");
            return -1;
        }
        const QFontMetricsF metrics(item->property("font").value<QFont>());
        const qreal plain = metrics.horizontalAdvance(kMarkup);
        // As markup, the text is a bold "x", which is far narrower.
        if (item->property("contentWidth").toReal() < plain * 0.9) {
            qWarning().noquote() << kMarkup << "is" << plain << "wide as plain text, but shows"
                                 << item->property("contentWidth").toReal();
            return -1;
        }
        ++shown;
    }
    return shown;
}

} // namespace

class TestStylePlainText : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void showsMarkupAsText_data()
    {
        QTest::addColumn<QByteArray>("control");
        QTest::addColumn<int>("labels");

        QTest::newRow("CheckBox") << QByteArray(R"(Style.CheckBox { objectName: "control"; text: "<b>x</b>" })") << 1;
        QTest::newRow("RadioButton") << QByteArray(R"(Style.RadioButton { objectName: "control"; text: "<b>x</b>" })")
                                     << 1;
        QTest::newRow("Switch") << QByteArray(R"(Style.Switch { objectName: "control"; text: "<b>x</b>" })") << 1;
        QTest::newRow("ComboBox") << QByteArray(
            R"(Style.ComboBox { objectName: "control"; width: 300; model: ["<b>x</b>"] })")
                                  << 1;
        QTest::newRow("Slider") << QByteArray(
            R"(Style.Slider { objectName: "control"; width: 300; suffix: "<b>x</b>" })")
                                << 1;
        QTest::newRow("Button") << QByteArray(R"(Style.Button { objectName: "control"; text: "<b>x</b>" })") << 1;
        QTest::newRow("ToolButton") << QByteArray(R"(Style.ToolButton { objectName: "control"; text: "<b>x</b>" })")
                                    << 1;
        QTest::newRow("TabButton") << QByteArray(R"(Style.TabButton { objectName: "control"; text: "<b>x</b>" })") << 1;
        QTest::newRow("ItemDelegate") << QByteArray(
            R"(Style.ItemDelegate { objectName: "control"; width: 300; text: "<b>x</b>" })")
                                      << 1;
        QTest::newRow("MenuItem") << QByteArray(
            R"(Style.MenuItem { objectName: "control"; width: 300; text: "<b>x</b>" })")
                                  << 1;
        QTest::newRow("SpinBox") << QByteArray(R"(Style.SpinBox { objectName: "control"; suffix: "<b>x</b>" })") << 1;
    }

    void showsMarkupAsText()
    {
        QFETCH(QByteArray, control);
        QFETCH(int, labels);

        QmlScene s;
        QVERIFY(s.load(QByteArray(R"(
import QtQuick
import Phosphor.Style as Style

Window {
    width: 600
    height: 400

)") + control + QByteArray(R"(
}
)")));
        s.settle();
        QCOMPARE(plainTexts(s.item(QStringLiteral("control"))), labels);
    }

    // A row of a list shows each "&" of its text, because the text is often
    // user data. A button and a menu item underline the mnemonic that "&"
    // marks and show "&&" as "&", as the controls of Qt do.
    void ampersands()
    {
        QmlScene s;
        QVERIFY(s.load(R"(
import QtQuick
import Phosphor.Style as Style

Window {
    width: 600
    height: 400

    Column {
        Style.ItemDelegate { objectName: "row"; width: 300; text: "Tom & Jerry" }
        Style.MenuItem { objectName: "menu"; width: 300; text: "&Save && go" }
        Style.Button { objectName: "button"; text: "&Save && go" }
    }
}
)"));
        s.settle();
        const auto shown = [](QQuickItem* control) {
            for (QQuickItem* item : QmlScene::descendants(control)) {
                if (item->inherits("QQuickText") && item->isVisible()) {
                    return item->property("text").toString();
                }
            }
            return QString();
        };
        QCOMPARE(shown(s.item(QStringLiteral("row"))), QStringLiteral("Tom & Jerry"));
        QCOMPARE(shown(s.item(QStringLiteral("menu"))), QStringLiteral("<u>S</u>ave &amp; go"));
        QCOMPARE(shown(s.item(QStringLiteral("button"))), QStringLiteral("<u>S</u>ave &amp; go"));
    }

    // The options in the list of a ComboBox, and the text of a ToolTip and of
    // a Dialog.
    void popups()
    {
        QmlScene s;
        QVERIFY(s.load(R"(
import QtQuick
import Phosphor.Style as Style

Window {
    width: 600
    height: 400

    Style.ComboBox {
        objectName: "combo"
        width: 300
        model: ["<b>x</b>", "<b>x</b>"]
    }

    Style.ToolTip {
        objectName: "tip"
        text: "<b>x</b>"
    }

    Style.Dialog {
        objectName: "dialog"
        width: 300
        title: "<b>x</b>"
    }
}
)"));
        QObject* combo = s.item(QStringLiteral("combo"));
        QVERIFY(combo);
        auto* list = combo->property("popup").value<QObject*>();
        QVERIFY(list);
        QMetaObject::invokeMethod(list, "open");
        QTRY_VERIFY(list->property("opened").toBool());
        s.settle();
        // The two options in the list.
        auto* listContent = list->property("contentItem").value<QQuickItem*>();
        QVERIFY(listContent);
        QCOMPARE(plainTexts(listContent), 2);

        QObject* tip = s.root()->findChild<QObject*>(QStringLiteral("tip"));
        QVERIFY(tip);
        QMetaObject::invokeMethod(tip, "open");
        QTRY_VERIFY(tip->property("opened").toBool());
        QCOMPARE(plainTexts(tip->property("contentItem").value<QQuickItem*>()), 1);

        QObject* dialog = s.root()->findChild<QObject*>(QStringLiteral("dialog"));
        QVERIFY(dialog);
        QMetaObject::invokeMethod(dialog, "open");
        QTRY_VERIFY(dialog->property("opened").toBool());
        auto* header = dialog->property("header").value<QQuickItem*>();
        QVERIFY(header);
        QCOMPARE(plainTexts(header), 1);
    }
};

QTEST_MAIN(TestStylePlainText)
#include "test_style_plain_text.moc"
