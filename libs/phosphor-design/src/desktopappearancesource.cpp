// SPDX-FileCopyrightText: 2026 Phosphor Works Team
// SPDX-License-Identifier: LGPL-2.1-or-later

#include "DesktopAppearanceSource.h"

#include <PhosphorIpc/IpcClient.h>
#include <PhosphorIpc/IpcRouter.h>

#include <QCoreApplication>
#include <QElapsedTimer>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonObject>
#include <QLocalSocket>
#include <QLoggingCategory>
#include <QMutexLocker>
#include <QSocketNotifier>
#include <QThread>
#include <QTimer>

#include <array>
#include <atomic>
#include <cerrno>
#include <cstdlib>
#include <cstring>
#include <utility>

#include <sys/inotify.h>
#include <sys/socket.h>
#include <sys/stat.h>
#include <unistd.h>

Q_LOGGING_CATEGORY(lcDesktopAppearance, "phosphor.design.desktopappearance")

namespace PhosphorDesign {

// What tells one socket file from the next at the same path: a server that
// starts again binds a new file. Not in the unnamed namespace: it is the type
// of a member of DesktopAppearanceSource::Connection.
struct SocketIdentity
{
    quint64 device = 0;
    quint64 inode = 0;
    qint64 changedSeconds = 0;
    qint64 changedNanoseconds = 0;
    bool operator==(const SocketIdentity&) const = default;
};

namespace {

std::optional<SocketIdentity> identityOf(const QString& path)
{
    struct stat info{};
    if (::stat(QFile::encodeName(path).constData(), &info) != 0) {
        return std::nullopt;
    }
    return SocketIdentity{quint64(info.st_dev), quint64(info.st_ino), qint64(info.st_ctim.tv_sec),
                          qint64(info.st_ctim.tv_nsec)};
}

// Tells a fault of the source from the thread of the application. A message
// handler need not take messages from other threads: the one of QtTest reads
// the failOnWarning patterns of the running test while that test adds and
// clears them, and a message from another thread then corrupts the heap. For
// the same reason the source watches with inotify itself: QFileSystemWatcher
// warns from the thread that calls it, at each failed watch.
void warnFromTheApplicationThread(const QString& directory, const QString& reason)
{
    QCoreApplication* app = QCoreApplication::instance();
    if (!app) {
        return;
    }
    QMetaObject::invokeMethod(
        app,
        [directory, reason] {
            qCWarning(lcDesktopAppearance)
                << "cannot watch" << directory << "for the socket of the desktop shell:" << reason;
        },
        Qt::QueuedConnection);
}

// The changes of a directory that can bring or take a socket file, and the
// end of the directory itself.
constexpr uint32_t kWatchMask =
    IN_CREATE | IN_DELETE | IN_MOVED_TO | IN_MOVED_FROM | IN_ATTRIB | IN_DELETE_SELF | IN_MOVE_SELF | IN_ONLYDIR;

std::atomic<int> slowRetryMs{DesktopAppearanceSource::kSlowRetryMs};
std::atomic<int> lingerMs{DesktopAppearanceSource::kLingerMs};

// The most reads of the inotify instance in one activation of its notifier.
// The notifier is level-triggered: events that still wait activate it again,
// so a directory with many changes cannot hold the thread of the source.
constexpr int kMaxWatchReads = 4;

// The thread and the source, for the life of the application.
struct Holder
{
    // Held while the thread stops, and taken before `mutex`. An exit in one
    // thread waits here for an end of the application in another thread.
    QBasicMutex stopping;
    // Guards the members below.
    QBasicMutex mutex;
    std::unique_ptr<QThread> thread;
    std::unique_ptr<DesktopAppearanceSource> source;
    // The application or the process ended the source. A reader that comes
    // later gets none.
    bool ended = false;
    // The process that started the thread. A child that fork() makes has the
    // memory of the holder, but not the thread. Atomic, because the child
    // cannot take a mutex that another thread of the parent held.
    std::atomic<pid_t> process{-1};

    // True in a child that fork() made after the thread started.
    [[nodiscard]] bool isForkedChild() const
    {
        const pid_t starter = process.load();
        return starter != -1 && starter != ::getpid();
    }
};

// Makes the static objects that Qt Network makes at the first use of a local
// socket (its list of socket engines, and the store of its SOCKS5 engine). An
// exit runs its handlers in the reverse order of their registration, and the
// destructor of a static object registers when the object is made. So an
// object that the thread of the source made would go before stopAtExit() stops
// that thread.
void makeSocketStatics()
{
    QLocalSocket socket; // makes the list, also when no descriptor is left
    std::array<int, 2> ends{-1, -1};
    if (::socketpair(AF_UNIX, SOCK_STREAM | SOCK_CLOEXEC | SOCK_NONBLOCK, 0, ends.data()) != 0) {
        return;
    }
    if (!socket.setSocketDescriptor(ends[0])) {
        ::close(ends[0]);
    }
    ::close(ends[1]);
}

// The holder is never destroyed: the end of the application, or else the exit
// of the process, stops the thread (stopAtExit).
Holder& holder()
{
    static Holder* const instance = new Holder;
    return *instance;
}

} // namespace

void DesktopAppearanceSource::stopThread(QThread& thread, DesktopAppearanceSource& source)
{
    if (!thread.isRunning()) {
        return; // the system gave no thread: a wait for it never ends
    }
    QMetaObject::invokeMethod(
        &source,
        [&source] {
            source.stop();
            // What stop() left for the event loop of the thread.
            QCoreApplication::sendPostedEvents(nullptr, QEvent::DeferredDelete);
        },
        Qt::BlockingQueuedConnection);
    thread.quit();
    thread.wait();
}

// A program can exit while the application lives: std::exit(), or an
// application that it never destroys. The exit destroys the static objects of
// Qt. A thread that still runs then uses objects that are gone, such as the
// registry of the meta types, and the program crashes. So the thread stops
// first.
void DesktopAppearanceSource::stopAtExit()
{
    Holder& ending = holder();
    if (ending.isForkedChild()) {
        return; // the child has no such thread
    }
    {
        const QMutexLocker lock(&ending.mutex);
        if (ending.thread && ending.thread->isCurrentThread()) {
            return; // the thread itself exits, and cannot wait for its own end
        }
    }
    const QMutexLocker stopLock(&ending.stopping);
    {
        const QMutexLocker lock(&ending.mutex);
        if (ending.ended) {
            return; // the application ended the thread
        }
        ending.ended = true;
    }
    // The holder keeps the two objects. The exit can come from another thread
    // than the one of the application, which can still use them.
    stopThread(*ending.thread, *ending.source);
}

// One run of the source: from the first acquire to the last release. Its
// objects belong to the thread of the source.
struct DesktopAppearanceSource::Connection
{
    QString path;
    quint64 epoch = 0;
    int slowRetryMs = kSlowRetryMs;
    std::unique_ptr<PhosphorIpc::IpcClient> client;
    // The subscription to the event of the open connection. An event or an
    // end of another one is not of this connection.
    qint64 subscription = 0;
    // The watch of the directory of the socket: an inotify instance and the
    // watch in it, or -1. The notifier goes before the descriptor closes.
    int inotifyFd = -1;
    int watchDescriptor = -1;
    std::unique_ptr<QSocketNotifier> notifier;
    // The watch failed for a cause other than a missing directory. It is
    // not tried again in this run: the slow pace looks for the socket, and
    // the fault is told once.
    bool watchFailed = false;
    // The state holds the last appearance of an earlier run, which no shell
    // of this run gave.
    bool provisional = false;
    // Delays the next attempt at a socket file that refused or closed. A
    // server binds its file a moment before it listens, and a server at its
    // connection limit closes at once. Single-shot. It runs only while a
    // socket file is there and gives no connection, so it never runs while
    // the source is connected or while there is no socket file.
    QTimer retry;
    // The attempts at the socket file `refused` that gave no connection that
    // lasted. A connection that answered and lasted sets it to 0.
    int attempts = 0;
    std::optional<SocketIdentity> refused;
    // The server of the open connection is not a shell that this reader
    // knows. Its socket file gets no further attempt.
    bool rejected = false;
    bool connected = false;
    // The open connection gave an appearance, and when it opened.
    bool answered = false;
    QElapsedTimer openedAt;
    // Counts the connections. An answer of an earlier one is dropped.
    quint64 generation = 0;

    Connection() = default;
    Q_DISABLE_COPY_MOVE(Connection)
    ~Connection()
    {
        closeWatch();
    }
    [[nodiscard]] bool watching() const
    {
        return watchDescriptor >= 0;
    }
    // Ends the watch and its inotify instance.
    void closeWatch()
    {
        notifier.reset();
        if (inotifyFd >= 0) {
            ::close(inotifyFd);
        }
        inotifyFd = -1;
        watchDescriptor = -1;
    }
};

DesktopAppearanceSource* DesktopAppearanceSource::instance()
{
    Holder& held = holder();
    const QMutexLocker lock(&held.mutex);
    if (!held.source && !held.ended) {
        held.thread = std::make_unique<QThread>();
        held.thread->setObjectName(QStringLiteral("desktop-appearance"));
        held.source.reset(new DesktopAppearanceSource);
        held.source->moveToThread(held.thread.get());
        held.process = ::getpid();
        // An exit that destroys no application stops the thread too. What the
        // thread uses is made before the handler registers.
        makeSocketStatics();
        if (std::atexit(&DesktopAppearanceSource::stopAtExit) != 0) {
            qCWarning(lcDesktopAppearance) << "cannot stop the appearance thread at the exit of the process";
        }
        held.thread->start();
        // The thread ends before the application does: the connection
        // closes in its own thread, and then nothing of it runs.
        qAddPostRoutine([] {
            Holder& ending = holder();
            if (ending.isForkedChild()) {
                return;
            }
            const QMutexLocker stopLock(&ending.stopping);
            {
                const QMutexLocker endLock(&ending.mutex);
                if (std::exchange(ending.ended, true)) {
                    return; // an exit stopped the thread
                }
            }
            stopThread(*ending.thread, *ending.source);
            // The objects go after the lock ends, the source first.
            std::unique_ptr<QThread> thread;
            std::unique_ptr<DesktopAppearanceSource> source;
            const QMutexLocker endLock(&ending.mutex);
            thread = std::move(ending.thread);
            source = std::move(ending.source);
        });
    }
    return held.ended ? nullptr : held.source.get();
}

DesktopAppearanceSource* DesktopAppearanceSource::existing()
{
    Holder& held = holder();
    const QMutexLocker lock(&held.mutex);
    return held.ended ? nullptr : held.source.get();
}

QString DesktopAppearanceSource::socketPath()
{
    const QString path = PhosphorIpc::IpcRouter::socketPathForApp(QString::fromLatin1(kSocketAppName));
    // A relative name is no path of this reader: QLocalSocket looks for it
    // in the temporary directory, and the watch would look in the working
    // directory. Nothing to follow.
    return QDir::isAbsolutePath(path) ? path : QString();
}

void DesktopAppearanceSource::setSlowRetryForTest(int milliseconds)
{
    slowRetryMs.store(milliseconds);
}

void DesktopAppearanceSource::setLingerForTest(int milliseconds)
{
    lingerMs.store(milliseconds);
}

DesktopAppearanceSource::DesktopAppearanceSource() = default;

DesktopAppearanceSource::~DesktopAppearanceSource() = default;

void DesktopAppearanceSource::acquire()
{
    // The path is read here, in the thread of the user: the environment is
    // not for another thread to read while the app may change it. The look
    // at the socket file comes before the lock: the thread of the source
    // does not wait for a stat().
    const QString path = socketPath();
    const bool socketThere = identityOf(path).has_value();
    const QMutexLocker lock(&m_mutex);
    if (m_users++ > 0) {
        return;
    }
    ++m_lingerToken; // a linger of the last run does not end it now
    if (m_running && path == m_path) {
        return; // the run lingers: its connection and its state stay
    }
    // A new run. A lingering run for another path ends, and its appearance
    // stays as the last one of its path. The last appearance of this path
    // is there until the shell answers.
    if (m_running) {
        keepLast();
    }
    m_running = true;
    m_path = path;
    m_state = State();
    if (socketThere) {
        m_state.data = lastOf(path);
    }
    const quint64 epoch = ++m_epoch;
    QMetaObject::invokeMethod(
        this,
        [this, path, epoch] {
            start(path, epoch);
        },
        Qt::QueuedConnection);
}

bool DesktopAppearanceSource::acquireIfRunning()
{
    const QMutexLocker lock(&m_mutex);
    if (m_users > 0) {
        ++m_users;
        return true;
    }
    if (!m_running || socketPath() != m_path) {
        return false;
    }
    ++m_users;
    ++m_lingerToken;
    return true;
}

std::optional<DesktopAppearanceData> DesktopAppearanceSource::lastAppearance() const
{
    const QString path = socketPath();
    const bool socketThere = identityOf(path).has_value();
    const QMutexLocker lock(&m_mutex);
    if (m_running && path == m_path) {
        return m_state.data;
    }
    // The last colors of a shell whose socket file is gone are of no shell.
    return socketThere ? lastOf(path) : std::nullopt;
}

void DesktopAppearanceSource::release()
{
    quint64 token = 0;
    {
        const QMutexLocker lock(&m_mutex);
        if (m_users <= 0 || --m_users > 0) {
            return;
        }
        token = ++m_lingerToken;
    }
    const int linger = lingerMs.load();
    QMetaObject::invokeMethod(
        this,
        [this, token, linger] {
            QTimer::singleShot(linger, this, [this, token] {
                endLinger(token);
            });
        },
        Qt::QueuedConnection);
}

void DesktopAppearanceSource::endLinger(quint64 token)
{
    {
        const QMutexLocker lock(&m_mutex);
        if (token != m_lingerToken || m_users > 0 || !m_running) {
            return; // a user came, or the run ended already
        }
        // The state goes with the run. Its appearance stays as the last one
        // of the path, for the next run.
        m_running = false;
        ++m_epoch;
        keepLast();
    }
    stop();
}

DesktopAppearanceSource::State DesktopAppearanceSource::state() const
{
    const QMutexLocker lock(&m_mutex);
    return m_state;
}

void DesktopAppearanceSource::keepLast()
{
    std::erase_if(m_last, [this](const LastAppearance& last) {
        return last.path == m_path;
    });
    if (m_state.data) {
        m_last.insert(m_last.begin(), LastAppearance{m_path, *m_state.data});
        if (m_last.size() > std::size_t(kMaxLastPaths)) {
            m_last.pop_back();
        }
    }
    m_state = State();
}

std::optional<DesktopAppearanceData> DesktopAppearanceSource::lastOf(const QString& path) const
{
    for (const LastAppearance& last : m_last) {
        if (last.path == path) {
            return last.data;
        }
    }
    return std::nullopt;
}

void DesktopAppearanceSource::start(const QString& path, quint64 epoch)
{
    stop();
    bool provisional = false;
    {
        const QMutexLocker lock(&m_mutex);
        if (epoch != m_epoch) {
            return; // a later run replaced this one
        }
        if (m_users == 0) {
            // The users ended this run before the thread came to it: no
            // connection for it, and no linger of a connection that never
            // was. The next user starts a run of its own.
            m_running = false;
            ++m_epoch;
            keepLast();
            return;
        }
        provisional = m_state.data.has_value();
    }
    if (path.isEmpty()) {
        return; // no runtime directory: there is no desktop to follow
    }
    m_connection = std::make_unique<Connection>();
    Connection& c = *m_connection;
    c.path = path;
    c.epoch = epoch;
    c.provisional = provisional;
    c.slowRetryMs = slowRetryMs.load();
    c.client = std::make_unique<PhosphorIpc::IpcClient>();
    c.client->setMaxReplyLineBytes(kMaxReplyLineBytes);
    c.retry.setSingleShot(true);
    connect(&c.retry, &QTimer::timeout, this, &DesktopAppearanceSource::attempt);
    connect(c.client.get(), &PhosphorIpc::IpcClient::connected, this, &DesktopAppearanceSource::opened);
    connect(c.client.get(), &PhosphorIpc::IpcClient::closed, this, &DesktopAppearanceSource::closed);
    connect(c.client.get(), &PhosphorIpc::IpcClient::eventReceived, this,
            [this](qint64 subscription, const QString& target, const QString& name, const QJsonArray& arguments) {
                if (m_connection && subscription != 0 && subscription == m_connection->subscription
                    && target == QLatin1String(kTargetName) && name == QLatin1String(kChangedEvent)) {
                    accept(arguments.at(0).toObject(), m_connection->generation);
                }
            });
    // The server took the target away: nothing more will come.
    connect(c.client.get(), &PhosphorIpc::IpcClient::subscriptionEnded, this, [this](qint64 subscription) {
        if (m_connection && subscription != 0 && subscription == m_connection->subscription) {
            reject();
        }
    });
    attempt();
}

void DesktopAppearanceSource::stop()
{
    if (!m_connection) {
        return;
    }
    // The client may be in one of its own signals: it goes from the event
    // loop, after its signals are cut and its connection is closed.
    PhosphorIpc::IpcClient* client = m_connection->client.release();
    client->disconnect(this);
    client->close();
    client->deleteLater();
    m_connection->retry.disconnect(this);
    m_connection.reset();
}

void DesktopAppearanceSource::attempt()
{
    if (!m_connection) {
        return;
    }
    Connection& c = *m_connection;
    if (c.client->state() != PhosphorIpc::IpcClient::State::Unconnected) {
        return;
    }
    // The watch first: a socket that appears after the look below is seen.
    watch();
    const auto identity = identityOf(c.path);
    if (!identity) {
        // No socket: wait for the shell to make it. The watch tells, with no
        // timer. Without the watch, look at the slow pace.
        c.attempts = 0;
        c.refused.reset();
        // The shell ended since the last run: its last appearance goes.
        if (c.provisional) {
            forgetProvisional();
        }
        if (c.watching()) {
            c.retry.stop();
        } else {
            c.retry.start(c.slowRetryMs);
        }
        return;
    }
    if (c.rejected && c.refused && *c.refused == *identity) {
        // The file of a server that is no shell: no new connection to it.
        // A shell that starts makes a new file. The watch tells, or else the
        // slow pace looks.
        if (!c.watching()) {
            c.retry.start(c.slowRetryMs);
        }
        return;
    }
    if (!c.refused || *c.refused != *identity) {
        c.attempts = 0; // a socket file that was not tried yet
        c.rejected = false;
    }
    c.refused = identity;
    ++c.attempts;
    const quint64 mine = ++c.generation;
    c.answered = false;
    c.subscription = 0;
    if (!c.client->connectToServer(c.path)) {
        // The client refused to start: no closed() follows. Try again later.
        scheduleRetry();
        return;
    }
    // The requests wait for the connection. The subscription is first, so
    // that every change after the answer of get() comes as an event.
    c.subscription = c.client->subscribe(QString::fromLatin1(kTargetName), QString::fromLatin1(kChangedEvent),
                                         [this, mine](const PhosphorIpc::IpcReply& reply) {
                                             if (m_connection && mine == m_connection->generation && reply.isError()
                                                 && !reply.fromClient) {
                                                 reject(); // a server without the event
                                             }
                                         });
    c.client->call(QString::fromLatin1(kTargetName), QStringLiteral("get"), {},
                   [this, mine](const PhosphorIpc::IpcReply& reply) {
                       if (!m_connection || mine != m_connection->generation || reply.fromClient) {
                           return;
                       }
                       if (reply.isError()) {
                           reject(); // a server without the call
                           return;
                       }
                       m_connection->answered = true;
                       accept(reply.result.toObject(), mine);
                   });
}

void DesktopAppearanceSource::watch()
{
    if (!m_connection || m_connection->watching() || m_connection->watchFailed) {
        return;
    }
    Connection& c = *m_connection;
    const QString directory = QFileInfo(c.path).absolutePath();
    if (c.inotifyFd < 0) {
        c.inotifyFd = ::inotify_init1(IN_NONBLOCK | IN_CLOEXEC);
        if (c.inotifyFd < 0) {
            c.watchFailed = true;
            warnFromTheApplicationThread(directory, QString::fromLocal8Bit(std::strerror(errno)));
            return;
        }
        c.notifier = std::make_unique<QSocketNotifier>(c.inotifyFd, QSocketNotifier::Read);
        connect(c.notifier.get(), &QSocketNotifier::activated, this, &DesktopAppearanceSource::watchEvents);
    }
    c.watchDescriptor = ::inotify_add_watch(c.inotifyFd, QFile::encodeName(directory).constData(), kWatchMask);
    if (c.watchDescriptor < 0) {
        // Without the watch, attempt() looks for the socket at the slow pace.
        // A directory that is not there (yet, or any more) is no fault, and
        // the next attempt tries the watch again. Another cause (no read
        // permission, no inotify watch left) is told once, and the watch is
        // not tried again in this run.
        const int error = errno;
        if (error != ENOENT && error != ENOTDIR) {
            c.watchFailed = true;
            c.closeWatch();
            warnFromTheApplicationThread(directory, QString::fromLocal8Bit(std::strerror(error)));
        }
        return;
    }
}

void DesktopAppearanceSource::watchEvents()
{
    if (!m_connection || m_connection->inotifyFd < 0) {
        return;
    }
    Connection& c = *m_connection;
    // Read the events that wait, kMaxWatchReads buffers at most. The watch
    // is gone when the kernel says so (IN_IGNORED): the directory was
    // deleted or moved away.
    alignas(inotify_event) std::array<char, 4096> buffer{};
    bool changed = false;
    bool lost = false;
    for (int reads = 0; reads < kMaxWatchReads; ++reads) {
        const ssize_t length = ::read(c.inotifyFd, buffer.data(), buffer.size());
        if (length <= 0) {
            break;
        }
        changed = true;
        for (ssize_t offset = 0; offset < length;) {
            const auto* event = reinterpret_cast<const inotify_event*>(buffer.data() + offset);
            if (event->wd == c.watchDescriptor && (event->mask & (IN_IGNORED | IN_DELETE_SELF | IN_MOVE_SELF))) {
                lost = true;
            }
            offset += ssize_t(sizeof(inotify_event)) + event->len;
        }
    }
    if (lost && c.watchDescriptor >= 0) {
        // The directory went: the watch in it is gone. attempt() watches the
        // directory again if it is back, or looks at the slow pace.
        ::inotify_rm_watch(c.inotifyFd, c.watchDescriptor);
        c.watchDescriptor = -1;
        if (c.client->state() == PhosphorIpc::IpcClient::State::Unconnected) {
            c.retry.stop();
            attempt();
        }
        return;
    }
    if (changed) {
        directoryChanged();
    }
}

void DesktopAppearanceSource::directoryChanged()
{
    if (!m_connection) {
        return;
    }
    Connection& c = *m_connection;
    if (c.client->state() != PhosphorIpc::IpcClient::State::Unconnected) {
        return;
    }
    // Another file of the directory changed, and the socket that gives no
    // connection is the same file: its timer, or nothing, comes next.
    const auto identity = identityOf(c.path);
    if (identity && c.refused && *identity == *c.refused) {
        return;
    }
    c.retry.stop();
    attempt();
}

void DesktopAppearanceSource::opened()
{
    if (!m_connection) {
        return;
    }
    Connection& c = *m_connection;
    c.retry.stop();
    c.closeWatch(); // the connection itself tells when the shell goes
    c.connected = true;
    c.openedAt.start();
    publishConnected(true);
}

void DesktopAppearanceSource::closed()
{
    if (!m_connection) {
        return;
    }
    Connection& c = *m_connection;
    // closed() of an attempt can come after the next attempt started.
    if (c.client->state() != PhosphorIpc::IpcClient::State::Unconnected) {
        return;
    }
    // The last appearance stays: a shell that crashed sent no withdrawal,
    // and comes back with the same colors.
    ++c.generation;
    const bool wasConnected = std::exchange(c.connected, false);
    publishConnected(false);
    watch();
    if (c.rejected) {
        // Not a shell that this reader knows: leave its socket file alone.
        // A shell that starts makes a new file, and the watch tells. With
        // no watch, the slow pace looks for it.
        c.refused = identityOf(c.path);
        if (!c.watching()) {
            c.retry.start(c.slowRetryMs);
        }
        return;
    }
    if (wasConnected && c.answered && c.openedAt.isValid() && c.openedAt.elapsed() >= kSettledMs) {
        // A shell that served this reader went away. Its socket file may
        // still be there, or a new shell may be up already: look at once.
        c.attempts = 0;
        c.refused.reset();
        attempt();
        return;
    }
    scheduleRetry();
}

void DesktopAppearanceSource::scheduleRetry()
{
    if (!m_connection) {
        return;
    }
    Connection& c = *m_connection;
    // No connection that lasted: the socket file has no listener, or the
    // server closed at once (it is at its connection limit, or it is going).
    // Try the same file again after a wait that grows, and then at a slow
    // pace for as long as the file is there, so that a reader that a full
    // server turned away connects when there is room. A server that closes
    // each connection cannot make this reader spin.
    const int failed = qMax(1, c.attempts);
    c.retry.start(failed >= kMaxAttempts ? c.slowRetryMs : kFirstRetryMs << (2 * (failed - 1)));
}

void DesktopAppearanceSource::reject()
{
    if (!m_connection || m_connection->rejected) {
        return;
    }
    m_connection->rejected = true;
    publish(std::nullopt);
    m_connection->client->close(); // closed() follows from the event loop
}

void DesktopAppearanceSource::accept(const QJsonObject& payload, quint64 fromGeneration)
{
    if (!m_connection || fromGeneration != m_connection->generation) {
        return;
    }
    publish(parseDesktopAppearance(payload));
}

void DesktopAppearanceSource::publish(const std::optional<DesktopAppearanceData>& data)
{
    {
        const QMutexLocker lock(&m_mutex);
        if (!m_connection || m_connection->epoch != m_epoch) {
            return;
        }
        m_connection->provisional = false; // the shell spoke for this run
        if (m_state.answered && m_state.data == data) {
            return;
        }
        m_state.answered = true;
        m_state.data = data;
    }
    Q_EMIT changed();
}

void DesktopAppearanceSource::forgetProvisional()
{
    {
        const QMutexLocker lock(&m_mutex);
        if (!m_connection || m_connection->epoch != m_epoch) {
            return;
        }
        m_connection->provisional = false;
        if (!m_state.data) {
            return;
        }
        m_state.data.reset();
    }
    Q_EMIT changed();
}

void DesktopAppearanceSource::publishConnected(bool connected)
{
    {
        const QMutexLocker lock(&m_mutex);
        if (!m_connection || m_connection->epoch != m_epoch || m_state.connected == connected) {
            return;
        }
        m_state.connected = connected;
        // The next shell has not answered yet. A server that is no shell said
        // so, and no other answer comes from it.
        if (connected || !m_connection->rejected) {
            m_state.answered = false;
        }
    }
    Q_EMIT changed();
}

} // namespace PhosphorDesign
