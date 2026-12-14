#pragma once

#include "core/PropertyInfo.h"

#include <QPair>
#include <QString>
#include <QStringList>
#include <optional>

namespace kl::gphoto {

// Maps a libgphoto2 Sony PTP2 widget name + current value + choices to a KamLynk PropertyInfo.
// Returns std::nullopt if the widget has no KamLynk equivalent.
std::optional<PropertyInfo> widgetToPropertyInfo(const QString &widgetName,
                                                 const QString &currentValue,
                                                 const QStringList &choices,
                                                 bool readOnly);

// Converts a KamLynk PropertyInfo value (from UI / CameraController) back into the
// libgphoto2 widget name and string value to set on the camera.
// `availableWidgets` is used to pick the matching widget name (e.g. "f-number" vs "aperture").
std::optional<QPair<QString, QString>> propertyToWidgetValue(quint32 code,
                                                             qint64 value,
                                                             const QStringList &availableWidgets,
                                                             const QStringList &widgetChoices);

// Parsing helpers exposed for unit testing.
qint64 parseFNumber(const QString &text);
qint64 parseShutterSpeed(const QString &text);
qint64 parseIso(const QString &text);
qint64 parseExposureBias(const QString &text);
qint64 parseBatteryPercent(const QString &text);

} // namespace kl::gphoto
