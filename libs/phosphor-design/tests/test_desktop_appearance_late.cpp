// SPDX-FileCopyrightText: 2026 Phosphor Works Team
// SPDX-License-Identifier: LGPL-2.1-or-later

// A reader that outlives the application, as a QML engine does that is
// destroyed after QCoreApplication: the source of the process ends with the
// application, and nothing makes it again. A thread that started after the
// end would still run at the exit of the program, and Qt aborts then.

#include "DesktopAppearance.h"
#include "DesktopAppearanceSource.h"

#include <QCoreApplication>
#include <QTemporaryDir>

#include <cstdio>
#include <memory>

using PhosphorDesign::DesktopAppearance;
using PhosphorDesign::DesktopAppearanceSource;

namespace {

int fail(const char* what)
{
    std::fprintf(stderr, "FAIL: %s\n", what);
    return 1;
}

} // namespace

int main(int argc, char** argv)
{
    std::unique_ptr<DesktopAppearance> late;
    {
        QCoreApplication app(argc, argv);
        QTemporaryDir dir;
        if (!dir.isValid()) {
            return fail("no temporary directory");
        }
        qputenv("PHOSPHOR_APPEARANCE_SOCKET", dir.filePath(QStringLiteral("phosphor-appearance.sock")).toUtf8());
        {
            // A reader that its host turns off in the same turn, as a window
            // in colors of its own: no source, and no thread.
            DesktopAppearance own;
            own.setActive(true);
            own.setActive(false);
            QCoreApplication::processEvents();
            if (DesktopAppearanceSource::existing()) {
                return fail("a reader that stopped in its first turn made the source");
            }
        }
        late = std::make_unique<DesktopAppearance>();
        late->setActive(true);
        QCoreApplication::processEvents(); // the first acquire comes one turn later
        if (!DesktopAppearanceSource::existing()) {
            return fail("an active reader made no source");
        }
    }
    // The application ended, and the source with it.
    if (DesktopAppearanceSource::existing()) {
        return fail("the source outlived the application");
    }
    if (DesktopAppearanceSource::instance()) {
        return fail("a source was made after the end of the application");
    }
    // The reader that is left can still change, and go, without a source.
    late->setActive(false);
    late->setActive(true);
    if (late->available() || late->connected()) {
        return fail("a reader follows after the end of the application");
    }
    late.reset();
    if (DesktopAppearanceSource::existing()) {
        return fail("a source was made after the end of the application");
    }
    std::printf("PASS: no source after the end of the application\n");
    return 0;
}
