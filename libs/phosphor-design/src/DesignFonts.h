// SPDX-FileCopyrightText: 2026 Phosphor Works Team
// SPDX-License-Identifier: LGPL-2.1-or-later
#pragma once

#include <QFont>
#include <QObject>
#include <QString>
#include <QtQmlIntegration/qqmlintegration.h>

namespace PhosphorDesign {

/// The two fonts in use and the weight of strong text in each one.
///
/// `uiFont` and `monoFont` are the fonts that the user selected, or empty for
/// the fonts of the design. A family that is not available gives the font of
/// the design too. The other properties follow them, and the font database.
/// `Metrics` creates one, and components read `Metrics`.
class DesignFonts : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    Q_PROPERTY(QString uiFont READ uiFont WRITE setUiFont NOTIFY uiFontChanged)
    Q_PROPERTY(QString monoFont READ monoFont WRITE setMonoFont NOTIFY monoFontChanged)
    Q_PROPERTY(QString ui READ ui NOTIFY facesChanged)
    Q_PROPERTY(QString mono READ mono NOTIFY facesChanged)
    Q_PROPERTY(int uiStrongWeight READ uiStrongWeight NOTIFY facesChanged)
    Q_PROPERTY(int monoStrongWeight READ monoStrongWeight NOTIFY facesChanged)
public:
    explicit DesignFonts(QObject* parent = nullptr);

    [[nodiscard]] QString uiFont() const;
    void setUiFont(const QString& family);
    [[nodiscard]] QString monoFont() const;
    void setMonoFont(const QString& family);
    [[nodiscard]] QString ui() const;
    [[nodiscard]] QString mono() const;
    [[nodiscard]] int uiStrongWeight() const;
    [[nodiscard]] int monoStrongWeight() const;

Q_SIGNALS:
    void uiFontChanged();
    void monoFontChanged();
    void facesChanged();

private:
    struct Faces
    {
        QString ui;
        QString mono;
        int uiStrongWeight = QFont::DemiBold;
        int monoStrongWeight = QFont::DemiBold;

        bool operator==(const Faces&) const = default;
    };
    void refresh();
    QString m_uiFont;
    QString m_monoFont;
    Faces m_faces;
};

} // namespace PhosphorDesign
