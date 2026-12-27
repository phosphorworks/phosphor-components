// SPDX-FileCopyrightText: 2026 Phosphor Works Team
// SPDX-License-Identifier: LGPL-2.1-or-later

// Metrics.textScale: each text size and each line height follows it at once,
// each component shows it once, and the text has room in the controls, whose
// heights do not change.

#include "QmlScene.h"

#include <QFont>
#include <QQmlProperty>
#include <QtQml/QQmlExtensionPlugin>

Q_IMPORT_QML_PLUGIN(Phosphor_DesignPlugin)

namespace {

// Components that own their text, with a text for each size that they use.
const QByteArray Scene = R"(
import QtQuick
import Phosphor.Design

Window {
    id: win

    width: 900
    height: 900

    property real scaling: 1
    property string density: "comfortable"
    readonly property var sizes: [Metrics.textCaption, Metrics.textLabel, Metrics.textBody, Metrics.textRow, Metrics.textHeading, Metrics.textTitle, Metrics.textDisplay, Metrics.lineCaption, Metrics.lineLabel, Metrics.lineBody, Metrics.lineRow, Metrics.lineHeading, Metrics.lineTitle, Metrics.lineDisplay]
    readonly property var heights: [Metrics.barHeight, Metrics.controlHeight, Metrics.fieldHeight, Metrics.rowHeight, Metrics.listRowHeight, Metrics.navRowHeight, Metrics.tileHeight]

    Binding {
        target: Metrics
        property: "textScale"
        value: win.scaling
    }
    Binding {
        target: Metrics
        property: "density"
        value: win.density
    }

    Column {
        objectName: "parts"
        width: 460
        spacing: 8

        PushButton {
            objectName: "button"
            text: "Agypq"
        }
        Chip {
            objectName: "chip"
            text: "Agypq"
        }
        Keycap {
            objectName: "key"
            text: "Ctrl"
        }
        Stepper {
            steps: ["Agypq", "Agypq"]
        }
        WindowTab {
            objectName: "tab"
            width: 200
            text: "Agypq"
        }
        Palette {
            objectName: "palette"
            width: parent.width
            query: "Agypq"
            model: [
                {
                    text: "Agypq",
                    icon: "plus",
                    detail: "Agypq",
                    keys: ["Ctrl", "T"]
                }
            ]
        }
        ListRow {
            objectName: "row"
            width: parent.width
            text: "Agypq"
        }
        InlineMessage {
            width: parent.width
            text: "Agypq"
        }
        DialogCard {
            objectName: "card"
            title: "Agypq"
            text: "Agypq"
        }
    }
}
)";

// The controls of the scene that have a fixed height.
constexpr const char* ControlNames[] = {"button", "chip", "key", "tab", "row"};

QList<int> pixelSizes(QQuickItem* top)
{
    QList<int> out;
    for (const QQuickItem* item : QmlScene::withProperty(top, "font")) {
        out << item->property("font").value<QFont>().pixelSize();
    }
    return out;
}

QList<qreal> lineHeights(QQuickItem* top)
{
    QList<qreal> out;
    for (const QQuickItem* item : QmlScene::withProperty(top, "lineHeight")) {
        out << item->property("lineHeight").toReal();
    }
    return out;
}

QList<int> scaled(const QList<int>& sizes, qreal scale)
{
    QList<int> out;
    for (const int size : sizes) {
        out << qRound(size * scale);
    }
    return out;
}

QList<int> numbers(const QVariant& list)
{
    QList<int> out;
    for (const QVariant& value : list.toList()) {
        out << value.toInt();
    }
    return out;
}

} // namespace

class TestTextScale : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void theDesignHasItsOwnSizes()
    {
        QmlScene s;
        QVERIFY(s.load(Scene));
        QCOMPARE(numbers(s.value("sizes")), (QList<int>{11, 12, 13, 14, 15, 22, 88, 14, 16, 18, 20, 20, 28, 96}));
    }

    void eachTextFollowsItOnce()
    {
        QmlScene s;
        QVERIFY(s.load(Scene));
        QQuickItem* const parts = s.item(QStringLiteral("parts"));
        const QList<int> tokens = numbers(s.value("sizes"));
        const QList<int> heights = numbers(s.value("heights"));
        const QList<int> shown = pixelSizes(parts);
        QVERIFY(shown.size() >= 12);
        const auto controls = [&] {
            s.settle();
            QList<qreal> out;
            for (const char* name : ControlNames) {
                out << s.item(QString::fromLatin1(name))->height();
            }
            return out;
        };
        const QList<qreal> controlHeights = controls();
        for (const qreal scale : {0.9, 1.15}) {
            s.root()->setProperty("scaling", scale);
            QCOMPARE(numbers(s.value("sizes")), scaled(tokens, scale));
            QCOMPARE(pixelSizes(parts), scaled(shown, scale));
            QCOMPARE(numbers(s.value("heights")), heights);
            QCOMPARE(controls(), controlHeights);
        }
        s.root()->setProperty("scaling", 1.0);
        QCOMPARE(numbers(s.value("sizes")), tokens);
        QCOMPARE(pixelSizes(parts), shown);
    }

    // A program that gives a card its own scale and also gives the scale to
    // Metrics gets the scale of the card, not the product of the two.
    void theScaleOfACardWins()
    {
        QmlScene s;
        QVERIFY(s.load(Scene));
        QQuickItem* const card = s.item(QStringLiteral("card"));
        const QList<int> design = pixelSizes(card);
        const QList<qreal> lines = lineHeights(card);
        QVERIFY(design.size() >= 4);
        QVERIFY(lines.contains(18.0));
        // QObject::setProperty() would keep the binding of the default.
        QVERIFY(QQmlProperty::write(card, QStringLiteral("textScale"), 1.15));
        QCOMPARE(pixelSizes(card), scaled(design, 1.15));
        s.root()->setProperty("scaling", 1.15);
        QCOMPARE(pixelSizes(card), scaled(design, 1.15));
        QVERIFY(QQmlProperty::write(card, QStringLiteral("textScale"), 1.0));
        // Each size is rounded one time: 15 px at 0.9 is 14 px, and 14 / 0.9 is 16 px.
        for (const qreal scale : {0.9, 0.96, 1.15}) {
            s.root()->setProperty("scaling", scale);
            QCOMPARE(pixelSizes(card), design);
            QCOMPARE(lineHeights(card), lines);
        }
    }

    void theTextHasRoomInTheControls_data()
    {
        QTest::addColumn<QString>("density");
        QTest::newRow("comfortable") << QStringLiteral("comfortable");
        QTest::newRow("compact") << QStringLiteral("compact");
    }

    void theTextHasRoomInTheControls()
    {
        QFETCH(QString, density);
        QmlScene s;
        QVERIFY(s.load(Scene));
        s.root()->setProperty("density", density);
        s.root()->setProperty("scaling", 1.15);
        s.settle();
        // The line of each text is inside its control, and eachTextFollowsItOnce shows that the control does
        // not grow with it.
        QList<QQuickItem*> controls = QmlScene::withProperty(s.item(QStringLiteral("palette")), "isCurrent");
        QCOMPARE(controls.size(), 1);
        for (const char* name : ControlNames) {
            controls << s.item(QString::fromLatin1(name));
        }
        for (QQuickItem* control : controls) {
            int texts = 0;
            for (QQuickItem* item : QmlScene::withProperty(control, "contentHeight")) {
                if (item->property("text").toString().isEmpty()) {
                    continue;
                }
                ++texts;
                const qreal line = item->property("contentHeight").toReal();
                const qreal center = item->mapToItem(control, QPointF(0, item->height() / 2)).y();
                QVERIFY2(center - line / 2 >= -0.5 && center + line / 2 <= control->height() + 0.5,
                         qPrintable(QStringLiteral("%1 px of text at %2 in %3 px: %4")
                                        .arg(line)
                                        .arg(center)
                                        .arg(control->height())
                                        .arg(control->objectName())));
            }
            QVERIFY2(texts > 0, qPrintable(control->objectName()));
        }
        const QQuickItem* const field = s.item(QStringLiteral("paletteField"));
        QVERIFY(field->property("contentHeight").toReal() <= field->height());
    }
};

QTEST_MAIN(TestTextScale)
#include "test_text_scale.moc"
