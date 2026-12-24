// SPDX-FileCopyrightText: 2026 Phosphor Works Team
// SPDX-License-Identifier: LGPL-2.1-or-later

// DesktopAppearance against a stand-in for the desktop shell: a phosphor-ipc
// router on a private socket, with a target `appearance` that the test
// drives. It covers the wire form, the connection, the event, the
// withdrawal, a version that the reader does not know, a shell that starts
// again, a socket that appears later, a server that is no shell, the pace of
// the attempts, and the linger of the connection after the last reader.

#include "DesktopAppearance.h"
#include "DesktopAppearanceSource.h"

#include <PhosphorIpc/IpcClient.h>
#include <PhosphorIpc/IpcProtocol.h>
#include <PhosphorIpc/IpcRouter.h>

#include <QColor>
#include <QDir>
#include <QElapsedTimer>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonObject>
#include <QLocalServer>
#include <QLocalSocket>
#include <QRegularExpression>
#include <QScopeGuard>
#include <QSemaphore>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QTest>
#include <QThread>

#include <atomic>
#include <memory>
#include <utility>
#include <vector>

#include <sys/socket.h>
#include <sys/un.h>
#include <unistd.h>

using PhosphorDesign::DesktopAppearance;
using PhosphorDesign::DesktopAppearanceSource;
using PhosphorDesign::parseDesktopAppearance;
using PhosphorIpc::IpcRouter;

namespace {

QJsonObject payload(const QString& mode, const QString& primary, int focusStop = -1, int version = 1)
{
    return QJsonObject{
        {QStringLiteral("version"), version},
        {QStringLiteral("mode"), mode},
        {QStringLiteral("roles"),
         QJsonObject{{QStringLiteral("primary"), primary},
                     {QStringLiteral("background"), QStringLiteral("#ff101418")}}},
        {QStringLiteral("focusStop"), focusStop},
    };
}

// The target of the stand-in shell.
class FakeAppearance : public QObject
{
    Q_OBJECT
public:
    QJsonObject current;
    int gets = 0;
    Q_INVOKABLE QJsonObject get()
    {
        ++gets;
        return current;
    }
Q_SIGNALS:
    void changed(const QJsonObject& appearance);
};

// A target that is no appearance: it has neither the call nor the event.
class OtherTarget : public QObject
{
    Q_OBJECT
public:
    Q_INVOKABLE int ping()
    {
        return 1;
    }
};

// The stand-in shell: one router at the appearance socket.
struct FakeShell
{
    FakeAppearance target;
    std::unique_ptr<IpcRouter> router;
    int connections = 0;

    bool start(const QString& path)
    {
        router = std::make_unique<IpcRouter>();
        QObject::connect(router.get(), &IpcRouter::connectionOpened, router.get(), [this] {
            ++connections;
        });
        return router->registerTarget(QStringLiteral("appearance"), &target) && router->start(path);
    }
    void publish(const QJsonObject& next)
    {
        target.current = next;
        router->broadcastEvent(QStringLiteral("appearance"), QStringLiteral("changed"), QJsonArray{next});
    }
    // Ends as a crash does: no withdrawal, the connections cut.
    void crash()
    {
        router.reset();
    }
};

// A shell that answers on the wire by hand: it takes the subscription,
// answers get(), and then does what the test says with the connection.
class WireShell : public QObject
{
    Q_OBJECT
public:
    enum class After {
        Close, // close the connection at once
        Hold, // keep it until closeAll()
    };
    QJsonObject current;
    After after = After::Close;
    // A reply to get() of this many bytes, past the cap of the reader.
    qsizetype hugeReply = 0;
    std::vector<qint64> openedAt;
    QElapsedTimer clock;

    bool start(const QString& path)
    {
        clock.start();
        connect(&m_server, &QLocalServer::newConnection, this, [this] {
            while (QLocalSocket* socket = m_server.nextPendingConnection()) {
                openedAt.push_back(clock.elapsed());
                m_sockets.push_back(socket);
                connect(socket, &QLocalSocket::readyRead, this, [this, socket] {
                    serve(socket);
                });
            }
        });
        return m_server.listen(path);
    }
    void closeAll()
    {
        for (QLocalSocket* socket : m_sockets) {
            socket->disconnectFromServer();
        }
    }

private:
    void serve(QLocalSocket* socket)
    {
        while (socket->canReadLine()) {
            QString error;
            const auto request = PhosphorIpc::parseRequest(socket->readLine().trimmed(), &error);
            if (!request) {
                continue;
            }
            if (request->type == QLatin1String("subscribe")) {
                socket->write(PhosphorIpc::writeLine(PhosphorIpc::buildReply(request->id, QJsonValue::Null)));
                continue;
            }
            if (hugeReply > 0) {
                QJsonObject big = current;
                big[QStringLiteral("padding")] = QString(hugeReply, QLatin1Char('x'));
                socket->write(PhosphorIpc::writeLine(PhosphorIpc::buildReply(request->id, big)));
            } else {
                socket->write(PhosphorIpc::writeLine(PhosphorIpc::buildReply(request->id, current)));
            }
            socket->flush();
            if (after == After::Close) {
                socket->disconnectFromServer();
            }
        }
    }
    QLocalServer m_server;
    std::vector<QLocalSocket*> m_sockets;
};

} // namespace

class TestDesktopAppearance : public QObject
{
    Q_OBJECT
    std::unique_ptr<QTemporaryDir> m_dir;
    QString m_path;
    // The socket of the test isolation, with no shell: every test gives it
    // back, so that a reader that starts later never finds a real shell.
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
        // The connection ends at once after the last reader, unless a test
        // checks the linger.
        DesktopAppearanceSource::setLingerForTest(0);
    }
    void cleanup()
    {
        if (m_hadIsolated) {
            qputenv("PHOSPHOR_APPEARANCE_SOCKET", m_isolated);
        } else {
            qunsetenv("PHOSPHOR_APPEARANCE_SOCKET");
        }
        DesktopAppearanceSource::setLingerForTest(DesktopAppearanceSource::kLingerMs);
        m_dir.reset();
    }

    void theWireFormIsRead()
    {
        const auto data = parseDesktopAppearance(payload(QStringLiteral("light"), QStringLiteral("#80336699"), 2));
        QVERIFY(data);
        QVERIFY(!data->dark);
        QCOMPARE(data->focusStop, 2);
        // The two colors, and the mode as the `dark` key of Theme.palette.
        QCOMPARE(data->roles.size(), 3);
        QCOMPARE(data->roles.value(QStringLiteral("dark")), QVariant(false));
        QCOMPARE(data->roles.value(QStringLiteral("primary")).value<QColor>(), QColor(0x33, 0x66, 0x99, 0x80));
        QCOMPARE(data->roles.value(QStringLiteral("background")).value<QColor>(), QColor(0x10, 0x14, 0x18));
        const auto dark = parseDesktopAppearance(payload(QStringLiteral("dark"), QStringLiteral("#ff000000")));
        QVERIFY(dark->dark);
        QCOMPARE(dark->roles.value(QStringLiteral("dark")), QVariant(true));
    }

    void aVersionThatIsNotKnownGivesNothing()
    {
        QVERIFY(!parseDesktopAppearance({}));
        QVERIFY(!parseDesktopAppearance(payload(QStringLiteral("dark"), QStringLiteral("#ff336699"), -1, 2)));
        QVERIFY(!parseDesktopAppearance(payload(QStringLiteral("dark"), QStringLiteral("#ff336699"), -1, 0)));
        auto text = payload(QStringLiteral("dark"), QStringLiteral("#ff336699"));
        text[QStringLiteral("version")] = QStringLiteral("1");
        QVERIFY(!parseDesktopAppearance(text));
        auto missing = payload(QStringLiteral("dark"), QStringLiteral("#ff336699"));
        missing.remove(QStringLiteral("version"));
        QVERIFY(!parseDesktopAppearance(missing));
        QVERIFY(!parseDesktopAppearance(payload(QStringLiteral("sepia"), QStringLiteral("#ff336699"))));
    }

    void whatTheReaderDoesNotKnowIsIgnored()
    {
        auto more = payload(QStringLiteral("dark"), QStringLiteral("#ff336699"));
        more[QStringLiteral("contrast")] = 2; // a field of a later shell
        auto roles = more.value(QStringLiteral("roles")).toObject();
        roles[QStringLiteral("a_new_role")] = QStringLiteral("#ff010203");
        roles[QStringLiteral("short")] = QStringLiteral("#336699"); // not the wire form
        roles[QStringLiteral("css")] = QStringLiteral("rgb(1, 2, 3)");
        roles[QStringLiteral("named")] = QStringLiteral("red");
        roles[QStringLiteral("signed")] = QStringLiteral("#+1234567");
        roles[QStringLiteral("number")] = 7;
        roles[QStringLiteral("dark")] = QStringLiteral("#ffffffff"); // cannot replace the mode
        more[QStringLiteral("roles")] = roles;
        const auto data = parseDesktopAppearance(more);
        QVERIFY(data);
        QCOMPARE(data->roles.keys(),
                 (QStringList{QStringLiteral("a_new_role"), QStringLiteral("background"), QStringLiteral("dark"),
                              QStringLiteral("primary")}));
        QCOMPARE(data->roles.value(QStringLiteral("dark")), QVariant(true));
        QCOMPARE(data->roles.value(QStringLiteral("a_new_role")).value<QColor>(), QColor(1, 2, 3));

        for (const QJsonValue& focus :
             {QJsonValue(4), QJsonValue(-2), QJsonValue(1.5), QJsonValue(QStringLiteral("2")), QJsonValue()}) {
            auto p = payload(QStringLiteral("dark"), QStringLiteral("#ff336699"));
            p[QStringLiteral("focusStop")] = focus;
            QCOMPARE(parseDesktopAppearance(p)->focusStop, -1);
        }
        auto none = payload(QStringLiteral("dark"), QStringLiteral("#ff336699"));
        none.remove(QStringLiteral("roles"));
        QCOMPARE(parseDesktopAppearance(none)->roles.keys(), QStringList{QStringLiteral("dark")});
    }

    void theStyleIsReadAndEachFieldIsOptional()
    {
        using PhosphorDesign::DesktopStyle;
        const auto base = payload(QStringLiteral("dark"), QStringLiteral("#ff336699"));
        QCOMPARE(parseDesktopAppearance(base)->style, DesktopStyle{}); // an older shell

        auto full = base;
        full[QStringLiteral("uiFont")] = QStringLiteral(" Noto Sans ");
        full[QStringLiteral("textScale")] = 115;
        full[QStringLiteral("cornerRadius")] = 0;
        full[QStringLiteral("density")] = QStringLiteral("compact");
        full[QStringLiteral("animations")] = false;
        const DesktopStyle told{QStringLiteral("Noto Sans"), 115, 0, QStringLiteral("compact"), false};
        QCOMPARE(parseDesktopAppearance(full)->style, told);

        // A value that cannot be used is not told, and the other fields stay.
        const std::pair<QString, QJsonValue> broken[] = {
            {QStringLiteral("uiFont"), 7},
            {QStringLiteral("uiFont"), QStringLiteral("Noto\nSans")},
            {QStringLiteral("uiFont"), QString(257, QLatin1Char('a'))},
            {QStringLiteral("textScale"), 49},
            {QStringLiteral("textScale"), 301},
            {QStringLiteral("textScale"), 100.5},
            {QStringLiteral("textScale"), QStringLiteral("100")},
            {QStringLiteral("cornerRadius"), -2},
            {QStringLiteral("cornerRadius"), 65},
            {QStringLiteral("density"), QStringLiteral("dense")},
            {QStringLiteral("animations"), QStringLiteral("no")},
        };
        for (const auto& [field, value] : broken) {
            DesktopStyle expected = told;
            if (field == QLatin1String("uiFont")) {
                expected.uiFont.clear();
            } else if (field == QLatin1String("textScale")) {
                expected.textScale = 0;
            } else if (field == QLatin1String("cornerRadius")) {
                expected.cornerRadius = -1;
            } else if (field == QLatin1String("density")) {
                expected.density.clear();
            } else {
                expected.animations = true;
            }
            auto p = full;
            p[field] = value;
            const auto data = parseDesktopAppearance(p);
            QVERIFY(data);
            QVERIFY2(data->style == expected, qPrintable(field));
            QCOMPARE(data->roles.size(), 3);
        }
    }

    // A shell that sends more roles than a palette has cannot grow the
    // reader: it takes kMaxDesktopRoles of them, and the mode.
    void theRolesHaveALimit()
    {
        auto many = payload(QStringLiteral("dark"), QStringLiteral("#ff336699"));
        QJsonObject roles;
        for (int i = 0; i < PhosphorDesign::kMaxDesktopRoles + 50; ++i) {
            roles.insert(QStringLiteral("role_%1").arg(i, 4, 10, QLatin1Char('0')), QStringLiteral("#ff010203"));
        }
        many[QStringLiteral("roles")] = roles;
        const auto data = parseDesktopAppearance(many);
        QVERIFY(data);
        QCOMPARE(data->roles.size(), PhosphorDesign::kMaxDesktopRoles + 1);
        QCOMPARE(data->roles.value(QStringLiteral("dark")), QVariant(true));
    }

    void itConnectsSubscribesAndReads()
    {
        FakeShell shell;
        shell.target.current = payload(QStringLiteral("light"), QStringLiteral("#ff336699"), 1);
        QVERIFY(shell.start(m_path));

        DesktopAppearance appearance;
        QVERIFY(!appearance.active());
        QVERIFY(!appearance.available());
        QCOMPARE(appearance.focusStop(), -1);
        QVERIFY(appearance.dark());
        QSignalSpy changes(&appearance, &DesktopAppearance::rolesChanged);
        QSignalSpy available(&appearance, &DesktopAppearance::availableChanged);
        appearance.setActive(true);
        QTRY_VERIFY(appearance.available());
        QVERIFY(appearance.connected());
        QVERIFY(!appearance.dark());
        QCOMPARE(appearance.focusStop(), 1);
        QCOMPARE(appearance.roles().value(QStringLiteral("primary")).value<QColor>(), QColor(0x33, 0x66, 0x99));
        QCOMPARE(changes.size(), 1);
        QCOMPARE(available.size(), 1);
        QCOMPARE(shell.target.gets, 1);
        // It subscribed before it read: the event has a subscriber.
        QVERIFY(shell.router->hasSubscribers(QStringLiteral("appearance"), QStringLiteral("changed")));
    }

    void aChangeComesAsAnEvent()
    {
        FakeShell shell;
        shell.target.current = payload(QStringLiteral("dark"), QStringLiteral("#ff336699"));
        QVERIFY(shell.start(m_path));
        DesktopAppearance appearance;
        appearance.setActive(true);
        QTRY_VERIFY(appearance.available());
        QSignalSpy changes(&appearance, &DesktopAppearance::rolesChanged);
        QSignalSpy modes(&appearance, &DesktopAppearance::darkChanged);
        QSignalSpy stops(&appearance, &DesktopAppearance::focusStopChanged);
        QSignalSpy available(&appearance, &DesktopAppearance::availableChanged);

        shell.publish(payload(QStringLiteral("light"), QStringLiteral("#ff996633"), 3));
        QTRY_COMPARE(changes.size(), 1);
        QCOMPARE(modes.size(), 1);
        QCOMPARE(stops.size(), 1);
        QCOMPARE(available.size(), 0);
        QVERIFY(!appearance.dark());
        QCOMPARE(appearance.focusStop(), 3);
        QCOMPARE(appearance.roles().value(QStringLiteral("primary")).value<QColor>(), QColor(0x99, 0x66, 0x33));
        // It polls nothing: one read for the whole connection.
        QCOMPARE(shell.target.gets, 1);

        // The same appearance again is no change.
        shell.publish(payload(QStringLiteral("light"), QStringLiteral("#ff996633"), 3));
        shell.publish(payload(QStringLiteral("light"), QStringLiteral("#ff996634"), 3));
        QTRY_COMPARE(changes.size(), 2);
        QCOMPARE(stops.size(), 1);

        // Only the focus choice: the roles tell nothing, so the colors that
        // come from them are not made again.
        shell.publish(payload(QStringLiteral("light"), QStringLiteral("#ff996634"), 0));
        QTRY_COMPARE(stops.size(), 2);
        QCOMPARE(appearance.focusStop(), 0);
        QCOMPARE(changes.size(), 2);
        QCOMPARE(modes.size(), 1);
        QCOMPARE(available.size(), 0);
    }

    void aWithdrawalGivesTheAppItsOwnColorsBack()
    {
        FakeShell shell;
        shell.target.current = payload(QStringLiteral("dark"), QStringLiteral("#ff336699"));
        QVERIFY(shell.start(m_path));
        DesktopAppearance appearance;
        appearance.setActive(true);
        QTRY_VERIFY(appearance.available());

        shell.publish({}); // a clean shutdown
        QTRY_VERIFY(!appearance.available());
        QVERIFY(appearance.roles().isEmpty());
        QVERIFY(appearance.connected());

        shell.publish(payload(QStringLiteral("dark"), QStringLiteral("#ff336699")));
        QTRY_VERIFY(appearance.available());
    }

    void aVersionThatIsNotKnownFallsBackAndAKnownOneComesBack()
    {
        FakeShell shell;
        shell.target.current = payload(QStringLiteral("dark"), QStringLiteral("#ff336699"), -1, 2);
        QVERIFY(shell.start(m_path));
        DesktopAppearance appearance;
        appearance.setActive(true);
        QTRY_VERIFY(appearance.connected());
        QTRY_COMPARE(shell.target.gets, 1);
        QTRY_VERIFY(appearance.answered()); // an answer that gives no colors
        QVERIFY(!appearance.available());

        shell.publish(payload(QStringLiteral("dark"), QStringLiteral("#ff336699"), -1, 1));
        QTRY_VERIFY(appearance.available());
        shell.publish(payload(QStringLiteral("dark"), QStringLiteral("#ff336699"), -1, 3));
        QTRY_VERIFY(!appearance.available());
    }

    void withNoSocketItWaitsAndConnectsWhenTheShellStarts()
    {
        DesktopAppearance appearance;
        appearance.setActive(true);
        QTest::qWait(100);
        QVERIFY(!appearance.available());
        QVERIFY(!appearance.connected());

        // Another file in the directory is not the socket.
        QFile other(m_dir->filePath(QStringLiteral("other")));
        QVERIFY(other.open(QIODevice::WriteOnly));
        other.close();
        QTest::qWait(50);
        QVERIFY(!appearance.connected());

        FakeShell shell;
        shell.target.current = payload(QStringLiteral("dark"), QStringLiteral("#ff336699"));
        QVERIFY(shell.start(m_path));
        QTRY_VERIFY(appearance.available());
        QCOMPARE(shell.connections, 1);
    }

    void afterACrashTheColorsStayAndTheNextShellIsFollowed()
    {
        auto shell = std::make_unique<FakeShell>();
        shell->target.current = payload(QStringLiteral("light"), QStringLiteral("#ff336699"));
        QVERIFY(shell->start(m_path));
        DesktopAppearance appearance;
        appearance.setActive(true);
        QTRY_VERIFY(appearance.available());
        QSignalSpy changes(&appearance, &DesktopAppearance::rolesChanged);

        shell->crash();
        QTRY_VERIFY(!appearance.connected());
        QVERIFY(appearance.available()); // no withdrawal came
        QVERIFY(!appearance.answered()); // the next shell can have other colors
        QVERIFY(!appearance.dark());
        QCOMPARE(changes.size(), 0);

        FakeShell next;
        next.target.current = payload(QStringLiteral("dark"), QStringLiteral("#ff996633"));
        QVERIFY(next.start(m_path));
        QTRY_VERIFY(appearance.connected());
        QTRY_COMPARE(changes.size(), 1);
        QVERIFY(appearance.answered());
        QVERIFY(appearance.dark());
        QCOMPARE(appearance.roles().value(QStringLiteral("primary")).value<QColor>(), QColor(0x99, 0x66, 0x33));
        QCOMPARE(next.connections, 1);
    }

    // A socket file that nothing listens on, as a shell leaves it when it
    // is killed: a few attempts, then the next shell is found by its file.
    void aSocketFileWithNoListenerIsLeftUntilAShellReplacesIt()
    {
        const int stale = ::socket(AF_UNIX, SOCK_STREAM, 0);
        QVERIFY(stale >= 0);
        sockaddr_un address{};
        address.sun_family = AF_UNIX;
        const QByteArray name = QFile::encodeName(m_path);
        QVERIFY(size_t(name.size()) < sizeof(address.sun_path));
        memcpy(address.sun_path, name.constData(), size_t(name.size()));
        QCOMPARE(::bind(stale, reinterpret_cast<sockaddr*>(&address), sizeof(address)), 0);
        ::close(stale); // bound, never listening: a connection is refused

        DesktopAppearance appearance;
        appearance.setActive(true);
        // Past every delayed attempt (50, 200 and 800 ms).
        QTest::qWait(1300);
        QVERIFY(!appearance.connected());
        QVERIFY(!appearance.available());
        QVERIFY(!appearance.answered()); // a refusal is no answer

        FakeShell shell;
        shell.target.current = payload(QStringLiteral("dark"), QStringLiteral("#ff336699"));
        QVERIFY(shell.start(m_path));
        QTRY_VERIFY(appearance.available());
        QCOMPARE(shell.connections, 1);
    }

    void aServerThatIsNoShellIsLeftAlone()
    {
        IpcRouter router;
        OtherTarget other;
        QVERIFY(router.registerTarget(QStringLiteral("appearance"), &other));
        int connections = 0;
        connect(&router, &IpcRouter::connectionOpened, this, [&connections] {
            ++connections;
        });
        QVERIFY(router.start(m_path));

        DesktopAppearance appearance;
        appearance.setActive(true);
        QTRY_COMPARE(connections, 1);
        QTRY_VERIFY(!appearance.connected());
        // No second attempt at the same socket, also when the directory changes.
        QFile file(m_dir->filePath(QStringLiteral("other")));
        QVERIFY(file.open(QIODevice::WriteOnly));
        file.close();
        QTest::qWait(1300);
        QCOMPARE(connections, 1);
        QVERIFY(!appearance.available());
        QVERIFY(appearance.answered()); // nothing more to wait for

        // A shell takes the socket over: it is followed.
        router.stop();
        FakeShell shell;
        shell.target.current = payload(QStringLiteral("dark"), QStringLiteral("#ff336699"));
        QVERIFY(shell.start(m_path));
        QTRY_VERIFY(appearance.available());
    }

    void aTargetThatGoesAwayEndsTheFollow()
    {
        FakeShell shell;
        shell.target.current = payload(QStringLiteral("dark"), QStringLiteral("#ff336699"));
        QVERIFY(shell.start(m_path));
        DesktopAppearance appearance;
        appearance.setActive(true);
        QTRY_VERIFY(appearance.available());
        shell.router->unregisterTarget(QStringLiteral("appearance"));
        QTRY_VERIFY(!appearance.available());
        QTRY_VERIFY(!appearance.connected());
        const int connections = shell.connections;
        QTest::qWait(300);
        QCOMPARE(shell.connections, connections);
    }

    void whileInactiveItHoldsNoConnection()
    {
        FakeShell shell;
        shell.target.current = payload(QStringLiteral("dark"), QStringLiteral("#ff336699"));
        QVERIFY(shell.start(m_path));

        // Never active: no connection.
        DesktopAppearance appearance;
        QTest::qWait(100);
        QCOMPARE(shell.connections, 0);

        // Turned off in the turn that turned it on, as a host does that sets
        // the follow off while it loads: no connection opens at all, and no
        // colors.
        appearance.setActive(true);
        appearance.setActive(false);
        QTest::qWait(150);
        QCOMPARE(shell.connections, 0);
        QVERIFY(!appearance.available());

        appearance.setActive(true);
        QTRY_VERIFY(appearance.available());
        QCOMPARE(shell.router->connectionCount(), 1);

        // Turned off: the connection ends, and the colors go.
        QSignalSpy changes(&appearance, &DesktopAppearance::availableChanged);
        appearance.setActive(false);
        QVERIFY(!appearance.available());
        QVERIFY(!appearance.connected());
        QCOMPARE(changes.size(), 1);
        QTRY_COMPARE(shell.router->connectionCount(), 0);
        shell.publish(payload(QStringLiteral("light"), QStringLiteral("#ff336699")));
        QTest::qWait(50);
        QVERIFY(!appearance.available());
    }

    // A process that publishes the appearance itself turns the follow off
    // for the whole process: no reader opens a connection, not even one.
    void aProcessThatTurnedTheFollowOffOpensNoConnection()
    {
        FakeShell shell;
        shell.target.current = payload(QStringLiteral("dark"), QStringLiteral("#ff336699"));
        QVERIFY(shell.start(m_path));
        qApp->setProperty(DesktopAppearance::kProcessProperty, false);
        {
            DesktopAppearance appearance;
            appearance.setActive(true);
            QTest::qWait(200);
            QVERIFY(appearance.active());
            QVERIFY(!appearance.available());
            QVERIFY(!appearance.connected());
            appearance.setActive(false);
        }
        qApp->setProperty(DesktopAppearance::kProcessProperty, QVariant());
        QCOMPARE(shell.connections, 0);

        // Without the property the same reader follows.
        DesktopAppearance appearance;
        appearance.setActive(true);
        QTRY_VERIFY(appearance.available());
    }

    // The readers of a process (one for each QML engine, so one for each
    // window of some apps) share one connection, and a reader that starts
    // while the process holds an appearance has it at once.
    void theReadersOfAProcessShareOneConnection()
    {
        FakeShell shell;
        shell.target.current = payload(QStringLiteral("light"), QStringLiteral("#ff336699"), 1);
        QVERIFY(shell.start(m_path));
        DesktopAppearance first;
        first.setActive(true);
        QTRY_VERIFY(first.available());

        DesktopAppearance second;
        QSignalSpy changes(&second, &DesktopAppearance::availableChanged);
        second.setActive(true);
        // In the same turn, with no wait: no frame with the app's own colors.
        QVERIFY(second.available());
        QVERIFY(second.connected());
        QVERIFY(!second.dark());
        QCOMPARE(second.focusStop(), 1);
        QCOMPARE(changes.size(), 1);
        QTest::qWait(100);
        QCOMPARE(shell.connections, 1);
        QCOMPARE(shell.router->connectionCount(), 1);
        QCOMPARE(shell.target.gets, 1);

        // A change reaches both.
        shell.publish(payload(QStringLiteral("dark"), QStringLiteral("#ff996633")));
        QTRY_VERIFY(first.dark());
        QTRY_VERIFY(second.dark());

        // The first one stops: the connection stays for the second.
        first.setActive(false);
        QVERIFY(!first.available());
        QTest::qWait(100);
        QCOMPARE(shell.router->connectionCount(), 1);
        QVERIFY(second.available());
        second.setActive(false);
        QTRY_COMPARE(shell.router->connectionCount(), 0);
    }

    // A host that stops following inside its own slot of changed().
    void theFollowCanBeTurnedOffFromASlotOfChanged()
    {
        FakeShell shell;
        shell.target.current = payload(QStringLiteral("dark"), QStringLiteral("#ff336699"));
        QVERIFY(shell.start(m_path));
        DesktopAppearance appearance;
        int calls = 0;
        connect(&appearance, &DesktopAppearance::availableChanged, this, [&] {
            ++calls;
            if (appearance.available()) {
                appearance.setActive(false);
            }
        });
        appearance.setActive(true);
        QTRY_VERIFY(calls >= 2); // the appearance came, and went with the follow
        QVERIFY(!appearance.active());
        QVERIFY(!appearance.available());
        QTRY_COMPARE(shell.router->connectionCount(), 0);
        // And it follows again.
        appearance.setActive(true);
        QTRY_VERIFY(calls >= 4);
        QVERIFY(!appearance.active());
    }

    // A server at its connection limit accepts a connection and closes it at
    // once. The reader does not answer with a connection loop, and it
    // connects when there is room, with no new socket file.
    void aServerAtItsLimitGetsNoStormAndIsReachedWhenThereIsRoom()
    {
        DesktopAppearanceSource::setSlowRetryForTest(400);
        const auto pace = qScopeGuard([] {
            DesktopAppearanceSource::setSlowRetryForTest(DesktopAppearanceSource::kSlowRetryMs);
        });
        FakeShell shell;
        shell.target.current = payload(QStringLiteral("dark"), QStringLiteral("#ff336699"));
        QVERIFY(shell.start(m_path));
        shell.router->setMaxConnections(1);
        int refusals = 0;
        connect(shell.router.get(), &IpcRouter::connectionRefused, this, [&refusals] {
            ++refusals;
        });
        auto other = std::make_unique<PhosphorIpc::IpcClient>();
        QSignalSpy otherConnected(other.get(), &PhosphorIpc::IpcClient::connected);
        QVERIFY(other->connectToServer(m_path));
        QTRY_COMPARE(otherConnected.size(), 1);
        QTRY_COMPARE(shell.router->connectionCount(), 1);

        DesktopAppearance appearance;
        appearance.setActive(true);
        // The quick attempts (at 0, 50, 250 and 1050 ms), then the slow pace.
        QTest::qWait(1250);
        QVERIFY2(refusals >= 2 && refusals <= DesktopAppearanceSource::kMaxAttempts + 1,
                 qPrintable(QStringLiteral("%1 connections in 1250 ms").arg(refusals)));
        QVERIFY(!appearance.available());

        // Room: the same socket file, and the reader comes in at its slow pace.
        other.reset();
        QTRY_VERIFY_WITH_TIMEOUT(appearance.available(), 3000);
        QVERIFY(appearance.connected());
        appearance.setActive(false);
    }

    // A server that answers and then closes each connection at once: the
    // reader takes the answer, and then waits more before each attempt. No
    // connection loop.
    void aServerThatAnswersAndClosesGetsTheBackoff()
    {
        WireShell shell;
        shell.current = payload(QStringLiteral("light"), QStringLiteral("#ff336699"));
        QVERIFY(shell.start(m_path));
        DesktopAppearance appearance;
        appearance.setActive(true);
        QTRY_VERIFY(appearance.available());
        QTest::qWait(1300);
        // The attempts at 0, 50, 250 and 1050 ms, then the slow pace.
        const auto& at = shell.openedAt;
        QVERIFY2(at.size() >= 3 && at.size() <= size_t(DesktopAppearanceSource::kMaxAttempts + 1),
                 qPrintable(QStringLiteral("%1 connections in 1300 ms").arg(at.size())));
        for (size_t i = 1; i < at.size(); ++i) {
            const qint64 expected = qint64(DesktopAppearanceSource::kFirstRetryMs) << (2 * (i - 1));
            // A coarse timer can fire up to 5 % early.
            QVERIFY2(at[i] - at[i - 1] >= expected - expected / 20 - 2,
                     qPrintable(QStringLiteral("attempt %1 came %2 ms after the last").arg(i).arg(at[i] - at[i - 1])));
        }
        // The colors stay: a closed connection is no withdrawal.
        QVERIFY(appearance.available());
        QVERIFY(!appearance.dark());
    }

    // A shell that served the reader for kSettledMs and then went away: the
    // reader looks for the next one at once, with no wait.
    void aShellThatServedForLongIsLookedForAgainAtOnce()
    {
        WireShell shell;
        shell.current = payload(QStringLiteral("light"), QStringLiteral("#ff336699"));
        shell.after = WireShell::After::Hold;
        QVERIFY(shell.start(m_path));
        DesktopAppearance appearance;
        appearance.setActive(true);
        QTRY_VERIFY(appearance.connected());
        QTest::qWait(DesktopAppearanceSource::kSettledMs + 100);
        QCOMPARE(shell.openedAt.size(), size_t(1));

        const qint64 closedAt = shell.clock.elapsed();
        shell.closeAll();
        QTRY_COMPARE(shell.openedAt.size(), size_t(2));
        // A connection that did not last would wait kFirstRetryMs first.
        const qint64 gap = shell.openedAt[1] - closedAt;
        QVERIFY2(gap < DesktopAppearanceSource::kFirstRetryMs,
                 qPrintable(QStringLiteral("the next attempt came after %1 ms").arg(gap)));
        QTRY_VERIFY(appearance.connected());
    }

    // A reply line past the cap ends the connection: a server that sends
    // without end cannot grow the reader.
    void aReplyPastTheCapEndsTheConnection()
    {
        WireShell shell;
        shell.current = payload(QStringLiteral("light"), QStringLiteral("#ff336699"));
        shell.after = WireShell::After::Hold;
        shell.hugeReply = DesktopAppearanceSource::kMaxReplyLineBytes + 1024;
        QVERIFY(shell.start(m_path));
        DesktopAppearance appearance;
        appearance.setActive(true);
        QTRY_VERIFY(shell.openedAt.size() >= 2); // closed, and tried again later
        QVERIFY(!appearance.available());
    }

    // An acquire and a release before the thread of the source comes to the
    // run: the run has no user then, and opens no connection for it.
    void anAcquireAndAReleaseInOneTurnOpenNoConnection()
    {
        FakeShell shell;
        shell.target.current = payload(QStringLiteral("dark"), QStringLiteral("#ff336699"));
        QVERIFY(shell.start(m_path));
        DesktopAppearanceSource* source = DesktopAppearanceSource::instance();
        // The thread of the source runs beside this one. A gate holds it, so
        // that it comes to the run only after the release.
        // The thread holds its own reference to the gate.
        const auto gate = std::make_shared<QSemaphore>();
        QMetaObject::invokeMethod(
            source,
            [gate] {
                gate->acquire();
            },
            Qt::QueuedConnection);
        source->acquire();
        source->release();
        gate->release();
        QTest::qWait(200);
        QCOMPARE(shell.connections, 0);

        // The next reader starts a run of its own, and follows.
        DesktopAppearance appearance;
        appearance.setActive(true);
        QTRY_VERIFY(appearance.available());
        QCOMPARE(shell.connections, 1);
    }

    // After the last reader the connection and the colors stay for a time.
    // A reader that comes in that time has the colors in its first turn: a
    // host that turns the follow off and on shows no frame in its own colors.
    void aReaderThatComesBackWhileTheConnectionLingersHasTheColorsAtOnce()
    {
        DesktopAppearanceSource::setLingerForTest(400);
        FakeShell shell;
        shell.target.current = payload(QStringLiteral("light"), QStringLiteral("#ff336699"), 2);
        QVERIFY(shell.start(m_path));
        DesktopAppearance appearance;
        appearance.setActive(true);
        QTRY_VERIFY(appearance.available());

        appearance.setActive(false);
        QVERIFY(!appearance.available());
        QTest::qWait(100);
        QCOMPARE(shell.router->connectionCount(), 1);
        appearance.setActive(true);
        QVERIFY(appearance.available());
        QVERIFY(!appearance.dark());
        QCOMPARE(appearance.focusStop(), 2);
        QCOMPARE(shell.connections, 1);

        // A withdrawal while it lingers takes the colors: the next reader has
        // none.
        appearance.setActive(false);
        shell.publish({});
        QTest::qWait(100);
        appearance.setActive(true);
        QVERIFY(!appearance.available());
        shell.publish(payload(QStringLiteral("light"), QStringLiteral("#ff336699"), 2));
        QTRY_VERIFY(appearance.available());

        // After the linger the connection ends.
        appearance.setActive(false);
        QTRY_COMPARE(shell.router->connectionCount(), 0);
        QCOMPARE(shell.connections, 1);
    }

    // After the linger, the last colors of the socket stay with the process.
    // The next reader has them in its first turn, before the shell answers,
    // and the answer of the shell replaces them.
    void aReaderAfterTheLingerHasTheLastColorsAtOnce()
    {
        FakeShell shell;
        shell.target.current = payload(QStringLiteral("light"), QStringLiteral("#ff336699"), 2);
        QVERIFY(shell.start(m_path));
        {
            DesktopAppearance first;
            first.setActive(true);
            QTRY_VERIFY(first.available());
        }
        QTRY_COMPARE(shell.router->connectionCount(), 0);
        shell.target.current = payload(QStringLiteral("dark"), QStringLiteral("#ff336699"), 1);

        DesktopAppearance appearance;
        QSignalSpy available(&appearance, &DesktopAppearance::availableChanged);
        appearance.setActive(true);
        QVERIFY(appearance.available());
        QVERIFY(!appearance.dark());
        QCOMPARE(appearance.focusStop(), 2);
        QCOMPARE(available.count(), 1);
        QTRY_VERIFY(appearance.dark());
        QCOMPARE(appearance.focusStop(), 1);
        QCOMPARE(available.count(), 1);
        QCOMPARE(shell.connections, 2);
    }

    // The last colors are of the socket: the shell that ended since (its
    // file is gone) takes them, and a withdrawal leaves none.
    void theLastColorsGoWithTheShell()
    {
        auto shell = std::make_unique<FakeShell>();
        shell->target.current = payload(QStringLiteral("light"), QStringLiteral("#ff336699"));
        QVERIFY(shell->start(m_path));
        {
            DesktopAppearance first;
            first.setActive(true);
            QTRY_VERIFY(first.available());
        }
        QTRY_COMPARE(shell->router->connectionCount(), 0);
        shell.reset(); // the shell ends, and its socket file goes
        QVERIFY(!QFileInfo::exists(m_path));
        {
            // The socket file is gone: the last colors are of no shell, and
            // the reader does not show them, not even for a frame.
            DesktopAppearance appearance;
            QSignalSpy available(&appearance, &DesktopAppearance::availableChanged);
            appearance.setActive(true);
            QVERIFY(!appearance.available());
            QTest::qWait(50);
            QVERIFY(!appearance.available());
            QCOMPARE(available.count(), 0);
        }

        // A withdrawal before the end of the run leaves no last colors.
        FakeShell next;
        next.target.current = payload(QStringLiteral("light"), QStringLiteral("#ff336699"));
        QVERIFY(next.start(m_path));
        {
            DesktopAppearance first;
            first.setActive(true);
            QTRY_VERIFY(first.available());
            next.publish({});
            QTRY_VERIFY(!first.available());
        }
        QTRY_COMPARE(next.router->connectionCount(), 0);
        next.target.current = payload(QStringLiteral("light"), QStringLiteral("#ff336699"));
        DesktopAppearance appearance;
        appearance.setActive(true);
        QVERIFY(!appearance.available());
        QTRY_VERIFY(appearance.available());
    }

    // The last colors are of one socket path: a reader of another path does
    // not show them.
    void theLastColorsAreOfTheirSocket()
    {
        FakeShell shell;
        shell.target.current = payload(QStringLiteral("light"), QStringLiteral("#ff336699"));
        QVERIFY(shell.start(m_path));
        {
            DesktopAppearance first;
            first.setActive(true);
            QTRY_VERIFY(first.available());
        }
        QTRY_COMPARE(shell.router->connectionCount(), 0);
        qputenv("PHOSPHOR_APPEARANCE_SOCKET", m_dir->filePath(QStringLiteral("other.sock")).toUtf8());
        DesktopAppearance appearance;
        appearance.setActive(true);
        QVERIFY(!appearance.available());
        QTest::qWait(50);
        QVERIFY(!appearance.available());
    }

    // A directory that cannot be watched (no read permission) is a fault to
    // tell, once. The source tells it from the thread of the application: a
    // message handler, such as the one of QtTest, need not take messages from
    // other threads.
    void theSourceTellsAFaultFromTheThreadOfTheApplication()
    {
        if (::geteuid() == 0) {
            QSKIP("root can watch a directory with no permissions");
        }
        DesktopAppearanceSource::setSlowRetryForTest(50);
        const auto restorePace = qScopeGuard([] {
            DesktopAppearanceSource::setSlowRetryForTest(DesktopAppearanceSource::kSlowRetryMs);
        });
        const QString directory = m_dir->filePath(QStringLiteral("closed"));
        QVERIFY(QDir().mkpath(directory));
        QVERIFY(QFile::setPermissions(directory, QFileDevice::Permissions()));
        const auto reopen = qScopeGuard([&] {
            QFile::setPermissions(directory, QFileDevice::ReadOwner | QFileDevice::WriteOwner | QFileDevice::ExeOwner);
        });
        qputenv("PHOSPHOR_APPEARANCE_SOCKET", (directory + QStringLiteral("/phosphor-appearance.sock")).toUtf8());

        static std::atomic<int> faults{0};
        static std::atomic<bool> fromOtherThread{false};
        static QtMessageHandler previous = nullptr;
        faults = 0;
        fromOtherThread = false;
        previous = qInstallMessageHandler([](QtMsgType type, const QMessageLogContext& context, const QString& text) {
            // No message at all comes from another thread: neither the
            // source's own nor one of Qt for the failed watch.
            if (QThread::currentThread() != QCoreApplication::instance()->thread()) {
                fromOtherThread = true;
                return;
            }
            if (text.contains(QLatin1String("cannot watch"))) {
                ++faults;
                return;
            }
            previous(type, context, text);
        });
        const auto restoreHandler = qScopeGuard([] {
            qInstallMessageHandler(previous);
        });
        DesktopAppearance appearance;
        appearance.setActive(true);
        QTRY_COMPARE(faults.load(), 1);
        QTest::qWait(300); // several slow attempts: still one message
        QCOMPARE(faults.load(), 1);
        QVERIFY(!fromOtherThread);
        appearance.setActive(false);
    }

    // The directory of the socket goes while a run lingers, and comes back:
    // the run and the next one follow the shell, with no fault. The shell
    // ends as a crash does (no withdrawal), so a reader of the lingering run
    // keeps its colors. A run whose directory went looks at the slow pace.
    void theDirectoryOfTheSocketGoesWhileARunLingers()
    {
        DesktopAppearanceSource::setLingerForTest(150);
        DesktopAppearanceSource::setSlowRetryForTest(50);
        const auto restorePace = qScopeGuard([] {
            DesktopAppearanceSource::setSlowRetryForTest(DesktopAppearanceSource::kSlowRetryMs);
        });
        QTest::failOnWarning(QRegularExpression(QStringLiteral("cannot watch")));
        const QString directory = m_dir->filePath(QStringLiteral("runtime"));
        const QString path = directory + QStringLiteral("/phosphor-appearance.sock");
        qputenv("PHOSPHOR_APPEARANCE_SOCKET", path.toUtf8());
        for (int round = 0; round < 10; ++round) {
            QVERIFY(QDir().mkpath(directory));
            auto shell = std::make_unique<FakeShell>();
            shell->target.current =
                payload(round % 2 ? QStringLiteral("dark") : QStringLiteral("light"), QStringLiteral("#ff336699"));
            QVERIFY(shell->start(path));
            {
                DesktopAppearance appearance;
                appearance.setActive(true);
                QTRY_COMPARE(appearance.dark(), bool(round % 2));
                QVERIFY(appearance.available());
            }
            // While the run lingers: the shell ends and the directory goes.
            shell.reset();
            QVERIFY(QDir(directory).removeRecursively());
            {
                DesktopAppearance appearance;
                appearance.setActive(true); // the lingering run, for a path with no directory
                QTRY_VERIFY(!appearance.connected());
                QCOMPARE(appearance.dark(), bool(round % 2)); // no withdrawal came
                appearance.setActive(false);
                appearance.setActive(true);
            }
            QTest::qWait(round % 3 == 0 ? 0 : 200); // inside and after the linger
        }
    }

    // Acquires and releases from the thread of the app, while the thread of
    // the source starts and ends runs, the shell comes and goes, and the
    // directory of the socket goes and comes: the count of users and the
    // state stay whole, and the last reader follows the shell.
    void acquiresAndReleasesRaceWithTheThreadOfTheSource()
    {
        DesktopAppearanceSource::setLingerForTest(0);
        const QString directory = m_dir->filePath(QStringLiteral("runtime"));
        const QString path = directory + QStringLiteral("/phosphor-appearance.sock");
        qputenv("PHOSPHOR_APPEARANCE_SOCKET", path.toUtf8());
        DesktopAppearanceSource* source = DesktopAppearanceSource::instance();
        std::unique_ptr<FakeShell> shell;
        for (int i = 0; i < 300; ++i) {
            if (i % 50 == 0) {
                shell.reset();
                QVERIFY(QDir(directory).removeRecursively());
            } else if (i % 50 == 10) {
                QVERIFY(QDir().mkpath(directory));
                shell = std::make_unique<FakeShell>();
                shell->target.current = payload(QStringLiteral("light"), QStringLiteral("#ff336699"));
                QVERIFY(shell->start(path));
            }
            source->acquire();
            if (i % 3 == 0) {
                QCoreApplication::processEvents();
            }
            (void)source->state();
            source->release();
            DesktopAppearance reader;
            reader.setActive(true);
            if (i % 7 == 0) {
                QCoreApplication::processEvents();
            }
            reader.setActive(false);
            if (i % 5 == 0) {
                QTest::qWait(1);
            }
        }
        QVERIFY(QDir().mkpath(directory));
        if (!shell) {
            shell = std::make_unique<FakeShell>();
            QVERIFY(shell->start(path));
        }
        DesktopAppearance appearance;
        appearance.setActive(true);
        QTRY_VERIFY(appearance.connected());
        shell->publish(payload(QStringLiteral("dark"), QStringLiteral("#ff336699")));
        QTRY_VERIFY(appearance.available() && appearance.dark());
        appearance.setActive(false);
        QTRY_COMPARE(shell->router->connectionCount(), 0);
    }

    // A reader that comes while a connection to another socket lingers (the
    // app changed the variable) does not take the colors of that one.
    void aLingeringConnectionToAnotherSocketIsNotTaken()
    {
        DesktopAppearanceSource::setLingerForTest(2000);
        FakeShell first;
        first.target.current = payload(QStringLiteral("light"), QStringLiteral("#ff336699"));
        QVERIFY(first.start(m_path));
        DesktopAppearance appearance;
        appearance.setActive(true);
        QTRY_VERIFY(appearance.available());
        appearance.setActive(false);

        const QString other = m_dir->filePath(QStringLiteral("other.sock"));
        qputenv("PHOSPHOR_APPEARANCE_SOCKET", other.toUtf8());
        FakeShell second;
        second.target.current = payload(QStringLiteral("dark"), QStringLiteral("#ff996633"));
        QVERIFY(second.start(other));
        appearance.setActive(true);
        QVERIFY(!appearance.available());
        QTRY_VERIFY(appearance.available());
        QVERIFY(appearance.dark());
        QTRY_COMPARE(first.router->connectionCount(), 0);
        appearance.setActive(false);
    }

    void withNoRuntimeDirectoryThereIsNothingToFollow()
    {
        qunsetenv("PHOSPHOR_APPEARANCE_SOCKET");
        const bool hadRuntime = qEnvironmentVariableIsSet("XDG_RUNTIME_DIR");
        const QByteArray runtime = qgetenv("XDG_RUNTIME_DIR");
        const auto restoreRuntime = qScopeGuard([&] {
            if (hadRuntime) {
                qputenv("XDG_RUNTIME_DIR", runtime);
            } else {
                qunsetenv("XDG_RUNTIME_DIR");
            }
        });
        qunsetenv("XDG_RUNTIME_DIR");
        DesktopAppearance appearance;
        appearance.setActive(true);
        QTest::qWait(50);
        QVERIFY(!appearance.available());
        QVERIFY(!appearance.connected());
    }

    // A relative name is no path of this reader: QLocalSocket would look for
    // it in the temporary directory, the watch in the working directory.
    // Nothing to follow, also when both have it.
    void aRelativeSocketNameIsNothingToFollow()
    {
        QTemporaryDir directory(QDir::tempPath() + QStringLiteral("/phosphor-relative-XXXXXX"));
        QVERIFY(directory.isValid());
        const QString name = QFileInfo(directory.path()).fileName() + QStringLiteral(".sock");
        FakeShell shell;
        shell.target.current = payload(QStringLiteral("light"), QStringLiteral("#ff336699"));
        QVERIFY(shell.start(QDir::tempPath() + QLatin1Char('/') + name));
        const QString working = QDir::currentPath();
        const auto restoreWorking = qScopeGuard([&] {
            QDir::setCurrent(working);
        });
        QVERIFY(QDir::setCurrent(QDir::tempPath()));
        qputenv("PHOSPHOR_APPEARANCE_SOCKET", name.toUtf8());
        DesktopAppearance appearance;
        appearance.setActive(true);
        QTest::qWait(200);
        QCOMPARE(shell.connections, 0);
        QVERIFY(!appearance.available());
    }

    // The directory of the socket is deleted while the reader waits for a
    // shell, and comes back with one: the reader watches it again and
    // connects.
    void aDirectoryThatComesBackIsWatchedAgain()
    {
        DesktopAppearanceSource::setSlowRetryForTest(100);
        const auto restorePace = qScopeGuard([] {
            DesktopAppearanceSource::setSlowRetryForTest(DesktopAppearanceSource::kSlowRetryMs);
        });
        QTest::failOnWarning(QRegularExpression(QStringLiteral("cannot watch")));
        const QString directory = m_dir->filePath(QStringLiteral("runtime"));
        const QString path = directory + QStringLiteral("/phosphor-appearance.sock");
        QVERIFY(QDir().mkpath(directory));
        qputenv("PHOSPHOR_APPEARANCE_SOCKET", path.toUtf8());
        DesktopAppearance appearance;
        appearance.setActive(true);
        QTest::qWait(100); // the run watches the directory
        QVERIFY(QDir(directory).removeRecursively());
        QTest::qWait(100);
        QVERIFY(QDir().mkpath(directory));
        FakeShell shell;
        shell.target.current = payload(QStringLiteral("light"), QStringLiteral("#ff336699"));
        QVERIFY(shell.start(path));
        QTRY_VERIFY(appearance.available());
        QVERIFY(!appearance.dark());
    }

    // A directory that the reader can enter but not read: no watch. The
    // server there is no shell. The reader does not connect to its file
    // again, and finds the shell that replaces it at the slow pace.
    void aRefusedFileWithNoWatchIsLeftAndTheNextShellIsFound()
    {
        if (::geteuid() == 0) {
            QSKIP("root can watch a directory with no read permission");
        }
        DesktopAppearanceSource::setSlowRetryForTest(50);
        const auto restorePace = qScopeGuard([] {
            DesktopAppearanceSource::setSlowRetryForTest(DesktopAppearanceSource::kSlowRetryMs);
        });
        const QString directory = m_dir->filePath(QStringLiteral("unreadable"));
        QVERIFY(QDir().mkpath(directory));
        const QString path = directory + QStringLiteral("/phosphor-appearance.sock");
        qputenv("PHOSPHOR_APPEARANCE_SOCKET", path.toUtf8());
        IpcRouter router;
        OtherTarget other;
        QVERIFY(router.registerTarget(QStringLiteral("appearance"), &other));
        int connections = 0;
        connect(&router, &IpcRouter::connectionOpened, this, [&connections] {
            ++connections;
        });
        QVERIFY(router.start(path));
        QVERIFY(QFile::setPermissions(directory, QFileDevice::WriteOwner | QFileDevice::ExeOwner));
        const auto reopen = qScopeGuard([&] {
            QFile::setPermissions(directory, QFileDevice::ReadOwner | QFileDevice::WriteOwner | QFileDevice::ExeOwner);
        });
        QTest::ignoreMessage(QtWarningMsg, QRegularExpression(QStringLiteral("cannot watch")));

        DesktopAppearance appearance;
        appearance.setActive(true);
        QTRY_COMPARE(connections, 1);
        QTRY_VERIFY(!appearance.connected());
        QTest::qWait(400); // several slow attempts
        QCOMPARE(connections, 1);
        QCOMPARE(router.connectionCount(), 0);

        router.stop();
        FakeShell shell;
        shell.target.current = payload(QStringLiteral("dark"), QStringLiteral("#ff336699"));
        QVERIFY(shell.start(path));
        QTRY_VERIFY(appearance.available());
        QVERIFY(appearance.dark());
    }

    // A directory that cannot be watched (it does not exist yet): the
    // reader looks for the socket at the slow pace, and finds a shell that
    // starts later.
    void withNoWatchTheReaderLooksAtTheSlowPace()
    {
        DesktopAppearanceSource::setSlowRetryForTest(100);
        const auto restorePace = qScopeGuard([] {
            DesktopAppearanceSource::setSlowRetryForTest(DesktopAppearanceSource::kSlowRetryMs);
        });
        const QString later = m_dir->filePath(QStringLiteral("later"));
        const QString path = later + QStringLiteral("/phosphor-appearance.sock");
        qputenv("PHOSPHOR_APPEARANCE_SOCKET", path.toUtf8());
        // A directory that is not there is no fault: no warning.
        QTest::failOnWarning(QRegularExpression(QStringLiteral("cannot watch")));
        DesktopAppearance appearance;
        appearance.setActive(true);
        QTest::qWait(50);
        QVERIFY(!appearance.available());
        QVERIFY(QDir().mkpath(later));
        FakeShell shell;
        shell.target.current = payload(QStringLiteral("light"), QStringLiteral("#ff336699"));
        QVERIFY(shell.start(path));
        QTRY_VERIFY(appearance.available());
        QVERIFY(!appearance.dark());
    }

    // A run that lingers is replaced by a run for another socket. Its colors
    // stay as the last ones of its socket. A reader that comes back to that
    // socket has them at once, and not the older colors of an earlier run.
    void aReplacedRunKeepsItsColorsForItsSocket()
    {
        FakeShell shell;
        shell.target.current = payload(QStringLiteral("light"), QStringLiteral("#ff336699"), 1);
        QVERIFY(shell.start(m_path));
        {
            DesktopAppearance first;
            first.setActive(true);
            QTRY_VERIFY(first.available());
        }
        QTRY_COMPARE(shell.router->connectionCount(), 0);

        // A later run of the same socket gets newer colors, and lingers.
        DesktopAppearanceSource::setLingerForTest(2000);
        shell.target.current = payload(QStringLiteral("dark"), QStringLiteral("#ff996633"), 2);
        DesktopAppearance appearance;
        appearance.setActive(true);
        QTRY_VERIFY(appearance.available() && appearance.dark() && appearance.focusStop() == 2);
        appearance.setActive(false);

        // A run for another socket replaces it, and lingers too.
        const QString other = m_dir->filePath(QStringLiteral("other.sock"));
        qputenv("PHOSPHOR_APPEARANCE_SOCKET", other.toUtf8());
        FakeShell second;
        second.target.current = payload(QStringLiteral("light"), QStringLiteral("#ff112233"), 3);
        QVERIFY(second.start(other));
        appearance.setActive(true);
        QTRY_VERIFY(appearance.available() && appearance.focusStop() == 3);
        QTRY_COMPARE(shell.router->connectionCount(), 0);
        appearance.setActive(false);

        // Back to the first socket: the newer colors, from the first turn on.
        qputenv("PHOSPHOR_APPEARANCE_SOCKET", m_path.toUtf8());
        const DesktopAppearanceSource* source = DesktopAppearanceSource::existing();
        QVERIFY(source);
        const auto last = source->lastAppearance();
        QVERIFY(last);
        QVERIFY(last->dark);
        QCOMPARE(last->focusStop, 2);
        DesktopAppearance back;
        QSignalSpy focusStop(&back, &DesktopAppearance::focusStopChanged);
        back.setActive(true);
        QVERIFY(back.available());
        QVERIFY(back.dark());
        QCOMPARE(back.focusStop(), 2);
        // The new run starts with the same colors, and the shell confirms them.
        QTRY_VERIFY(back.connected());
        QVERIFY(back.dark());
        QCOMPARE(back.focusStop(), 2);
        QCOMPARE(focusStop.count(), 1);

        DesktopAppearanceSource::setLingerForTest(0);
        back.setActive(false);
        QTRY_COMPARE(shell.router->connectionCount(), 0);
        QTRY_COMPARE(second.router->connectionCount(), 0);
    }

    // A host that stops following in a slot of an early signal of a change.
    // Each later signal tells a real change: none is left of the change that
    // the stop undid.
    void aStopInAnEarlySignalLeavesNoStaleSignal()
    {
        FakeShell shell;
        shell.target.current = payload(QStringLiteral("light"), QStringLiteral("#ff336699"), 2);
        QVERIFY(shell.start(m_path));
        DesktopAppearance appearance;
        // The value of each property at its last signal.
        bool available = appearance.available();
        bool dark = appearance.dark();
        QVariantMap roles = appearance.roles();
        int focusStop = appearance.focusStop();
        bool connected = appearance.connected();
        bool answered = appearance.answered();
        QStringList stale;
        connect(&appearance, &DesktopAppearance::answeredChanged, this, [&] {
            const bool was = std::exchange(answered, appearance.answered());
            if (was == answered) {
                stale << QStringLiteral("answered");
            }
        });
        connect(&appearance, &DesktopAppearance::availableChanged, this, [&] {
            const bool was = std::exchange(available, appearance.available());
            if (was == available) {
                stale << QStringLiteral("available");
            }
        });
        connect(&appearance, &DesktopAppearance::darkChanged, this, [&] {
            const bool was = std::exchange(dark, appearance.dark());
            if (was == dark) {
                stale << QStringLiteral("dark");
            }
            // The colors of the shell came: the host stops following.
            if (!dark && appearance.active()) {
                appearance.setActive(false);
            }
        });
        connect(&appearance, &DesktopAppearance::rolesChanged, this, [&] {
            const QVariantMap was = std::exchange(roles, appearance.roles());
            if (was == roles) {
                stale << QStringLiteral("roles");
            }
        });
        connect(&appearance, &DesktopAppearance::focusStopChanged, this, [&] {
            const int was = std::exchange(focusStop, appearance.focusStop());
            if (was == focusStop) {
                stale << QStringLiteral("focusStop");
            }
        });
        connect(&appearance, &DesktopAppearance::connectedChanged, this, [&] {
            const bool was = std::exchange(connected, appearance.connected());
            if (was == connected) {
                stale << QStringLiteral("connected");
            }
        });
        appearance.setActive(true);
        QTRY_VERIFY(!appearance.active());
        QTRY_COMPARE(shell.router->connectionCount(), 0);
        QCOMPARE(stale, QStringList());
        // No signal is missing: the value of each last signal is the value now.
        QCOMPARE(available, appearance.available());
        QCOMPARE(dark, appearance.dark());
        QCOMPARE(roles, appearance.roles());
        QCOMPARE(focusStop, appearance.focusStop());
        QCOMPARE(connected, appearance.connected());
        QCOMPARE(answered, appearance.answered());
        QVERIFY(!appearance.available());
        QVERIFY(appearance.dark());
        QCOMPARE(appearance.roles(), QVariantMap());
        QCOMPARE(appearance.focusStop(), -1);
        QVERIFY(!appearance.connected());
    }
};

QTEST_MAIN(TestDesktopAppearance)
#include "test_desktop_appearance.moc"
