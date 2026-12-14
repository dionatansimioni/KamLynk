#include "sdk/GPhotoPropertyMap.h"

#include "CrDeviceProperty.h"
#include "core/PropertyCodec.h"

#include <QRegularExpression>
#include <QtMath>

namespace SDK = SCRSDK;

namespace kl::gphoto {

namespace {

qint64 parseExposureProgram(const QString &text)
{
    const QString s = text.trimmed().toLower();
    if (s == QLatin1String("m") || s == QLatin1String("manual"))
        return SDK::CrExposure_M_Manual;
    if (s == QLatin1String("p") || s == QLatin1String("program") || s == QLatin1String("program auto"))
        return SDK::CrExposure_P_Auto;
    if (s == QLatin1String("a") || s == QLatin1String("aperture priority") || s == QLatin1String("av"))
        return SDK::CrExposure_A_AperturePriority;
    if (s == QLatin1String("s") || s == QLatin1String("shutter priority") || s == QLatin1String("tv"))
        return SDK::CrExposure_S_ShutterSpeedPriority;
    if (s.contains(QLatin1String("intelligent auto")) || s == QLatin1String("auto"))
        return SDK::CrExposure_Auto;
    if (s.contains(QLatin1String("superior auto")) || s == QLatin1String("auto+"))
        return SDK::CrExposure_Auto_Plus;
    if (s.contains(QLatin1String("movie")) || s.contains(QLatin1String("film"))) {
        if (s.contains(QLatin1String("manual")) || s.contains(QLatin1String("(m)")) || s.endsWith(QLatin1String(" m")))
            return SDK::CrExposure_Movie_M;
        if (s.contains(QLatin1String("aperture")) || s.contains(QLatin1String("(a)")) || s.endsWith(QLatin1String(" a")))
            return SDK::CrExposure_Movie_A;
        if (s.contains(QLatin1String("shutter")) || s.contains(QLatin1String("(s)")) || s.endsWith(QLatin1String(" s")))
            return SDK::CrExposure_Movie_S;
        if (s.contains(QLatin1String("program")) || s.contains(QLatin1String("(p)")) || s.endsWith(QLatin1String(" p")))
            return SDK::CrExposure_Movie_P;
        return SDK::CrExposure_Movie_Auto;
    }
    if (s.contains(QLatin1String("s&q"))) {
        if (s.contains(QLatin1String("manual")) || s.endsWith(QLatin1String(" m")))
            return SDK::CrExposure_Movie_SQMotion_M;
        if (s.contains(QLatin1String("aperture")) || s.endsWith(QLatin1String(" a")))
            return SDK::CrExposure_Movie_SQMotion_A;
        if (s.contains(QLatin1String("shutter")) || s.endsWith(QLatin1String(" s")))
            return SDK::CrExposure_Movie_SQMotion_S;
        if (s.contains(QLatin1String("program")) || s.endsWith(QLatin1String(" p")))
            return SDK::CrExposure_Movie_SQMotion_P;
        return SDK::CrExposure_Movie_SQMotion_AUTO;
    }
    return SDK::CrExposure_P_Auto;
}

qint64 parseWhiteBalance(const QString &text)
{
    const QString s = text.trimmed().toLower();
    if (s.contains(QLatin1String("underwater")))
        return SDK::CrWhiteBalance_Underwater_Auto;
    if (s == QLatin1String("awb") || s.contains(QLatin1String("automatic")) || s == QLatin1String("auto"))
        return SDK::CrWhiteBalance_AWB;
    if (s.contains(QLatin1String("daylight")))
        return SDK::CrWhiteBalance_Daylight;
    if (s.contains(QLatin1String("shade")) || s.contains(QLatin1String("shadow")))
        return SDK::CrWhiteBalance_Shadow;
    if (s.contains(QLatin1String("cloudy")))
        return SDK::CrWhiteBalance_Cloudy;
    if (s.contains(QLatin1String("tungsten")) || s.contains(QLatin1String("incandescent")))
        return SDK::CrWhiteBalance_Tungsten;
    if (s.contains(QLatin1String("warm")) && s.contains(QLatin1String("fluor")))
        return SDK::CrWhiteBalance_Fluorescent_WarmWhite;
    if (s.contains(QLatin1String("cool")) && s.contains(QLatin1String("fluor")))
        return SDK::CrWhiteBalance_Fluorescent_CoolWhite;
    if (s.contains(QLatin1String("day white")) && s.contains(QLatin1String("fluor")))
        return SDK::CrWhiteBalance_Fluorescent_DayWhite;
    if (s.contains(QLatin1String("daylight")) && s.contains(QLatin1String("fluor")))
        return SDK::CrWhiteBalance_Fluorescent_Daylight;
    if (s.contains(QLatin1String("fluorescent")))
        return SDK::CrWhiteBalance_Fluorescent;
    if (s.contains(QLatin1String("flash")))
        return SDK::CrWhiteBalance_Flush;
    if (s.contains(QLatin1String("temp")) || s.contains(QLatin1String("kelvin")))
        return SDK::CrWhiteBalance_ColorTemp;
    if (s.contains(QLatin1String("custom 1")) || s.contains(QLatin1String("custom1")))
        return SDK::CrWhiteBalance_Custom_1;
    if (s.contains(QLatin1String("custom 2")) || s.contains(QLatin1String("custom2")))
        return SDK::CrWhiteBalance_Custom_2;
    if (s.contains(QLatin1String("custom 3")) || s.contains(QLatin1String("custom3")))
        return SDK::CrWhiteBalance_Custom_3;
    if (s.contains(QLatin1String("custom")))
        return SDK::CrWhiteBalance_Custom;
    return SDK::CrWhiteBalance_AWB;
}

qint64 parseFocusMode(const QString &text)
{
    const QString s = text.trimmed().toLower();
    if (s == QLatin1String("mf") || s.contains(QLatin1String("manual")))
        return SDK::CrFocus_MF;
    if (s == QLatin1String("af-s") || s.contains(QLatin1String("single")))
        return SDK::CrFocus_AF_S;
    if (s == QLatin1String("af-c") || s.contains(QLatin1String("continuous")))
        return SDK::CrFocus_AF_C;
    if (s == QLatin1String("af-a") || s.contains(QLatin1String("automatic")))
        return SDK::CrFocus_AF_A;
    if (s == QLatin1String("dmf") || s.contains(QLatin1String("direct")))
        return SDK::CrFocus_DMF;
    return SDK::CrFocus_AF_C;
}

qint64 parseFocusArea(const QString &text)
{
    const QString s = text.trimmed().toLower();
    const bool tracking = s.contains(QLatin1String("tracking"));
    if (s.contains(QLatin1String("wide")))
        return tracking ? SDK::CrFocusArea_Tracking_Wide : SDK::CrFocusArea_Wide;
    if (s.contains(QLatin1String("zone")))
        return tracking ? SDK::CrFocusArea_Tracking_Zone : SDK::CrFocusArea_Zone;
    if (s.contains(QLatin1String("center")))
        return tracking ? SDK::CrFocusArea_Tracking_Center : SDK::CrFocusArea_Center;
    if (s.contains(QLatin1String("expand")))
        return tracking ? SDK::CrFocusArea_Tracking_Expand_Flexible_Spot : SDK::CrFocusArea_Expand_Flexible_Spot;
    if (s.contains(QLatin1String("spot s")) || s.endsWith(QLatin1String(" s")))
        return tracking ? SDK::CrFocusArea_Tracking_Flexible_Spot_S : SDK::CrFocusArea_Flexible_Spot_S;
    if (s.contains(QLatin1String("spot l")) || s.endsWith(QLatin1String(" l")))
        return tracking ? SDK::CrFocusArea_Tracking_Flexible_Spot_L : SDK::CrFocusArea_Flexible_Spot_L;
    if (s.contains(QLatin1String("spot")))
        return tracking ? SDK::CrFocusArea_Tracking_Flexible_Spot_M : SDK::CrFocusArea_Flexible_Spot_M;
    return SDK::CrFocusArea_Wide;
}

qint64 parseCreativeStyle(const QString &text)
{
    // Sony ZV-E10 Mark I uses Creative Style (Standard, Vivid, Neutral, Clear, Deep, Light,
    // Portrait, Landscape, Sunset, Night, Autumn, B&W, Sepia) -> mapped to CreativeLook equivalents.
    const QString s = text.trimmed().toLower();
    if (s.contains(QLatin1String("vivid")) || s == QLatin1String("vv"))
        return SDK::CrCreativeLook_VV;
    if (s.contains(QLatin1String("neutral")) || s == QLatin1String("nt"))
        return SDK::CrCreativeLook_NT;
    if (s.contains(QLatin1String("black")) || s.contains(QLatin1String("b&w")) || s == QLatin1String("bw"))
        return SDK::CrCreativeLook_BW;
    if (s.contains(QLatin1String("sepia")) || s == QLatin1String("se"))
        return SDK::CrCreativeLook_SE;
    if (s.contains(QLatin1String("portrait")) || s == QLatin1String("pt"))
        return SDK::CrCreativeLook_PT;
    if (s.contains(QLatin1String("film")) || s == QLatin1String("fl"))
        return SDK::CrCreativeLook_FL;
    if (s.contains(QLatin1String("instant")) || s == QLatin1String("in"))
        return SDK::CrCreativeLook_IN;
    if (s.contains(QLatin1String("soft")) || s == QLatin1String("sh"))
        return SDK::CrCreativeLook_SH;
    return SDK::CrCreativeLook_ST;
}

qint64 parsePictureProfile(const QString &text)
{
    const QString s = text.trimmed().toLower();
    if (s == QLatin1String("off") || s == QLatin1String("0"))
        return SDK::CrPictureProfile_Off;
    static const QRegularExpression re(QStringLiteral("(\\d+)"));
    const auto m = re.match(s);
    if (m.hasMatch())
        return m.captured(1).toLongLong();
    return SDK::CrPictureProfile_Off;
}

PropertyInfo buildEnumProp(quint32 code,
                           quint32 dataType,
                           const QString &current,
                           const QStringList &choices,
                           bool readOnly,
                           qint64 (*parser)(const QString &))
{
    PropertyInfo info;
    info.code = code;
    info.dataType = dataType;
    info.current = parser(current);
    info.readable = true;
    info.writable = !readOnly && !choices.isEmpty();
    for (const QString &c : choices) {
        const qint64 v = parser(c);
        if (!info.values.contains(v))
            info.values.append(v);
    }
    if (!info.values.contains(info.current) && !choices.isEmpty())
        info.values.prepend(info.current);
    return info;
}

} // namespace

qint64 parseFNumber(const QString &text)
{
    QString s = text.trimmed();
    if (s.isEmpty() || s == QLatin1String("--"))
        return SDK::CrFnumber_Nothing;
    if (s.startsWith(QLatin1String("f/"), Qt::CaseInsensitive) || s.startsWith(QLatin1Char('F')))
        s = s.mid(s.startsWith(QLatin1String("f/"), Qt::CaseInsensitive) ? 2 : 1).trimmed();
    bool ok = false;
    const double val = s.toDouble(&ok);
    if (!ok || val <= 0.0 || val >= 655.0)
        return SDK::CrFnumber_Nothing;
    return qRound64(val * 100.0);
}

qint64 parseShutterSpeed(const QString &text)
{
    QString s = text.trimmed();
    if (s.isEmpty() || s == QLatin1String("--"))
        return SDK::CrShutterSpeed_Nothing;
    if (s.compare(QLatin1String("bulb"), Qt::CaseInsensitive) == 0)
        return SDK::CrShutterSpeed_Bulb;
    if (s.endsWith(QLatin1Char('"')) || s.endsWith(QLatin1Char('s')))
        s.chop(1);
    const int slash = s.indexOf(QLatin1Char('/'));
    if (slash > 0) {
        bool ok1 = false, ok2 = false;
        const quint32 num = s.left(slash).trimmed().toUInt(&ok1);
        const quint32 den = s.mid(slash + 1).trimmed().toUInt(&ok2);
        if (ok1 && ok2 && den > 0)
            return qint64((num << 16) | den);
    }
    bool ok = false;
    const double sec = s.toDouble(&ok);
    if (ok && sec > 0.0) {
        const quint32 num = static_cast<quint32>(qRound(sec * 10.0));
        return qint64((num << 16) | 10u);
    }
    return SDK::CrShutterSpeed_Nothing;
}

qint64 parseIso(const QString &text)
{
    const QString s = text.trimmed().toLower();
    if (s.contains(QLatin1String("auto")))
        return SDK::CrISO_AUTO;
    static const QRegularExpression re(QStringLiteral("(\\d+)"));
    const auto m = re.match(s);
    if (m.hasMatch())
        return m.captured(1).toLongLong();
    return SDK::CrISO_AUTO;
}

qint64 parseExposureBias(const QString &text)
{
    QString s = text.trimmed();
    s.remove(QLatin1String("EV"), Qt::CaseInsensitive);
    s.remove(QLatin1String("±"));
    s = s.trimmed();
    bool ok = false;
    const double ev = s.toDouble(&ok);
    if (!ok)
        return 0;
    return qRound64(ev * 1000.0);
}

qint64 parseBatteryPercent(const QString &text)
{
    static const QRegularExpression re(QStringLiteral("(\\d+)"));
    const auto m = re.match(text);
    if (m.hasMatch())
        return qBound(qint64(0), qint64(m.captured(1).toLongLong()), qint64(100));
    return -1;
}

std::optional<PropertyInfo> widgetToPropertyInfo(const QString &widgetName,
                                                 const QString &currentValue,
                                                 const QStringList &choices,
                                                 bool readOnly)
{
    const QString w = widgetName.trimmed().toLower();
    if (w == QLatin1String("f-number") || w == QLatin1String("aperture")) {
        return buildEnumProp(SDK::CrDeviceProperty_FNumber, SDK::CrDataType_UInt16Array, currentValue, choices,
                             readOnly, &parseFNumber);
    }
    if (w == QLatin1String("d229")) {
        PropertyInfo info;
        info.code = SDK::CrDeviceProperty_ShutterSpeed;
        info.dataType = SDK::CrDataType_UInt32Array;
        bool ok = false;
        const quint32 cur = currentValue.trimmed().toUInt(&ok);
        info.current = ok ? qint64(cur) : qint64(SDK::CrShutterSpeed_Nothing);
        info.readable = true;
        info.writable = !readOnly && !choices.isEmpty();
        for (const QString &c : choices) {
            bool cok = false;
            const quint32 v = c.trimmed().toUInt(&cok);
            if (cok && !info.values.contains(qint64(v)))
                info.values.append(qint64(v));
        }
        if (!info.values.contains(info.current) && info.current != SDK::CrShutterSpeed_Nothing && !choices.isEmpty())
            info.values.prepend(info.current);
        return info;
    }
    if (w == QLatin1String("shutterspeed")) {
        PropertyInfo info = buildEnumProp(SDK::CrDeviceProperty_ShutterSpeed, SDK::CrDataType_UInt32Array, currentValue,
                                          choices, readOnly, &parseShutterSpeed);
        if (info.values.size() <= 1) {
            info.values.clear();
            for (int den : {4, 5, 6, 8, 10, 13, 15, 20, 25, 30, 40, 50, 60, 80, 100, 125,
                            160, 200, 250, 320, 400, 500, 640, 800, 1000, 1250, 1600, 2000, 2500, 3200, 4000})
                info.values.append(qint64((1u << 16) | static_cast<quint32>(den)));
            if (!info.values.contains(info.current) && info.current != SDK::CrShutterSpeed_Nothing)
                info.values.prepend(info.current);
            info.writable = !readOnly;
        }
        return info;
    }
    if (w == QLatin1String("iso")) {
        return buildEnumProp(SDK::CrDeviceProperty_IsoSensitivity, SDK::CrDataType_UInt32Array, currentValue, choices,
                             readOnly, &parseIso);
    }
    if (w == QLatin1String("exposurecompensation")) {
        PropertyInfo info = buildEnumProp(SDK::CrDeviceProperty_ExposureBiasCompensation, SDK::CrDataType_Int16Array,
                                          currentValue, choices, readOnly, &parseExposureBias);
        if (info.values.isEmpty()) {
            info.values = {-3000, -2700, -2300, -2000, -1700, -1300, -1000, -700, -300, 0,
                           300,   700,   1000,  1300,  1700,  2000,  2300,  2700, 3000};
            info.writable = !readOnly;
        }
        return info;
    }
    if (w == QLatin1String("expprogram")) {
        return buildEnumProp(SDK::CrDeviceProperty_ExposureProgramMode, SDK::CrDataType_UInt32Array, currentValue,
                             choices, readOnly, &parseExposureProgram);
    }
    if (w == QLatin1String("whitebalance")) {
        return buildEnumProp(SDK::CrDeviceProperty_WhiteBalance, SDK::CrDataType_UInt16Array, currentValue, choices,
                             readOnly, &parseWhiteBalance);
    }
    if (w == QLatin1String("colortemp") || w == QLatin1String("colortemperature")) {
        PropertyInfo info;
        info.code = SDK::CrDeviceProperty_Colortemp;
        info.dataType = SDK::CrDataType_UInt16Range;
        info.current = currentValue.toLongLong();
        if (info.current < 2500 || info.current > 9900)
            info.current = 5500;
        info.isRange = true;
        info.rangeMin = 2500;
        info.rangeMax = 9900;
        info.rangeStep = 100;
        info.readable = true;
        info.writable = !readOnly;
        return info;
    }
    if (w == QLatin1String("focusmode")) {
        return buildEnumProp(SDK::CrDeviceProperty_FocusMode, SDK::CrDataType_UInt16Array, currentValue, choices,
                             readOnly, &parseFocusMode);
    }
    if (w == QLatin1String("afmethod") || w == QLatin1String("focusarea")) {
        return buildEnumProp(SDK::CrDeviceProperty_FocusArea, SDK::CrDataType_UInt16Array, currentValue, choices,
                             readOnly, &parseFocusArea);
    }
    if (w == QLatin1String("creativestyle") || w == QLatin1String("creativelook")) {
        return buildEnumProp(SDK::CrDeviceProperty_CreativeLook, SDK::CrDataType_UInt16Array, currentValue, choices,
                             readOnly, &parseCreativeStyle);
    }
    if (w == QLatin1String("pictureprofile") || w == QLatin1String("d23f")) {
        return buildEnumProp(SDK::CrDeviceProperty_PictureProfile, SDK::CrDataType_UInt8Array, currentValue, choices,
                             readOnly, &parsePictureProfile);
    }
    if (w == QLatin1String("d240")) {
        PropertyInfo info;
        info.code = SDK::CrDeviceProperty_CreativeLook;
        info.dataType = SDK::CrDataType_UInt16Array;
        info.current = currentValue.toLongLong();
        info.readable = true;
        info.writable = !readOnly && !choices.isEmpty();
        for (const QString &c : choices)
            info.values.append(c.toLongLong());
        return info;
    }
    if (w == QLatin1String("d241")) {
        PropertyInfo info;
        info.code = SDK::CrDeviceProperty_Movie_File_Format;
        info.dataType = SDK::CrDataType_UInt16Array;
        info.current = currentValue.toLongLong();
        info.readable = true;
        info.writable = !readOnly && !choices.isEmpty();
        for (const QString &c : choices)
            info.values.append(c.toLongLong());
        return info;
    }
    if (w == QLatin1String("d242")) {
        PropertyInfo info;
        info.code = SDK::CrDeviceProperty_Movie_Recording_Setting;
        info.dataType = SDK::CrDataType_UInt16Array;
        info.current = currentValue.toLongLong();
        info.readable = true;
        info.writable = !readOnly && !choices.isEmpty();
        for (const QString &c : choices)
            info.values.append(c.toLongLong());
        return info;
    }
    if (w == QLatin1String("d235")) {
        PropertyInfo info;
        info.code = SDK::CrDeviceProperty_AudioRecording;
        info.dataType = SDK::CrDataType_UInt8Array;
        info.current = currentValue.toLongLong();
        info.readable = true;
        info.writable = !readOnly && !choices.isEmpty();
        for (const QString &c : choices)
            info.values.append(c.toLongLong());
        return info;
    }
    if (w == QLatin1String("batterylevel")) {
        const qint64 pct = parseBatteryPercent(currentValue);
        if (pct < 0)
            return std::nullopt;
        PropertyInfo info;
        info.code = SDK::CrDeviceProperty_BatteryRemain;
        info.dataType = SDK::CrDataType_Int16Range;
        info.current = pct;
        info.isRange = true;
        info.rangeMin = 0;
        info.rangeMax = 100;
        info.rangeStep = 1;
        info.readable = true;
        info.writable = false;
        return info;
    }
    if (w == QLatin1String("d217")) {
        PropertyInfo info;
        info.code = SDK::CrDeviceProperty_MediaSLOT1_Status;
        info.dataType = SDK::CrDataType_UInt16Array;
        info.current = (currentValue.trimmed() == QLatin1String("1")) ? SDK::CrSlotStatus_OK
                                                                      : SDK::CrSlotStatus_NoCard;
        info.readable = true;
        info.writable = false;
        return info;
    }
    if (w == QLatin1String("d249")) {
        const qint64 val = qRound64(currentValue.toDouble());
        if (val <= 0)
            return std::nullopt;
        PropertyInfo info;
        info.code = SDK::CrDeviceProperty_MediaSLOT1_RemainingNumber;
        info.dataType = SDK::CrDataType_UInt32Range;
        info.current = val;
        info.isRange = true;
        info.rangeMin = 0;
        info.rangeMax = 0x7FFFFFFF;
        info.rangeStep = 1;
        info.readable = true;
        info.writable = false;
        return info;
    }
    if (w == QLatin1String("d24a")) {
        const qint64 val = qRound64(currentValue.toDouble());
        if (val <= 0)
            return std::nullopt;
        PropertyInfo info;
        info.code = SDK::CrDeviceProperty_MediaSLOT1_RemainingTime;
        info.dataType = SDK::CrDataType_UInt32Range;
        info.current = val;
        info.isRange = true;
        info.rangeMin = 0;
        info.rangeMax = 0x7FFFFFFF;
        info.rangeStep = 1;
        info.readable = true;
        info.writable = false;
        return info;
    }
    if (w == QLatin1String("movie")) {
        PropertyInfo info;
        info.code = SDK::CrDeviceProperty_RecordingState;
        info.dataType = SDK::CrDataType_UInt16Range;
        const QString s = currentValue.trimmed().toLower();
        const bool rec = (s == QLatin1String("1") || s == QLatin1String("on") || s == QLatin1String("true"));
        info.current = rec ? SDK::CrMovie_Recording_State_Recording : SDK::CrMovie_Recording_State_Not_Recording;
        info.isRange = true;
        info.rangeMin = 0;
        info.rangeMax = 3;
        info.rangeStep = 1;
        info.readable = true;
        info.writable = false;
        return info;
    }
    return std::nullopt;
}

std::optional<QPair<QString, QString>> propertyToWidgetValue(quint32 code,
                                                             qint64 value,
                                                             const QStringList &availableWidgets,
                                                             const QStringList &widgetChoices)
{
    auto findWidget = [&](std::initializer_list<const char *> candidates) -> QString {
        for (const char *c : candidates) {
            for (const QString &w : availableWidgets) {
                if (w.compare(QLatin1String(c), Qt::CaseInsensitive) == 0)
                    return w;
            }
        }
        return {};
    };

    auto matchChoice = [&](qint64 (*parser)(const QString &)) -> std::optional<QString> {
        for (const QString &choice : widgetChoices) {
            if (parser(choice) == value)
                return choice;
        }
        return std::nullopt;
    };

    switch (code) {
    case SDK::CrDeviceProperty_FNumber: {
        const QString w = findWidget({"f-number", "aperture"});
        if (w.isEmpty())
            return std::nullopt;
        if (auto c = matchChoice(&parseFNumber))
            return qMakePair(w, *c);
        return qMakePair(w, QString::number(value / 100.0, 'g'));
    }
    case SDK::CrDeviceProperty_ShutterSpeed: {
        const QString w = findWidget({"d229", "shutterspeed"});
        if (w.isEmpty())
            return std::nullopt;
        if (w.compare(QLatin1String("d229"), Qt::CaseInsensitive) == 0)
            return qMakePair(w, QString::number(static_cast<quint32>(value)));
        if (auto c = matchChoice(&parseShutterSpeed))
            return qMakePair(w, *c);
        return qMakePair(w, codec::formatShutterSpeed(value));
    }
    case SDK::CrDeviceProperty_IsoSensitivity: {
        const QString w = findWidget({"iso"});
        if (w.isEmpty())
            return std::nullopt;
        if (auto c = matchChoice(&parseIso))
            return qMakePair(w, *c);
        return qMakePair(w, value == SDK::CrISO_AUTO ? QStringLiteral("Auto") : QString::number(value));
    }
    case SDK::CrDeviceProperty_ExposureBiasCompensation: {
        const QString w = findWidget({"exposurecompensation"});
        if (w.isEmpty())
            return std::nullopt;
        if (auto c = matchChoice(&parseExposureBias))
            return qMakePair(w, *c);
        return qMakePair(w, QString::number(value / 1000.0, 'f', 1));
    }
    case SDK::CrDeviceProperty_ExposureProgramMode: {
        const QString w = findWidget({"expprogram"});
        if (!w.isEmpty()) {
            if (auto c = matchChoice(&parseExposureProgram))
                return qMakePair(w, *c);
        }
        return std::nullopt;
    }
    case SDK::CrDeviceProperty_WhiteBalance: {
        const QString w = findWidget({"whitebalance"});
        if (!w.isEmpty()) {
            if (auto c = matchChoice(&parseWhiteBalance))
                return qMakePair(w, *c);
        }
        return std::nullopt;
    }
    case SDK::CrDeviceProperty_Colortemp: {
        const QString w = findWidget({"colortemperature", "colortemp"});
        if (!w.isEmpty())
            return qMakePair(w, QString::number(value));
        return std::nullopt;
    }
    case SDK::CrDeviceProperty_FocusMode: {
        const QString w = findWidget({"focusmode"});
        if (!w.isEmpty()) {
            if (auto c = matchChoice(&parseFocusMode))
                return qMakePair(w, *c);
        }
        return std::nullopt;
    }
    case SDK::CrDeviceProperty_FocusArea: {
        const QString w = findWidget({"afmethod", "focusarea"});
        if (!w.isEmpty()) {
            if (auto c = matchChoice(&parseFocusArea))
                return qMakePair(w, *c);
        }
        return std::nullopt;
    }
    case SDK::CrDeviceProperty_CreativeLook: {
        const QString w = findWidget({"creativestyle", "creativelook", "d240"});
        if (!w.isEmpty()) {
            if (w == QLatin1String("d240"))
                return qMakePair(w, QString::number(value));
            if (auto c = matchChoice(&parseCreativeStyle))
                return qMakePair(w, *c);
        }
        return std::nullopt;
    }
    case SDK::CrDeviceProperty_PictureProfile: {
        const QString w = findWidget({"pictureprofile", "d23f"});
        if (!w.isEmpty()) {
            if (w == QLatin1String("d23f"))
                return qMakePair(w, QString::number(value));
            if (auto c = matchChoice(&parsePictureProfile))
                return qMakePair(w, *c);
        }
        return std::nullopt;
    }
    case SDK::CrDeviceProperty_Movie_File_Format: {
        const QString w = findWidget({"d241"});
        if (!w.isEmpty())
            return qMakePair(w, QString::number(value));
        return std::nullopt;
    }
    case SDK::CrDeviceProperty_Movie_Recording_Setting: {
        const QString w = findWidget({"d242"});
        if (!w.isEmpty())
            return qMakePair(w, QString::number(value));
        return std::nullopt;
    }
    case SDK::CrDeviceProperty_AudioRecording: {
        const QString w = findWidget({"d235"});
        if (!w.isEmpty())
            return qMakePair(w, QString::number(value));
        return std::nullopt;
    }
    default:
        return std::nullopt;
    }
}

} // namespace kl::gphoto
