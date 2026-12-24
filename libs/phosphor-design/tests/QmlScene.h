// SPDX-FileCopyrightText: 2026 Phosphor Works Team
// SPDX-License-Identifier: LGPL-2.1-or-later

// A window that a test loads from QML text, shows on the offscreen platform and
// presses with the pointer and the keys. The tests of Phosphor.Design and of
// Phosphor.Style use it to check what a component does, not only that it
// loads.

#pragma once

#include <QQmlComponent>
#include <QQmlEngine>
#include <QQuickItem>
#include <QQuickWindow>
#include <QRegularExpression>
#include <QTest>
#include <QtQuickTest/quicktest.h>

#include <algorithm>
#include <functional>
#include <memory>

class QmlScene
{
public:
    // Loads `qml`, whose root is a Window, and shows it. A QML warning fails
    // the test, as in the load tests.
    bool load(const QByteArray& qml)
    {
        QTest::failOnWarning(QRegularExpression(QStringLiteral("\\.qml:\\d+")));
        // A property of a part that hides one of its base.
        QTest::failOnWarning(QRegularExpression(QStringLiteral("overrides a member of the base object")));
        QQmlComponent component(&m_engine);
        component.setData(qml, QUrl(QStringLiteral("scene.qml")));
        if (component.isError()) {
            qWarning().noquote() << component.errorString();
            return false;
        }
        m_root.reset(component.create());
        m_window = qobject_cast<QQuickWindow*>(m_root.get());
        if (!m_window) {
            qWarning().noquote() << "the root of the scene is not a window:"
                                 << (m_root ? m_root->metaObject()->className() : "nothing");
            return false;
        }
        m_window->show();
        return QTest::qWaitForWindowExposed(m_window);
    }

    QQuickWindow* window() const
    {
        return m_window;
    }

    // The engine of the scene, for an import path that load() needs.
    QQmlEngine& engine()
    {
        return m_engine;
    }

    QObject* root() const
    {
        return m_root.get();
    }

    // The item with this objectName, anywhere in the scene. An item that a
    // Repeater or a Loader made is in the visual tree only.
    QQuickItem* item(const QString& name) const
    {
        if (auto* found = m_root->findChild<QQuickItem*>(name)) {
            return found;
        }
        for (QQuickItem* candidate : descendants(m_window->contentItem())) {
            if (candidate->objectName() == name) {
                return candidate;
            }
        }
        return nullptr;
    }

    // The popups that are open now, in the overlay of the window.
    QList<QObject*> openPopups() const
    {
        QList<QObject*> out;
        for (QQuickItem* candidate : descendants(m_window->contentItem())) {
            QObject* popup = candidate->parent();
            if (popup && popup->inherits("QQuickPopup") && popup->property("opened").toBool() && !out.contains(popup)) {
                out << popup;
            }
        }
        return out;
    }

    // The rows of a ListPopup, in their order.
    static QList<QQuickItem*> rows(QObject* popup)
    {
        auto* content = popup ? popup->property("contentItem").value<QQuickItem*>() : nullptr;
        if (!content) {
            return {};
        }
        QList<QQuickItem*> out = withProperty(content, "isCurrent");
        std::sort(out.begin(), out.end(), [](QQuickItem* a, QQuickItem* b) {
            return a->property("index").toInt() < b->property("index").toInt();
        });
        return out;
    }

    QVariant value(const char* property) const
    {
        return m_root->property(property);
    }

    // Each item below `top` in the visual tree. A Repeater makes items that
    // are not QObject children of their row, so findChildren misses them.
    static QList<QQuickItem*> descendants(QQuickItem* top)
    {
        QList<QQuickItem*> out;
        for (QQuickItem* child : top->childItems()) {
            out << child << descendants(child);
        }
        return out;
    }

    // The visible items below `top` that have the property `marker`, for
    // example `lit` for a Keycap.
    static QList<QQuickItem*> withProperty(QQuickItem* top, const char* marker)
    {
        QList<QQuickItem*> out;
        for (QQuickItem* item : descendants(top)) {
            if (item->isVisible() && item->property(marker).isValid()) {
                out << item;
            }
        }
        return out;
    }

    // A press and a release at the center of `target`.
    void click(QQuickItem* target, Qt::MouseButton button = Qt::LeftButton) const
    {
        settle();
        QTest::mouseClick(m_window, button, {}, center(target));
    }

    // Waits until the rows and the anchors placed their items again after a
    // change of a property.
    void settle() const
    {
        if (!QQuickTest::qWaitForPolish(m_window)) {
            qWarning("the scene did not finish its layout");
        }
    }

    QPoint center(QQuickItem* target) const
    {
        return target->mapToScene(QPointF(target->width() / 2, target->height() / 2)).toPoint();
    }

    void key(int key, Qt::KeyboardModifiers modifiers = {}) const
    {
        QTest::keyClick(m_window, Qt::Key(key), modifiers);
    }

private:
    QQmlEngine m_engine;
    std::unique_ptr<QObject> m_root;
    QQuickWindow* m_window = nullptr;
};
