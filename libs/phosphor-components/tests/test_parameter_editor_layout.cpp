// SPDX-FileCopyrightText: 2026 Phosphor Works Team
// SPDX-License-Identifier: LGPL-2.1-or-later

// A parameter row has the same layout inside a group as outside one. The
// editor shares its width with a preview column, as a host does that shows a
// pack's parameters beside its preview. Then:
//
// - The grouped editor gets the width that its rows need, as the flat editor
//   does. No row ends to the right of the editor, where it is clipped.
// - The lock and randomize buttons of the toolbar, of each group header and of
//   each row have the same center x.
// - The width of the editor does not change when every group is collapsed.
// - A grouped editor gets the same width as a flat one, so a row in a group
//   starts and ends where a row outside one does.
// - In a host narrower than the rows' natural width, the rows give up slider
//   width and fit. The editor and a wrapped text above it in the same column
//   are no wider than the host, so the host's clip cuts nothing.

#include <QQmlComponent>
#include <QQmlEngine>
#include <QQuickItem>
#include <QQuickWindow>
#include <QTest>
#include <QtQml/QQmlExtensionPlugin>
#include <QtQuickTest/quicktest.h>

#include <memory>

Q_IMPORT_QML_PLUGIN(Phosphor_ComponentsPlugin)
Q_IMPORT_QML_PLUGIN(Phosphor_DesignPlugin)
Q_IMPORT_QML_PLUGIN(org_phosphor_animationPlugin)

namespace {

// The editor beside a preview column with the shape that a host gives it: a
// fixed preferred width and a child that fills it.
const char* const kScene = R"(
import QtQuick
import QtQuick.Layouts
import Phosphor.Components

Window {
    id: window

    property alias editor: editor
    property bool grouped: true
    readonly property var parameters: {
        const all = [
            { id: "radius", name: "Corner radius", type: "int", min: 0, max: 64, default: 8,
              description: "Corner rounding of the pane", group: "Shape" },
            { id: "bottom", name: "Round bottom corners", type: "bool", default: true,
              description: "Round the bottom corners as well as the top. Turn off to round only the top two, for a pane that sits against a panel or the screen edge.",
              group: "Shape" },
            { id: "soft", name: "Edge softness", type: "float", min: 0, max: 2, default: 0.7,
              description: "Anti-alias feather of the pane edge, in device pixels. Lower is crisper.", group: "Shape" },
            { id: "tint", name: "Tint", type: "color", default: "#ff2050a0", group: "Colour" },
            { id: "blur", name: "Blur", type: "float", min: 0, max: 1, default: 0.5, group: "Blur" }
        ];
        if (grouped)
            return all;
        return all.map(p => {
            const copy = Object.assign({}, p);
            delete copy.group;
            return copy;
        });
    }

    function actionButtons(item, out) {
        if (item.visible === false)
            return out;
        // A button, not the icon label inside it, which has an icon too.
        if (item.pressed !== undefined && item.icon !== undefined && item.icon !== null) {
            const name = item.icon.name;
            const kind = (name === "object-locked" || name === "object-unlocked") ? "lock" : (name === "roll" ? "roll" : "");
            if (kind.length > 0) {
                const center = item.mapToItem(window.contentItem, item.width / 2, 0);
                out.push({ kind: kind, x: center.x });
                return out;
            }
        }
        for (const child of item.children)
            actionButtons(child, out);
        return out;
    }

    function parameterRows(item, out) {
        if (item.visible === false)
            return out;
        if (item.paramData !== undefined && item.currentValues !== undefined && item.lockedParams !== undefined) {
            const right = item.mapToItem(window.contentItem, item.width, 0).x;
            out.push({ id: item.paramData.id, right: right, width: item.width, minimum: item.minimumContentWidth });
        }
        for (const child of item.children)
            parameterRows(child, out);
        return out;
    }

    width: 940
    height: 900
    visible: true

    GridLayout {
        width: window.width
        columns: 2
        columnSpacing: 8

        ParameterEditor {
            id: editor

            Layout.fillWidth: true
            Layout.alignment: Qt.AlignTop
            compact: true
            parameters: window.parameters
            currentValues: ({})
        }

        ColumnLayout {
            Layout.preferredWidth: 430
            Layout.alignment: Qt.AlignTop

            Rectangle {
                Layout.fillWidth: true
                implicitHeight: 200
                color: "steelblue"
            }
        }
    }
}
)";

// The editor under a wrapped text in a column of a fixed width, as a host
// does that shows a pack's description above its parameters.
const char* const kNarrowScene = R"(
import QtQuick
import QtQuick.Layouts
import Phosphor.Components

Window {
    id: window

    property alias host: host
    property alias editor: editor
    property alias description: description
    property real hostWidth: 520
    readonly property var parameters: [
        { id: "radius", name: "Corner radius", type: "int", min: 0, max: 64, default: 8,
          description: "Corner rounding of the pane", group: "Shape" },
        { id: "soft", name: "Edge softness", type: "float", min: 0, max: 2, default: 0.7,
          description: "Anti-alias feather of the pane edge, in device pixels. Lower is crisper.", group: "Shape" },
        { id: "mode", name: "Mode", type: "enum", default: "a", enumOptions: ["a", "b"], group: "Shape" },
        { id: "tint", name: "Tint", type: "color", default: "#ff2050a0", group: "Colour" }
    ]

    width: 900
    height: 900
    visible: true

    Item {
        id: host

        width: window.hostWidth
        height: column.implicitHeight
        clip: true

        ColumnLayout {
            id: column

            width: host.width

            Text {
                id: description

                Layout.fillWidth: true
                wrapMode: Text.WordWrap
                text: "Dark navy glass over a real blur that behaves like a phosphor screen. Bright content behind the surface excites a glowing response."
            }

            ParameterEditor {
                id: editor

                Layout.fillWidth: true
                compact: true
                parameters: window.parameters
                currentValues: ({})
            }
        }
    }
}
)";

} // namespace

class TestParameterEditorLayout : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void narrowHostFitsRows_data()
    {
        QTest::addColumn<qreal>("hostWidth");
        QTest::newRow("520 px") << qreal(520);
        QTest::newRow("460 px") << qreal(460);
    }

    void narrowHostFitsRows()
    {
        QFETCH(qreal, hostWidth);
        QQmlEngine engine;
        QQmlComponent component(&engine);
        component.setData(kNarrowScene, QUrl(QStringLiteral("narrow.qml")));
        QVERIFY2(!component.isError(), qPrintable(component.errorString()));
        std::unique_ptr<QObject> object(
            component.createWithInitialProperties({{QStringLiteral("hostWidth"), hostWidth}}));
        QVERIFY2(object, qPrintable(component.errorString()));
        auto* window = qobject_cast<QQuickWindow*>(object.get());
        QVERIFY(window);
        QVERIFY(QTest::qWaitForWindowExposed(window));
        QVERIFY(QQuickTest::qWaitForPolish(window));

        auto* editor = object->property("editor").value<QQuickItem*>();
        auto* description = object->property("description").value<QQuickItem*>();
        QVERIFY(editor && description);
        QVERIFY2(
            editor->width() <= hostWidth + 0.5,
            qPrintable(QStringLiteral("the editor is %1 px wide in a %2 px host").arg(editor->width()).arg(hostWidth)));
        QVERIFY2(description->width() <= hostWidth + 0.5,
                 qPrintable(QStringLiteral("the text above the editor is %1 px wide in a %2 px host")
                                .arg(description->width())
                                .arg(hostWidth)));

        // Every row ends inside the host and has the width that its controls
        // need, so the value, the swatch and the buttons are on screen.
        QVariant result;
        QQmlComponent walker(&engine);
        walker.setData(
            "import QtQuick\nQtObject {\n"
            "function rows(item, out) {\n"
            "  if (item.visible === false) return out;\n"
            "  if (item.paramData !== undefined && item.minimumContentWidth !== undefined)\n"
            "    out.push({ id: item.paramData.id, right: item.mapToItem(null, item.width, 0).x,\n"
            "               width: item.width, minimum: item.minimumContentWidth });\n"
            "  for (const child of item.children) rows(child, out);\n"
            "  return out;\n"
            "}\n}\n",
            QUrl(QStringLiteral("walker.qml")));
        std::unique_ptr<QObject> walk(walker.create());
        QVERIFY2(walk, qPrintable(walker.errorString()));
        QMetaObject::invokeMethod(walk.get(), "rows", Q_RETURN_ARG(QVariant, result),
                                  Q_ARG(QVariant, QVariant::fromValue(window->contentItem())),
                                  Q_ARG(QVariant, QVariantList()));
        const QVariantList rows = result.toList();
        QCOMPARE(rows.size(), 4);
        for (const QVariant& value : rows) {
            const QVariantMap row = value.toMap();
            const QString id = row.value(QStringLiteral("id")).toString();
            QVERIFY2(row.value(QStringLiteral("right")).toReal() <= hostWidth + 0.5,
                     qPrintable(QStringLiteral("row %1 ends at %2, right of the %3 px host")
                                    .arg(id)
                                    .arg(row.value(QStringLiteral("right")).toReal())
                                    .arg(hostWidth)));
            QVERIFY2(row.value(QStringLiteral("width")).toReal() >= row.value(QStringLiteral("minimum")).toReal() - 0.5,
                     qPrintable(QStringLiteral("row %1 is narrower than its controls").arg(id)));
        }
    }

    void groupedTakesFlatWidth_data()
    {
        QTest::addColumn<int>("width");
        QTest::newRow("narrow") << 940;
        QTest::newRow("wide") << 1600;
    }

    void groupedTakesFlatWidth()
    {
        QFETCH(int, width);
        QQmlEngine engine;
        std::unique_ptr<QObject> grouped = createScene(engine, true, width);
        QVERIFY(grouped);
        std::unique_ptr<QObject> flat = createScene(engine, false, width);
        QVERIFY(flat);
        auto* groupedEditor = grouped->property("editor").value<QQuickItem*>();
        auto* flatEditor = flat->property("editor").value<QQuickItem*>();
        QVERIFY(groupedEditor && flatEditor);
        QCOMPARE(groupedEditor->width(), flatEditor->width());
    }

    void rowsFitAndButtonsAlign_data()
    {
        QTest::addColumn<bool>("grouped");
        QTest::addColumn<int>("width");
        QTest::newRow("grouped, narrow") << true << 940;
        QTest::newRow("grouped, wide") << true << 1600;
        QTest::newRow("flat, narrow") << false << 940;
        QTest::newRow("flat, wide") << false << 1600;
    }

    void rowsFitAndButtonsAlign()
    {
        QFETCH(bool, grouped);
        QFETCH(int, width);

        QQmlEngine engine;
        std::unique_ptr<QObject> object = createScene(engine, grouped, width);
        QVERIFY(object);
        auto* window = qobject_cast<QQuickWindow*>(object.get());

        auto* editor = object->property("editor").value<QQuickItem*>();
        QVERIFY(editor);
        const qreal editorRight = editor->mapToItem(window->contentItem(), QPointF(editor->width(), 0)).x();

        // Every row ends inside the editor and is no narrower than the width
        // at which all its controls show, so its control, its value and its
        // buttons are on screen.
        const QVariantList rows = rowsOf(window);
        QVERIFY(!rows.isEmpty());
        for (const QVariant& value : rows) {
            const QVariantMap row = value.toMap();
            const QString id = row.value(QStringLiteral("id")).toString();
            QVERIFY2(row.value(QStringLiteral("right")).toReal() <= editorRight + 0.5,
                     qPrintable(QStringLiteral("row %1 ends at %2, right of the editor at %3")
                                    .arg(id)
                                    .arg(row.value(QStringLiteral("right")).toReal())
                                    .arg(editorRight)));
            QVERIFY2(row.value(QStringLiteral("width")).toReal() >= row.value(QStringLiteral("minimum")).toReal() - 0.5,
                     qPrintable(QStringLiteral("row %1 is narrower than its controls").arg(id)));
        }

        // Every row exists, also the rows of a collapsed group, which hold the
        // editor's width.
        QCOMPARE(rows.size(), 5);

        // The toolbar, every group header and every row put the lock and the
        // randomize button at the same x.
        verifyButtonColumn(window, QStringLiteral("lock"), grouped ? 1 + 3 + 5 : 1 + 5);
        verifyButtonColumn(window, QStringLiteral("roll"), grouped ? 1 + 3 + 5 : 1 + 5);

        // Collapsing every group does not give the width to the preview.
        if (grouped) {
            const qreal expandedWidth = editor->width();
            QVERIFY(editor->setProperty("expandedGroupIndex", -1));
            QVERIFY(QQuickTest::qWaitForPolish(window));
            QCOMPARE(editor->width(), expandedWidth);
        }
    }

private:
    /// The scene, shown and laid out, or null after a test failure.
    static std::unique_ptr<QObject> createScene(QQmlEngine& engine, bool grouped, int width)
    {
        QQmlComponent component(&engine);
        component.setData(kScene, QUrl(QStringLiteral("scene.qml")));
        if (component.isError()) {
            qWarning().noquote() << component.errorString();
            return {};
        }
        std::unique_ptr<QObject> object(component.createWithInitialProperties({
            {QStringLiteral("grouped"), grouped},
            {QStringLiteral("width"), width},
        }));
        auto* window = qobject_cast<QQuickWindow*>(object.get());
        if (!window || !QTest::qWaitForWindowExposed(window) || !QQuickTest::qWaitForPolish(window)) {
            qWarning().noquote() << component.errorString();
            return {};
        }
        return object;
    }

    static QVariantList rowsOf(QQuickWindow* window)
    {
        QVariant result;
        QMetaObject::invokeMethod(window, "parameterRows", Q_RETURN_ARG(QVariant, result),
                                  Q_ARG(QVariant, QVariant::fromValue(window->contentItem())),
                                  Q_ARG(QVariant, QVariantList()));
        return result.toList();
    }

    static void verifyButtonColumn(QQuickWindow* window, const QString& kind, int expectedCount)
    {
        QVariant result;
        QMetaObject::invokeMethod(window, "actionButtons", Q_RETURN_ARG(QVariant, result),
                                  Q_ARG(QVariant, QVariant::fromValue(window->contentItem())),
                                  Q_ARG(QVariant, QVariantList()));
        QList<qreal> xs;
        for (const QVariant& value : result.toList()) {
            const QVariantMap button = value.toMap();
            if (button.value(QStringLiteral("kind")).toString() == kind)
                xs.append(button.value(QStringLiteral("x")).toReal());
        }
        QCOMPARE(xs.size(), expectedCount);
        for (qreal x : std::as_const(xs)) {
            QVERIFY2(qAbs(x - xs.first()) <= 0.5,
                     qPrintable(QStringLiteral("a %1 button is centered at %2, the toolbar's at %3")
                                    .arg(kind)
                                    .arg(x)
                                    .arg(xs.first())));
        }
    }
};

QTEST_MAIN(TestParameterEditorLayout)
#include "test_parameter_editor_layout.moc"
