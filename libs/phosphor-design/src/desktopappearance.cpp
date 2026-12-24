// SPDX-FileCopyrightText: 2026 Phosphor Works Team
// SPDX-License-Identifier: LGPL-2.1-or-later

#include "DesktopAppearance.h"

#include "DesktopAppearanceSource.h"

#include <QColor>
#include <QCoreApplication>
#include <QJsonValue>
#include <QLoggingCategory>
#include <QThread>
#include <QVariant>

#include <algorithm>
#include <cmath>
#include <utility>

Q_DECLARE_LOGGING_CATEGORY(lcDesktopAppearance)

namespace PhosphorDesign {

namespace {

// `#aarrggbb`, and nothing else: one form, so that no reader takes the
// alpha for a color channel.
std::optional<QColor> parseColor(const QJsonValue& value)
{
    const QString text = value.toString();
    if (text.size() != 9 || text.at(0) != QLatin1Char('#')) {
        return std::nullopt;
    }
    quint32 argb = 0;
    for (const QChar character : QStringView(text).sliced(1)) {
        const char16_t c = character.unicode();
        const int digit = c >= u'0' && c <= u'9' ? c - u'0'
            : c >= u'a' && c <= u'f'             ? c - u'a' + 10
            : c >= u'A' && c <= u'F'             ? c - u'A' + 10
                                                 : -1;
        if (digit < 0) {
            return std::nullopt;
        }
        argb = (argb << 4) | quint32(digit);
    }
    return QColor::fromRgba(argb);
}

// A whole number from @p minimum to @p maximum, else @p none.
int parseNumber(const QJsonValue& value, int minimum, int maximum, int none)
{
    const double number = value.toDouble(none);
    return number >= minimum && number <= maximum && std::floor(number) == number ? int(number) : none;
}

// The values that a shell can publish, with room for a later shell that
// allows more. A value outside is no size to draw with.
DesktopStyle parseStyle(const QJsonObject& payload)
{
    constexpr qsizetype MaxFamily = 256;
    DesktopStyle style;
    const QString family = payload.value(QLatin1String("uiFont")).toString().trimmed();
    if (family.size() <= MaxFamily && std::ranges::all_of(family, [](QChar c) {
            return c.isPrint();
        })) {
        style.uiFont = family;
    }
    style.textScale = parseNumber(payload.value(QLatin1String("textScale")), 50, 300, 0);
    style.cornerRadius = parseNumber(payload.value(QLatin1String("cornerRadius")), 0, 64, -1);
    const QString density = payload.value(QLatin1String("density")).toString();
    if (density == QLatin1String("comfortable") || density == QLatin1String("compact")) {
        style.density = density;
    }
    style.animations = payload.value(QLatin1String("animations")).toBool(true);
    return style;
}

// A reader is of the thread of the application: the end of the application
// destroys the source in that thread. With no application, there is no
// source to use.
bool inApplicationThread()
{
    const QCoreApplication* app = QCoreApplication::instance();
    return !app || QThread::currentThread() == app->thread();
}

} // namespace

std::optional<DesktopAppearanceData> parseDesktopAppearance(const QJsonObject& payload)
{
    const QJsonValue version = payload.value(QLatin1String("version"));
    if (!version.isDouble() || version.toDouble() != DesktopAppearanceVersion) {
        return std::nullopt;
    }
    const QString mode = payload.value(QLatin1String("mode")).toString();
    if (mode != QLatin1String("dark") && mode != QLatin1String("light")) {
        return std::nullopt;
    }
    DesktopAppearanceData data;
    data.dark = mode == QLatin1String("dark");
    const QJsonObject roles = payload.value(QLatin1String("roles")).toObject();
    for (auto it = roles.constBegin(); it != roles.constEnd() && data.roles.size() < kMaxDesktopRoles; ++it) {
        if (const auto color = parseColor(it.value()); color && !it.key().isEmpty()) {
            data.roles.insert(it.key(), *color);
        }
    }
    data.roles.insert(QStringLiteral("dark"), data.dark);
    const QJsonValue focus = payload.value(QLatin1String("focusStop"));
    const double stop = focus.toDouble(-1);
    data.focusStop = (stop == 0 || stop == 1 || stop == 2 || stop == 3) ? int(stop) : -1;
    data.style = parseStyle(payload);
    return data;
}

DesktopAppearance::DesktopAppearance(QObject* parent)
    : QObject(parent)
{
}

DesktopAppearance::~DesktopAppearance()
{
    Q_ASSERT(inApplicationThread());
    if (m_holding) {
        // The source can be gone: the application ended before this object.
        if (DesktopAppearanceSource* source = DesktopAppearanceSource::existing()) {
            source->release();
        }
    }
}

bool DesktopAppearance::active() const
{
    return m_active;
}

bool DesktopAppearance::followAllowed()
{
    // A process that turned the follow off never makes the source.
    const QCoreApplication* app = QCoreApplication::instance();
    const QVariant process = app ? app->property(kProcessProperty) : QVariant();
    return !(process.isValid() && !process.toBool());
}

void DesktopAppearance::hold(DesktopAppearanceSource* source)
{
    m_holding = true;
    // The source lives in its own thread: its signals come through the event
    // loop of this object.
    connect(source, &DesktopAppearanceSource::changed, this, &DesktopAppearance::read);
}

void DesktopAppearance::setActive(bool active)
{
    Q_ASSERT(inApplicationThread());
    if (!inApplicationThread()) {
        // A reader in another thread never holds the source: the end of the
        // application could destroy it while that thread uses it.
        qCWarning(lcDesktopAppearance) << "A DesktopAppearance outside the thread of the application follows nothing.";
        return;
    }
    if (m_active == active) {
        return;
    }
    m_active = active;
    if (active && !m_holding && followAllowed()) {
        // A connection of the process is there: take its appearance in this
        // turn, so that a second window of an app has the colors of the
        // desktop from its first frame. Else start one in the next turn, if
        // the host still wants it then: a host that turns the follow off in
        // the same turn (as one that sets the follow of a new Theme does)
        // opens no connection, and starts no thread. Until then, the last
        // appearance of the socket shows (read), so a host that follows again
        // has the colors at once.
        DesktopAppearanceSource* source = DesktopAppearanceSource::existing();
        if (source && source->acquireIfRunning()) {
            hold(source);
        } else if (!std::exchange(m_acquirePending, true)) {
            QMetaObject::invokeMethod(this, &DesktopAppearance::acquireLater, Qt::QueuedConnection);
        }
    } else if (!active && m_holding) {
        m_holding = false;
        if (DesktopAppearanceSource* source = DesktopAppearanceSource::existing()) {
            disconnect(source, nullptr, this, nullptr);
            source->release();
        }
    }
    read();
    Q_EMIT activeChanged();
}

void DesktopAppearance::acquireLater()
{
    m_acquirePending = false;
    if (!m_active || m_holding || !followAllowed()) {
        read();
        return;
    }
    // The first reader that still follows makes the source and its thread.
    DesktopAppearanceSource* source = DesktopAppearanceSource::instance();
    if (!source) {
        read();
        return; // the application ended
    }
    hold(source);
    source->acquire();
    read();
}

bool DesktopAppearance::available() const
{
    return m_data.has_value();
}

bool DesktopAppearance::answered() const
{
    return m_answered;
}

bool DesktopAppearance::dark() const
{
    return m_data ? m_data->dark : true;
}

QVariantMap DesktopAppearance::roles() const
{
    return m_data ? m_data->roles : QVariantMap();
}

int DesktopAppearance::focusStop() const
{
    return m_data ? m_data->focusStop : -1;
}

DesktopStyle DesktopAppearance::style() const
{
    return m_data ? m_data->style : DesktopStyle();
}

QString DesktopAppearance::uiFont() const
{
    return style().uiFont;
}

int DesktopAppearance::textScale() const
{
    return style().textScale;
}

int DesktopAppearance::cornerRadius() const
{
    return style().cornerRadius;
}

QString DesktopAppearance::density() const
{
    return style().density;
}

bool DesktopAppearance::animations() const
{
    return style().animations;
}

bool DesktopAppearance::connected() const
{
    return m_connected;
}

void DesktopAppearance::read()
{
    Q_ASSERT(inApplicationThread());
    std::optional<DesktopAppearanceData> data;
    bool connected = false;
    bool answered = false;
    if (m_holding) {
        if (const DesktopAppearanceSource* source = DesktopAppearanceSource::existing()) {
            const auto state = source->state();
            data = state.data;
            connected = state.connected;
            answered = state.answered;
        }
    } else if (m_active && m_acquirePending) {
        // The connection starts in the next turn: until then, the last
        // appearance of the socket, which the new connection starts with.
        if (const DesktopAppearanceSource* source = DesktopAppearanceSource::existing()) {
            data = source->lastAppearance();
        }
    }
    if (connected == m_connected && answered == m_answered && data == m_data) {
        return;
    }
    m_connected = connected;
    m_answered = answered;
    m_data = std::move(data);
    // The state first, then the signals: a slot reads the new values, and
    // the Theme recomputes only what changed. The Theme reads the roles only
    // while `available` is true. So on arrival the values come first and
    // `available` last, and on withdrawal `available` comes first:
    // `_palette` and `_focusStop` of the Theme then see one change, not two.
    // `answered` says that the values are those of now: it becomes true
    // after them, and false before them.
    //
    // A signal tells a value that differs from the one that its last signal
    // told. A slot can read again (it turns the follow off): that read tells
    // the values of then, and this one then finds nothing more to tell.
    if (m_told.connected != m_connected) {
        m_told.connected = m_connected;
        Q_EMIT connectedChanged();
    }
    if (m_told.answered && !m_answered) {
        m_told.answered = false;
        Q_EMIT answeredChanged();
    }
    if (m_told.available && !available()) {
        m_told.available = false;
        Q_EMIT availableChanged();
    }
    if (m_told.dark != dark()) {
        m_told.dark = dark();
        Q_EMIT darkChanged();
    }
    if (m_told.roles != roles()) {
        m_told.roles = roles();
        Q_EMIT rolesChanged();
    }
    if (m_told.focusStop != focusStop()) {
        m_told.focusStop = focusStop();
        Q_EMIT focusStopChanged();
    }
    if (m_told.style != style()) {
        m_told.style = style();
        Q_EMIT styleChanged();
    }
    if (!m_told.available && available()) {
        m_told.available = true;
        Q_EMIT availableChanged();
    }
    if (!m_told.answered && m_answered) {
        m_told.answered = true;
        Q_EMIT answeredChanged();
    }
}

} // namespace PhosphorDesign
