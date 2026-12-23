// SPDX-FileCopyrightText: 2026 Phosphor Works Team
// SPDX-License-Identifier: LGPL-2.1-or-later

// What a program gets from the fonts of Phosphor.Design when it does not link the
// module, but loads it from an import directory.

#pragma once

#include "QmlScene.h"

#include <QFontDatabase>

inline void checkModuleFonts(const QString& importDirectory)
{
    QmlScene scene;
    scene.engine().addImportPath(importDirectory);
    QVERIFY(scene.load(QByteArrayLiteral(R"(
import QtQuick
import Phosphor.Design

Window {
    width: 200
    height: 120
    property string uiFont
    onUiFontChanged: Metrics.uiFont = uiFont
    readonly property string fontUi: Metrics.fontUi
    readonly property string fontMono: Metrics.fontMono
    readonly property int weightStrong: Metrics.weightStrong
    readonly property int weightStrongMono: Metrics.weightStrongMono
}
)")));
    QCOMPARE(scene.root()->property("fontUi").toString(), QStringLiteral("Manrope"));
    QCOMPARE(scene.root()->property("fontMono").toString(), QStringLiteral("JetBrains Mono"));
    QCOMPARE(scene.root()->property("weightStrong").toInt(), 600);
    QCOMPARE(scene.root()->property("weightStrongMono").toInt(), 600);
    QVERIFY(QFontDatabase::styles(QStringLiteral("Manrope")).contains(QStringLiteral("SemiBold")));
    QVERIFY(QFontDatabase::styles(QStringLiteral("JetBrains Mono")).contains(QStringLiteral("SemiBold")));

    // The font of the user, set from the program.
    QVERIFY(scene.root()->setProperty("uiFont", QStringLiteral("JetBrains Mono")));
    QCOMPARE(scene.root()->property("fontUi").toString(), QStringLiteral("JetBrains Mono"));
}
