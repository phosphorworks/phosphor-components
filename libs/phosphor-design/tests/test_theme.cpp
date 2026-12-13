// SPDX-FileCopyrightText: 2026 Phosphor Works Team
// SPDX-License-Identifier: LGPL-2.1-or-later

// Theme follows the built-in dark and light tables, reads the active Qt
// platform palette when scheme is "system", keeps WCAG contrast bounds on
// system palettes, and routes status and state roles through Theme.palette.

#include "QmlScene.h"

#include <QColor>
#include <QGuiApplication>
#include <QPalette>
#include <QStyleHints>
#include <QtQml/QQmlExtensionPlugin>

Q_IMPORT_QML_PLUGIN(Phosphor_DesignPlugin)

namespace {

QPalette makeDarkPalette()
{
    QPalette pal;
    pal.setColor(QPalette::Window, QColor(QStringLiteral("#2A2E32")));
    pal.setColor(QPalette::Base, QColor(QStringLiteral("#1B1E20")));
    pal.setColor(QPalette::AlternateBase, QColor(QStringLiteral("#232629")));
    pal.setColor(QPalette::Button, QColor(QStringLiteral("#31363B")));
    pal.setColor(QPalette::Mid, QColor(QStringLiteral("#42484E")));
    pal.setColor(QPalette::WindowText, QColor(QStringLiteral("#EFF0F1")));
    pal.setColor(QPalette::PlaceholderText, QColor(QStringLiteral("#99EFF0F1")));
    pal.setColor(QPalette::Accent, QColor(QStringLiteral("#3DAEE9")));
    pal.setColor(QPalette::Highlight, QColor(QStringLiteral("#2980B9")));
    pal.setColor(QPalette::HighlightedText, QColor(QStringLiteral("#0B0E11")));
    return pal;
}

QPalette makeLightPalette()
{
    QPalette pal;
    pal.setColor(QPalette::Window, QColor(QStringLiteral("#EFF0F1")));
    pal.setColor(QPalette::Base, QColor(QStringLiteral("#FFFFFF")));
    pal.setColor(QPalette::AlternateBase, QColor(QStringLiteral("#F7F7F7")));
    pal.setColor(QPalette::Button, QColor(QStringLiteral("#E3E5E7")));
    pal.setColor(QPalette::Mid, QColor(QStringLiteral("#CFD3D7")));
    pal.setColor(QPalette::WindowText, QColor(QStringLiteral("#232629")));
    pal.setColor(QPalette::PlaceholderText, QColor(QStringLiteral("#A6232629")));
    pal.setColor(QPalette::Accent, QColor(QStringLiteral("#1D70B8")));
    pal.setColor(QPalette::Highlight, QColor(QStringLiteral("#1D70B8")));
    pal.setColor(QPalette::HighlightedText, QColor(QStringLiteral("#FFFFFF")));
    return pal;
}

QPalette makeLowContrastPalette()
{
    QPalette pal;
    pal.setColor(QPalette::Window, QColor(QStringLiteral("#2A2E32")));
    pal.setColor(QPalette::Base, QColor(QStringLiteral("#22262A")));
    pal.setColor(QPalette::AlternateBase, QColor(QStringLiteral("#262A2E")));
    pal.setColor(QPalette::Button, QColor(QStringLiteral("#34393E")));
    pal.setColor(QPalette::Mid, QColor(QStringLiteral("#40464C")));
    // Deliberately poor contrast on text, placeholder, accent, and highlightedText.
    pal.setColor(QPalette::WindowText, QColor(QStringLiteral("#5B6168")));
    pal.setColor(QPalette::PlaceholderText, QColor(QStringLiteral("#484E54")));
    pal.setColor(QPalette::Accent, QColor(QStringLiteral("#FACC15")));
    pal.setColor(QPalette::Highlight, QColor(QStringLiteral("#3B4046")));
    pal.setColor(QPalette::HighlightedText, QColor(QStringLiteral("#FFFFFF")));
    return pal;
}

const QByteArray kScene = QByteArrayLiteral(R"(
import QtQuick
import Phosphor.Design

Window {
    id: win
    width: 200
    height: 120

    property string scheme: "dark"
    property var paletteOverrides: ({})

    Binding {
        target: Theme
        property: "scheme"
        value: win.scheme
    }
    Binding {
        target: Theme
        property: "palette"
        value: win.paletteOverrides
    }

    readonly property bool isDark: Theme.dark
    readonly property color desktop: Theme.desktop
    readonly property color sidebar: Theme.sidebar
    readonly property color surface: Theme.surface
    readonly property color card: Theme.card
    readonly property color field: Theme.field
    readonly property color track: Theme.track
    readonly property color text: Theme.text
    readonly property color muted: Theme.muted
    readonly property color accent: Theme.accent
    readonly property color focus: Theme.focus
    readonly property color ink: Theme.ink
    readonly property color line: Theme.line
    readonly property color hover: Theme.hover
    readonly property color shade: Theme.shade
    readonly property color danger: Theme.danger
    readonly property color success: Theme.success
    readonly property color warning: Theme.warning

    readonly property real textOnSurface: Theme.contrast(Theme.text, Theme.surface)
    readonly property real textOnCard: Theme.contrast(Theme.text, Theme.card)
    readonly property real textOnField: Theme.contrast(Theme.text, Theme.field)
    readonly property real mutedOnSurface: Theme.contrast(Theme.muted, Theme.surface)
    readonly property real mutedOnCard: Theme.contrast(Theme.muted, Theme.card)
    readonly property real mutedOnSidebar: Theme.contrast(Theme.muted, Theme.sidebar)
    readonly property real mutedOnTrack: Theme.contrast(Theme.muted, Theme.track)
    readonly property real inkOnAccent: Theme.contrast(Theme.ink, Theme.accent)
    readonly property real accentOnSurface: Theme.contrast(Theme.accent, Theme.surface)
    readonly property real accentOnTrack: Theme.contrast(Theme.accent, Theme.track)
    readonly property real focusOnSurface: Theme.contrast(Theme.focus, Theme.surface)
}
)");

} // namespace

class TestTheme : public QObject
{
    Q_OBJECT

private:
    QPalette m_savedPalette;
    Qt::ColorScheme m_savedColorScheme = Qt::ColorScheme::Unknown;

private Q_SLOTS:
    void initTestCase()
    {
        m_savedPalette = QGuiApplication::palette();
        m_savedColorScheme = QGuiApplication::styleHints()->colorScheme();
    }

    void cleanup()
    {
        QGuiApplication::styleHints()->setColorScheme(m_savedColorScheme);
        QGuiApplication::setPalette(m_savedPalette);
    }

    void builtInSchemesKeepPalettes()
    {
        QmlScene s;
        QVERIFY(s.load(kScene));
        QCOMPARE(s.value("isDark").toBool(), true);
        QCOMPARE(s.value("surface").value<QColor>(), QColor(QStringLiteral("#070F22")));
        QCOMPARE(s.value("card").value<QColor>(), QColor(QStringLiteral("#0B1730")));
        QCOMPARE(s.value("danger").value<QColor>(), QColor(QStringLiteral("#F43F5E")));

        s.window()->setProperty("scheme", QStringLiteral("light"));
        QCOMPARE(s.value("isDark").toBool(), false);
        QCOMPARE(s.value("surface").value<QColor>(), QColor(QStringLiteral("#F8FAFC")));
        QCOMPARE(s.value("card").value<QColor>(), QColor(QStringLiteral("#FFFFFF")));
        QCOMPARE(s.value("danger").value<QColor>(), QColor(QStringLiteral("#E11D48")));
    }

    void systemSchemeFollowsDarkPalette()
    {
        QGuiApplication::styleHints()->setColorScheme(Qt::ColorScheme::Dark);
        QGuiApplication::setPalette(makeDarkPalette());

        QmlScene s;
        QVERIFY(s.load(kScene));
        s.window()->setProperty("scheme", QStringLiteral("system"));

        QCOMPARE(s.value("isDark").toBool(), true);
        QCOMPARE(s.value("surface").value<QColor>(), QColor(QStringLiteral("#2A2E32")));
        QCOMPARE(s.value("card").value<QColor>(), QColor(QStringLiteral("#1B1E20")));
        QCOMPARE(s.value("sidebar").value<QColor>(), QColor(QStringLiteral("#232629")));
        QCOMPARE(s.value("field").value<QColor>(), QColor(QStringLiteral("#31363B")));
        QCOMPARE(s.value("accent").value<QColor>(), QColor(QStringLiteral("#3DAEE9")));
        QCOMPARE(s.value("focus").value<QColor>(), QColor(QStringLiteral("#3DAEE9")));
        QCOMPARE(s.value("text").value<QColor>(), QColor(QStringLiteral("#EFF0F1")));
        QCOMPARE(s.value("ink").value<QColor>(), QColor(QStringLiteral("#0B0E11")));
        // Status colors and modal shade keep the dark scheme defaults.
        QCOMPARE(s.value("danger").value<QColor>(), QColor(QStringLiteral("#F43F5E")));
        QCOMPARE(s.value("success").value<QColor>(), QColor(QStringLiteral("#34D399")));
        QCOMPARE(s.value("warning").value<QColor>(), QColor(QStringLiteral("#FBBF24")));
        QCOMPARE(s.value("shade").value<QColor>(), QColor(QStringLiteral("#80000000")));

        QVERIFY(s.value("textOnSurface").toDouble() >= 4.5);
        QVERIFY(s.value("textOnCard").toDouble() >= 4.5);
        QVERIFY(s.value("textOnField").toDouble() >= 4.5);
        QVERIFY(s.value("mutedOnSurface").toDouble() >= 4.5);
        QVERIFY(s.value("mutedOnCard").toDouble() >= 4.5);
        QVERIFY(s.value("mutedOnSidebar").toDouble() >= 4.5);
        QVERIFY(s.value("mutedOnTrack").toDouble() >= 3.0);
        QVERIFY(s.value("inkOnAccent").toDouble() >= 4.5);
        QVERIFY(s.value("accentOnSurface").toDouble() >= 3.0);
        QVERIFY(s.value("accentOnTrack").toDouble() >= 3.0);
        QVERIFY(s.value("focusOnSurface").toDouble() >= 3.0);
    }

    void systemSchemeFollowsLightPalette()
    {
        QGuiApplication::styleHints()->setColorScheme(Qt::ColorScheme::Light);
        QGuiApplication::setPalette(makeLightPalette());

        QmlScene s;
        QVERIFY(s.load(kScene));
        s.window()->setProperty("scheme", QStringLiteral("system"));

        QCOMPARE(s.value("isDark").toBool(), false);
        QCOMPARE(s.value("surface").value<QColor>(), QColor(QStringLiteral("#EFF0F1")));
        QCOMPARE(s.value("card").value<QColor>(), QColor(QStringLiteral("#FFFFFF")));
        QCOMPARE(s.value("sidebar").value<QColor>(), QColor(QStringLiteral("#F7F7F7")));
        QCOMPARE(s.value("field").value<QColor>(), QColor(QStringLiteral("#E3E5E7")));
        QCOMPARE(s.value("accent").value<QColor>(), QColor(QStringLiteral("#1D70B8")));
        QCOMPARE(s.value("text").value<QColor>(), QColor(QStringLiteral("#232629")));
        QCOMPARE(s.value("ink").value<QColor>(), QColor(QStringLiteral("#FFFFFF")));
        // Status colors and modal shade keep the light scheme defaults.
        QCOMPARE(s.value("danger").value<QColor>(), QColor(QStringLiteral("#E11D48")));
        QCOMPARE(s.value("success").value<QColor>(), QColor(QStringLiteral("#059669")));
        QCOMPARE(s.value("warning").value<QColor>(), QColor(QStringLiteral("#B45309")));
        QCOMPARE(s.value("shade").value<QColor>(), QColor(QStringLiteral("#330B1730")));

        QVERIFY(s.value("textOnSurface").toDouble() >= 4.5);
        QVERIFY(s.value("textOnCard").toDouble() >= 4.5);
        QVERIFY(s.value("textOnField").toDouble() >= 4.5);
        QVERIFY(s.value("mutedOnSurface").toDouble() >= 4.5);
        QVERIFY(s.value("mutedOnCard").toDouble() >= 4.5);
        QVERIFY(s.value("mutedOnSidebar").toDouble() >= 4.5);
        QVERIFY(s.value("mutedOnTrack").toDouble() >= 3.0);
        QVERIFY(s.value("inkOnAccent").toDouble() >= 4.5);
        QVERIFY(s.value("accentOnSurface").toDouble() >= 3.0);
        QVERIFY(s.value("accentOnTrack").toDouble() >= 3.0);
        QVERIFY(s.value("focusOnSurface").toDouble() >= 3.0);
    }

    void systemSchemeFallsBackToWindowLuminanceAndUpdatesLive()
    {
        QGuiApplication::styleHints()->setColorScheme(Qt::ColorScheme::Unknown);
        QGuiApplication::setPalette(makeDarkPalette());

        QmlScene s;
        QVERIFY(s.load(kScene));
        s.window()->setProperty("scheme", QStringLiteral("system"));
        QCOMPARE(s.value("isDark").toBool(), true);
        QCOMPARE(s.value("surface").value<QColor>(), QColor(QStringLiteral("#2A2E32")));

        // Updating QGuiApplication::setPalette updates SystemPalette and Theme live.
        QGuiApplication::setPalette(makeLightPalette());
        QTRY_COMPARE(s.value("isDark").toBool(), false);
        QCOMPARE(s.value("surface").value<QColor>(), QColor(QStringLiteral("#EFF0F1")));
    }

    void systemSchemeEnforcesContrastRatios()
    {
        QGuiApplication::styleHints()->setColorScheme(Qt::ColorScheme::Dark);
        QGuiApplication::setPalette(makeLowContrastPalette());

        QmlScene s;
        QVERIFY(s.load(kScene));
        s.window()->setProperty("scheme", QStringLiteral("system"));

        QVERIFY2(s.value("textOnSurface").toDouble() >= 4.5,
                 qPrintable(QString::number(s.value("textOnSurface").toDouble())));
        QVERIFY2(s.value("textOnCard").toDouble() >= 4.5,
                 qPrintable(QString::number(s.value("textOnCard").toDouble())));
        QVERIFY2(s.value("textOnField").toDouble() >= 4.5,
                 qPrintable(QString::number(s.value("textOnField").toDouble())));
        QVERIFY2(s.value("mutedOnSurface").toDouble() >= 4.5,
                 qPrintable(QString::number(s.value("mutedOnSurface").toDouble())));
        QVERIFY2(s.value("mutedOnCard").toDouble() >= 4.5,
                 qPrintable(QString::number(s.value("mutedOnCard").toDouble())));
        QVERIFY2(s.value("mutedOnSidebar").toDouble() >= 4.5,
                 qPrintable(QString::number(s.value("mutedOnSidebar").toDouble())));
        QVERIFY2(s.value("mutedOnTrack").toDouble() >= 3.0,
                 qPrintable(QString::number(s.value("mutedOnTrack").toDouble())));
        QVERIFY2(s.value("inkOnAccent").toDouble() >= 4.5,
                 qPrintable(QString::number(s.value("inkOnAccent").toDouble())));
        QVERIFY2(s.value("accentOnSurface").toDouble() >= 3.0,
                 qPrintable(QString::number(s.value("accentOnSurface").toDouble())));
        QVERIFY2(s.value("accentOnTrack").toDouble() >= 3.0,
                 qPrintable(QString::number(s.value("accentOnTrack").toDouble())));
        QVERIFY2(s.value("focusOnSurface").toDouble() >= 3.0,
                 qPrintable(QString::number(s.value("focusOnSurface").toDouble())));
        // On a bright yellow accent, white highlightedText fails contrast so ink flips to black.
        QCOMPARE(s.value("ink").value<QColor>(), QColor(QStringLiteral("#000000")));
    }

    void paletteOverridesRouteStatusAndStateRoles()
    {
        QGuiApplication::styleHints()->setColorScheme(Qt::ColorScheme::Dark);
        QGuiApplication::setPalette(makeDarkPalette());

        QmlScene s;
        QVERIFY(s.load(kScene));

        const QVariantMap overrides{
            {QStringLiteral("focus"), QStringLiteral("#11CCEE")},
            {QStringLiteral("danger"), QStringLiteral("#DA4453")},
            {QStringLiteral("success"), QStringLiteral("#27AE60")},
            {QStringLiteral("warning"), QStringLiteral("#F67400")},
            {QStringLiteral("line"), QStringLiteral("#40FFFFFF")},
            {QStringLiteral("hover"), QStringLiteral("#18FFFFFF")},
            {QStringLiteral("shade"), QStringLiteral("#99000000")},
        };
        s.window()->setProperty("paletteOverrides", overrides);

        for (const QString& scheme : {QStringLiteral("dark"), QStringLiteral("light"), QStringLiteral("system")}) {
            s.window()->setProperty("scheme", scheme);
            QCOMPARE(s.value("focus").value<QColor>(), QColor(QStringLiteral("#11CCEE")));
            QCOMPARE(s.value("danger").value<QColor>(), QColor(QStringLiteral("#DA4453")));
            QCOMPARE(s.value("success").value<QColor>(), QColor(QStringLiteral("#27AE60")));
            QCOMPARE(s.value("warning").value<QColor>(), QColor(QStringLiteral("#F67400")));
            QCOMPARE(s.value("line").value<QColor>(), QColor(QStringLiteral("#40FFFFFF")));
            QCOMPARE(s.value("hover").value<QColor>(), QColor(QStringLiteral("#18FFFFFF")));
            QCOMPARE(s.value("shade").value<QColor>(), QColor(QStringLiteral("#99000000")));
        }

        s.window()->setProperty("paletteOverrides", QVariantMap{});
        s.window()->setProperty("scheme", QStringLiteral("dark"));
        QCOMPARE(s.value("danger").value<QColor>(), QColor(QStringLiteral("#F43F5E")));
    }
};

QTEST_MAIN(TestTheme)
#include "test_theme.moc"
