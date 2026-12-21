// SPDX-FileCopyrightText: 2026 Phosphor Works Team
// SPDX-License-Identifier: LGPL-2.1-or-later

// ShortcutField shows the capture in the roles of a selection: the selected
// fill, an edge in the text color and the hint in the text color. Theme.focus
// shows keyboard focus only, and Theme.accent shows an action, hover or an on
// state, so a capture that a click starts has no part in these two colors. The
// focus ring stays outside the field when the keyboard focus is on it, also
// while it captures.

#include "QmlScene.h"

#include <QColor>
#include <QtQml/QQmlExtensionPlugin>

Q_IMPORT_QML_PLUGIN(Phosphor_DesignPlugin)

namespace {
const QByteArray scene = R"QML(
import QtQuick
import Phosphor.Design

Window {
    width: 320
    height: 160

    readonly property color focusColor: Theme.focus
    readonly property color accentColor: Theme.accent
    readonly property color selectedColor: Theme.selected
    readonly property color textColor: Theme.text
    readonly property real focusOffset: Metrics.focusOffset
    readonly property real focusWidth: Metrics.focusWidth

    Column {
        anchors.centerIn: parent
        spacing: 16

        ShortcutField {
            objectName: "before"
            label: "Before"
            sequence: "Ctrl+A"
            focus: true
        }

        ShortcutField {
            objectName: "field"
            label: "Open"
            sequence: "Meta+T"
        }
    }
}
)QML";

// Whether a part (a fill, an edge or a text) shows `color`.
bool showsColor(QQuickItem* item, const QColor& color)
{
    if (item->property("color").value<QColor>() == color) {
        return true;
    }
    QObject* border = item->property("border").value<QObject*>();
    return border && border->property("width").toReal() > 0 && border->property("color").value<QColor>() == color;
}

// The visible parts of `top` that show `color`, `top` included.
QList<QQuickItem*> partsIn(QQuickItem* top, const QColor& color)
{
    QList<QQuickItem*> out;
    QList<QQuickItem*> all = QmlScene::descendants(top);
    all.prepend(top);
    for (QQuickItem* item : all) {
        if (item->isVisible() && item->opacity() > 0 && showsColor(item, color)) {
            out << item;
        }
    }
    return out;
}

QQuickItem* background(QQuickItem* control)
{
    return control->property("background").value<QQuickItem*>();
}
} // namespace

class TestShortcutField : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void captureByClickShowsNoFocusColor()
    {
        QmlScene s;
        QVERIFY(s.load(scene));
        QQuickItem* field = s.item(QStringLiteral("field"));
        QVERIFY(field);
        const QColor focus = s.value("focusColor").value<QColor>();

        s.click(field);
        QTRY_VERIFY(field->property("capturing").toBool());
        QVERIFY(field->hasActiveFocus());
        QVERIFY(!field->property("visualFocus").toBool());

        QQuickItem* ground = background(field);
        QVERIFY(ground);
        QTRY_COMPARE(ground->property("color").value<QColor>(), s.value("selectedColor").value<QColor>());
        QVERIFY2(partsIn(field, focus).isEmpty(), "a capture that a click starts shows the focus color");
        QVERIFY2(partsIn(field, s.value("accentColor").value<QColor>()).isEmpty(),
                 "a capture, which is a selection, shows the accent");
        QObject* border = ground->property("border").value<QObject*>();
        QVERIFY(border);
        QVERIFY(border->property("width").toReal() > 0);
        const QColor text = s.value("textColor").value<QColor>();
        QCOMPARE(border->property("color").value<QColor>(), text);
        bool hintInText = false;
        for (QQuickItem* item : QmlScene::descendants(field)) {
            if (item->isVisible() && item->inherits("QQuickText") && item->property("color").value<QColor>() == text) {
                hintInText = true;
            }
        }
        QVERIFY2(hintInText, "the hint of the capture is not in the text color");
    }

    void keyboardFocusWhileCapturingShowsTheRingOutside()
    {
        QmlScene s;
        QVERIFY(s.load(scene));
        QQuickItem* before = s.item(QStringLiteral("before"));
        QQuickItem* field = s.item(QStringLiteral("field"));
        QVERIFY(before && field);
        QTRY_VERIFY(before->hasActiveFocus());

        s.key(Qt::Key_Tab);
        QTRY_VERIFY(field->hasActiveFocus());
        QVERIFY(field->property("visualFocus").toBool());
        s.key(Qt::Key_Return);
        QTRY_VERIFY(field->property("capturing").toBool());

        const QColor focus = s.value("focusColor").value<QColor>();
        const qreal offset = s.value("focusOffset").toReal();
        const qreal width = s.value("focusWidth").toReal();
        QList<QQuickItem*> rings;
        QTRY_COMPARE((rings = partsIn(field, focus)).size(), 1);
        QQuickItem* ring = rings.first();

        // Only the ring shows the focus color, and it stands outside the field.
        QObject* edge = ring->property("border").value<QObject*>();
        QVERIFY(edge);
        QCOMPARE(edge->property("width").toReal(), width);
        const QRectF ringRect = ring->mapRectToScene(QRectF(0, 0, ring->width(), ring->height()));
        const QRectF fieldRect = field->mapRectToScene(QRectF(0, 0, field->width(), field->height()));
        QCOMPARE(ringRect, fieldRect.adjusted(-offset, -offset, offset, offset));
    }
};

QTEST_MAIN(TestShortcutField)
#include "test_shortcut_field.moc"
