// SPDX-FileCopyrightText: 2026 Phosphor Works Team
// SPDX-License-Identifier: LGPL-2.1-or-later

// The checks that each library with translations runs on its own catalogs
// (phosphorcomponents_add_catalog_test()). The catalogs hold each text of the
// QML, no translation loses a placeholder, and the compiled catalogs give the
// translations.

#include <QDir>
#include <QFile>
#include <QProcess>
#include <QRegularExpression>
#include <QTemporaryDir>
#include <QTest>
#include <QTranslator>
#include <QXmlStreamReader>

#include <algorithm>
#include <iterator>

namespace {

struct Message
{
    QString context;
    QString source;
    QString comment;
    QStringList forms;
    bool plural = false;
    bool finished = true;

    QString key() const
    {
        return context + QLatin1String(" | ") + source + QLatin1String(" | ") + comment;
    }
};

QList<Message> readCatalog(const QString& path)
{
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly))
        return {};
    QList<Message> messages;
    QString context;
    QXmlStreamReader xml(&file);
    while (!xml.atEnd()) {
        if (!xml.readNextStartElement())
            continue;
        const auto name = xml.name();
        if (name == QLatin1String("name")) {
            context = xml.readElementText();
        } else if (name == QLatin1String("message")) {
            Message message;
            message.context = context;
            message.plural = xml.attributes().value(QLatin1String("numerus")) == QLatin1String("yes");
            while (xml.readNextStartElement()) {
                if (xml.name() == QLatin1String("source")) {
                    message.source = xml.readElementText();
                } else if (xml.name() == QLatin1String("comment")) {
                    message.comment = xml.readElementText();
                } else if (xml.name() == QLatin1String("translation")) {
                    message.finished = !xml.attributes().hasAttribute(QLatin1String("type"));
                    if (!message.plural) {
                        message.forms << xml.readElementText();
                        continue;
                    }
                    while (xml.readNextStartElement())
                        message.forms << xml.readElementText();
                } else {
                    xml.skipCurrentElement();
                }
            }
            messages << message;
        }
    }
    return xml.hasError() ? QList<Message>() : messages;
}

QStringList keys(const QList<Message>& messages)
{
    QStringList list;
    for (const Message& message : messages)
        list << message.key();
    list.sort();
    return list;
}

QStringList without(const QStringList& list, const QStringList& other)
{
    QStringList rest;
    std::ranges::copy_if(list, std::back_inserter(rest), [&other](const QString& entry) {
        return !other.contains(entry);
    });
    return rest;
}

QStringList placeholders(const QString& text)
{
    static const QRegularExpression pattern(QStringLiteral("%(?:L?\\d+|n)"));
    QStringList found;
    for (const QRegularExpressionMatch& match : pattern.globalMatch(text))
        found << match.captured();
    found.sort();
    found.removeDuplicates();
    return found;
}

} // namespace

class TestCatalogs : public QObject
{
    Q_OBJECT

private:
    const QString m_name = QStringLiteral(PHOSPHOR_CATALOG_NAME);
    const QDir m_sources{QStringLiteral(PHOSPHOR_CATALOG_TS_DIR)};

    void addCatalogRows() const
    {
        QTest::addColumn<QString>("catalog");
        const QStringList files = m_sources.entryList({m_name + QLatin1String("_*.ts")}, QDir::Files);
        for (const QString& file : files)
            QTest::newRow(qPrintable(file)) << file.chopped(3);
    }

private Q_SLOTS:
    void theEnglishCatalogHoldsEachTextOfTheQml()
    {
        QTemporaryDir directory;
        QVERIFY(directory.isValid());
        const QString fresh = directory.filePath(QStringLiteral("fresh.ts"));
        QProcess lupdate;
        lupdate.setProcessChannelMode(QProcess::MergedChannels);
        lupdate.start(QStringLiteral(PHOSPHOR_CATALOG_LUPDATE),
                      {QStringLiteral("-source-language"), QStringLiteral("en"), QStringLiteral("-target-language"),
                       QStringLiteral("en"), QStringLiteral("@" PHOSPHOR_CATALOG_SOURCES), QStringLiteral("-ts"),
                       fresh});
        QVERIFY2(lupdate.waitForFinished(), qPrintable(lupdate.errorString()));
        QVERIFY2(lupdate.exitStatus() == QProcess::NormalExit && lupdate.exitCode() == 0,
                 lupdate.readAll().constData());

        const QStringList expected = keys(readCatalog(fresh));
        const QStringList actual = keys(readCatalog(m_sources.filePath(m_name + QLatin1String("_en.ts"))));
        QVERIFY(!expected.isEmpty());
        // Build the target <library>-update-ts after a change of a text.
        QCOMPARE(without(expected, actual), QStringList());
        QCOMPARE(without(actual, expected), QStringList());
    }

    void eachCatalogHoldsTheSameTexts_data()
    {
        addCatalogRows();
    }

    void eachCatalogHoldsTheSameTexts()
    {
        QFETCH(QString, catalog);
        const QStringList english = keys(readCatalog(m_sources.filePath(m_name + QLatin1String("_en.ts"))));
        const QStringList own = keys(readCatalog(m_sources.filePath(catalog + QLatin1String(".ts"))));
        QVERIFY(!own.isEmpty());
        QCOMPARE(without(english, own), QStringList());
        QCOMPARE(without(own, english), QStringList());
    }

    void noTranslationLosesAPlaceholder_data()
    {
        addCatalogRows();
    }

    void noTranslationLosesAPlaceholder()
    {
        QFETCH(QString, catalog);
        const QList<Message> messages = readCatalog(m_sources.filePath(catalog + QLatin1String(".ts")));
        QVERIFY(!messages.isEmpty());
        for (const Message& message : messages) {
            if (!message.finished)
                continue;
            for (const QString& form : message.forms) {
                QVERIFY2(!form.isEmpty(), qPrintable(message.key()));
                QStringList expected = placeholders(message.source);
                QStringList actual = placeholders(form);
                // A form for one thing can say the number as a word.
                if (message.plural) {
                    expected.removeAll(QStringLiteral("%n"));
                    actual.removeAll(QStringLiteral("%n"));
                }
                QVERIFY2(actual == expected, qPrintable(message.key() + QLatin1String(" -> ") + form));
            }
        }
    }

    void theCompiledCatalogGivesTheTranslations_data()
    {
        addCatalogRows();
    }

    void theCompiledCatalogGivesTheTranslations()
    {
        QFETCH(QString, catalog);
        QTranslator translator;
        QVERIFY(translator.load(catalog, QStringLiteral(PHOSPHOR_CATALOG_QM_DIR)));
        const QList<Message> messages = readCatalog(m_sources.filePath(catalog + QLatin1String(".ts")));
        QVERIFY(!messages.isEmpty());
        for (const Message& message : messages) {
            if (!message.finished)
                continue;
            const QByteArray context = message.context.toUtf8();
            const QByteArray source = message.source.toUtf8();
            const QByteArray comment = message.comment.toUtf8();
            const QList<int> counts = message.plural ? QList<int>{1, 2, 5} : QList<int>{-1};
            for (const int count : counts) {
                const QString text =
                    translator.translate(context.constData(), source.constData(), comment.constData(), count);
                QVERIFY2(message.forms.contains(text), qPrintable(message.key() + QLatin1String(" -> ") + text));
            }
        }
    }
};

QTEST_GUILESS_MAIN(TestCatalogs)
#include "PhosphorComponentsCatalogTest.moc"
