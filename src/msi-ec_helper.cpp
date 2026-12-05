/* Copyright (C) 2022  Jérôme Lécuyer, Dmitry Serov
 *
 * This file is part of MControlCenter.
 *
 * MControlCenter is free software: you can redistribute it and/or
 * modify it under the terms of the GNU General Public License as
 * published by the Free Software Foundation, either version 3 of
 * the License, or (at your option) any later version.
 *
 * MControlCenter is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License along
 * with MControlCenter. If not, see <https://www.gnu.org/licenses/>.
 */

#include "msi-ec_helper.h"
#include "helper/service.h"
#include "mainwindow.h"

#include <QDBusReply>
#include <QFile>
#include <functional>

enum class SysfsReadResult {
    Ok,
    Missing,
    PermissionOrIoError
};

static inline SysfsReadResult readSysfs(const QString &path, QString &out) {
    if (!QFile::exists(path))
        return SysfsReadResult::Missing;
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly))
        return SysfsReadResult::PermissionOrIoError;
    out = QString::fromUtf8(file.readAll()).trimmed();
    return SysfsReadResult::Ok;
}

static inline bool existsSysfs(const QString &path) {
    return QFile::exists(path);
}

const QString msi_ec_webcam = "/sys/devices/platform/msi-ec/webcam";
const QString msi_ec_webcam_block = "/sys/devices/platform/msi-ec/webcam_block";
const QString msi_ec_fn_key = "/sys/devices/platform/msi-ec/fn_key";
const QString msi_ec_win_key = "/sys/devices/platform/msi-ec/win_key";
const QString msi_ec_cooler_boost = "/sys/devices/platform/msi-ec/cooler_boost";
const QString msi_ec_shift_mode = "/sys/devices/platform/msi-ec/shift_mode";
const QString msi_ec_available_shift_modes = "/sys/devices/platform/msi-ec/available_shift_modes";
const QString msi_ec_super_battery = "/sys/devices/platform/msi-ec/super_battery";
const QString msi_ec_fan_mode = "/sys/devices/platform/msi-ec/fan_mode";
const QString msi_ec_available_fan_modes = "/sys/devices/platform/msi-ec/available_fan_modes";
const QString msi_ec_fw_version = "/sys/devices/platform/msi-ec/fw_version";
const QString msi_ec_fw_release_date = "/sys/devices/platform/msi-ec/fw_release_date";
const QString msi_ec_cpu_realtime_temperature = "/sys/devices/platform/msi-ec/cpu/realtime_temperature";
const QString msi_ec_cpu_realtime_fan_speed = "/sys/devices/platform/msi-ec/cpu/realtime_fan_speed";
const QString msi_ec_cpu_basic_fan_speed = "/sys/devices/platform/msi-ec/cpu/basic_fan_speed";
const QString msi_ec_gpu_realtime_temperature = "/sys/devices/platform/msi-ec/gpu/realtime_temperature";
const QString msi_ec_gpu_realtime_fan_speed = "/sys/devices/platform/msi-ec/gpu/realtime_fan_speed";
const QString msi_ec_bat1_start_threshold = "/sys/class/power_supply/BAT1/charge_control_start_threshold";
const QString msi_ec_bat1_end_threshold = "/sys/class/power_supply/BAT1/charge_control_end_threshold";
const QString msi_ec_bat1_capacity = "/sys/class/power_supply/BAT1/capacity";
const QString msi_ec_bat1_status = "/sys/class/power_supply/BAT1/status";
const QString msi_ec_kbd_backlight_brightness = "/sys/class/leds/msiacpi::kbd_backlight/brightness";

MsiEcHelper::MsiEcHelper() {
    if (!QDBusConnection::systemBus().isConnected()) {
        fprintf(stderr, "Cannot connect to the D-Bus system bus");
        return;
    }
    iface = new QDBusInterface(SERVICE_NAME, "/msi_ec", INTERFACE_NAME_MSI_EC, QDBusConnection::systemBus());
}

template <typename T, typename Parser>
static inline T readSysfsOrFallback(const QString &path, T missingDefault, Parser parse, const std::function<T()> &fallback) {
    QString val;
    switch (readSysfs(path, val)) {
        case SysfsReadResult::Ok: return parse(val);
        case SysfsReadResult::Missing: return missingDefault;
        case SysfsReadResult::PermissionOrIoError: return fallback();
    }
    return missingDefault;
}

bool MsiEcHelper::isMsiEcModuleLoaded() {
    return existsSysfs(msi_ec_fw_version);
}

//////////////// webcam ////////////////

bool MsiEcHelper::hasWebcam() const {
    return existsSysfs(msi_ec_webcam);
}

bool MsiEcHelper::getWebcam() const {
    return readSysfsOrFallback<bool>(
        msi_ec_webcam, false,
        [](const QString &v) { return v == "on"; },
        [this]() { return getValue<bool>("getWebcam", false); });
}

void MsiEcHelper::setWebcam(bool enabled) const {
    setValue<bool>("setWebcam", enabled);
}

//////////////// webcam_block ////////////////

bool MsiEcHelper::hasWebcamBlock() const {
    return existsSysfs(msi_ec_webcam_block);
}

bool MsiEcHelper::getWebcamBlock() const {
    return readSysfsOrFallback<bool>(
        msi_ec_webcam_block, false,
        [](const QString &v) { return v == "on"; },
        [this]() { return getValue<bool>("getWebcamBlock", false); });
}

void MsiEcHelper::setWebcamBlock(bool enabled) const {
    setValue<bool>("setWebcamBlock", enabled);
}

//////////////// fn_win_swap ////////////////

bool MsiEcHelper::hasFnWinSwap() const {
    return existsSysfs(msi_ec_fn_key);
}

bool MsiEcHelper::getFnWinSwap() const {
    return readSysfsOrFallback<bool>(
        msi_ec_fn_key, false,
        [](const QString &v) { return v == "left"; },
        [this]() { return getValue<bool>("getFnWinSwap", false); });
}

void MsiEcHelper::setFnWinSwap(bool swap) const {
    setValue<bool>("setFnWinSwap", swap);
}

//////////////// cooler_boost ////////////////

bool MsiEcHelper::hasCoolerBoost() const {
    return existsSysfs(msi_ec_cooler_boost);
}

bool MsiEcHelper::getCoolerBoost() const {
    return readSysfsOrFallback<bool>(
        msi_ec_cooler_boost, false,
        [](const QString &v) { return v == "on"; },
        [this]() { return getValue<bool>("getCoolerBoost", false); });
}

void MsiEcHelper::setCoolerBoost(bool enable) const {
    setValue<bool>("setCoolerBoost", enable);
}

//////////////// shift_mode ////////////////

bool MsiEcHelper::hasShiftMode() const {
    return existsSysfs(msi_ec_shift_mode);
}

QList<shift_mode> MsiEcHelper::getAvailableShiftModes() const {
    if (!cachedAvailableShiftModes.isEmpty())
        return cachedAvailableShiftModes;

    QString val = readSysfsOrFallback<QString>(
        msi_ec_available_shift_modes, "",
        [](const QString &v) { return v; },
        [this]() { return getValue<QString>("getAvailableShiftModes", ""); });

    QList<shift_mode> shiftModes;
    for (const QString &mode : val.split("\n", Qt::SkipEmptyParts)) {
        if (mode == "eco")
            shiftModes.append(shift_mode::eco_mode);
        else if (mode == "comfort")
            shiftModes.append(shift_mode::comfort_mode);
        else if (mode == "sport")
            shiftModes.append(shift_mode::sport_mode);
        else if (mode == "turbo")
            shiftModes.append(shift_mode::turbo_mode);
    }
    cachedAvailableShiftModes = shiftModes;
    return shiftModes;
}

shift_mode MsiEcHelper::getShiftMode() const {
    QString mode = readSysfsOrFallback<QString>(
        msi_ec_shift_mode, "",
        [](const QString &v) { return v; },
        [this]() { return getValue<QString>("getShiftMode", ""); });
    if (mode == "eco")
        return shift_mode::eco_mode;
    if (mode == "comfort")
        return shift_mode::comfort_mode;
    if (mode == "sport")
        return shift_mode::sport_mode;
    if (mode == "turbo")
        return shift_mode::turbo_mode;
    return shift_mode::unknown_mode;
}

void MsiEcHelper::setShiftMode(shift_mode mode) const {
    QString modeStr;
    switch (mode) {
        case shift_mode::eco_mode: modeStr = "eco"; break;
        case shift_mode::comfort_mode: modeStr = "comfort"; break;
        case shift_mode::sport_mode: modeStr = "sport"; break;
        case shift_mode::turbo_mode: modeStr = "turbo"; break;
        case shift_mode::unknown_mode: return;
    }
    setValue<QString>("setShiftMode", modeStr);
}

//////////////// super_battery ////////////////

bool MsiEcHelper::hasSuperBattery() const {
    return existsSysfs(msi_ec_super_battery);
}

bool MsiEcHelper::getSuperBattery() const {
    return readSysfsOrFallback<bool>(
        msi_ec_super_battery, false,
        [](const QString &v) { return v == "on"; },
        [this]() { return getValue<bool>("getSuperBattery", false); });
}

void MsiEcHelper::setSuperBattery(bool enable) const {
    setValue<bool>("setSuperBattery", enable);
}

//////////////// fan_mode ////////////////

bool MsiEcHelper::hasFanMode() const {
    return existsSysfs(msi_ec_fan_mode);
}

QList<fan_mode> MsiEcHelper::getAvailableFanModes() const {
    if (!cachedAvailableFanModes.isEmpty())
        return cachedAvailableFanModes;

    QString val = readSysfsOrFallback<QString>(
        msi_ec_available_fan_modes, "",
        [](const QString &v) { return v; },
        [this]() { return getValue<QString>("getAvailableFanModes", ""); });

    QList<fan_mode> fanModes;
    for (const QString &mode : val.split("\n", Qt::SkipEmptyParts)) {
        if (mode == "auto")
            fanModes.append(fan_mode::auto_fan_mode);
        else if (mode == "silent")
            fanModes.append(fan_mode::silent_fan_mode);
        else if (mode == "basic")
            fanModes.append(fan_mode::basic_fan_mode);
        else if (mode == "advanced")
            fanModes.append(fan_mode::advanced_fan_mode);
    }
    cachedAvailableFanModes = fanModes;
    return fanModes;
}

fan_mode MsiEcHelper::getFanMode() const {
    QString mode = readSysfsOrFallback<QString>(
        msi_ec_fan_mode, "",
        [](const QString &v) { return v; },
        [this]() { return getValue<QString>("getFanMode", ""); });
    if (mode == "auto")
        return fan_mode::auto_fan_mode;
    if (mode == "silent")
        return fan_mode::silent_fan_mode;
    if (mode == "basic")
        return fan_mode::basic_fan_mode;
    if (mode == "advanced")
        return fan_mode::advanced_fan_mode;
    return fan_mode::unknown_fan_mode;
}

void MsiEcHelper::setFanMode(fan_mode mode) const {
    QString modeStr;
    switch (mode) {
        case fan_mode::auto_fan_mode: modeStr = "auto"; break;
        case fan_mode::silent_fan_mode: modeStr = "silent"; break;
        case fan_mode::basic_fan_mode: modeStr = "basic"; break;
        case fan_mode::advanced_fan_mode: modeStr = "advanced"; break;
        default: return;
    }
    setValue<QString>("setFanMode", modeStr);
}

//////////////// fw_version ////////////////

QString MsiEcHelper::getFWVersion() const {
    if (!cachedFWVersion.isEmpty())
        return cachedFWVersion;

    cachedFWVersion = readSysfsOrFallback<QString>(
        msi_ec_fw_version, "",
        [](const QString &v) { return v; },
        [this]() { return getValue<QString>("getFWVersion", ""); });
    return cachedFWVersion;
}

//////////////// fw_release_date ////////////////

QString MsiEcHelper::getFWReleaseDate() const {
    if (!cachedFWReleaseDate.isEmpty())
        return cachedFWReleaseDate;

    cachedFWReleaseDate = readSysfsOrFallback<QString>(
        msi_ec_fw_release_date, "",
        [](const QString &v) { return v; },
        [this]() { return getValue<QString>("getFWReleaseDate", ""); });
    return cachedFWReleaseDate;
}

//////////////// CPU ////////////////

bool MsiEcHelper::hasCPURealtimeTemperature() const {
    return existsSysfs(msi_ec_cpu_realtime_temperature);
}

int MsiEcHelper::getCPURealtimeTemperature() const {
    return readSysfsOrFallback<int>(
        msi_ec_cpu_realtime_temperature, -1,
        [](const QString &v) { return v.toInt(); },
        [this]() { return getValue<int>("getCPURealtimeTemperature", -1); });
}

bool MsiEcHelper::hasCPURealtimeFanSpeed() const {
    return existsSysfs(msi_ec_cpu_realtime_fan_speed);
}

int MsiEcHelper::getCPURealtimeFanSpeed() const {
    return readSysfsOrFallback<int>(
        msi_ec_cpu_realtime_fan_speed, -1,
        [](const QString &v) { return v.toInt(); },
        [this]() { return getValue<int>("getCPURealtimeFanSpeed", -1); });
}

bool MsiEcHelper::hasCPUBasicFanSpeed() const {
    return existsSysfs(msi_ec_cpu_basic_fan_speed);
}

int MsiEcHelper::getCPUBasicFanSpeed() const {
    return readSysfsOrFallback<int>(
        msi_ec_cpu_basic_fan_speed, -1,
        [](const QString &v) { return v.toInt(); },
        [this]() { return getValue<int>("getCPUBasicFanSpeed", -1); });
}

void MsiEcHelper::setCPUBasicFanSpeed(int value) const {
    setValue<int>("setCPUBasicFanSpeed", value);
}

//////////////// GPU ////////////////

bool MsiEcHelper::hasGPURealtimeTemperature() const {
    return existsSysfs(msi_ec_gpu_realtime_temperature);
}

std::optional<int> MsiEcHelper::getGPURealtimeTemperature() const {
    return readSysfsOrFallback<std::optional<int>>(
        msi_ec_gpu_realtime_temperature, std::nullopt,
        [](const QString &v) { return std::optional<int>(v.toInt()); },
        [this]() { return getOptionalValue<int>("getGPURealtimeTemperature"); });
}

bool MsiEcHelper::hasGPURealtimeFanSpeed() const {
    return existsSysfs(msi_ec_gpu_realtime_fan_speed);
}

std::optional<int> MsiEcHelper::getGPURealtimeFanSpeed() const {
    return readSysfsOrFallback<std::optional<int>>(
        msi_ec_gpu_realtime_fan_speed, std::nullopt,
        [](const QString &v) { return std::optional<int>(v.toInt()); },
        [this]() { return getOptionalValue<int>("getGPURealtimeFanSpeed"); });
}

//////////////// Charge control ////////////////

bool MsiEcHelper::hasBatteryStartThreshold() const {
    return existsSysfs(msi_ec_bat1_start_threshold);
}

int MsiEcHelper::getBatteryStartThreshold() const {
    return readSysfsOrFallback<int>(
        msi_ec_bat1_start_threshold, -1,
        [](const QString &v) { return v.toInt(); },
        [this]() { return getValue<int>("getBatteryStartThreshold", -1); });
}

void MsiEcHelper::setBatteryStartThreshold(int value) const {
    setValue<int>("setBatteryStartThreshold", value);
}

bool MsiEcHelper::hasBatteryEndThreshold() const {
    return existsSysfs(msi_ec_bat1_end_threshold);
}

int MsiEcHelper::getBatteryEndThreshold() const {
    return readSysfsOrFallback<int>(
        msi_ec_bat1_end_threshold, -1,
        [](const QString &v) { return v.toInt(); },
        [this]() { return getValue<int>("getBatteryEndThreshold", -1); });
}

void MsiEcHelper::setBatteryEndThreshold(int value) const {
    setValue<int>("setBatteryEndThreshold", value);
}

bool MsiEcHelper::hasBatteryCapacity() const {
    return existsSysfs(msi_ec_bat1_capacity);
}

int MsiEcHelper::getBatteryCapacity() const {
    return readSysfsOrFallback<int>(
        msi_ec_bat1_capacity, -1,
        [](const QString &v) { return v.toInt(); },
        [this]() { return getValue<int>("getBatteryCapacity", -1); });
}

bool MsiEcHelper::hasBatteryStatus() const {
    return existsSysfs(msi_ec_bat1_status);
}

QString MsiEcHelper::getBatteryStatus() const {
    return readSysfsOrFallback<QString>(
        msi_ec_bat1_status, "",
        [](const QString &v) { return v; },
        [this]() { return getValue<QString>("getBatteryStatus", ""); });
}

//////////////// Keyboard Backlight ////////////////

bool MsiEcHelper::hasKeyboardBacklightBrightness() const {
    return existsSysfs(msi_ec_kbd_backlight_brightness);
}

int MsiEcHelper::getKeyboardBacklightBrightness() const {
    return readSysfsOrFallback<int>(
        msi_ec_kbd_backlight_brightness, -1,
        [](const QString &v) { return v.toInt(); },
        [this]() { return getValue<int>("getKeyboardBacklightBrightness", -1); });
}

void MsiEcHelper::setKeyboardBacklightBrightness(int value) const {
    setValue<int>("setKeyboardBacklightBrightness", value);
}

////////////////////////////////

void MsiEcHelper::printError(QDBusError const &error) const {
    if (error.isValid())
        fprintf(stderr, "Call failed: %s\n", qPrintable(error.message()));
}

template <typename T>
inline std::optional<T> MsiEcHelper::getOptionalValue(QString method) const {
    if (QDBusReply<T> reply = iface->call(method); reply.isValid())
        return reply.value();
    printError(iface->lastError());
    return std::nullopt;
}

template <typename T>
inline T MsiEcHelper::getValue(QString method, T defaultValue) const {
    return getOptionalValue<T>(method).value_or(defaultValue);
}

template <typename T>
void MsiEcHelper::setValue(QString method, T value) const {
    iface->asyncCall(method, value);
}
