// SPDX-FileCopyrightText: 2026 Phosphor Works Team
// SPDX-License-Identifier: LGPL-2.1-or-later

// A component shows the text of its caller as plain text. Such a text is often
// user data, for example the name of a folder or the title of a window, and
// can contain "<" and "&". A label of "<b>x</b>" shows those 8 characters and
// not a bold "x".

#include "QmlScene.h"

#include <QFontMetricsF>
#include <QtQml/QQmlExtensionPlugin>

Q_IMPORT_QML_PLUGIN(Phosphor_DesignPlugin)

namespace {

const QString kMarkup = QStringLiteral("<b>x</b>");

} // namespace

class TestPlainText : public QObject
{
    Q_OBJECT

private Q_SLOTS:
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
        QTest::newRow("SummaryTree") << QByteArray(R"(SummaryTree {
            width: 400
            model: [{ text: "<b>x</b>", pairs: [{ caption: "<b>x</b>", value: "<b>x</b>" }] }]
        })") << 4; // the hidden Chip of a group row too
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
            if (!item->inherits("QQuickText") || item->property("text").toString() != kMarkup) {
                continue;
            }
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
        QCOMPARE(shown, labels);
    }
};

QTEST_MAIN(TestPlainText)
#include "test_plain_text.moc"
