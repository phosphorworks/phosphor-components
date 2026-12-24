// SPDX-FileCopyrightText: 2026 Phosphor Works Team
// SPDX-License-Identifier: LGPL-2.1-or-later

// A program that exits while the application still lives: std::exit() after
// QML loaded, or an application object that the program never destroys. The
// end of the application never comes, so the exit itself must stop the thread
// of the source. A thread that still runs while the exit destroys the static
// objects of Qt crashes the program, but only in a few of 1000 runs. So the
// test does not wait for a crash: it looks whether the thread ended.

#include "DesktopAppearance.h"
#include "DesktopAppearanceSource.h"

#include <QCoreApplication>
#include <QDir>
#include <QElapsedTimer>
#include <QFile>
#include <QThread>

#include <cstdio>
#include <cstdlib>

using PhosphorDesign::DesktopAppearance;
using PhosphorDesign::DesktopAppearanceSource;

namespace {

const QThread* sourceThread = nullptr;

// Runs at the exit, after each exit handler that the source registered: the
// last handler that a program registers runs first.
void checkThreadAtExit()
{
    if (sourceThread && !sourceThread->isFinished()) {
        std::fprintf(stderr, "FAIL: the thread of the source runs during the exit\n");
        std::fflush(stderr);
        std::_Exit(1);
    }
}

} // namespace

int main(int argc, char** argv)
{
    if (std::atexit(&checkThreadAtExit) != 0) {
        std::fprintf(stderr, "FAIL: no exit handler\n");
        return 1;
    }
    QCoreApplication app(argc, argv);
    // A socket in a directory that is not there: the exit skips every
    // destructor, so the test makes nothing that it must remove. The source
    // still starts its thread and looks for the socket at its slow pace.
    const QString socket = QDir::current().filePath(QStringLiteral("no-such-directory/phosphor-appearance.sock"));
    qputenv("PHOSPHOR_APPEARANCE_SOCKET", QFile::encodeName(socket));
    DesktopAppearance reader;
    reader.setActive(true);
    QCoreApplication::processEvents(); // the first acquire comes one turn later
    const DesktopAppearanceSource* source = DesktopAppearanceSource::existing();
    if (!source) {
        std::fprintf(stderr, "FAIL: an active reader made no source\n");
        return 1;
    }
    // The thread of the source runs its event loop.
    QElapsedTimer clock;
    clock.start();
    while (!source->thread()->isRunning() && clock.elapsed() < 5000) {
        QThread::msleep(1);
    }
    if (!source->thread()->isRunning()) {
        std::fprintf(stderr, "FAIL: the thread of the source does not run\n");
        return 1;
    }
    sourceThread = source->thread();
    std::printf("PASS if the exit stops the thread and does not abort\n");
    std::fflush(stdout);
    // No destructor of this scope runs: the application never ends.
    std::exit(0);
}
