// SPDX-FileCopyrightText: 2026 Phosphor Works Team
// SPDX-License-Identifier: LGPL-2.1-or-later
#pragma once

#include <QJsonObject>
#include <QObject>
#include <QString>
#include <QVariantMap>
#include <QtQmlIntegration/qqmlintegration.h>

#include <optional>

namespace PhosphorDesign {

class DesktopAppearanceSource;

/// The parts of the look of the shell that are not colors, as plain data. An
/// older shell publishes none of them, so each one can say "not told".
struct DesktopStyle
{
    /// The family of the interface font that the shell shows. Empty: not told.
    QString uiFont;
    /// The size of text in percent, 100 for the sizes of the design. 0: not told.
    int textScale = 0;
    /// The radius of the bar in logical pixels, as `Metrics.corners`. -1: not told.
    int cornerRadius = -1;
    /// "comfortable" or "compact", as `Metrics.density`. Empty: not told.
    QString density;
    /// False when the user turned the animations of the shell off.
    bool animations = true;

    bool operator==(const DesktopStyle&) const = default;
};

/// The appearance that the desktop shell publishes, as plain data.
struct DesktopAppearanceData
{
    /// The mode of the roles.
    bool dark = true;
    /// The input of `Theme.palette`: role name to QColor, and the key
    /// `dark` (a bool) with the mode, which `Theme.dark` follows.
    QVariantMap roles;
    /// The focus choice: 0 to 3 is a spectrum stop, -1 follows the theme.
    int focusStop = -1;
    DesktopStyle style;

    bool operator==(const DesktopAppearanceData&) const = default;
};

/// The version of the wire format that this reader knows.
inline constexpr int DesktopAppearanceVersion = 1;
/// The most roles that the reader takes from one appearance. A palette has
/// some dozens.
inline constexpr int kMaxDesktopRoles = 256;

/// Reads the wire form `{"version":1,"mode":"dark"|"light","roles":{..},"focusStop":n}`.
///
/// Nothing for an empty object (the shell publishes nothing), for a version
/// that this reader does not know, and for a mode that is not "dark" or
/// "light": the app then keeps its own colors. A field or a role that the
/// reader does not know is ignored. A role is a color as `#aarrggbb`: 9
/// characters, sRGB, alpha first. A role in another form is ignored. The
/// reader adds the key `dark` from the mode after the roles, so a role of
/// that name cannot replace the mode. At most kMaxDesktopRoles roles are
/// read. A focus choice outside -1 to 3 is -1.
///
/// The style has five optional fields: `uiFont`, `textScale`, `cornerRadius`,
/// `density` and `animations`. A field that is missing, or that has a value
/// that the reader cannot use, is "not told" (DesktopStyle), and the rest of
/// the appearance still counts.
[[nodiscard]] std::optional<DesktopAppearanceData> parseDesktopAppearance(const QJsonObject& payload);

/// Follows the appearance of the desktop shell.
///
/// The shell serves the IPC target `appearance` on the socket
/// `IpcRouter::socketPathForApp("phosphor-appearance")`:
/// `$PHOSPHOR_APPEARANCE_SOCKET`, else
/// `$XDG_RUNTIME_DIR/phosphor-appearance.sock`. A process has one connection
/// to it (DesktopAppearanceSource), which every object of this type shares,
/// and which is open while one of them is `active`. An object that becomes
/// active takes the appearance that the process holds in the same turn: the
/// one of the open connection, or the last one of the same socket until the
/// shell answers again. The first one starts the connection one turn of the
/// event loop later, and only when it is still active then: a host that
/// turns the follow off in the same turn opens no connection.
///
/// `available` is true while the object is active and the process holds an
/// appearance. It becomes false when the shell withdraws (a clean shutdown)
/// or sends a version that this reader does not know. When the connection
/// ends without a withdrawal (the shell crashed), the last appearance stays.
///
/// `answered` tells whether the shell answered on the open connection of the
/// process. While it is false, the appearance is the last one of an earlier
/// connection, or none, and the shell can have another one now. A host that
/// must not start in old colors waits for it, with a limit: with no shell, no
/// answer comes.
///
/// `Theme` creates one, and reads it when `Theme.followDesktop` is true.
/// A host whose QML loads over several turns (an asynchronous incubation)
/// sets `followDesktop` on the `Theme` singleton of its engine before it
/// creates the scene: a binding in the scene comes only at the end of the
/// incubation, after the turn in which the reader connects.
///
/// A process that publishes the desktop appearance itself (the shell) must
/// never read its own socket. It sets the property `kProcessProperty` of its
/// QCoreApplication to false before it loads QML:
/// `app.setProperty("phosphorFollowDesktop", false)`. No reader of the
/// process then opens a connection, whatever a `Theme` says.
///
/// An object of this type is for the thread of the application only: make
/// it, use it and destroy it there, as a QML engine of the GUI thread does.
/// The end of the application destroys the source of the process in that
/// thread, and a reader in another thread could then use freed memory. A
/// debug build asserts the thread.
class DesktopAppearance : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    /// The host wants to follow the desktop. False (the default) holds no
    /// connection and no watch, and `available` is false.
    Q_PROPERTY(bool active READ active WRITE setActive NOTIFY activeChanged)
    Q_PROPERTY(bool available READ available NOTIFY availableChanged)
    /// The shell answered on the open connection: the values are what it told. True
    /// also with no appearance, when the shell withdrew or sent a version
    /// that this reader does not know. When it becomes true, the other
    /// properties told their changes already.
    Q_PROPERTY(bool answered READ answered NOTIFY answeredChanged)
    Q_PROPERTY(bool dark READ dark NOTIFY darkChanged)
    Q_PROPERTY(QVariantMap roles READ roles NOTIFY rolesChanged)
    Q_PROPERTY(int focusStop READ focusStop NOTIFY focusStopChanged)
    /// The style, as DesktopStyle describes it.
    Q_PROPERTY(QString uiFont READ uiFont NOTIFY styleChanged)
    Q_PROPERTY(int textScale READ textScale NOTIFY styleChanged)
    Q_PROPERTY(int cornerRadius READ cornerRadius NOTIFY styleChanged)
    Q_PROPERTY(QString density READ density NOTIFY styleChanged)
    Q_PROPERTY(bool animations READ animations NOTIFY styleChanged)
public:
    /// The property of the application that turns the follow off for the
    /// whole process when it is false.
    static constexpr const char* kProcessProperty = "phosphorFollowDesktop";

    explicit DesktopAppearance(QObject* parent = nullptr);
    ~DesktopAppearance() override;
    Q_DISABLE_COPY_MOVE(DesktopAppearance)

    [[nodiscard]] bool active() const;
    void setActive(bool active);
    [[nodiscard]] bool available() const;
    [[nodiscard]] bool answered() const;
    [[nodiscard]] bool dark() const;
    [[nodiscard]] QVariantMap roles() const;
    [[nodiscard]] int focusStop() const;
    [[nodiscard]] QString uiFont() const;
    [[nodiscard]] int textScale() const;
    [[nodiscard]] int cornerRadius() const;
    [[nodiscard]] QString density() const;
    [[nodiscard]] bool animations() const;

    /// True while the object is active and the connection of the process to
    /// the shell is open. For tests.
    [[nodiscard]] bool connected() const;

Q_SIGNALS:
    void activeChanged();
    void availableChanged();
    void answeredChanged();
    void darkChanged();
    void rolesChanged();
    void focusStopChanged();
    /// One of the values of the style changed.
    void styleChanged();
    void connectedChanged();

private:
    [[nodiscard]] static bool followAllowed();
    void hold(DesktopAppearanceSource* source);
    void acquireLater();
    void read();
    [[nodiscard]] DesktopStyle style() const;
    bool m_active = false;
    // The object holds the source of the process (acquire).
    bool m_holding = false;
    // The first acquire of the process waits for the next turn.
    bool m_acquirePending = false;
    bool m_connected = false;
    bool m_answered = false;
    std::optional<DesktopAppearanceData> m_data;
    // The values that the last signal of each property told. A read tells
    // only what differs from them, so a read in a slot of another read
    // leaves the outer one no stale signal.
    struct Told
    {
        bool connected = false;
        bool available = false;
        bool answered = false;
        bool dark = true;
        QVariantMap roles;
        int focusStop = -1;
        DesktopStyle style;
    };
    Told m_told;
};

} // namespace PhosphorDesign
