// SPDX-FileCopyrightText: 2026 Phosphor Works Team
// SPDX-License-Identifier: LGPL-2.1-or-later

// The name of the app beside the heading of a SettingSection: it has room in a
// section that shows later, and it is not there with no source.

#include "QmlScene.h"

#include <QtQml/QQmlExtensionPlugin>

Q_IMPORT_QML_PLUGIN(Phosphor_DesignPlugin)

namespace {
const QByteArray scene = R"QML(
import QtQuick
import Phosphor.Design

Window {
    id: window

    width: 700
    height: 400

    property bool ready: false
    property string source: "Phosphor"
    property var names: []

    Column {
        width: 640

        SettingSection {
            objectName: "later"
            visible: window.ready
            text: "Later"
            source: window.source
        }

        Repeater {
            model: window.names

            SettingSection {
                required property string modelData

                objectName: modelData
                width: 600
                text: modelData
                source: window.source
            }
        }
    }
}
)QML";

// The text with the name of the app, or null when the user does not see it.
QQuickItem* origin(QQuickItem* section, const QString& text)
{
    for (QQuickItem* item : QmlScene::withProperty(section, "elide")) {
        if (item->property("text").toString() == text) {
            return item;
        }
    }
    return nullptr;
}
} // namespace

class TestSettingSection : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    // QmlScene fails the test on a warning, for example a binding loop.
    void showsTheAppInASectionThatShowsLater()
    {
        QmlScene s;
        QVERIFY(s.load(scene));
        QVERIFY(s.root()->setProperty("ready", true));
        QVERIFY(s.root()->setProperty("names", QStringList{QStringLiteral("First"), QStringLiteral("Second")}));
        s.settle();
        for (const char* const name : {"later", "First", "Second"}) {
            QQuickItem* const section = s.item(QLatin1String(name));
            QVERIFY2(section, name);
            QQuickItem* const text = origin(section, QStringLiteral("From Phosphor"));
            QVERIFY2(text, name);
            QVERIFY2(text->width() >= text->implicitWidth(), name);
            QVERIFY2(text->width() > 0, name);
        }
    }

    // The name goes away with the source.
    void hasNoAppWithNoSource()
    {
        QmlScene s;
        QVERIFY(s.load(scene));
        QVERIFY(s.root()->setProperty("ready", true));
        s.settle();
        QQuickItem* const section = s.item(QStringLiteral("later"));
        QVERIFY(section);
        QVERIFY(origin(section, QStringLiteral("From Phosphor")));
        QVERIFY(s.root()->setProperty("source", QString()));
        s.settle();
        QCOMPARE(origin(section, QStringLiteral("From ")), nullptr);
    }
};

QTEST_MAIN(TestSettingSection)

#include "test_setting_section.moc"
