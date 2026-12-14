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

        // Sony ZV-E10 raw 0xd229 shutter speed widget
        const QStringList d229Choices{QStringLiteral("65586"), QStringLiteral("65596"), QStringLiteral("65616")};
        auto d229Info = widgetToPropertyInfo(QStringLiteral("d229"), QStringLiteral("65596"), d229Choices, false);
        QVERIFY(d229Info.has_value());
        QCOMPARE(d229Info->code, quint32(SDK::CrDeviceProperty_ShutterSpeed));
        QCOMPARE(d229Info->current, qint64((1u << 16) | 60u));
        QVERIFY(d229Info->writable);
        QCOMPARE(d229Info->values.size(), 3);
        QCOMPARE(d229Info->values[0], qint64((1u << 16) | 50u));
        QCOMPARE(d229Info->values[1], qint64((1u << 16) | 60u));
        QCOMPARE(d229Info->values[2], qint64((1u << 16) | 80u));

        // Prefer d229 over shutterspeed when both are available
        auto d229Rev = propertyToWidgetValue(SDK::CrDeviceProperty_ShutterSpeed, qint64((1u << 16) | 60u),
                                             {QStringLiteral("shutterspeed"), QStringLiteral("d229")}, {});
        QVERIFY(d229Rev.has_value());
        QCOMPARE(d229Rev->first, QStringLiteral("d229"));
        QCOMPARE(d229Rev->second, QStringLiteral("65596"));

        // Fall back to shutterspeed when d229 is not available
        auto ssRev = propertyToWidgetValue(SDK::CrDeviceProperty_ShutterSpeed, qint64((1u << 16) | 60u),
                                           {QStringLiteral("shutterspeed")},
                                           {QStringLiteral("1/50"), QStringLiteral("1/60"), QStringLiteral("1/80")});
        QVERIFY(ssRev.has_value());
        QCOMPARE(ssRev->first, QStringLiteral("shutterspeed"));
        QCOMPARE(ssRev->second, QStringLiteral("1/60"));
    }
};

QTEST_MAIN(TestGPhotoPropertyMap)
#include "tst_gphotopropertymap.moc"
