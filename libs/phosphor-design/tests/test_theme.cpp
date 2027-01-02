// SPDX-FileCopyrightText: 2026 Phosphor Works Team
// SPDX-License-Identifier: LGPL-2.1-or-later

// Theme follows the built-in dark and light tables, reads the active Qt
// platform palette when scheme is "system", keeps WCAG contrast bounds on
// system palettes, and routes status and state roles through Theme.palette.
// With a matugen palette, the focus, the spectrum, the drop target and the
// status colors follow the palette, and the grounds keep their order.

#include "QmlScene.h"

#include <QColor>
#include <QFile>
#include <QGuiApplication>
#include <QJsonDocument>
#include <QJsonObject>
#include <QPalette>
#include <QStyleHints>
#include <QtQml/QQmlExtensionPlugin>

#include <algorithm>
#include <array>
#include <cmath>
#include <numbers>

Q_IMPORT_QML_PLUGIN(Phosphor_DesignPlugin)

namespace {

// The WCAG relative luminance and contrast ratio, as Theme.contrast() measures
// them, computed here on their own so that the test does not trust Theme.
double channel(double v)
{
    return v <= 0.03928 ? v / 12.92 : std::pow((v + 0.055) / 1.055, 2.4);
}

double luminance(const QColor& c)
{
    return 0.2126 * channel(c.redF()) + 0.7152 * channel(c.greenF()) + 0.0722 * channel(c.blueF());
}

double contrast(const QColor& a, const QColor& b)
{
    const double la = luminance(a);
    const double lb = luminance(b);
    return (std::max(la, lb) + 0.05) / (std::min(la, lb) + 0.05);
}

// OKLab, for the distance between two colors and the hue of a color.
std::array<double, 3> oklab(const QColor& c)
{
    const auto lin = [](double v) {
        return v <= 0.04045 ? v / 12.92 : std::pow((v + 0.055) / 1.055, 2.4);
    };
    const double r = lin(c.redF());
    const double g = lin(c.greenF());
    const double b = lin(c.blueF());
    const double l = std::cbrt(0.4122214708 * r + 0.5363325363 * g + 0.0514459929 * b);
    const double m = std::cbrt(0.2119034982 * r + 0.6806995451 * g + 0.1073969566 * b);
    const double s = std::cbrt(0.0883024619 * r + 0.2817188376 * g + 0.6299787005 * b);
    return {0.2104542553 * l + 0.7936177850 * m - 0.0040720468 * s,
            1.9779984951 * l - 2.4285922050 * m + 0.4505937099 * s,
            0.0259040371 * l + 0.7827717662 * m - 0.8086757660 * s};
}

double difference(const QColor& a, const QColor& b)
{
    const auto x = oklab(a);
    const auto y = oklab(b);
    return std::hypot(x[0] - y[0], x[1] - y[1], x[2] - y[2]);
}

// The OKLCH hue in degrees, 0 to 360.
double hue(const QColor& c)
{
    const auto x = oklab(c);
    const double h = std::atan2(x[2], x[1]) * 180.0 / std::numbers::pi;
    return h < 0 ? h + 360.0 : h;
}

// The smallest OKLCH hue distance, in degrees, of a chromatic target from a
// chromatic accent.
constexpr double kTargetHueDistance = 25.0;

double hueDistance(double a, double b)
{
    const double d = std::fmod(std::abs(a - b), 360.0);
    return d > 180.0 ? 360.0 - d : d;
}

// Real matugen 4.2 palettes, one flat role table for each mode. The command was
// `matugen image FILE --json hex --prefer saturation -t scheme-TYPE` (the
// command of the shell). FILE is a picture of one color, the source color of
// the palette. A name is the picture and the type. Teal, red, yellow, green and
// navy each have tonal-spot, content, fidelity, vibrant, expressive, neutral,
// rainbow and fruit-salad. Teal also has monochrome, and pale has tonal-spot
// only. Teal and pale are cyan pictures. Red, yellow and green have a key
// color in the band of a status color. Navy is a dark picture. teal-monochrome
// has a gray primary and a gray secondary.
const QJsonObject& matugenPalettes()
{
    static const QJsonObject palettes = [] {
        QFile file(QStringLiteral(PHOSPHOR_DESIGN_TEST_DATA "/matugen-palettes.json"));
        if (!file.open(QIODevice::ReadOnly)) {
            qWarning() << "cannot read" << file.fileName() << file.errorString();
            return QJsonObject();
        }
        QJsonParseError error;
        const QJsonDocument document = QJsonDocument::fromJson(file.readAll(), &error);
        if (error.error != QJsonParseError::NoError) {
            qWarning() << "cannot parse" << file.fileName() << "at" << error.offset << error.errorString();
            return QJsonObject();
        }
        return document.object();
    }();
    return palettes;
}

QVariantMap matugenPalette(const QString& name, const QString& mode)
{
    return matugenPalettes().value(name).toObject().value(mode).toObject().toVariantMap();
}

QColor role(const QVariantMap& palette, const char* name)
{
    return QColor(palette.value(QString::fromLatin1(name)).toString());
}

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

// The grounds of a color scheme, with the accent of the user.
QPalette makeSchemePalette(const QString& scheme, const QColor& accent)
{
    struct Grounds
    {
        const char* window;
        const char* base;
        const char* alternate;
        const char* button;
        const char* mid;
        const char* text;
        const char* muted;
    };
    // Breeze as the platform theme of Plasma gives it: Mid of Breeze Dark is darker than its panel.
    static const QHash<QString, Grounds> schemes = {
        {QStringLiteral("breeze-dark"), {"#202326", "#141618", "#1D1F22", "#292C30", "#1C1F21", "#FCFCFC", "#A1A9B1"}},
        {QStringLiteral("breeze-light"), {"#EFF0F1", "#FFFFFF", "#F7F7F7", "#FCFCFC", "#C3C6CA", "#232629", "#707D8A"}},
        // Mid is the panel, and the button is darker than the panel.
        {QStringLiteral("flat-dark"), {"#2E3440", "#242933", "#292E39", "#272C36", "#2E3440", "#ECEFF4", "#9AA3B2"}},
        // Mid is lighter than the panel in the light mode.
        {QStringLiteral("raised-light"), {"#D8DEE9", "#ECEFF4", "#E5E9F0", "#E5E9F0", "#FFFFFF", "#2E3440", "#5C6880"}},
        // Text of a low contrast. Mid of the dark scheme is darker than the panel, and Mid of the
        // light scheme is too near to the text.
        {QStringLiteral("solarized-dark"),
         {"#073642", "#002B36", "#04303C", "#073642", "#05272F", "#839496", "#586E75"}},
        {QStringLiteral("solarized-light"),
         {"#EEE8D5", "#FDF6E3", "#F5EFDC", "#EEE8D5", "#C0BBA8", "#657B83", "#93A1A1"}},
        // Grounds of a middle gray: a dark mode where no lighter tone passes.
        {QStringLiteral("gray-dark"), {"#808080", "#8A8A8A", "#858585", "#8C8C8C", "#777777", "#000000", "#202020"}},
        // A high contrast, where the button has the color of its grounds.
        {QStringLiteral("contrast-dark"),
         {"#000000", "#000000", "#000000", "#000000", "#000000", "#FFFFFF", "#FFFFFF"}},
        {QStringLiteral("contrast-light"),
         {"#FFFFFF", "#FFFFFF", "#FFFFFF", "#FFFFFF", "#FFFFFF", "#000000", "#000000"}},
    };
    const Grounds g = schemes.value(scheme);
    QPalette pal;
    pal.setColor(QPalette::Window, QColor(QLatin1String(g.window)));
    pal.setColor(QPalette::Base, QColor(QLatin1String(g.base)));
    pal.setColor(QPalette::AlternateBase, QColor(QLatin1String(g.alternate)));
    pal.setColor(QPalette::Button, QColor(QLatin1String(g.button)));
    pal.setColor(QPalette::Mid, QColor(QLatin1String(g.mid)));
    pal.setColor(QPalette::WindowText, QColor(QLatin1String(g.text)));
    pal.setColor(QPalette::PlaceholderText, QColor(QLatin1String(g.muted)));
    pal.setColor(QPalette::Accent, accent);
    pal.setColor(QPalette::Highlight, accent);
    pal.setColor(QPalette::HighlightedText, QColor(QStringLiteral("#FFFFFF")));
    return pal;
}

double chroma(const QColor& c)
{
    const auto x = oklab(c);
    return std::hypot(x[1], x[2]);
}

const QByteArray kScene = QByteArrayLiteral(R"(
import QtQuick
import Phosphor.Design

Window {
    id: win
    width: 200
    height: 120

    property string scheme: "dark"
    property int focusStop: -1
    property string accentName: "blue"
    property real backdropLuminance: -1
    property real backdropLuminanceLow: -1
    property real backdropLuminanceHigh: -1
    property real glassOpacity: 0.93
    property var paletteOverrides: ({})

    Binding {
        target: Theme
        property: "backdropLuminance"
        value: win.backdropLuminance
    }
    Binding {
        target: Theme
        property: "backdropLuminanceLow"
        value: win.backdropLuminanceLow
    }
    Binding {
        target: Theme
        property: "backdropLuminanceHigh"
        value: win.backdropLuminanceHigh
    }
    Binding {
        target: Theme
        property: "glassOpacity"
        value: win.glassOpacity
    }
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
    Binding {
        target: Theme
        property: "focusStop"
        value: win.focusStop
    }
    Binding {
        target: Theme
        property: "accentName"
        value: win.accentName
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
    readonly property color target: Theme.target
    readonly property color shellSurface: Theme.shellSurface
    readonly property color logo: Theme.logo
    readonly property color stop0: Theme.spectrum[0]
    readonly property color stop1: Theme.spectrum[1]
    readonly property color stop2: Theme.spectrum[2]
    readonly property color stop3: Theme.spectrum[3]
    readonly property real focusFromAccent: Theme.difference(Theme.focus, Theme.accent)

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
        QVERIFY2(!matugenPalettes().isEmpty(), "the matugen palettes do not load");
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
        QCOMPARE(s.value("danger").value<QColor>(), QColor(QStringLiteral("#D80941")));
        // The light brand status colors are text: they keep 4.5:1 on the surface and the card.
        for (const char* status : {"danger", "success", "warning"}) {
            const QColor color = s.value(status).value<QColor>();
            for (const char* ground : {"surface", "card"}) {
                const double ratio = contrast(color, s.value(ground).value<QColor>());
                QVERIFY2(ratio >= 4.5,
                         qPrintable(QStringLiteral("%1 on %2: %3")
                                        .arg(QLatin1String(status), QLatin1String(ground))
                                        .arg(ratio, 0, 'f', 2)));
            }
        }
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
        // The system highlight is also the accent: the focus moves apart.
        QVERIFY(difference(s.value("focus").value<QColor>(), s.value("accent").value<QColor>()) >= 0.05);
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
        // The target is the purple, turned away from the system accent, not a
        // tint of the accent.
        const QColor target = s.value("target").value<QColor>();
        QVERIFY(difference(target, s.value("accent").value<QColor>()) >= 0.05);
        QVERIFY(difference(target, QColor(QStringLiteral("#A855F7"))) >= 0.05);
        // Accent, focus and target are not three tints of one hue.
        QVERIFY(difference(target, s.value("focus").value<QColor>()) >= 0.1);
        QVERIFY(difference(target, s.value("accent").value<QColor>()) >= 0.1);
        QVERIFY(contrast(target, s.value("surface").value<QColor>()) >= 3.0);
        QVERIFY(contrast(target, s.value("card").value<QColor>()) >= 3.0);
    }

    // In the light mode each ground reads the role one step higher than its name, as in the dark
    // mode: the window is surface_container (tone 94), the sidebar surface_container_high (92),
    // the card surface (98) and the field surface_container_highest (90). The desktop is
    // surface_dim. A palette without a role takes the next one.
    void aLightPaletteReadsTheLadder()
    {
        QmlScene s;
        QVERIFY(s.load(kScene));
        QVariantMap palette = matugenPalette(QStringLiteral("teal-tonal-spot"), QStringLiteral("light"));
        palette[QStringLiteral("dark")] = false;
        s.window()->setProperty("paletteOverrides", palette);
        QCOMPARE(s.value("isDark").toBool(), false);
        const struct
        {
            const char* ground;
            const char* role;
        } ladder[] = {{"desktop", "surface_dim"},
                      {"sidebar", "surface_container_high"},
                      {"surface", "surface_container"},
                      {"card", "surface"},
                      {"field", "surface_container_highest"}};
        for (const auto& step : ladder)
            QVERIFY2(s.value(step.ground).value<QColor>() == role(palette, step.role), step.ground);
        // The track is surface_variant, or surface_dim when surface_variant is almost the field.
        // Here the surface_variant of matugen is almost the field (0.012 apart in OKLab).
        QCOMPARE(s.value("track").value<QColor>(), role(palette, "surface_dim"));
        // A surface_variant that stands apart from the field is the track, also when surface_dim is
        // farther: a palette that the shell moved from its first format has the old field (tone 94),
        // surface_variant (90) and surface_dim (87).
        palette[QStringLiteral("surface_container_highest")] = QStringLiteral("#ecf2f4");
        palette[QStringLiteral("surface_variant")] = QStringLiteral("#dbe4e7");
        palette[QStringLiteral("surface_dim")] = QStringLiteral("#d5dbdd");
        s.window()->setProperty("paletteOverrides", palette);
        QCOMPARE(s.value("track").value<QColor>(), QColor(QStringLiteral("#dbe4e7")));

        // The fallbacks: the roles that a palette of fewer roles has.
        for (const char* name : {"surface_container_high", "surface_container_highest", "surface_variant"})
            palette.remove(QString::fromLatin1(name));
        s.window()->setProperty("paletteOverrides", palette);
        QCOMPARE(s.value("sidebar").value<QColor>(), role(palette, "surface_container_low"));
        QCOMPARE(s.value("field").value<QColor>(), role(palette, "surface_container"));
        QCOMPARE(s.value("track").value<QColor>(), role(palette, "surface_dim"));
        palette.remove(QStringLiteral("surface_container"));
        s.window()->setProperty("paletteOverrides", palette);
        QCOMPARE(s.value("surface").value<QColor>(), role(palette, "surface"));
    }

    // A palette that gives its mode decides `dark` with it. A mid-gray light
    // ground keeps the role names of the light mode.
    void aPaletteKeyDecidesTheMode()
    {
        QmlScene s;
        QVERIFY(s.load(kScene));
        QVariantMap palette = matugenPalette(QStringLiteral("teal-tonal-spot"), QStringLiteral("light"));
        palette[QStringLiteral("background")] = QStringLiteral("#7a7a7a");
        palette[QStringLiteral("surface_dim")] = QStringLiteral("#7a7a7a");
        s.window()->setProperty("paletteOverrides", palette);
        QCOMPARE(s.value("isDark").toBool(), true);
        palette[QStringLiteral("dark")] = false;
        s.window()->setProperty("paletteOverrides", palette);
        QCOMPARE(s.value("isDark").toBool(), false);
        QCOMPARE(s.value("card").value<QColor>(), role(palette, "surface"));
        QCOMPARE(s.value("surface").value<QColor>(), role(palette, "surface_container"));
        palette[QStringLiteral("dark")] = true;
        palette[QStringLiteral("background")] = QStringLiteral("#f5fafc");
        s.window()->setProperty("paletteOverrides", palette);
        QCOMPARE(s.value("isDark").toBool(), true);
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
        QCOMPARE(s.value("danger").value<QColor>(), QColor(QStringLiteral("#D80941")));
        QCOMPARE(s.value("success").value<QColor>(), QColor(QStringLiteral("#027C56")));
        QCOMPARE(s.value("warning").value<QColor>(), QColor(QStringLiteral("#B15103")));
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

    void systemSchemeKeepsTheAccentOfTheUser_data()
    {
        QTest::addColumn<QString>("scheme");
        QTest::addColumn<QColor>("own");
        for (const char* scheme : {"breeze-dark", "breeze-light", "flat-dark", "raised-light", "solarized-dark",
                                   "solarized-light", "gray-dark", "contrast-dark", "contrast-light"}) {
            for (const char* accent : {"#3DAEE9", "#26A269", "#E95420", "#FACC15", "#808080", "#0A0A0C", "#100020",
                                       "#F8F8FF", "#000000", "#FFFFFF"})
                QTest::addRow("%s %s", scheme, accent) << QString::fromLatin1(scheme) << QColor(QLatin1String(accent));
        }
    }

    // The accent changes its tone only, and only when it must. It is readable as text on the panel
    // and the card, and it stands out from the track. The track stands out from the panel and the
    // field, on the side of the text.
    void systemSchemeKeepsTheAccentOfTheUser()
    {
        QFETCH(QString, scheme);
        QFETCH(QColor, own);
        QGuiApplication::styleHints()->setColorScheme(scheme.endsWith(QLatin1String("-dark")) ? Qt::ColorScheme::Dark
                                                                                              : Qt::ColorScheme::Light);
        QGuiApplication::setPalette(makeSchemePalette(scheme, own));
        QmlScene s;
        QVERIFY(s.load(kScene));
        s.window()->setProperty("scheme", QStringLiteral("system"));
        const auto color = [&s](const char* name) {
            return s.value(name).value<QColor>();
        };
        const QColor accent = color("accent");
        const QColor track = color("track");
        const auto passes = [&](const QColor& c) {
            return contrast(c, color("surface")) >= 4.5 && contrast(c, color("card")) >= 4.5
                && contrast(c, track) >= 3.0;
        };
        QVERIFY2(passes(accent), qPrintable(accent.name() + QLatin1String(" on track ") + track.name()));
        if (passes(own)) {
            QCOMPARE(accent, own);
        } else if (scheme != QLatin1String("gray-dark")) {
            // The nearest tone that passes: one of the bounds is tight.
            const double spare = std::min({contrast(accent, color("surface")) - 4.5,
                                           contrast(accent, color("card")) - 4.5, contrast(accent, track) - 3.0});
            QVERIFY2(spare < 0.15, qPrintable(QString::number(spare)));
        }
        // On the grounds of a middle gray only an almost black tone passes, which holds little hue.
        if (chroma(own) > 0.04 && scheme != QLatin1String("gray-dark")) {
            QVERIFY2(chroma(accent) > 0.04, qPrintable(accent.name()));
            QVERIFY2(hueDistance(hue(own), hue(accent)) < 6.0,
                     qPrintable(own.name() + QLatin1Char(' ') + accent.name()));
        }
        if (chroma(own) < 0.001)
            QVERIFY2(chroma(accent) < 0.001, qPrintable(accent.name()));
        QVERIFY(contrast(color("ink"), accent) >= 4.5);
        // The focus is another tone of the accent.
        const QColor focus = color("focus");
        QVERIFY2(difference(focus, accent) >= 0.05, qPrintable(focus.name()));
        if (chroma(focus) > 0.04 && chroma(accent) > 0.04)
            QVERIFY2(hueDistance(hue(accent), hue(focus)) < 6.0,
                     qPrintable(accent.name() + QLatin1Char(' ') + focus.name()));
        for (const char* ground : {"desktop", "surface", "card", "field"})
            QVERIFY(contrast(focus, color(ground)) >= 3.0);
        for (const char* ground : {"surface", "card", "field"}) {
            QVERIFY2(contrast(track, color(ground)) >= 1.15,
                     qPrintable(track.name() + QLatin1String(" on ") + color(ground).name()));
            QVERIFY(contrast(track, color("text")) < contrast(color(ground), color("text")));
        }
        // The text of a key cap, and of an option that is off.
        const double onTrack = contrast(color("text"), track);
        if (scheme != QLatin1String("gray-dark"))
            QVERIFY2(onTrack >= 4.5, qPrintable(QString::number(onTrack)));
        QVERIFY2(contrast(color("muted"), track) >= std::min(4.5, onTrack), qPrintable(color("muted").name()));
        for (const char* ground : {"surface", "card"}) {
            const double muted = contrast(color("muted"), color(ground));
            QVERIFY2(muted >= 4.5 && muted <= contrast(color("text"), color(ground)),
                     qPrintable(color("muted").name()));
        }
        // The edge of a check box: muted when it is empty, the accent when it is marked.
        for (const char* ground : {"desktop", "sidebar", "surface", "card", "field", "track"}) {
            for (const char* edge : {"muted", "accent"}) {
                const double seen = contrast(color(edge), color(ground));
                QVERIFY2(seen >= 3.0,
                         qPrintable(
                             QStringLiteral("%1 on %2: %3").arg(QLatin1String(edge), QLatin1String(ground)).arg(seen)));
            }
        }
        // A Mid that stands out is the track.
        if (scheme == QLatin1String("breeze-light"))
            QCOMPARE(track, QColor(QStringLiteral("#C3C6CA")));
    }

    // A resting button has a visible shape on the page and on a card. The button of a color scheme
    // that stands apart from both stays as it is.
    void systemSchemeKeepsAFieldVisible_data()
    {
        QTest::addColumn<QString>("scheme");
        QTest::addColumn<bool>("keepsItsButton");
        QTest::newRow("breeze-dark") << QStringLiteral("breeze-dark") << true;
        QTest::newRow("breeze-light") << QStringLiteral("breeze-light") << false;
        QTest::newRow("flat-dark") << QStringLiteral("flat-dark") << false;
        QTest::newRow("raised-light") << QStringLiteral("raised-light") << false;
        QTest::newRow("solarized-dark") << QStringLiteral("solarized-dark") << false;
        QTest::newRow("solarized-light") << QStringLiteral("solarized-light") << false;
        QTest::newRow("gray-dark") << QStringLiteral("gray-dark") << false;
        QTest::newRow("contrast-dark") << QStringLiteral("contrast-dark") << false;
        QTest::newRow("contrast-light") << QStringLiteral("contrast-light") << false;
    }
    void systemSchemeKeepsAFieldVisible()
    {
        QFETCH(QString, scheme);
        QFETCH(bool, keepsItsButton);
        QGuiApplication::styleHints()->setColorScheme(scheme.endsWith(QLatin1String("-dark")) ? Qt::ColorScheme::Dark
                                                                                              : Qt::ColorScheme::Light);
        const QPalette pal = makeSchemePalette(scheme, QColor(QStringLiteral("#3DAEE9")));
        QGuiApplication::setPalette(pal);
        QmlScene s;
        QVERIFY(s.load(kScene));
        s.window()->setProperty("scheme", QStringLiteral("system"));
        const auto color = [&s](const char* name) {
            return s.value(name).value<QColor>();
        };
        const QColor field = color("field");
        // A picture of a layout has windows with this color on the desktop.
        for (const char* ground : {"surface", "card", "sidebar", "desktop"}) {
            const double seen = contrast(field, color(ground));
            QVERIFY2(seen >= 1.1,
                     qPrintable(QStringLiteral("%1 on %2: %3").arg(field.name(), QLatin1String(ground)).arg(seen)));
            // A small step, not a second track.
            if (!keepsItsButton && QLatin1String(ground) != QLatin1String("desktop"))
                QVERIFY2(seen < 1.4, qPrintable(field.name() + QLatin1Char(' ') + QString::number(seen)));
        }
        QCOMPARE(field == pal.color(QPalette::Button), keepsItsButton);
        QVERIFY2(contrast(color("text"), field) >= 4.5, qPrintable(color("text").name()));
        // The pointer changes the field to the track.
        QVERIFY2(contrast(color("track"), field) >= 1.15, qPrintable(color("track").name()));
        // The colors of the shell come as roles. They take nothing from the color scheme.
        for (const QString& mode : {QStringLiteral("dark"), QStringLiteral("light")}) {
            QVariantMap palette = matugenPalette(QStringLiteral("teal-tonal-spot"), mode);
            palette[QStringLiteral("dark")] = mode == QLatin1String("dark");
            s.window()->setProperty("paletteOverrides", palette);
            QCOMPARE(color("field"),
                     role(palette, mode == QLatin1String("dark") ? "surface_bright" : "surface_container_highest"));
        }
    }

    // Grounds where a step toward the text is wrong, and a button that only almost stands apart.
    void systemSchemeKeepsTheTextOfAField_data()
    {
        QTest::addColumn<QColor>("window");
        QTest::addColumn<QColor>("base");
        QTest::addColumn<QColor>("button");
        QTest::addColumn<QColor>("text");
        QTest::addColumn<bool>("keepsItsButton");
        const auto row = [](const char* name, const char* window, const char* base, const char* button,
                            const char* text, bool keeps) {
            QTest::newRow(name) << QColor(QLatin1String(window)) << QColor(QLatin1String(base))
                                << QColor(QLatin1String(button)) << QColor(QLatin1String(text)) << keeps;
        };
        row("white text on a middle gray", "#707070", "#707070", "#707070", "#FFFFFF", false);
        row("black text on a middle gray", "#808080", "#787878", "#808080", "#000000", false);
        row("a light window with a dark base", "#F0F0F0", "#202020", "#F0F0F0", "#202020", true);
        row("one dark and one middle gray", "#606060", "#787878", "#606060", "#FFFFFF", false);
        row("almost black on black", "#000000", "#000000", "#0A0A0A", "#FFFFFF", false);
    }
    void systemSchemeKeepsTheTextOfAField()
    {
        QFETCH(QColor, window);
        QFETCH(QColor, base);
        QFETCH(QColor, button);
        QFETCH(QColor, text);
        QFETCH(bool, keepsItsButton);
        QGuiApplication::styleHints()->setColorScheme(luminance(text) > luminance(window) ? Qt::ColorScheme::Dark
                                                                                          : Qt::ColorScheme::Light);
        QPalette pal = makeSchemePalette(QStringLiteral("breeze-dark"), QColor(QStringLiteral("#3DAEE9")));
        pal.setColor(QPalette::Window, window);
        pal.setColor(QPalette::Base, base);
        pal.setColor(QPalette::AlternateBase, base);
        pal.setColor(QPalette::Button, button);
        pal.setColor(QPalette::Mid, button);
        pal.setColor(QPalette::WindowText, text);
        QGuiApplication::setPalette(pal);
        QmlScene s;
        QVERIFY(s.load(kScene));
        s.window()->setProperty("scheme", QStringLiteral("system"));
        const QColor field = s.value("field").value<QColor>();
        QVERIFY2((field == button) == keepsItsButton, qPrintable(field.name()));
        const double read = contrast(s.value("text").value<QColor>(), field);
        QVERIFY2(read >= 4.5, qPrintable(field.name() + QLatin1Char(' ') + QString::number(read)));
        if (!keepsItsButton)
            QVERIFY2(contrast(field, window) >= 1.1 && contrast(field, base) >= 1.1, qPrintable(field.name()));
    }

    // Dark windows with white pages: no tone is readable on both. The accent is then the tone of its
    // hue with the most contrast.
    void systemSchemeKeepsTheHueWhenNoTonePasses_data()
    {
        QTest::addColumn<QColor>("own");
        for (const char* accent : {"#3DAEE9", "#0000FF", "#2563EB", "#E95420"})
            QTest::addRow("%s", accent) << QColor(QLatin1String(accent));
    }
    void systemSchemeKeepsTheHueWhenNoTonePasses()
    {
        QFETCH(QColor, own);
        QGuiApplication::styleHints()->setColorScheme(Qt::ColorScheme::Dark);
        QPalette pal = makeSchemePalette(QStringLiteral("breeze-dark"), own);
        pal.setColor(QPalette::Window, QColor(QStringLiteral("#3C3C3C")));
        pal.setColor(QPalette::Base, QColor(QStringLiteral("#FFFFFF")));
        QGuiApplication::setPalette(pal);
        QmlScene s;
        QVERIFY(s.load(kScene));
        s.window()->setProperty("scheme", QStringLiteral("system"));
        const QColor accent = s.value("accent").value<QColor>();
        const double least = std::min({contrast(accent, s.value("surface").value<QColor>()),
                                       contrast(accent, s.value("card").value<QColor>()),
                                       contrast(accent, s.value("track").value<QColor>())});
        QVERIFY2(least >= 3.2, qPrintable(accent.name() + QLatin1Char(' ') + QString::number(least)));
        QVERIFY2(hueDistance(hue(own), hue(accent)) < 6.0, qPrintable(accent.name()));
    }

    // The built-in schemes read nothing of the palette of the system.
    void builtInSchemesIgnoreTheSystemPalette()
    {
        QGuiApplication::styleHints()->setColorScheme(Qt::ColorScheme::Light);
        QGuiApplication::setPalette(
            makeSchemePalette(QStringLiteral("breeze-light"), QColor(QStringLiteral("#E95420"))));
        const struct
        {
            const char* role;
            const char* dark;
            const char* light;
        } roles[] = {
            {"desktop", "#ff050916", "#ffdde4ef"}, {"sidebar", "#ff060c1b", "#ffeef2f8"},
            {"surface", "#ff070f22", "#fff8fafc"}, {"card", "#ff0b1730", "#ffffffff"},
            {"field", "#ff101a36", "#ffeaeff7"},   {"track", "#ff18244a", "#ffd3dcea"},
            {"text", "#ffe6edff", "#ff0b1730"},    {"muted", "#ff94a3b8", "#ff4b5a75"},
            {"ink", "#ff050916", "#ffffffff"},     {"line", "#2494a3b8", "#210b1730"},
            {"hover", "#12e6edff", "#0f0b1730"},   {"shade", "#80000000", "#330b1730"},
            {"accent", "#ff3b82f6", "#ff2563eb"},  {"focus", "#ff22d3ee", "#ff0e7490"},
            {"target", "#ffc148df", "#ffac20d1"},  {"danger", "#fff43f5e", "#ffd80941"},
            {"success", "#ff34d399", "#ff027c56"}, {"warning", "#fffbbf24", "#ffb15103"},
        };
        QmlScene s;
        QVERIFY(s.load(kScene));
        QStringList changed;
        for (const bool dark : {true, false}) {
            s.window()->setProperty("scheme", dark ? QStringLiteral("dark") : QStringLiteral("light"));
            for (const auto& r : roles) {
                const QString now = s.value(r.role).value<QColor>().name(QColor::HexArgb);
                if (now != QLatin1String(dark ? r.dark : r.light))
                    changed += QStringLiteral("%1 %2 %3")
                                   .arg(QLatin1String(dark ? "dark" : "light"), QLatin1String(r.role), now);
            }
        }
        QVERIFY2(changed.isEmpty(), qPrintable(changed.join(QLatin1String(", "))));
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
    void builtInThemeKeepsTheBrand()
    {
        QmlScene s;
        QVERIFY(s.load(kScene));
        // With no palette, focus is the brand cyan and the spectrum is the
        // brand, in the two schemes. A drop target is the purple, turned away
        // from the accent.
        const auto turnedAway = [&s](const QColor& purple) {
            const QColor accent = s.value("accent").value<QColor>();
            const QColor target = s.value("target").value<QColor>();
            return difference(target, accent) > difference(purple, accent) && difference(target, purple) < 0.1
                && difference(target, s.value("focus").value<QColor>()) >= 0.1;
        };
        QCOMPARE(s.value("focus").value<QColor>(), QColor(QStringLiteral("#22D3EE")));
        QVERIFY(turnedAway(QColor(QStringLiteral("#A855F7"))));
        QCOMPARE(s.value("stop0").value<QColor>(), QColor(QStringLiteral("#22D3EE")));
        QCOMPARE(s.value("stop1").value<QColor>(), QColor(QStringLiteral("#3B82F6")));
        QCOMPARE(s.value("stop2").value<QColor>(), QColor(QStringLiteral("#A855F7")));
        QCOMPARE(s.value("stop3").value<QColor>(), QColor(QStringLiteral("#F43F5E")));
        QCOMPARE(s.value("success").value<QColor>(), QColor(QStringLiteral("#34D399")));
        QCOMPARE(s.value("warning").value<QColor>(), QColor(QStringLiteral("#FBBF24")));

        s.window()->setProperty("scheme", QStringLiteral("light"));
        QCOMPARE(s.value("focus").value<QColor>(), QColor(QStringLiteral("#0E7490")));
        QVERIFY(turnedAway(QColor(QStringLiteral("#9333EA"))));
        QCOMPARE(s.value("stop0").value<QColor>(), QColor(QStringLiteral("#22D3EE")));
    }

    // Focus, selection and a drop target look different in the brand theme
    // too, whatever accent the user chooses.
    void theBrandKeepsFocusAccentAndTargetApart()
    {
        QmlScene s;
        QVERIFY(s.load(kScene));
        for (const QString& scheme : {QStringLiteral("dark"), QStringLiteral("light")}) {
            s.window()->setProperty("scheme", scheme);
            for (const QString& accentName :
                 {QStringLiteral("blue"), QStringLiteral("cyan"), QStringLiteral("purple"), QStringLiteral("rose")}) {
                s.window()->setProperty("accentName", accentName);
                for (int stop = -1; stop < 4; ++stop) {
                    s.window()->setProperty("focusStop", stop);
                    const QString where = scheme + u' ' + accentName + u' ' + QString::number(stop);
                    const QColor accent = s.value("accent").value<QColor>();
                    const QColor focus = s.value("focus").value<QColor>();
                    const QColor target = s.value("target").value<QColor>();
                    QVERIFY2(difference(focus, accent) >= 0.05, qPrintable(where));
                    QVERIFY2(difference(target, accent) >= 0.05, qPrintable(where));
                    QVERIFY2(difference(target, focus) >= 0.1, qPrintable(where));
                    QVERIFY2(difference(focus, s.value("danger").value<QColor>()) >= 0.05, qPrintable(where));
                    for (const char* ground : {"surface", "card"})
                        QVERIFY2(contrast(target, s.value(ground).value<QColor>()) >= 3.0, qPrintable(where));
                }
            }
        }
        s.window()->setProperty("accentName", QStringLiteral("blue"));
        s.window()->setProperty("focusStop", -1);
        s.window()->setProperty("scheme", QStringLiteral("dark"));
    }

    // Accent, focus and target are three different hues, not three tints of
    // one: the system scheme, the brand with two accents and each matugen
    // palette. The table goes to the log of the test.
    void accentFocusAndTargetAreThreeColors()
    {
        QGuiApplication::styleHints()->setColorScheme(Qt::ColorScheme::Dark);
        QGuiApplication::setPalette(makeDarkPalette());
        // The colors are apart in OKLab, and a chromatic target has its own
        // hue: not a tint of the hue of the accent.
        const auto check = [](QmlScene& scene, const QString& where) {
            const QColor accent = scene.value("accent").value<QColor>();
            const QColor focus = scene.value("focus").value<QColor>();
            const QColor target = scene.value("target").value<QColor>();
            const auto chroma = [](const QColor& c) {
                const auto x = oklab(c);
                return std::hypot(x[1], x[2]);
            };
            const double hues = hueDistance(hue(target), hue(accent));
            // The least contrast of the focus on the grounds of a ring, and
            // of the target on the grounds of a drop.
            double focusContrast = 21.0;
            for (const char* ground : {"desktop", "surface", "card", "field"})
                focusContrast = std::min(focusContrast, contrast(focus, scene.value(ground).value<QColor>()));
            double targetContrast = 21.0;
            for (const char* ground : {"surface", "card"})
                targetContrast = std::min(targetContrast, contrast(target, scene.value(ground).value<QColor>()));
            qInfo().noquote() << where << "accent" << accent.name() << "focus" << focus.name() << "target"
                              << target.name() << "focus-accent" << QString::number(difference(focus, accent), 'f', 3)
                              << "target-accent" << QString::number(difference(target, accent), 'f', 3)
                              << "target-focus" << QString::number(difference(target, focus), 'f', 3)
                              << "target-accent hue" << QString::number(hues, 'f', 1) << "focus contrast"
                              << QString::number(focusContrast, 'f', 2) << "target contrast"
                              << QString::number(targetContrast, 'f', 2);
            QVERIFY2(focusContrast >= 3.0, qPrintable(where));
            QVERIFY2(targetContrast >= 3.0, qPrintable(where));
            QVERIFY2(difference(focus, accent) >= 0.05, qPrintable(where));
            QVERIFY2(difference(target, accent) >= 0.05, qPrintable(where));
            QVERIFY2(difference(target, focus) >= 0.1, qPrintable(where));
            if (chroma(accent) >= 0.05 && chroma(target) >= 0.05)
                QVERIFY2(hues >= kTargetHueDistance,
                         qPrintable(where + QStringLiteral(" hue ") + QString::number(hues)));
        };
        QmlScene s;
        QVERIFY(s.load(kScene));
        s.window()->setProperty("scheme", QStringLiteral("system"));
        check(s, QStringLiteral("system breeze-dark"));
        // Other system accents: two more in the blue band of Breeze, one
        // near the purple start (the turn is less than 15 degrees there) and
        // a pink one. Each target stays apart from its own focus.
        for (const char* accent : {"#2980B9", "#1D99F3", "#9B59B6", "#E93D82"}) {
            QPalette system = makeDarkPalette();
            system.setColor(QPalette::Accent, QColor(QString::fromLatin1(accent)));
            QGuiApplication::setPalette(system);
            QmlScene other;
            QVERIFY(other.load(kScene));
            other.window()->setProperty("scheme", QStringLiteral("system"));
            check(other, QStringLiteral("system ") + QString::fromLatin1(accent));
        }
        QGuiApplication::setPalette(makeDarkPalette());
        s.window()->setProperty("scheme", QStringLiteral("dark"));
        for (const QString& accentName :
             {QStringLiteral("cyan"), QStringLiteral("blue"), QStringLiteral("purple"), QStringLiteral("rose")}) {
            s.window()->setProperty("accentName", accentName);
            check(s, QStringLiteral("brand ") + accentName);
        }
        s.window()->setProperty("accentName", QStringLiteral("blue"));
        const QJsonObject& palettes = matugenPalettes();
        // A data file that does not load must not pass with no checks.
        QCOMPARE(palettes.size(), 42);
        for (auto it = palettes.begin(); it != palettes.end(); ++it) {
            for (const QString& mode : {QStringLiteral("dark"), QStringLiteral("light")}) {
                s.window()->setProperty("paletteOverrides", matugenPalette(it.key(), mode));
                check(s, it.key() + u' ' + mode);
            }
        }
    }

    // A status color turns away from an accent near it by 15 degrees at
    // most: the 30 degree turn is for the target only.
    void aStatusColorTurnsAwayByFifteenDegreesAtMost()
    {
        QmlScene s;
        QVERIFY(s.load(kScene));
        QVariantMap palette = matugenPalette(QStringLiteral("red-tonal-spot"), QStringLiteral("dark"));
        // The primary and the error are near the brand rose.
        palette[QStringLiteral("primary")] = QStringLiteral("#f0506a");
        palette[QStringLiteral("error")] = QStringLiteral("#f0506a");
        s.window()->setProperty("paletteOverrides", palette);
        const double rose = hue(QColor(QStringLiteral("#F43F5E")));
        const double error = hue(QColor(QStringLiteral("#f0506a")));
        const double danger = hue(s.value("danger").value<QColor>());
        const double turn = std::min(hueDistance(danger, rose), hueDistance(danger, error));
        QVERIFY2(turn <= 16.0, qPrintable(QString::number(turn)));
    }

    void focusStopSelectsAStopOfTheSpectrum()
    {
        QmlScene s;
        QVERIFY(s.load(kScene));
        s.window()->setProperty("focusStop", 0);
        QCOMPARE(s.value("focus").value<QColor>(), QColor(QStringLiteral("#22D3EE")));
        // The rose stop is the red of danger: the focus moves away from it.
        s.window()->setProperty("focusStop", 3);
        QVERIFY(difference(s.value("focus").value<QColor>(), s.value("danger").value<QColor>()) >= 0.05);

        // With a palette, the stop is a stop of the palette spectrum, with 3
        // to 1 on the grounds of the palette. A stop that is the accent (the
        // primary role) moves away from it, so focus and selection differ.
        const QVariantMap palette = matugenPalette(QStringLiteral("teal-tonal-spot"), QStringLiteral("light"));
        s.window()->setProperty("paletteOverrides", palette);
        for (int stop = 0; stop < 4; ++stop) {
            s.window()->setProperty("focusStop", stop);
            const QColor focus = s.value("focus").value<QColor>();
            QVERIFY2(difference(focus, s.value("accent").value<QColor>()) >= 0.05, qPrintable(QString::number(stop)));
            for (const char* ground : {"desktop", "surface", "card", "field"})
                QVERIFY2(contrast(focus, s.value(ground).value<QColor>()) >= 3.0, ground);
            // The target, the tertiary role, stays apart from a focus on the
            // tertiary stop.
            QVERIFY2(difference(s.value("target").value<QColor>(), focus) >= 0.1, qPrintable(QString::number(stop)));
        }
        // A danger of the palette is the red that the focus keeps apart from.
        s.window()->setProperty("focusStop", 2);
        QVariantMap red = palette;
        red[QStringLiteral("danger")] = s.value("stop2").value<QColor>().name();
        s.window()->setProperty("paletteOverrides", red);
        QVERIFY(difference(s.value("focus").value<QColor>(), s.value("stop2").value<QColor>()) >= 0.05);
        s.window()->setProperty("paletteOverrides", palette);
        s.window()->setProperty("focusStop", 2);
        QCOMPARE(s.value("focus").value<QColor>(), s.value("stop2").value<QColor>());
    }

    // A palette decides the focus in the system scheme too: its secondary,
    // with 3 to 1 on its own grounds.
    void aPaletteGivesTheFocusInTheSystemScheme()
    {
        QmlScene s;
        QVERIFY(s.load(kScene));
        const QVariantMap palette = matugenPalette(QStringLiteral("teal-tonal-spot"), QStringLiteral("dark"));
        s.window()->setProperty("paletteOverrides", palette);
        const QColor own = s.value("focus").value<QColor>();
        s.window()->setProperty("scheme", QStringLiteral("system"));
        QCOMPARE(s.value("focus").value<QColor>(), own);
        for (const char* ground : {"desktop", "surface", "card", "field"})
            QVERIFY2(contrast(own, s.value(ground).value<QColor>()) >= 3.0, ground);
    }

    // A palette without a tertiary role gives a target that does not look
    // like the selection.
    void aTargetWithoutTertiaryStaysApartFromTheAccent()
    {
        QmlScene s;
        QVERIFY(s.load(kScene));
        for (const QString& mode : {QStringLiteral("dark"), QStringLiteral("light")}) {
            QVariantMap palette = matugenPalette(QStringLiteral("teal-tonal-spot"), mode);
            palette.remove(QStringLiteral("tertiary"));
            s.window()->setProperty("paletteOverrides", palette);
            const QColor target = s.value("target").value<QColor>();
            QVERIFY2(difference(target, s.value("accent").value<QColor>()) >= 0.05, qPrintable(mode));
            for (const char* ground : {"surface", "card"})
                QVERIFY2(contrast(target, s.value(ground).value<QColor>()) >= 3.0, ground);
        }
    }

    void matugenPaletteRoles_data()
    {
        QTest::addColumn<QString>("name");
        QTest::addColumn<QString>("mode");
        for (const QString& name : matugenPalettes().keys()) {
            for (const QString& mode : {QStringLiteral("dark"), QStringLiteral("light")})
                QTest::addRow("%s-%s", qPrintable(name), qPrintable(mode)) << name << mode;
        }
    }

    void matugenPaletteRoles()
    {
        QFETCH(QString, name);
        QFETCH(QString, mode);
        const QVariantMap palette = matugenPalette(name, mode);
        QVERIFY(!palette.isEmpty());

        QmlScene s;
        QVERIFY(s.load(kScene));
        // The scheme is the other one on purpose: the palette decides.
        s.window()->setProperty("scheme",
                                mode == QLatin1String("dark") ? QStringLiteral("light") : QStringLiteral("dark"));
        s.window()->setProperty("paletteOverrides", palette);
        QCOMPARE(s.value("isDark").toBool(), mode == QLatin1String("dark"));

        // Each color as a reader of the theme gets it: 8 bits for each channel. The bounds
        // hold after that rounding.
        const auto c = [&s](const char* name) {
            return QColor(s.value(name).value<QColor>().name(QColor::HexArgb));
        };
        const QColor accent = c("accent");
        QCOMPARE(accent, role(palette, "primary"));
        QCOMPARE(c("text"), role(palette, "on_surface"));

        // Each ground in front is lighter: desktop, sidebar, surface, card.
        QVERIFY2(luminance(c("desktop")) < luminance(c("sidebar")), "desktop < sidebar");
        QVERIFY2(luminance(c("sidebar")) < luminance(c("surface")), "sidebar < surface");
        QVERIFY2(luminance(c("surface")) < luminance(c("card")), "surface < card");
        // A field and a track differ from the card that they are on.
        QVERIFY(c("field") != c("card"));
        QVERIFY(c("track") != c("card"));
        QVERIFY(c("track") != c("field"));
        // The text and the accent keep their contrast on the new grounds.
        for (const char* ground : {"surface", "card", "field"}) {
            QVERIFY2(contrast(c("text"), c(ground)) >= 4.5, ground);
            QVERIFY2(contrast(c("muted"), c(ground)) >= 4.5, ground);
            QVERIFY2(contrast(accent, c(ground)) >= 3.0, ground);
        }

        // Focus: the secondary role of the palette, or a tone of it, with 3 to
        // 1 on each ground that it is drawn on, and apart from the accent.
        const QColor focus = c("focus");
        for (const char* ground : {"desktop", "surface", "card", "field"})
            QVERIFY2(contrast(focus, c(ground)) >= 3.0,
                     qPrintable(
                         QStringLiteral("focus on %1: %2").arg(QLatin1String(ground)).arg(contrast(focus, c(ground)))));
        QVERIFY2(difference(focus, accent) >= 0.05, qPrintable(QString::number(difference(focus, accent))));
        QVERIFY2(std::abs(s.value("focusFromAccent").toDouble() - difference(focus, accent)) < 0.002,
                 "Theme.difference");
        // It also stays apart from the red of danger (the error role).
        QVERIFY(difference(focus, role(palette, "error")) >= 0.05);
        const QColor secondary = role(palette, "secondary");
        if (difference(secondary, accent) >= 0.05 && difference(secondary, role(palette, "error")) >= 0.05
            && contrast(secondary, c("desktop")) >= 3.0 && contrast(secondary, c("surface")) >= 3.0
            && contrast(secondary, c("card")) >= 3.0 && contrast(secondary, c("field")) >= 3.0) {
            QCOMPARE(focus, secondary);
        } else {
            QVERIFY(focus != secondary);
        }

        // A drop target: the tertiary role, 3 to 1 on the surface and the card.
        QVERIFY(contrast(c("target"), c("surface")) >= 3.0);
        QVERIFY(contrast(c("target"), c("card")) >= 3.0);
        QVERIFY(difference(c("target"), accent) >= 0.05);

        // The spectrum: primary, secondary, tertiary and the key color, each
        // 3 to 1 on the surface.
        const std::array<const char*, 4> stops{"stop0", "stop1", "stop2", "stop3"};
        for (const char* stop : stops)
            QVERIFY2(contrast(c(stop), c("surface")) >= 3.0, stop);
        QCOMPARE(c("stop0"), accent);
        QCOMPARE(c("stop1"), secondary);
        QVERIFY(c("stop0") != QColor(QStringLiteral("#22D3EE")));

        // The status colors keep their meaning: a hue near the brand color,
        // which the palette may move by 15 degrees at most (the band). They are
        // text, so they keep 4.5 to 1 on the surface and the card. The brand color
        // is the one of the mode. Danger also
        // stays apart from the accent.
        const bool dark = mode == QLatin1String("dark");
        const struct
        {
            const char* role;
            double brandHue;
        } statuses[] = {{"danger", hue(QColor(dark ? QStringLiteral("#F43F5E") : QStringLiteral("#D80941")))},
                        {"success", hue(QColor(dark ? QStringLiteral("#34D399") : QStringLiteral("#027C56")))},
                        {"warning", hue(QColor(dark ? QStringLiteral("#FBBF24") : QStringLiteral("#B15103")))}};
        for (const auto& status : statuses) {
            const QColor value = c(status.role);
            QVERIFY2(contrast(value, c("surface")) >= 4.5, status.role);
            QVERIFY2(contrast(value, c("card")) >= 4.5, status.role);
            QVERIFY2(hueDistance(hue(value), status.brandHue) <= 40.0,
                     qPrintable(QStringLiteral("%1 hue %2").arg(QLatin1String(status.role)).arg(hue(value))));
        }
        QVERIFY2(difference(c("danger"), accent) >= 0.08, qPrintable(QString::number(difference(c("danger"), accent))));
    }

    void focusMovesAwayFromAnAccentOfTheSameColor()
    {
        QmlScene s;
        QVERIFY(s.load(kScene));
        // A palette whose secondary is its primary: the focus must still differ.
        QVariantMap palette = matugenPalette(QStringLiteral("navy-tonal-spot"), QStringLiteral("dark"));
        palette.insert(QStringLiteral("secondary"), palette.value(QStringLiteral("primary")));
        s.window()->setProperty("paletteOverrides", palette);
        const QColor focus = s.value("focus").value<QColor>();
        QVERIFY2(difference(focus, s.value("accent").value<QColor>()) >= 0.05, qPrintable(focus.name()));
        QVERIFY(contrast(focus, s.value("surface").value<QColor>()) >= 3.0);
    }

    void focusMovesForContrast()
    {
        QmlScene s;
        QVERIFY(s.load(kScene));
        // A secondary with the color of the card has no contrast at all.
        QVariantMap palette = matugenPalette(QStringLiteral("teal-tonal-spot"), QStringLiteral("light"));
        palette.insert(QStringLiteral("secondary"), palette.value(QStringLiteral("surface_container_lowest")));
        s.window()->setProperty("paletteOverrides", palette);
        const QColor focus = s.value("focus").value<QColor>();
        for (const char* ground : {"desktop", "surface", "card", "field"})
            QVERIFY2(contrast(focus, s.value(ground).value<QColor>()) >= 3.0, ground);
    }

    void dangerLeavesAnAccentOfTheSameRed()
    {
        QmlScene s;
        QVERIFY(s.load(kScene));
        // In the red palette, matugen gives error the color of primary.
        const QVariantMap palette = matugenPalette(QStringLiteral("red-tonal-spot"), QStringLiteral("dark"));
        QVERIFY(difference(role(palette, "error"), role(palette, "primary")) < 0.01);
        s.window()->setProperty("paletteOverrides", palette);
        QVERIFY(difference(s.value("danger").value<QColor>(), s.value("accent").value<QColor>()) >= 0.08);
    }

    // Glass over a white and over a black wallpaper shows the lightness of the
    // opaque surface, so text keeps its contrast.
    void glassKeepsItsLightnessOverTheBackdrop_data()
    {
        QTest::addColumn<QString>("scheme");
        QTest::addColumn<QString>("palette");
        QTest::addColumn<double>("backdrop");
        for (const auto& scheme : {QStringLiteral("dark"), QStringLiteral("light")}) {
            for (const auto& palette : {QString(), QStringLiteral("teal-tonal-spot"), QStringLiteral("red-content")}) {
                for (const double backdrop : {0.002, 0.95}) {
                    const QString name = palette.isEmpty() ? QStringLiteral("built-in") : palette;
                    QTest::addRow("%s %s %.3f", qPrintable(name), qPrintable(scheme), backdrop)
                        << scheme << palette << backdrop;
                }
            }
        }
    }

    void glassKeepsItsLightnessOverTheBackdrop()
    {
        QFETCH(QString, scheme);
        QFETCH(QString, palette);
        QFETCH(double, backdrop);
        QmlScene s;
        QVERIFY(s.load(kScene));
        s.window()->setProperty("scheme", scheme);
        if (!palette.isEmpty())
            s.window()->setProperty("paletteOverrides", matugenPalette(palette, scheme));
        const QColor surface = s.value("surface").value<QColor>();
        const QColor text = s.value("text").value<QColor>();
        const auto gamma = [](double v) {
            return v <= 0.0031308 ? 12.92 * v : 1.055 * std::pow(v, 1.0 / 2.4) - 0.055;
        };
        const double w = gamma(backdrop);
        // The glass as the eye sees it: blended over a gray backdrop.
        const auto shown = [w](const QColor& glass) {
            const double a = glass.alphaF();
            return QColor::fromRgbF(float(a * glass.redF() + (1 - a) * w), float(a * glass.greenF() + (1 - a) * w),
                                    float(a * glass.blueF() + (1 - a) * w));
        };
        const QColor plain = shown(s.value("shellSurface").value<QColor>());
        s.window()->setProperty("backdropLuminance", backdrop);
        const QColor glass = s.value("shellSurface").value<QColor>();
        QVERIFY(glass.alphaF() >= 0.93f);
        const QColor corrected = shown(glass);
        const double opaque = contrast(text, surface);
        // Without the correction, a backdrop of the other mode moves the
        // text contrast.
        const bool adverse = (scheme == QLatin1String("dark")) == (backdrop > 0.5);
        if (adverse)
            QVERIFY2(std::abs(contrast(text, plain) - opaque) / opaque > 0.04,
                     qPrintable(QStringLiteral("%1 vs %2").arg(contrast(text, plain)).arg(opaque)));
        QVERIFY2(std::abs(contrast(text, corrected) - opaque) / opaque < 0.02,
                 qPrintable(QStringLiteral("%1 vs %2").arg(contrast(text, corrected)).arg(opaque)));
        QVERIFY(contrast(text, corrected) >= 4.5);
    }

    // Light glass is almost opaque, so that a resting button stays visible over a dark backdrop. Dark glass, and glass
    // that knows its backdrop, keep the opacity 0.93.
    void lightGlassKeepsARestingButtonVisible()
    {
        QmlScene s;
        QVERIFY(s.load(QByteArrayLiteral(R"(
import QtQuick
import Phosphor.Design

Window {
    property string scheme: "dark"
    property real backdropLuminance: -1
    readonly property color glass: Theme.shellSurface
    readonly property real opacityOfGlass: Theme.glassOpacity
    readonly property color button: Theme.field
    readonly property color overBlack: Qt.tint("black", Theme.shellSurface)

    Binding {
        target: Theme
        property: "scheme"
        value: scheme
    }
    Binding {
        target: Theme
        property: "backdropLuminance"
        value: backdropLuminance
    }
}
)")));
        const auto alpha = [&s] {
            return s.value("glass").value<QColor>().alphaF();
        };
        QVERIFY(qAbs(alpha() - 0.93f) < 1e-3f);
        s.window()->setProperty("scheme", QStringLiteral("light"));
        QVERIFY(qAbs(alpha() - 0.99f) < 1e-3f);
        const QColor button = s.value("button").value<QColor>();
        const QColor panel = s.value("overBlack").value<QColor>();
        QVERIFY2(luminance(panel) > luminance(button), qPrintable(panel.name()));
        QVERIFY2(contrast(panel, button) >= 1.07, qPrintable(panel.name()));
        // Glass over a known backdrop starts from 0.93 and adapts from there.
        s.window()->setProperty("backdropLuminance", 0.5);
        QCOMPARE(s.value("opacityOfGlass").toDouble(), 0.93);
    }

    // Glass that knows the lightest and the darkest part of the backdrop lets the backdrop show
    // through, as far as the text and the muted text keep their contrast over the worst part.
    void openGlassKeepsTheTextOverTheWorstPart_data()
    {
        QTest::addColumn<QString>("scheme");
        QTest::addColumn<QString>("palette");
        QTest::addColumn<double>("mean");
        QTest::addColumn<double>("low");
        QTest::addColumn<double>("high");
        const struct
        {
            const char* scheme;
            double mean, low, high;
        } backdrops[] = {{"dark", 0.05, 0.001, 0.08}, {"dark", 0.25, 0.01, 0.72}, {"dark", 0.6, 0.2, 1.0},
                         {"light", 0.85, 0.7, 0.95},  {"light", 0.5, 0.007, 0.9}, {"light", 0.05, 0.0, 0.3}};
        for (const auto& b : backdrops) {
            for (const auto& palette : {QString(), QStringLiteral("teal-tonal-spot"), QStringLiteral("red-content")}) {
                const QString name = palette.isEmpty() ? QStringLiteral("built-in") : palette;
                QTest::addRow("%s %s %.2f %.3f %.2f", qPrintable(name), b.scheme, b.mean, b.low, b.high)
                    << QString::fromLatin1(b.scheme) << palette << b.mean << b.low << b.high;
            }
        }
    }

    void openGlassKeepsTheTextOverTheWorstPart()
    {
        QFETCH(QString, scheme);
        QFETCH(QString, palette);
        QFETCH(double, mean);
        QFETCH(double, low);
        QFETCH(double, high);
        QmlScene s;
        QVERIFY(s.load(kScene));
        s.window()->setProperty("scheme", scheme);
        if (!palette.isEmpty())
            s.window()->setProperty("paletteOverrides", matugenPalette(palette, scheme));
        s.window()->setProperty("glassOpacity", 0.78);
        s.window()->setProperty("backdropLuminance", mean);
        s.window()->setProperty("backdropLuminanceLow", low);
        s.window()->setProperty("backdropLuminanceHigh", high);
        const QColor glass = s.value("shellSurface").value<QColor>();
        // Where no share of the backdrop keeps the contrast, the glass becomes more opaque.
        QVERIFY(glass.alphaF() >= 0.78f - 1e-3f);
        const auto gamma = [](double v) {
            return v <= 0.0031308 ? 12.92 * v : 1.055 * std::pow(v, 1.0 / 2.4) - 0.055;
        };
        const auto shown = [&glass](double w) {
            const double a = glass.alphaF();
            return QColor::fromRgbF(float(a * glass.redF() + (1 - a) * w), float(a * glass.greenF() + (1 - a) * w),
                                    float(a * glass.blueF() + (1 - a) * w));
        };
        const bool dark = scheme == QLatin1String("dark");
        const QColor worst = shown(gamma(dark ? high : low));
        for (const char* role : {"text", "muted"}) {
            const QColor fg = s.value(role).value<QColor>();
            QVERIFY2(contrast(fg, worst) >= 4.5,
                     qPrintable(QStringLiteral("%1 %2").arg(QLatin1String(role)).arg(contrast(fg, worst))));
        }
        // With room for it, the glass over the mean backdrop moves toward that backdrop.
        if (dark && high < 0.1) {
            const QColor surface = s.value("surface").value<QColor>();
            QVERIFY2(luminance(shown(gamma(mean))) > luminance(surface) * 1.05,
                     qPrintable(QStringLiteral("%1 vs %2").arg(luminance(shown(gamma(mean)))).arg(luminance(surface))));
        }
    }

    // Thin glass over a dark wallpaper with a white part: no share keeps the text, so the
    // glass becomes more opaque until it does.
    void openGlassBecomesOpaqueWhenNoShareIsEnough()
    {
        QmlScene s;
        QVERIFY(s.load(kScene));
        s.window()->setProperty("paletteOverrides",
                                matugenPalette(QStringLiteral("teal-tonal-spot"), QStringLiteral("dark")));
        s.window()->setProperty("glassOpacity", 0.5);
        s.window()->setProperty("backdropLuminance", 0.02);
        s.window()->setProperty("backdropLuminanceLow", 0.0);
        s.window()->setProperty("backdropLuminanceHigh", 1.0);
        const QColor glass = s.value("shellSurface").value<QColor>();
        QVERIFY2(glass.alphaF() > 0.5f, qPrintable(QString::number(glass.alphaF())));
        const double a = glass.alphaF();
        const QColor shown = QColor::fromRgbF(float(a * glass.redF() + (1 - a)), float(a * glass.greenF() + (1 - a)),
                                              float(a * glass.blueF() + (1 - a)));
        for (const char* role : {"text", "muted"})
            QVERIFY2(contrast(s.value(role).value<QColor>(), shown) >= 4.5, role);
    }

    void paletteBrandStopsWin()
    {
        QmlScene s;
        QVERIFY(s.load(kScene));
        QVariantMap palette = matugenPalette(QStringLiteral("teal-tonal-spot"), QStringLiteral("dark"));
        palette.insert(QStringLiteral("brand_stop_0"), QStringLiteral("#E8C988"));
        palette.insert(QStringLiteral("brand_stop_3"), QStringLiteral("#D27B83"));
        s.window()->setProperty("paletteOverrides", palette);
        QCOMPARE(s.value("stop0").value<QColor>(), QColor(QStringLiteral("#E8C988")));
        QCOMPARE(s.value("stop1").value<QColor>(), role(palette, "secondary"));
        QCOMPARE(s.value("stop3").value<QColor>(), QColor(QStringLiteral("#D27B83")));
    }

    void theLogoIsTheBrandCyan_data()
    {
        QTest::addColumn<QString>("scheme");
        QTest::addColumn<QColor>("cyan");
        QTest::newRow("dark") << QStringLiteral("dark") << QColor(QStringLiteral("#22D3EE"));
        QTest::newRow("light") << QStringLiteral("light") << QColor(QStringLiteral("#0E7490"));
    }

    // The logo is the cyan of the scheme. A shell publishes the brand as a palette
    // too, with the bright stop in the two modes, and the logo stays that cyan.
    void theLogoIsTheBrandCyan()
    {
        QFETCH(QString, scheme);
        QFETCH(QColor, cyan);
        QmlScene s;
        QVERIFY(s.load(kScene));
        s.window()->setProperty("scheme", scheme);
        QCOMPARE(s.value("logo").value<QColor>(), cyan);
        s.window()->setProperty("paletteOverrides",
                                QVariantMap{{QStringLiteral("dark"), scheme == QLatin1String("dark")},
                                            {QStringLiteral("primary"), QStringLiteral("#2563EB")},
                                            {QStringLiteral("brand_stop_0"), QStringLiteral("#22D3EE")}});
        QCOMPARE(s.value("logo").value<QColor>(), cyan);
        // A palette that has only a state color does not change the brand.
        s.window()->setProperty("paletteOverrides", QVariantMap{{QStringLiteral("focus"), QStringLiteral("#A855F7")}});
        QCOMPARE(s.value("logo").value<QColor>(), cyan);
    }

    void theLogoFollowsAPalette_data()
    {
        matugenPaletteRoles_data();
    }

    void theLogoFollowsAPalette()
    {
        QFETCH(QString, name);
        QFETCH(QString, mode);
        QVariantMap palette = matugenPalette(name, mode);
        QmlScene s;
        QVERIFY(s.load(kScene));
        s.window()->setProperty("paletteOverrides", palette);
        const auto c = [&s](const char* property) {
            return s.value(property).value<QColor>();
        };
        // The primary role of each of these palettes has the contrast on the two grounds.
        QCOMPARE(c("logo"), c("stop0"));
        QVERIFY(contrast(c("logo"), c("surface")) >= 3.0);
        QVERIFY(contrast(c("logo"), c("sidebar")) >= 3.0);

        // Theme.spectrum has a stop of the palette as it is. The logo gets its contrast.
        const QColor weak = c("surface");
        palette.insert(QStringLiteral("brand_stop_0"), weak);
        s.window()->setProperty("paletteOverrides", palette);
        QCOMPARE(c("stop0"), weak);
        QVERIFY(contrast(c("logo"), c("surface")) >= 3.0);
        QVERIFY(contrast(c("logo"), c("sidebar")) >= 3.0);
    }

    void theLogoKeepsItsContrastOnTheGlass_data()
    {
        openGlassKeepsTheTextOverTheWorstPart_data();
    }

    // The glass shows a part of the wallpaper, and the logo of the bar is on the glass.
    void theLogoKeepsItsContrastOnTheGlass()
    {
        QFETCH(QString, scheme);
        QFETCH(QString, palette);
        QFETCH(double, mean);
        QFETCH(double, low);
        QFETCH(double, high);
        QmlScene s;
        QVERIFY(s.load(kScene));
        s.window()->setProperty("scheme", scheme);
        const bool dark = scheme == QLatin1String("dark");
        if (!palette.isEmpty()) {
            QVariantMap roles = matugenPalette(palette, scheme);
            // A gray that has little more than the contrast on the opaque surface.
            roles.insert(QStringLiteral("brand_stop_0"), dark ? QStringLiteral("#7A7A7A") : QStringLiteral("#808080"));
            s.window()->setProperty("paletteOverrides", roles);
        }
        s.window()->setProperty("glassOpacity", 0.78);
        s.window()->setProperty("backdropLuminance", mean);
        s.window()->setProperty("backdropLuminanceLow", low);
        s.window()->setProperty("backdropLuminanceHigh", high);
        const QColor logo = s.value("logo").value<QColor>();
        if (palette.isEmpty()) {
            // The brand keeps its cyan over each wallpaper.
            QCOMPARE(logo, QColor(dark ? QStringLiteral("#22D3EE") : QStringLiteral("#0E7490")));
            return;
        }
        const QColor glass = s.value("shellSurface").value<QColor>();
        const double part = dark ? high : low;
        const double w = part <= 0.0031308 ? 12.92 * part : 1.055 * std::pow(part, 1.0 / 2.4) - 0.055;
        const double a = glass.alphaF();
        const QColor shown =
            QColor::fromRgbF(float(a * glass.redF() + (1 - a) * w), float(a * glass.greenF() + (1 - a) * w),
                             float(a * glass.blueF() + (1 - a) * w));
        // The test rounds the glass to 8 bits for each channel, so the bound has a small margin.
        QVERIFY2(contrast(logo, shown) >= 2.95, qPrintable(QString::number(contrast(logo, shown))));
    }

    // With only the mean luminance, the logo has its contrast over that mean. It does not become
    // darker than that, as it would over a black part.
    void theLogoUsesTheMeanWithNoWorstPart()
    {
        QmlScene s;
        QVERIFY(s.load(kScene));
        QVariantMap roles = matugenPalette(QStringLiteral("teal-tonal-spot"), QStringLiteral("light"));
        roles.insert(QStringLiteral("brand_stop_0"), QStringLiteral("#808080"));
        s.window()->setProperty("paletteOverrides", roles);
        const QColor onSurface = s.value("logo").value<QColor>();
        s.window()->setProperty("glassOpacity", 0.78);
        s.window()->setProperty("backdropLuminance", 0.9);
        const QColor logo = s.value("logo").value<QColor>();
        QCOMPARE(logo, onSurface);
    }
};

QTEST_MAIN(TestTheme)
#include "test_theme.moc"
