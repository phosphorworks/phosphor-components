// SPDX-FileCopyrightText: 2026 Phosphor Works Team
// SPDX-License-Identifier: LGPL-2.1-or-later

// Theme follows the appearance of the desktop shell: the order of an app's own
// palette, the desktop and the app's own scheme, the opt-out, the withdrawal,
// a real matugen palette that arrives over the socket, and a host that turns
// the follow off and on. The stand-in for the shell is a phosphor-ipc router
// on a private socket.

#include "DesktopAppearanceSource.h"
#include "QmlScene.h"

#include <PhosphorIpc/IpcRouter.h>

#include <QColor>
#include <QFile>
#include <QGuiApplication>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QPalette>
#include <QScopeGuard>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QtQml/QQmlExtensionPlugin>

#include <cstring>
#include <memory>

#include <sys/socket.h>
#include <sys/un.h>
#include <unistd.h>

Q_IMPORT_QML_PLUGIN(Phosphor_DesignPlugin)

using PhosphorDesign::DesktopAppearanceSource;

namespace {

const QByteArray kScene = QByteArrayLiteral(R"(
import QtQuick
import Phosphor.Design

Window {
    id: win
    width: 200
    height: 120

    property bool follow: true
    property var own: ({})
    property int ownFocusStop: -1
    property string ownScheme: "dark"

    readonly property QtObject theme: Theme
    readonly property bool desktopActive: Theme.desktopActive
    readonly property bool dark: Theme.dark
    readonly property color accent: Theme.accent
    readonly property color focus: Theme.focus
    readonly property color surface: Theme.surface
    readonly property color text: Theme.text
    readonly property color stop2: Theme.spectrum[2]
    readonly property color brandBlue: Theme.blue
    readonly property color brandCyan: Theme.cyan

    // The accent when the change of desktopAnswered is told.
    property color accentAtAnswer
    Connections {
        target: Theme
        function onDesktopAnsweredChanged() { win.accentAtAnswer = Theme.accent }
    }

    Binding { target: Theme; property: "followDesktop"; value: win.follow }
    Binding { target: Theme; property: "palette"; value: win.own }
    Binding { target: Theme; property: "focusStop"; value: win.ownFocusStop }
    Binding { target: Theme; property: "scheme"; value: win.ownScheme }
}
)");

QString wire(const QColor& color)
{
    return color.name(QColor::HexArgb);
}

// A real matugen palette of the test data, as the shell sends it.
QJsonObject matugenRoles(const QString& name, const QString& mode)
{
    QFile file(QStringLiteral(PHOSPHOR_DESIGN_TEST_DATA "/matugen-palettes.json"));
    if (!file.open(QIODevice::ReadOnly)) {
        return {};
    }
    const QJsonObject roles =
        QJsonDocument::fromJson(file.readAll()).object().value(name).toObject().value(mode).toObject();
    QJsonObject out;
    for (auto it = roles.constBegin(); it != roles.constEnd(); ++it) {
        out.insert(it.key(), wire(QColor(it.value().toString())));
    }
    return out;
}

QJsonObject payload(const QString& mode, const QJsonObject& roles, int focusStop = -1)
{
    return QJsonObject{{QStringLiteral("version"), 1},
                       {QStringLiteral("mode"), mode},
                       {QStringLiteral("roles"), roles},
                       {QStringLiteral("focusStop"), focusStop}};
}

class FakeAppearance : public QObject
{
    Q_OBJECT
public:
    QJsonObject current;
    Q_INVOKABLE QJsonObject get()
    {
        return current;
    }
Q_SIGNALS:
    void changed(const QJsonObject& appearance);
};

struct FakeShell
{
    FakeAppearance target;
    PhosphorIpc::IpcRouter router;
    int connections = 0;
    bool start(const QString& path, const QJsonObject& first)
    {
        target.current = first;
        QObject::connect(&router, &PhosphorIpc::IpcRouter::connectionOpened, &router, [this] {
            ++connections;
        });
        return router.registerTarget(QStringLiteral("appearance"), &target) && router.start(path);
    }
    void publish(const QJsonObject& next)
    {
        target.current = next;
        router.broadcastEvent(QStringLiteral("appearance"), QStringLiteral("changed"), QJsonArray{next});
    }
};

QColor color(const QObject* root, const char* name)
{
    return root->property(name).value<QColor>();
}

} // namespace

class TestThemeDesktop : public QObject
{
    Q_OBJECT
    std::unique_ptr<QTemporaryDir> m_dir;
    QString m_path;
    // The socket of the test isolation, with no shell, given back after each
    // test.
    QByteArray m_isolated;
    bool m_hadIsolated = false;

private Q_SLOTS:
    void initTestCase()
    {
        m_hadIsolated = qEnvironmentVariableIsSet("PHOSPHOR_APPEARANCE_SOCKET");
        m_isolated = qgetenv("PHOSPHOR_APPEARANCE_SOCKET");
    }
    void init()
    {
        m_dir = std::make_unique<QTemporaryDir>();
        QVERIFY(m_dir->isValid());
        m_path = m_dir->filePath(QStringLiteral("phosphor-appearance.sock"));
        qputenv("PHOSPHOR_APPEARANCE_SOCKET", m_path.toUtf8());
    }
    void cleanup()
    {
        if (m_hadIsolated) {
            qputenv("PHOSPHOR_APPEARANCE_SOCKET", m_isolated);
        } else {
            qunsetenv("PHOSPHOR_APPEARANCE_SOCKET");
        }
        m_dir.reset();
    }

    void withNoShellTheThemeIsTheBrand()
    {
        QmlScene scene;
        QVERIFY(scene.load(kScene));
        QTest::qWait(100);
        QVERIFY(!scene.root()->property("desktopActive").toBool());
        QVERIFY(scene.root()->property("dark").toBool());
        QCOMPARE(color(scene.root(), "accent"), color(scene.root(), "brandBlue"));
        QCOMPARE(color(scene.root(), "focus"), color(scene.root(), "brandCyan"));

        // An app that binds the palette to null has no palette: no error.
        scene.root()->setProperty("own", QVariant::fromValue(nullptr));
        QCOMPARE(color(scene.root(), "accent"), color(scene.root(), "brandBlue"));
        QVERIFY(scene.root()->property("dark").toBool());
    }

    void theDesktopGivesTheRolesTheModeAndTheFocus()
    {
        const QJsonObject roles = matugenRoles(QStringLiteral("teal-tonal-spot"), QStringLiteral("light"));
        QVERIFY2(roles.contains(QStringLiteral("primary")), "the test data has no teal-tonal-spot palette");
        FakeShell shell;
        QVERIFY(shell.start(m_path, payload(QStringLiteral("light"), roles, 2)));

        QmlScene scene;
        QVERIFY(scene.load(kScene));
        QTRY_VERIFY(scene.root()->property("desktopActive").toBool());
        QVERIFY(!scene.root()->property("dark").toBool());
        QCOMPARE(wire(color(scene.root(), "accent")), roles.value(QStringLiteral("primary")).toString());
        QCOMPARE(wire(color(scene.root(), "text")), roles.value(QStringLiteral("on_surface")).toString());
        // The focus starts from the stop that the shell chose, not from the
        // app's own -1: with -1 from the shell it is another color.
        const QColor chosen = color(scene.root(), "focus");
        QVERIFY(chosen != color(scene.root(), "brandCyan"));
        shell.publish(payload(QStringLiteral("light"), roles, -1));
        QTRY_VERIFY(color(scene.root(), "focus") != chosen);
        shell.publish(payload(QStringLiteral("light"), roles, 2));
        QTRY_COMPARE(color(scene.root(), "focus"), chosen);

        // The shell changes: the theme follows, with no step of the app.
        const QJsonObject dark = matugenRoles(QStringLiteral("red-tonal-spot"), QStringLiteral("dark"));
        QVERIFY(dark.contains(QStringLiteral("primary")));
        shell.publish(payload(QStringLiteral("dark"), dark));
        QTRY_VERIFY(scene.root()->property("dark").toBool());
        QCOMPARE(wire(color(scene.root(), "accent")), dark.value(QStringLiteral("primary")).toString());
    }

    void theDesktopGivesItsFontAndTheRestOfItsLook()
    {
        const QJsonObject roles{{QStringLiteral("primary"), QStringLiteral("#ff336699")}};
        const QJsonObject older = payload(QStringLiteral("dark"), roles);
        QJsonObject styled = older;
        styled[QStringLiteral("uiFont")] = QStringLiteral("Noto Sans");
        styled[QStringLiteral("textScale")] = 110;
        styled[QStringLiteral("cornerRadius")] = 24;
        styled[QStringLiteral("density")] = QStringLiteral("compact");
        styled[QStringLiteral("animations")] = false;
        FakeShell shell;
        QVERIFY(shell.start(m_path, styled));
        QmlScene scene;
        QVERIFY(scene.load(kScene));
        auto* const theme = scene.engine().singletonInstance<QObject*>("Phosphor.Design", "Theme");
        QVERIFY(theme);
        const auto look = [theme] {
            return QVariantList{theme->property("desktopFont"), theme->property("desktopTextScale"),
                                theme->property("desktopCornerRadius"), theme->property("desktopDensity"),
                                theme->property("desktopAnimations")};
        };
        const QVariantList none{QString(), 0, -1, QString(), true};
        QTRY_COMPARE(look(), (QVariantList{QStringLiteral("Noto Sans"), 110, 24, QStringLiteral("compact"), false}));

        // Only the font changes: no other value tells a change.
        QSignalSpy fonts(theme, SIGNAL(desktopFontChanged()));
        QSignalSpy sizes(theme, SIGNAL(desktopTextScaleChanged()));
        QSignalSpy accents(theme, SIGNAL(accentChanged()));
        styled[QStringLiteral("uiFont")] = QStringLiteral("Manrope");
        shell.publish(styled);
        QTRY_COMPARE(theme->property("desktopFont").toString(), QStringLiteral("Manrope"));
        QCOMPARE(fonts.count(), 1);
        QCOMPARE(sizes.count(), 0);
        QCOMPARE(accents.count(), 0);

        // An older shell takes over, and then the shell ends.
        shell.publish(older);
        QTRY_COMPARE(look(), none);
        QVERIFY(theme->property("desktopActive").toBool());
        shell.publish(styled);
        QTRY_COMPARE(theme->property("desktopFont").toString(), QStringLiteral("Manrope"));
        shell.publish({});
        QTRY_COMPARE(look(), none);
    }

    void theModeOfTheDesktopCountsWhenTheRolesHaveNoBackground()
    {
        FakeShell shell;
        QVERIFY(shell.start(
            m_path,
            payload(QStringLiteral("light"), QJsonObject{{QStringLiteral("primary"), QStringLiteral("#ff336699")}})));
        QmlScene scene;
        QVERIFY(scene.load(kScene));
        QTRY_VERIFY(scene.root()->property("desktopActive").toBool());
        QVERIFY(!scene.root()->property("dark").toBool()); // the app's own scheme is dark
        QCOMPARE(color(scene.root(), "accent"), QColor(0x33, 0x66, 0x99));
    }

    // An app with the "system" scheme and a desktop that gives one role: the other roles are the
    // built-in table of the mode of the desktop, not the Qt palette of the system.
    void aRoleThatTheDesktopDoesNotGiveIsTheBuiltInTableOfItsMode()
    {
        QByteArray systemScene = kScene;
        systemScene.replace("property string ownScheme: \"dark\"", "property string ownScheme: \"system\"");
        QmlScene own;
        qputenv("PHOSPHOR_APPEARANCE_SOCKET", m_dir->filePath(QStringLiteral("no-shell.sock")).toUtf8());
        // The built-in light table, from a scene that follows nothing.
        QByteArray light = kScene;
        light.replace("property string ownScheme: \"dark\"", "property string ownScheme: \"light\"");
        light.replace("property bool follow: true", "property bool follow: false");
        QVERIFY(own.load(light));
        const QColor lightSurface = color(own.root(), "surface");
        const QColor lightText = color(own.root(), "text");

        qputenv("PHOSPHOR_APPEARANCE_SOCKET", m_path.toUtf8());
        FakeShell shell;
        QVERIFY(shell.start(
            m_path,
            payload(QStringLiteral("light"), QJsonObject{{QStringLiteral("primary"), QStringLiteral("#ff336699")}})));
        // A dark Qt palette, so that the system scheme alone would be dark.
        const QPalette saved = QGuiApplication::palette();
        QPalette system;
        system.setColor(QPalette::Window, QColor(0x20, 0x22, 0x24));
        system.setColor(QPalette::Base, QColor(0x18, 0x1a, 0x1c));
        system.setColor(QPalette::WindowText, QColor(0xf0, 0xf0, 0xf0));
        QGuiApplication::setPalette(system);
        QmlScene scene;
        const bool loaded = scene.load(systemScene);
        if (loaded) {
            [&] {
                QTRY_VERIFY(scene.root()->property("desktopActive").toBool());
                QVERIFY(!scene.root()->property("dark").toBool());
                QCOMPARE(color(scene.root(), "accent"), QColor(0x33, 0x66, 0x99));
                QCOMPARE(color(scene.root(), "surface"), lightSurface);
                QCOMPARE(color(scene.root(), "text"), lightText);
            }();
        }
        QGuiApplication::setPalette(saved);
        QVERIFY(loaded);
    }

    void thePaletteOfTheAppComesFirstAndOpensNoConnection()
    {
        FakeShell shell;
        QVERIFY(shell.start(
            m_path,
            payload(QStringLiteral("light"), QJsonObject{{QStringLiteral("primary"), QStringLiteral("#ff336699")}})));
        QmlScene scene;
        QVERIFY(scene.load(kScene));
        QTRY_VERIFY(scene.root()->property("desktopActive").toBool());
        QTRY_COMPARE(shell.router.connectionCount(), 1);

        scene.root()->setProperty("own", QVariantMap{{QStringLiteral("primary"), QColor(Qt::magenta)}});
        QVERIFY(!scene.root()->property("desktopActive").toBool());
        QCOMPARE(color(scene.root(), "accent"), QColor(Qt::magenta));
        QVERIFY(scene.root()->property("dark").toBool());
        QTRY_COMPARE(shell.router.connectionCount(), 0);

        scene.root()->setProperty("own", QVariantMap{});
        QTRY_VERIFY(scene.root()->property("desktopActive").toBool());
        QCOMPARE(color(scene.root(), "accent"), QColor(0x33, 0x66, 0x99));
    }

    void anAppThatDoesNotFollowKeepsItsOwnSchemeAndOpensNoConnection()
    {
        FakeShell shell;
        QVERIFY(shell.start(
            m_path,
            payload(QStringLiteral("light"), QJsonObject{{QStringLiteral("primary"), QStringLiteral("#ff336699")}})));
        // Off while the scene loads, as an app with its own scheme does. The theme is made
        // with the follow on, and the host turns it off in the same load: no connection
        // opens at all, not even for a moment.
        QByteArray scene_ = kScene;
        scene_.replace("property bool follow: true", "property bool follow: false");
        QmlScene scene;
        QVERIFY(scene.load(scene_));
        QTest::qWait(150);
        QCOMPARE(shell.connections, 0);
        QVERIFY(!scene.root()->property("desktopActive").toBool());
        QCOMPARE(color(scene.root(), "accent"), color(scene.root(), "brandBlue"));

        scene.root()->setProperty("follow", true);
        QTRY_VERIFY(scene.root()->property("desktopActive").toBool());
        scene.root()->setProperty("follow", false);
        QVERIFY(!scene.root()->property("desktopActive").toBool());
        QVERIFY(scene.root()->property("dark").toBool());
        scene.root()->setProperty("ownScheme", QStringLiteral("light"));
        QVERIFY(!scene.root()->property("dark").toBool());
    }

    // A host that turns the follow off and on again, as an app does when the user picks
    // another scheme and then follows the desktop again. Within the linger of the
    // connection, the colors of the desktop are there in the same turn.
    void aFollowThatComesBackHasTheColorsAtOnce()
    {
        FakeShell shell;
        QVERIFY(shell.start(
            m_path,
            payload(QStringLiteral("light"), QJsonObject{{QStringLiteral("primary"), QStringLiteral("#ff336699")}})));
        QmlScene scene;
        QVERIFY(scene.load(kScene));
        QTRY_VERIFY(scene.root()->property("desktopActive").toBool());

        scene.root()->setProperty("follow", false);
        QVERIFY(!scene.root()->property("desktopActive").toBool());
        QTest::qWait(200);
        scene.root()->setProperty("follow", true);
        QVERIFY(scene.root()->property("desktopActive").toBool());
        QVERIFY(!scene.root()->property("dark").toBool());
        QCOMPARE(color(scene.root(), "accent"), QColor(0x33, 0x66, 0x99));
        QCOMPARE(shell.connections, 1);

        // After the linger the connection closes, and the last colors stay
        // with the process: a follow that comes back still has them in the
        // same turn, and the shell then answers on a new connection.
        DesktopAppearanceSource::setLingerForTest(0);
        const auto restoreLinger = qScopeGuard([] {
            DesktopAppearanceSource::setLingerForTest(DesktopAppearanceSource::kLingerMs);
        });
        scene.root()->setProperty("follow", false);
        QTRY_COMPARE(shell.router.connectionCount(), 0);
        scene.root()->setProperty("follow", true);
        QVERIFY(scene.root()->property("desktopActive").toBool());
        QCOMPARE(color(scene.root(), "accent"), QColor(0x33, 0x66, 0x99));
        QTRY_COMPARE(shell.connections, 2);
    }

    // `desktopAnswered` tells the colors of the shell of now from the last
    // ones that an earlier connection gave.
    void theAnswerOfTheShellTellsNewColorsFromOldOnes()
    {
        const auto primary = [](const char* value) {
            return payload(QStringLiteral("light"), QJsonObject{{QStringLiteral("primary"), QLatin1String(value)}});
        };
        FakeShell shell;
        QVERIFY(shell.start(m_path, primary("#ff336699")));
        QmlScene scene;
        QVERIFY(scene.load(kScene));
        QObject* theme = scene.root()->property("theme").value<QObject*>();
        QVERIFY(theme);
        QVERIFY(!theme->property("desktopAnswered").toBool());
        QTRY_VERIFY(theme->property("desktopAnswered").toBool());
        QVERIFY(theme->property("desktopActive").toBool());
        // A follow that comes back while the connection lingers has the answer.
        scene.root()->setProperty("follow", false);
        QVERIFY(!theme->property("desktopAnswered").toBool());
        scene.root()->setProperty("follow", true);
        QVERIFY(theme->property("desktopAnswered").toBool());

        // The connection closes, and the shell changes its colors.
        DesktopAppearanceSource::setLingerForTest(0);
        const auto restoreLinger = qScopeGuard([] {
            DesktopAppearanceSource::setLingerForTest(DesktopAppearanceSource::kLingerMs);
        });
        const auto end = [&] {
            scene.root()->setProperty("follow", false);
            QTRY_COMPARE(shell.router.connectionCount(), 0);
        };
        end();
        shell.target.current = primary("#ff993366");
        scene.root()->setProperty("follow", true);
        QVERIFY(theme->property("desktopActive").toBool());
        QVERIFY(!theme->property("desktopAnswered").toBool());
        QCOMPARE(color(scene.root(), "accent"), QColor(0x33, 0x66, 0x99));
        // The colors are new when the change of `desktopAnswered` is told.
        QTRY_VERIFY(theme->property("desktopAnswered").toBool());
        QCOMPARE(color(scene.root(), "accentAtAnswer"), QColor(0x99, 0x33, 0x66));

        // The same colors as before are an answer too, and so is a shell that
        // publishes nothing.
        end();
        scene.root()->setProperty("follow", true);
        QVERIFY(!theme->property("desktopAnswered").toBool());
        QTRY_VERIFY(theme->property("desktopAnswered").toBool());
        QCOMPARE(color(scene.root(), "accent"), QColor(0x99, 0x33, 0x66));
        end();
        shell.target.current = {};
        scene.root()->setProperty("follow", true);
        QVERIFY(theme->property("desktopActive").toBool());
        QTRY_VERIFY(theme->property("desktopAnswered").toBool());
        QVERIFY(!theme->property("desktopActive").toBool());
    }

    // The socket file is gone while a run starts: its old colors go, and no
    // shell answered.
    void aShellThatIsGoneIsNoAnswer()
    {
        QmlScene scene;
        QVERIFY(scene.load(kScene));
        QObject* theme = scene.root()->property("theme").value<QObject*>();
        QVERIFY(theme);
        DesktopAppearanceSource::setLingerForTest(0);
        const auto restoreLinger = qScopeGuard([] {
            DesktopAppearanceSource::setLingerForTest(DesktopAppearanceSource::kLingerMs);
        });
        {
            FakeShell shell;
            QVERIFY(shell.start(m_path,
                                payload(QStringLiteral("light"),
                                        QJsonObject{{QStringLiteral("primary"), QStringLiteral("#ff336699")}})));
            QTRY_VERIFY(theme->property("desktopAnswered").toBool());
            scene.root()->setProperty("follow", false);
            QTRY_COMPARE(shell.router.connectionCount(), 0);
            scene.root()->setProperty("follow", true);
            QVERIFY(theme->property("desktopActive").toBool());
        }
        // The turn that starts the run finds no socket file.
        QTRY_VERIFY(!theme->property("desktopActive").toBool());
        QTest::qWait(100);
        QVERIFY(!theme->property("desktopAnswered").toBool());

        // The same with a file that refuses the connection: the last colors
        // stay until the file goes.
        {
            FakeShell shell;
            QVERIFY(shell.start(m_path,
                                payload(QStringLiteral("light"),
                                        QJsonObject{{QStringLiteral("primary"), QStringLiteral("#ff336699")}})));
            QTRY_VERIFY(theme->property("desktopAnswered").toBool());
            scene.root()->setProperty("follow", false);
            QTRY_COMPARE(shell.router.connectionCount(), 0);
        }
        const int stale = ::socket(AF_UNIX, SOCK_STREAM, 0);
        QVERIFY(stale >= 0);
        sockaddr_un address{};
        address.sun_family = AF_UNIX;
        const QByteArray name = QFile::encodeName(m_path);
        QVERIFY(size_t(name.size()) < sizeof(address.sun_path));
        memcpy(address.sun_path, name.constData(), size_t(name.size()));
        const int bound = ::bind(stale, reinterpret_cast<sockaddr*>(&address), sizeof(address));
        ::close(stale); // bound, never listening
        QCOMPARE(bound, 0);
        scene.root()->setProperty("follow", true);
        QTest::qWait(100);
        QVERIFY(theme->property("desktopActive").toBool());
        QVERIFY(!theme->property("desktopAnswered").toBool());
        QVERIFY(QFile::remove(m_path));
        QTRY_VERIFY(!theme->property("desktopActive").toBool());
        QVERIFY(!theme->property("desktopAnswered").toBool());
    }

    // The roles of the theme change once when the desktop comes and once
    // when it goes: no frame computes the colors from a half-read state.
    void theRolesOfTheThemeChangeOnceAtEachStep()
    {
        const QJsonObject roles = matugenRoles(QStringLiteral("teal-tonal-spot"), QStringLiteral("light"));
        QVERIFY2(roles.contains(QStringLiteral("primary")), "the test data has no teal-tonal-spot palette");
        QmlScene scene;
        QVERIFY(scene.load(kScene));
        QObject* theme = scene.root()->property("theme").value<QObject*>();
        QVERIFY(theme);
        QSignalSpy palette(theme, SIGNAL(_paletteChanged()));
        QVERIFY(palette.isValid());
        QTest::qWait(50);
        QCOMPARE(palette.count(), 0);

        FakeShell shell;
        QVERIFY(shell.start(m_path, payload(QStringLiteral("light"), roles, 2)));
        QTRY_VERIFY(scene.root()->property("desktopActive").toBool());
        QCOMPARE(palette.count(), 1);

        // A change while the colors of the desktop are in use.
        const QColor before = color(scene.root(), "accent");
        const QJsonObject next = matugenRoles(QStringLiteral("red-tonal-spot"), QStringLiteral("light"));
        QVERIFY2(next.contains(QStringLiteral("primary")), "the test data has no red-tonal-spot palette");
        shell.publish(payload(QStringLiteral("light"), next, 2));
        QTRY_VERIFY(color(scene.root(), "accent") != before);
        QCOMPARE(palette.count(), 2);

        // The shell withdraws.
        shell.publish(QJsonObject());
        QTRY_VERIFY(!scene.root()->property("desktopActive").toBool());
        QCOMPARE(palette.count(), 3);

        // The shell publishes again, and then the host stops the follow.
        shell.publish(payload(QStringLiteral("light"), roles, 2));
        QTRY_VERIFY(scene.root()->property("desktopActive").toBool());
        QCOMPARE(palette.count(), 4);
        scene.root()->setProperty("follow", false);
        QVERIFY(!scene.root()->property("desktopActive").toBool());
        QCOMPARE(palette.count(), 5);
    }

    // With the scheme "system", the mode of the Theme depends on
    // `desktopActive` twice: through `_palette` and through `_system`. A
    // desktop that comes gives the final mode, in a fixed number of steps.
    void theModeWithTheSystemSchemeSettlesWhenTheDesktopComes()
    {
        QPalette darkSystem = QGuiApplication::palette();
        darkSystem.setColor(QPalette::Window, QColor(0x10, 0x10, 0x10));
        darkSystem.setColor(QPalette::WindowText, QColor(0xf0, 0xf0, 0xf0));
        darkSystem.setColor(QPalette::Base, QColor(0x18, 0x18, 0x18));
        darkSystem.setColor(QPalette::Text, QColor(0xf0, 0xf0, 0xf0));
        const QPalette before = QGuiApplication::palette();
        QGuiApplication::setPalette(darkSystem);
        const auto restorePalette = qScopeGuard([&] {
            QGuiApplication::setPalette(before);
        });
        QByteArray source = kScene;
        source.replace("property string ownScheme: \"dark\"", "property string ownScheme: \"system\"");
        QmlScene scene;
        QVERIFY(scene.load(source));
        QObject* theme = scene.root()->property("theme").value<QObject*>();
        QVERIFY(theme);
        QTest::qWait(50);
        QVERIFY(theme->property("dark").toBool());
        QSignalSpy dark(theme, SIGNAL(darkChanged()));
        QVERIFY(dark.isValid());

        const QJsonObject roles = matugenRoles(QStringLiteral("teal-tonal-spot"), QStringLiteral("light"));
        QVERIFY2(roles.contains(QStringLiteral("primary")), "the test data has no teal-tonal-spot palette");
        FakeShell shell;
        QVERIFY(shell.start(m_path, payload(QStringLiteral("light"), roles)));
        QTRY_VERIFY(scene.root()->property("desktopActive").toBool());
        QVERIFY(!theme->property("dark").toBool());
        // One change of the mode, from dark to light, with no step between.
        QCOMPARE(dark.count(), 1);
    }

    void aWithdrawalAndAnUnknownVersionGiveTheBrandBack()
    {
        const QJsonObject roles{{QStringLiteral("primary"), QStringLiteral("#ff336699")}};
        FakeShell shell;
        QVERIFY(shell.start(m_path, payload(QStringLiteral("light"), roles)));
        QmlScene scene;
        QVERIFY(scene.load(kScene));
        QTRY_VERIFY(scene.root()->property("desktopActive").toBool());

        shell.publish({});
        QTRY_VERIFY(!scene.root()->property("desktopActive").toBool());
        QCOMPARE(color(scene.root(), "accent"), color(scene.root(), "brandBlue"));
        QVERIFY(scene.root()->property("dark").toBool());

        shell.publish(payload(QStringLiteral("light"), roles));
        QTRY_VERIFY(scene.root()->property("desktopActive").toBool());
        QJsonObject later = payload(QStringLiteral("light"), roles);
        later[QStringLiteral("version")] = 2;
        shell.publish(later);
        QTRY_VERIFY(!scene.root()->property("desktopActive").toBool());
        QCOMPARE(color(scene.root(), "accent"), color(scene.root(), "brandBlue"));
    }
};

QTEST_MAIN(TestThemeDesktop)
#include "test_theme_desktop.moc"
