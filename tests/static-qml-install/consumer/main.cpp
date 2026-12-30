// SPDX-FileCopyrightText: 2026 Phosphor Works Team
// SPDX-License-Identifier: LGPL-2.1-or-later

#include <PhosphorDesign/Fonts.h>

#include <QFontDatabase>
#include <QGuiApplication>
#include <QJsonArray>
#include <QPluginLoader>
#include <QQmlComponent>
#include <QQmlEngine>
#include <QStringList>
#include <QUrl>

#include <cstdio>
#include <memory>

int main(int argc, char* argv[])
{
    QGuiApplication app(argc, argv);

    QStringList linked;
    const auto plugins = QPluginLoader::staticPlugins();
    for (const QStaticPlugin& plugin : plugins) {
        const QJsonArray uris = plugin.metaData().value(QLatin1String("uri")).toArray();
        for (const auto& uri : uris) {
            linked.append(uri.toString());
        }
    }
    const QStringList expected{
        QStringLiteral("Phosphor.Design"),
        QStringLiteral("Phosphor.Style"),
        QStringLiteral("Phosphor.Settings"),
    };
    bool ok = true;
    for (const QString& uri : expected) {
        if (!linked.contains(uri)) {
            std::fprintf(stderr, "no static plugin for %s is linked\n", qPrintable(uri));
            ok = false;
        }
    }
    if (!ok) {
        return 1;
    }

    QQmlEngine engine;
    QQmlComponent component(&engine, QUrl::fromLocalFile(QStringLiteral(MAIN_QML)));
    std::unique_ptr<QObject> root(component.create());
    if (!root) {
        std::fprintf(stderr, "main.qml: %s\n", qPrintable(component.errorString()));
        return 1;
    }
    // A C++ type of Phosphor.Design. Without it Theme keeps its own
    // colors with no warning, so the load above passes also when the
    // registration of the type is missing from the installed module.
    QQmlComponent desktop(&engine, QStringLiteral("Phosphor.Design"), QStringLiteral("DesktopAppearance"));
    if (!desktop.isReady()) {
        std::fprintf(stderr, "Phosphor.Design has no DesktopAppearance: %s\n", qPrintable(desktop.errorString()));
        return 1;
    }
    // The installed header and library, and the font files in the resources.
    if (!PhosphorDesign::registerFonts() || PhosphorDesign::uiFontFamily() != QLatin1String("Manrope")
        || !QFontDatabase::hasFamily(QStringLiteral("JetBrains Mono"))) {
        std::fprintf(stderr, "the installed module has no bundled fonts\n");
        return 1;
    }
    std::printf("loaded %s, and DesktopAppearance\n", qPrintable(expected.join(QLatin1String(", "))));
    return 0;
}
