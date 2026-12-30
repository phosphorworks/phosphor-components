// SPDX-FileCopyrightText: 2026 Phosphor Works Team
// SPDX-License-Identifier: LGPL-2.1-or-later

#include "ReturnKey.h"

#include <QCoreApplication>
#include <QKeyEvent>
#include <QQuickWindow>

#include <algorithm>
#include <array>

namespace PhosphorDesign {

namespace {

bool takesReturn(const QQuickItem* item)
{
    static constexpr std::array choices{"QQuickCheckBox",      "QQuickCheckDelegate", "QQuickRadioButton",
                                        "QQuickRadioDelegate", "QQuickSwitch",        "QQuickSwitchDelegate"};
    return item->inherits("QQuickAbstractButton") && std::ranges::none_of(choices, [item](const char* type) {
               return item->inherits(type);
           });
}

} // namespace

ReturnKey::ReturnKey(QObject* parent)
    : QObject(parent)
{
    if (auto* const app = QCoreApplication::instance()) {
        app->installEventFilter(this);
    }
}

bool ReturnKey::press()
{
    return send(QEvent::KeyPress);
}

bool ReturnKey::release()
{
    return send(QEvent::KeyRelease);
}

bool ReturnKey::eventFilter(QObject* watched, QEvent* event)
{
    if (event->type() == QEvent::KeyPress || event->type() == QEvent::KeyRelease) {
        // HeldKeys gets the event after the button, and it is in no window.
        if (auto* const item = qobject_cast<QQuickItem*>(watched); item && item->window()) {
            m_receiver = item;
        }
    }
    return false;
}

bool ReturnKey::send(QEvent::Type type) const
{
    // A child with the focus, for example a text field in a row, passes a key on. That key is not for the row.
    if (!m_receiver || !m_receiver->window() || m_receiver->window()->activeFocusItem() != m_receiver
        || !takesReturn(m_receiver)) {
        return false;
    }
    QKeyEvent space(type, Qt::Key_Space, Qt::NoModifier, QStringLiteral(" "));
    QCoreApplication::sendEvent(m_receiver, &space);
    return space.isAccepted();
}

} // namespace PhosphorDesign
