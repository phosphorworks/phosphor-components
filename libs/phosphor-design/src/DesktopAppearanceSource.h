// SPDX-FileCopyrightText: 2026 Phosphor Works Team
// SPDX-License-Identifier: LGPL-2.1-or-later
#pragma once

#include "DesktopAppearance.h"

#include <QMutex>
#include <QObject>
#include <QString>

#include <memory>
#include <optional>
#include <vector>

QT_BEGIN_NAMESPACE
class QThread;
class QTimer;
QT_END_NAMESPACE

namespace PhosphorIpc {
class IpcClient;
}

namespace PhosphorDesign {

/// The connection of the process to the desktop shell: one for every
/// DesktopAppearance, and so for every QML engine of the process.
///
/// It lives in a thread of its own. The thread that draws never waits for the
/// shell. The first answer usually comes while an app still loads its QML.
/// state() gives what the process holds, from any thread, without a wait.
///
/// While a user holds it (acquire), it connects when the socket is there,
/// subscribes to the event `changed` and then calls `get`, so that no change
/// is lost between the two. While the socket is absent or closed it watches
/// the directory of the socket, and connects again when the shell starts
/// again. It runs no timer while it is connected or while there is no socket
/// file, so its thread sleeps. A socket file that gives no connection (a
/// server at its connection limit, a file that a killed shell left) gets a
/// few quick attempts and then one every 30 seconds.
///
/// After the last release the connection and the state stay for kLingerMs.
/// A user that comes in that time has the colors at once, so a host that
/// turns the follow off and on again shows no frame in its own colors. Then
/// the connection closes. The source keeps the last appearance of the path:
/// the next connection starts with it, so a later user also has colors at
/// once. The answer of the shell replaces it. When the socket file is gone
/// (the shell ended), it goes, and a new run does not start with it. A run
/// for another path keeps it too: the source holds the last appearance of
/// each of the last kMaxLastPaths paths.
class DesktopAppearanceSource : public QObject
{
    Q_OBJECT
public:
    /// The app name of the socket, by the phosphor-ipc convention.
    static constexpr const char* kSocketAppName = "phosphor-appearance";
    static constexpr const char* kTargetName = "appearance";
    static constexpr const char* kChangedEvent = "changed";
    /// The quick attempts at one socket file that gives no connection, with
    /// waits of kFirstRetryMs, 4 times that, and 16 times that. After them an
    /// attempt comes every kSlowRetryMs while the file is there.
    static constexpr int kMaxAttempts = 4;
    static constexpr int kFirstRetryMs = 50;
    static constexpr int kSlowRetryMs = 30000;
    /// A connection that answered and lasted this long was a shell that
    /// served the reader: when it ends, the next attempt comes at once.
    static constexpr int kSettledMs = 2000;
    /// How long the connection and the state stay after the last release.
    static constexpr int kLingerMs = 2000;
    /// The longest line that the reader takes from the shell. The appearance
    /// is a few kilobytes.
    static constexpr qint64 kMaxReplyLineBytes = 1024 * 1024;
    /// The most socket paths that the source keeps a last appearance of. An
    /// app changes its path rarely, if at all.
    static constexpr int kMaxLastPaths = 4;
    /// Other paces, for a test that cannot wait kSlowRetryMs or kLingerMs.
    /// They count from the next start of a connection, and from the next
    /// release.
    static void setSlowRetryForTest(int milliseconds);
    static void setLingerForTest(int milliseconds);

    struct State
    {
        /// The appearance, or nothing: no shell, a withdrawal, or a version
        /// that the reader does not know.
        std::optional<DesktopAppearanceData> data;
        bool connected = false;
        /// The shell answered on the open connection: `data` is what it
        /// told, not the last appearance of an earlier connection. A
        /// withdrawal and a version that the reader does not know are answers
        /// too. So is the end of a server that is no shell: that server stays
        /// answered until the reader connects again.
        bool answered = false;
    };

    /// The source of the process, made at the first call. It ends with the
    /// application, or with the exit of the process while the application
    /// still lives. Null after that end: a reader that comes so late
    /// follows nothing, and no thread starts again. Use the pointer only in
    /// the thread of the application, as for existing().
    [[nodiscard]] static DesktopAppearanceSource* instance();
    /// The source of the process when it exists, else null. It never makes
    /// one. Use the pointer only in the thread of the application: the end
    /// of the application destroys the source in that thread, and a pointer
    /// that another thread holds can then point to freed memory.
    [[nodiscard]] static DesktopAppearanceSource* existing();

    ~DesktopAppearanceSource() override;
    Q_DISABLE_COPY_MOVE(DesktopAppearanceSource)

    /// One more user, only when the process has a run that the user can
    /// join now. It then has the state at once. While the run has users, a
    /// new user joins it whatever the socket path of now is. A run that
    /// lingers is joined only for the same socket path. False, with no
    /// change, when the first user would have to start a run. Any thread.
    [[nodiscard]] bool acquireIfRunning();
    /// The appearance that a new run for the socket path of now starts with:
    /// the last one of an earlier run of that path, or nothing. Any thread.
    [[nodiscard]] std::optional<DesktopAppearanceData> lastAppearance() const;
    /// One more user. While the run has users, the new user joins it
    /// whatever the socket path of now is. Else this first user resolves the
    /// socket path. It keeps the run that lingers for the same path, or it
    /// starts a new run. A new run starts with the last appearance of the
    /// same path, until the shell answers or the socket is gone. Any thread.
    void acquire();
    /// One user less. After the last one the connection lingers, and then
    /// ends with the state. Any thread.
    void release();
    /// What the process holds now. Any thread.
    [[nodiscard]] State state() const;

Q_SIGNALS:
    /// state() changed. Emitted in the thread of the source.
    void changed();

private:
    DesktopAppearanceSource();
    struct Connection;

    /// The socket of the shell for this process: an absolute path, or empty
    /// when there is nothing to follow.
    [[nodiscard]] static QString socketPath();

    // Closes the connection in the thread of the source, and ends the thread.
    static void stopThread(QThread& thread, DesktopAppearanceSource& source);
    // Stops the thread when the process exits and the application still lives.
    static void stopAtExit();

    // In the thread of the source.
    void start(const QString& path, quint64 epoch);
    void stop();
    void endLinger(quint64 token);
    // Under the mutex: the state of the run becomes the last one of its path.
    void keepLast();
    // Under the mutex: the last appearance of the path, or nothing.
    [[nodiscard]] std::optional<DesktopAppearanceData> lastOf(const QString& path) const;
    void attempt();
    void scheduleRetry();
    void watch();
    void watchEvents();
    void directoryChanged();
    void opened();
    void closed();
    void reject();
    void accept(const QJsonObject& payload, quint64 fromGeneration);
    // What the shell told on the open connection.
    void publish(const std::optional<DesktopAppearanceData>& data);
    // The last appearance of an earlier run goes: its shell is gone. That is
    // no answer.
    void forgetProvisional();
    void publishConnected(bool connected);

    mutable QMutex m_mutex;
    // Under the mutex: the users, the state, and the count of the runs. A
    // run that ended cannot publish into the next one.
    int m_users = 0;
    quint64 m_epoch = 0;
    // A run exists for m_path: it has users, or it lingers.
    bool m_running = false;
    QString m_path;
    // Counts the releases of the last user and the acquires of the first. A
    // linger ends the run only when no user came after its release.
    quint64 m_lingerToken = 0;
    State m_state;
    // The last appearance of a run that ended, for each socket path, the
    // newest first. The next run for the same path starts with it. A run
    // that ended with no appearance leaves no entry for its path.
    struct LastAppearance
    {
        QString path;
        DesktopAppearanceData data;
    };
    std::vector<LastAppearance> m_last;

    // Of the thread of the source.
    std::unique_ptr<Connection> m_connection;
};

} // namespace PhosphorDesign
