// SPDX-FileCopyrightText: 2026 Phosphor Works Team
// SPDX-License-Identifier: LGPL-2.1-or-later

// The fonts of the design: the bundled files draw the weights 500 and 600, the
// font of the user wins, and the strong weight fits the font in use, also when
// the font changes while the program runs.

#include "QmlScene.h"

#include <PhosphorDesign/Fonts.h>

#include <QFile>
#include <QFontDatabase>
#include <QFontInfo>
#include <QGuiApplication>
#include <QImage>
#include <QPainter>
#include <QRawFont>
#include <QScopeGuard>
#include <QSignalSpy>
#include <QtEndian>

namespace {

// Qt reads them one time, when the program starts.
const bool kEnvironment = [] {
    qunsetenv("LC_ALL");
    qunsetenv("LC_MESSAGES");
    qunsetenv("LANGUAGE");
    return qputenv("LANG", "en_US.UTF-8") && qputenv("LC_TIME", "ru_RU.UTF-8");
}();

const QByteArray kScene = QByteArrayLiteral(R"(
import QtQuick
import Phosphor.Design

Window {
    width: 900
    height: 200
    Component.onDestruction: {
        Metrics.uiFont = "";
        Metrics.monoFont = "";
    }
    property string uiFont
    property string monoFont
    onUiFontChanged: Metrics.uiFont = uiFont
    onMonoFontChanged: Metrics.monoFont = monoFont
    readonly property string fontUi: Metrics.fontUi
    readonly property string fontMono: Metrics.fontMono
    readonly property int weightBody: Metrics.weightBody
    readonly property int weightStrong: Metrics.weightStrong
    readonly property int weightStrongMono: Metrics.weightStrongMono
    Text {
        objectName: "body"
        text: "Three columns"
        font.family: Metrics.fontUi
        font.weight: Metrics.weightBody
    }
    Text {
        objectName: "strong"
        text: "Three columns"
        font.family: Metrics.fontUi
        font.weight: Metrics.weightStrong
    }
}
)");

// The sum of the ink of a text: a face with more weight has more ink.
double ink(const QString& family, int weight)
{
    QFont font(family);
    font.setPixelSize(40);
    font.setWeight(QFont::Weight(weight));
    QImage image(900, 70, QImage::Format_Grayscale8);
    image.fill(255);
    QPainter painter(&image);
    painter.setFont(font);
    painter.drawText(5, 50, QStringLiteral("Three columns 0123"));
    painter.end();
    double sum = 0;
    for (int y = 0; y < image.height(); ++y) {
        const uchar* line = image.constScanLine(y);
        for (int x = 0; x < image.width(); ++x) {
            sum += 255 - line[x];
        }
    }
    return sum / 255;
}

QString styleOf(const QString& family, int weight)
{
    QFont font(family);
    font.setPixelSize(16);
    font.setWeight(QFont::Weight(weight));
    const QRawFont raw = QRawFont::fromFont(font);
    return raw.familyName() + QLatin1Char('/') + raw.styleName();
}

} // namespace

class TestFonts : public QObject
{
    Q_OBJECT
private Q_SLOTS:
    void initTestCase()
    {
        const QStringList files{
            QStringLiteral("PhosphorTestSans-Medium"),   QStringLiteral("PhosphorTestSans-Bold"),
            QStringLiteral("PhosphorTestBlack-Medium"),  QStringLiteral("PhosphorTestBlack-Black"),
            QStringLiteral("PhosphorTestLight-Regular"), QStringLiteral("PhosphorTestPlain-Regular"),
            QStringLiteral("PhosphorTestPlain-Bold"),    QStringLiteral("PhosphorTestSymbols-Regular"),
            QStringLiteral("PhosphorTestIcons-Regular")};
        for (const QString& file : files) {
            QVERIFY2(addTestFont(file) >= 0, qPrintable(file));
        }
    }

    void theBundledFontsAreRegisteredOneTime()
    {
        QVERIFY(PhosphorDesign::registerFonts());
        QVERIFY(QFontDatabase::hasFamily(QStringLiteral("Manrope")));
        QVERIFY(QFontDatabase::hasFamily(QStringLiteral("JetBrains Mono")));
        QSignalSpy spy(qGuiApp, &QGuiApplication::fontDatabaseChanged);
        QVERIFY(PhosphorDesign::registerFonts());
        QCOMPARE(spy.count(), 0);
    }

    void theBundledFontsDrawTheTwoWeights_data()
    {
        QTest::addColumn<QString>("family");
        QTest::newRow("ui") << QStringLiteral("Manrope");
        QTest::newRow("mono") << QStringLiteral("JetBrains Mono");
    }
    void theBundledFontsDrawTheTwoWeights()
    {
        QFETCH(const QString, family);
        QVERIFY(PhosphorDesign::registerFonts());
        QCOMPARE(styleOf(family, 500), family + QStringLiteral("/Medium"));
        QCOMPARE(styleOf(family, 600), family + QStringLiteral("/SemiBold"));
        QVERIFY(ink(family, 600) > ink(family, 500) * 1.05);
    }

    void theStrongWeightFitsTheFont_data()
    {
        QTest::addColumn<QString>("family");
        QTest::addColumn<int>("weight");
        QTest::newRow("Manrope has 600") << QStringLiteral("Manrope") << 600;
        QTest::newRow("JetBrains Mono has 600") << QStringLiteral("JetBrains Mono") << 600;
        QTest::newRow("500 and 700") << QStringLiteral("Phosphor Test Sans") << 700;
        QTest::newRow("500 and 900") << QStringLiteral("Phosphor Test Black") << 900;
        QTest::newRow("400 and 700") << QStringLiteral("Phosphor Test Plain") << 700;
        // Qt makes a bold of its own for 700, and not for 600.
        QTest::newRow("only 400") << QStringLiteral("Phosphor Test Light") << 700;
    }
    void theStrongWeightFitsTheFont()
    {
        QFETCH(const QString, family);
        QFETCH(const int, weight);
        QVERIFY(PhosphorDesign::registerFonts());
        QCOMPARE(PhosphorDesign::strongFontWeight(family), weight);
        // What the user sees: the strong text is heavier than the body text.
        QVERIFY(ink(family, weight) > ink(family, 500) * 1.05);
    }

    // Body text has weight 500. A font with no 500 draws it with its 400, and not
    // with its 700: only strong text is bold in such a font.
    void theBodyTextOfAFontWithNo500IsNotBold()
    {
        const QString plain = QStringLiteral("Phosphor Test Plain");
        QCOMPARE(ink(plain, 500), ink(plain, 400));
        QVERIFY(ink(plain, 700) > ink(plain, 500) * 1.05);

        // The font that texts in a scene ask for, after each change of the family.
        QmlScene scene;
        QVERIFY(scene.load(kScene));
        const auto drawn = [&scene](const QString& name) {
            const QFont font = scene.item(name)->property("font").value<QFont>();
            return ink(font.family(), font.weight());
        };
        const QString body = QStringLiteral("body");
        const QString strong = QStringLiteral("strong");
        QVERIFY(scene.root()->setProperty("uiFont", plain));
        QCOMPARE(drawn(body), ink(plain, 400));
        QCOMPARE(drawn(strong), ink(plain, 700));
        const QString sans = QStringLiteral("Phosphor Test Sans");
        QVERIFY(scene.root()->setProperty("uiFont", sans));
        QCOMPARE(styleOf(sans, scene.item(body)->property("font").value<QFont>().weight()),
                 QStringLiteral("Phosphor Test Sans/Medium"));
        QCOMPARE(drawn(strong), ink(sans, 700));
        QVERIFY(scene.root()->setProperty("uiFont", plain));
        QCOMPARE(drawn(body), ink(plain, 400));
        QVERIFY(scene.root()->setProperty("uiFont", QString()));
        QCOMPARE(drawn(body), ink(QStringLiteral("Manrope"), 500));
        QCOMPARE(drawn(strong), ink(QStringLiteral("Manrope"), 600));
    }

    void aListOfInterfaceFontsHasOnlyFontsWithTheLetters()
    {
        const QStringList english = PhosphorDesign::interfaceFontFamilies(QLocale(QLocale::English));
        QVERIFY(english.contains(QStringLiteral("Manrope")));
        QVERIFY(english.contains(QStringLiteral("JetBrains Mono")));
        QVERIFY(english.contains(QStringLiteral("Phosphor Test Sans")));
        // The file says that it is symbolic, and it has a glyph for each letter.
        QVERIFY(QFontDatabase::hasFamily(QStringLiteral("Phosphor Test Symbols")));
        QVERIFY(!english.contains(QStringLiteral("Phosphor Test Symbols")));
        QVERIFY(QFontDatabase::hasFamily(QStringLiteral("Phosphor Test Icons")));
        QVERIFY(!english.contains(QStringLiteral("Phosphor Test Icons")));

        // The rule for one family gives the same answer.
        const QLocale language(QLocale::English);
        for (const QString& family : QFontDatabase::families()) {
            QVERIFY2(PhosphorDesign::isInterfaceFont(family, language) == english.contains(family), qPrintable(family));
        }
        QVERIFY(!PhosphorDesign::isInterfaceFont(QStringLiteral("Phosphor No Such Font"), language));
        QVERIFY(!PhosphorDesign::isInterfaceFont(QString(), language));
        QVERIFY(!PhosphorDesign::isInterfaceFont(QStringLiteral("sans-serif"), language));
        QVERIFY(PhosphorDesign::isInterfaceFont(QStringLiteral("manrope"), language)); // in any case
        QVERIFY(!PhosphorDesign::isInterfaceFont(QStringLiteral("Manr"), language));
    }

    // Qt lists such a family only as "Name [Foundry]", and a setting of the
    // desktop has the name alone.
    void aFamilyOfTwoFoundriesIsAnInterfaceFontByItsName()
    {
        const QString family = QStringLiteral("Phosphor Test Semi");
        const int medium = addTestFont(QStringLiteral("PhosphorTestSemi-Medium"));
        QVERIFY(medium >= 0);
        const auto removeMedium = qScopeGuard([medium] {
            QFontDatabase::removeApplicationFont(medium);
        });
        QFile file(QStringLiteral(PHOSPHOR_DESIGN_TEST_FONTS "/PhosphorTestSemi-Bold.ttf"));
        QVERIFY(file.open(QIODevice::ReadOnly));
        QByteArray bold = file.readAll();
        // The table directory has the offset of OS/2 8 bytes after its tag,
        // and the vendor is at byte 58 of the table.
        const qsizetype entry = bold.indexOf("OS/2");
        QVERIFY(entry > 0);
        bold.replace(qsizetype(qFromBigEndian<quint32>(bold.constData() + entry + 8)) + 58, 4, "ACME");
        const int other = QFontDatabase::addApplicationFontFromData(bold);
        QVERIFY(other >= 0);
        const auto removeOther = qScopeGuard([other] {
            QFontDatabase::removeApplicationFont(other);
        });
        QVERIFY(!QFontDatabase::families().contains(family));
        QVERIFY(PhosphorDesign::isInterfaceFont(family, QLocale(QLocale::English)));
        QVERIFY(!PhosphorDesign::isInterfaceFont(QStringLiteral("Phosphor Test"), QLocale(QLocale::English)));
    }

    // The test font has A to Z only. Manrope has German and Russian letters, and
    // no Georgian or Japanese ones.
    void theLettersComeFromTheLanguage_data()
    {
        QTest::addColumn<QLocale>("language");
        QTest::addColumn<bool>("manrope");
        QTest::addColumn<bool>("onlyAToZ");
        QTest::newRow("English") << QLocale(QLocale::English) << true << true;
        QTest::newRow("Dutch") << QLocale(QLocale::Dutch) << true << true;
        QTest::newRow("German") << QLocale(QLocale::German) << true << false;
        QTest::newRow("Russian") << QLocale(QLocale::Russian) << true << false;
        // The names of its days have U+02BC, which Manrope does not have.
        QTest::newRow("Ukrainian") << QLocale(QLocale::Ukrainian) << true << false;
        QTest::newRow("Georgian") << QLocale(QLocale::Georgian) << false << false;
        QTest::newRow("Japanese") << QLocale(QLocale::Japanese) << false << false;
    }
    void theLettersComeFromTheLanguage()
    {
        QFETCH(const QLocale, language);
        const QStringList families = PhosphorDesign::interfaceFontFamilies(language);
        QTEST(families.contains(QStringLiteral("Manrope")), "manrope");
        QTEST(families.contains(QStringLiteral("Phosphor Test Sans")), "onlyAToZ");
    }

    // One family: it gives way to the bundled font only where that one is better.
    void aFamilyWithoutTheLettersGivesWayToABetterFontOnly_data()
    {
        QTest::addColumn<QString>("family");
        QTest::addColumn<QLocale>("language");
        QTest::addColumn<bool>("usable");
        const QString aToZ = QStringLiteral("Phosphor Test Sans");
        QTest::newRow("Manrope has the letters") << aToZ << QLocale(QLocale::Russian) << false;
        QTest::newRow("Manrope has them neither") << aToZ << QLocale(QLocale::Georgian) << true;
        // Manrope has most letters of Kazakh, and the test font none.
        QTest::newRow("Manrope has more of them") << aToZ << QLocale(QLocale::Kazakh) << false;
        QTest::newRow("no letters at all")
            << QStringLiteral("Phosphor Test Icons") << QLocale(QLocale::Georgian) << false;
        QTest::newRow("a symbol font") << QStringLiteral("Phosphor Test Symbols") << QLocale(QLocale::Georgian)
                                       << false;
    }
    void aFamilyWithoutTheLettersGivesWayToABetterFontOnly()
    {
        QFETCH(const QString, family);
        QFETCH(const QLocale, language);
        QTEST(PhosphorDesign::isInterfaceFont(family, language), "usable");
    }

    // English with Russian dates (the variables of kEnvironment): the names of
    // the months are Russian, and the interface needs only English letters.
    // Manrope has the Russian letters, so the test font would give way to it.
    void theLanguageOfTheDatesDoesNotCount()
    {
        const QLocale system = QLocale::system();
        QCOMPARE(system.language(), QLocale::English);
        QVERIFY(system.monthName(1).contains(QChar(0x044F)));
        QVERIFY(PhosphorDesign::isInterfaceFont(QStringLiteral("Phosphor Test Sans"), system));
    }

    // A generic name has no styles of its own: the font that Qt draws for it counts.
    void aGenericNameTakesTheFontThatQtDraws()
    {
        const QString drawn = QFontInfo(QFont(QStringLiteral("monospace"))).family();
        QCOMPARE(PhosphorDesign::strongFontWeight(QStringLiteral("monospace")),
                 PhosphorDesign::strongFontWeight(drawn));
        // An alias of a font with a 600: the name alone has no styles, and gives 700.
        QFont::insertSubstitution(QStringLiteral("Phosphor Test Alias"), QStringLiteral("JetBrains Mono"));
        QCOMPARE(PhosphorDesign::strongFontWeight(QStringLiteral("Phosphor Test Alias")), 600);
        QFont::removeSubstitutions(QStringLiteral("Phosphor Test Alias"));
    }

    void metricsUsesTheBundledFonts()
    {
        QmlScene scene;
        QVERIFY(scene.load(kScene));
        QCOMPARE(scene.root()->property("fontUi").toString(), QStringLiteral("Manrope"));
        QCOMPARE(scene.root()->property("fontMono").toString(), QStringLiteral("JetBrains Mono"));
        QCOMPARE(scene.root()->property("weightBody").toInt(), 500);
        QCOMPARE(scene.root()->property("weightStrong").toInt(), 600);
        QCOMPARE(scene.root()->property("weightStrongMono").toInt(), 600);
    }

    void theFontOfTheUserWinsAndEachFontHasItsOwnWeight()
    {
        QmlScene scene;
        QVERIFY(scene.load(kScene));
        QSignalSpy strong(scene.root(), SIGNAL(weightStrongChanged()));
        QSignalSpy mono(scene.root(), SIGNAL(weightStrongMonoChanged()));

        QVERIFY(scene.root()->setProperty("uiFont", QStringLiteral("Phosphor Test Sans")));
        QCOMPARE(scene.root()->property("fontUi").toString(), QStringLiteral("Phosphor Test Sans"));
        QCOMPARE(scene.root()->property("weightStrong").toInt(), 700);
        QCOMPARE(scene.root()->property("weightStrongMono").toInt(), 600);
        QCOMPARE(strong.count(), 1);
        QCOMPARE(mono.count(), 0);
        QCOMPARE(scene.item(QStringLiteral("strong"))->property("font").value<QFont>().weight(), QFont::Bold);

        QVERIFY(scene.root()->setProperty("monoFont", QStringLiteral("Phosphor Test Black")));
        QCOMPARE(scene.root()->property("fontMono").toString(), QStringLiteral("Phosphor Test Black"));
        QCOMPARE(scene.root()->property("weightStrongMono").toInt(), 900);
        QCOMPARE(scene.root()->property("weightStrong").toInt(), 700);

        // No selection: the fonts of the design again.
        QVERIFY(scene.root()->setProperty("uiFont", QString()));
        QVERIFY(scene.root()->setProperty("monoFont", QString()));
        QCOMPARE(scene.root()->property("fontUi").toString(), QStringLiteral("Manrope"));
        QCOMPARE(scene.root()->property("fontMono").toString(), QStringLiteral("JetBrains Mono"));
        QCOMPARE(scene.root()->property("weightStrong").toInt(), 600);
        QCOMPARE(scene.root()->property("weightStrongMono").toInt(), 600);
    }

    // A font that the user removed, or that a shared setting names: the design
    // font shows, and the selected one comes back with the family.
    void aMissingFamilyFallsBackToTheBundledFont()
    {
        const QString missing = QStringLiteral("Phosphor No Such Font");
        QCOMPARE(PhosphorDesign::uiFontFamily(missing), QStringLiteral("Manrope"));
        QCOMPARE(PhosphorDesign::monoFontFamily(missing), QStringLiteral("JetBrains Mono"));
        QCOMPARE(PhosphorDesign::uiFontFamily(QStringLiteral("Phosphor Test Sans")),
                 QStringLiteral("Phosphor Test Sans"));

        QmlScene scene;
        QVERIFY(scene.load(kScene));
        QVERIFY(scene.root()->setProperty("uiFont", missing));
        QVERIFY(scene.root()->setProperty("monoFont", missing));
        QCOMPARE(scene.root()->property("fontUi").toString(), QStringLiteral("Manrope"));
        QCOMPARE(scene.root()->property("fontMono").toString(), QStringLiteral("JetBrains Mono"));
        QCOMPARE(scene.root()->property("weightStrong").toInt(), 600);
    }

    // A wide font of the user, JetBrains Mono here: a tile and a panel header
    // show the full words, which one line at the full size cannot hold.
    void aWideFontCutsNoLabelOfAPanel()
    {
        QmlScene scene;
        QVERIFY(scene.load(QByteArrayLiteral(R"(
import QtQuick
import Phosphor.Design

Window {
    width: 400
    height: 200
    Component.onCompleted: Metrics.uiFont = "JetBrains Mono"
    Component.onDestruction: Metrics.uiFont = ""
    Tile {
        objectName: "tile"
        width: 184
        text: "Airplane mode"
        icon: "airplane"
        hasMore: true
    }
    Tile {
        objectName: "tileOfOneWord"
        x: 200
        width: 184
        text: "NetworkWithoutSpaces"
        icon: "wifi"
        hasMore: true
    }
    PanelHeader {
        objectName: "header"
        y: 80
        width: 128
        canGoBack: false
        text: "November 2026"
    }
}
)")));
        for (const auto& name : {QStringLiteral("tile"), QStringLiteral("tileOfOneWord"), QStringLiteral("header")}) {
            QQuickItem* label = nullptr;
            QList<QQuickItem*> items{scene.item(name)};
            while (!label && !items.isEmpty()) {
                QQuickItem* const item = items.takeFirst();
                if (item->inherits("QQuickText") && !item->property("text").toString().isEmpty()) {
                    label = item;
                }
                items.append(item->childItems());
            }
            QVERIFY(label);
            QCOMPARE(label->property("font").value<QFont>().family(), QStringLiteral("JetBrains Mono"));
            QVERIFY2(!label->property("truncated").toBool(), qPrintable(name));
            QVERIFY2(label->property("contentWidth").toReal() <= label->width() + 0.5, qPrintable(name));
        }
    }

    // A list and a menu that exist have the width that new ones get in the new font.
    void aFontChangeMeasuresTheListsAndMenusAgain()
    {
        QmlScene scene;
        QVERIFY(scene.load(QByteArrayLiteral(R"(
import QtQuick
import Phosphor.Design

Window {
    id: window
    width: 600
    height: 400
    property string family
    property bool withNew: false
    readonly property real list: old.item.list
    readonly property real menu: old.item.menu
    readonly property real newList: withNew ? fresh.item.list : 0
    readonly property real newMenu: withNew ? fresh.item.menu : 0
    onFamilyChanged: Metrics.uiFont = family
    Component.onDestruction: Metrics.uiFont = ""
    Component {
        id: both
        Item {
            width: 600
            height: 400
            readonly property real list: popup.implicitWidth
            readonly property real menu: contextMenu._mainWidth
            ListPopup {
                id: popup
                model: ["A row that is as wide as a list can need it", "Short"]
            }
            ContextMenu {
                id: contextMenu
                items: [{ text: "A long action", shortcut: "Ctrl+K" }, { text: "Short" }]
            }
        }
    }
    Loader { id: old; sourceComponent: both }
    Loader { id: fresh; active: window.withNew; sourceComponent: both }
}
)")));
        QObject* const root = scene.root();
        const qreal list = root->property("list").toReal();
        const qreal menu = root->property("menu").toReal();
        QVERIFY(root->setProperty("family", QStringLiteral("JetBrains Mono")));
        QVERIFY(root->setProperty("withNew", true));
        QVERIFY(root->property("list").toReal() > list);
        QVERIFY2(root->property("menu").toReal() > menu,
                 qPrintable(QStringLiteral("%1 and %2").arg(root->property("menu").toReal()).arg(menu)));
        QCOMPARE(root->property("list").toReal(), root->property("newList").toReal());
        QCOMPARE(root->property("menu").toReal(), root->property("newMenu").toReal());
    }

    // The name of a folder can end with spaces, which the row shows too.
    void aListHasRoomForSpacesAtTheEnd()
    {
        QmlScene scene;
        QVERIFY(scene.load(QByteArrayLiteral(R"(
import QtQuick
import Phosphor.Design

Window {
    readonly property real plain: short.implicitWidth
    readonly property real spaces: padded.implicitWidth
    ListPopup { id: short; model: ["A row that is wider than the minimum", "Short"] }
    ListPopup { id: padded; model: ["A row that is wider than the minimum    ", "Short"] }
}
)")));
        QVERIFY(scene.root()->property("spaces").toReal() > scene.root()->property("plain").toReal() + 4);
    }

    // The font database changes while the program runs: the weight follows.
    void theWeightFollowsTheFontDatabase()
    {
        QmlScene scene;
        QVERIFY(scene.load(kScene));
        const int medium = addTestFont(QStringLiteral("PhosphorTestSemi-Medium"));
        const int bold = addTestFont(QStringLiteral("PhosphorTestSemi-Bold"));
        QVERIFY(medium >= 0 && bold >= 0);
        QVERIFY(scene.root()->setProperty("uiFont", QStringLiteral("Phosphor Test Semi")));
        QCOMPARE(scene.root()->property("weightStrong").toInt(), 700);
        QVERIFY(addTestFont(QStringLiteral("PhosphorTestSemi-SemiBold")) >= 0);
        QTRY_COMPARE(scene.root()->property("weightStrong").toInt(), 600);
    }

private:
    static int addTestFont(const QString& name)
    {
        return QFontDatabase::addApplicationFont(QStringLiteral(PHOSPHOR_DESIGN_TEST_FONTS "/") + name
                                                 + QStringLiteral(".ttf"));
    }
};

QTEST_MAIN(TestFonts)
#include "test_fonts.moc"
