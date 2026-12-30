// SPDX-FileCopyrightText: 2026 Phosphor Works Team
// SPDX-License-Identifier: LGPL-2.1-or-later
#pragma once

#include <QObject>
#include <QPointer>
#include <QQuickItem>
#include <QtQmlIntegration/qqmlintegration.h>

namespace PhosphorDesign {

/// Lets Return and Enter press a button, as Space does.
///
/// A button of Qt Quick takes Return only where the platform theme says so, and QML cannot hold a button down. This
/// type gives the button a Space in the place of the Return, so the press, the click, the cancel and `autoRepeat` are
/// the ones of Qt. `HeldKeys` creates one, and components use `HeldKeys`.
///
/// The click runs while Qt forwards the key. A click that runs an event loop of its own gets no second Return on the
/// same button in that loop. Space works there.
class ReturnKey : public QObject
{
    Q_OBJECT
    QML_ELEMENT
public:
    explicit ReturnKey(QObject* parent = nullptr);

    /// Gives a Space to the button that gets the current key event. False when the button does not take it. A check
    /// box, a radio button and a switch take only Space, so that Return goes on to the dialog around them.
    Q_INVOKABLE bool press();
    Q_INVOKABLE bool release();

protected:
    bool eventFilter(QObject* watched, QEvent* event) override;

private:
    bool send(QEvent::Type type) const;

    /// The item that got the last key event. An event that `Keys.forwardTo` gives to `HeldKeys` does not name it, and
    /// the focus object of the application can be in a different window while a popup window is open.
    QPointer<QQuickItem> m_receiver;
};

} // namespace PhosphorDesign
