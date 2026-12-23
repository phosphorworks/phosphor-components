// SPDX-FileCopyrightText: 2026 Phosphor Works Team
// SPDX-License-Identifier: LGPL-2.1-or-later

#include "DesignFonts.h"

#include "PhosphorDesign/Fonts.h"

#include <QGuiApplication>

namespace PhosphorDesign {

DesignFonts::DesignFonts(QObject* parent)
    : QObject(parent)
{
    refresh();
    connect(qGuiApp, &QGuiApplication::fontDatabaseChanged, this, &DesignFonts::refresh);
}

QString DesignFonts::uiFont() const
{
    return m_uiFont;
}

void DesignFonts::setUiFont(const QString& family)
{
    if (m_uiFont == family) {
        return;
    }
    m_uiFont = family;
    Q_EMIT uiFontChanged();
    refresh();
}

QString DesignFonts::monoFont() const
{
    return m_monoFont;
}

void DesignFonts::setMonoFont(const QString& family)
{
    if (m_monoFont == family) {
        return;
    }
    m_monoFont = family;
    Q_EMIT monoFontChanged();
    refresh();
}

QString DesignFonts::ui() const
{
    return m_faces.ui;
}

QString DesignFonts::mono() const
{
    return m_faces.mono;
}

int DesignFonts::uiStrongWeight() const
{
    return m_faces.uiStrongWeight;
}

int DesignFonts::monoStrongWeight() const
{
    return m_faces.monoStrongWeight;
}

void DesignFonts::refresh()
{
    Faces next;
    next.ui = uiFontFamily(m_uiFont);
    next.mono = monoFontFamily(m_monoFont);
    next.uiStrongWeight = strongFontWeight(next.ui);
    next.monoStrongWeight = strongFontWeight(next.mono);
    if (next == m_faces) {
        return;
    }
    m_faces = next;
    Q_EMIT facesChanged();
}

} // namespace PhosphorDesign
