#include "sdk/GPhotoPropertyMap.h"

#include "CrDeviceProperty.h"

#include <QTest>

namespace SDK = SCRSDK;
using namespace kl::gphoto;

class TestGPhotoPropertyMap : public QObject
{
    Q_OBJECT

private slots:
    void parseValues()
    {
        QCOMPARE(parseFNumber(QStringLiteral("f/3.5")), 350);
        QCOMPARE(parseFNumber(QStringLiteral("5.6")), 560);
        QCOMPARE(parseFNumber(QStringLiteral("--")), qint64(SDK::CrFnumber_Nothing));

        QCOMPARE(parseShutterSpeed(QStringLiteral("1/50")), qint64((1u << 16) | 50u));
        QCOMPARE(parseShutterSpeed(QStringLiteral("1/1000")), qint64((1u << 16) | 1000u));
        QCOMPARE(parseShutterSpeed(QStringLiteral("Bulb")), qint64(SDK::CrShutterSpeed_Bulb));

        QCOMPARE(parseIso(QStringLiteral("Auto")), qint64(SDK::CrISO_AUTO));
        QCOMPARE(parseIso(QStringLiteral("800")), 800);

        QCOMPARE(parseExposureBias(QStringLiteral("-0.7")), -700);
        QCOMPARE(parseExposureBias(QStringLiteral("+1.3")), 1300);

        QCOMPARE(parseBatteryPercent(QStringLiteral("78%")), 78);
    }

    void mapWidgetsAndReverse()
    {
        const QStringList fChoices{QStringLiteral("3.5"), QStringLiteral("4"), QStringLiteral("5.6")};
        auto fInfo = widgetToPropertyInfo(QStringLiteral("f-number"), QStringLiteral("4"), fChoices, false);
        QVERIFY(fInfo.has_value());
        QCOMPARE(fInfo->code, quint32(SDK::CrDeviceProperty_FNumber));
        QCOMPARE(fInfo->current, 400);
        QVERIFY(fInfo->writable);
        QCOMPARE(fInfo->values.size(), 3);

        auto rev = propertyToWidgetValue(SDK::CrDeviceProperty_FNumber, 560, {QStringLiteral("f-number")}, fChoices);
        QVERIFY(rev.has_value());
        QCOMPARE(rev->first, QStringLiteral("f-number"));
        QCOMPARE(rev->second, QStringLiteral("5.6"));

        auto styleInfo = widgetToPropertyInfo(QStringLiteral("creativestyle"), QStringLiteral("Vivid"),
                                              {QStringLiteral("Standard"), QStringLiteral("Vivid")}, false);
        QVERIFY(styleInfo.has_value());
        QCOMPARE(styleInfo->code, quint32(SDK::CrDeviceProperty_CreativeLook));
        QCOMPARE(styleInfo->current, qint64(SDK::CrCreativeLook_VV));

        auto ppInfo = widgetToPropertyInfo(QStringLiteral("d23f"), QStringLiteral("8"),
                                           {QStringLiteral("0"), QStringLiteral("8"), QStringLiteral("9")}, false);
        QVERIFY(ppInfo.has_value());
        QCOMPARE(ppInfo->code, quint32(SDK::CrDeviceProperty_PictureProfile));
        QCOMPARE(ppInfo->current, qint64(8));
        auto ppRev = propertyToWidgetValue(SDK::CrDeviceProperty_PictureProfile, 8, {QStringLiteral("d23f")}, {});
        QVERIFY(ppRev.has_value());
        QCOMPARE(ppRev->first, QStringLiteral("d23f"));
        QCOMPARE(ppRev->second, QStringLiteral("8"));
    }
};

QTEST_MAIN(TestGPhotoPropertyMap)
#include "tst_gphotopropertymap.moc"
