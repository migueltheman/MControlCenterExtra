/* Copyright (C) 2022  Dmitry Serov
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

#include "readwrite.h"
#include <fstream>
#include <fcntl.h>
#include <unistd.h>

#include <QFile>

const QString acpi_ec_file = "/dev/ec";
const QString ec_sys_file = "/sys/kernel/debug/ec/ec0/io";
QString ioFile = ec_sys_file;

ReadWrite::ReadWrite() = default;

QByteArray ReadWrite::readFromFile() const {
    if (QFile file(ioFile); file.open(QIODevice::ReadOnly))
        return file.readAll();
    return {};
}

QByteArray ReadWrite::readEssentialData() const {
    QByteArray result(256, 0);
    int fd = ::open(ioFile.toUtf8().constData(), O_RDONLY);
    if (fd < 0)
        return {};

    // Read only the EC registers needed when msi-ec is active to avoid 4.7s full-EC dumps
    struct Range {
        off_t offset;
        size_t len;
    };
    static constexpr Range ranges[] = {
        {0x2C, 1},               // keyboard backlight mode
        {0x6A, 0x90 - 0x6A + 1}, // fan1 & fan2 temp/speed curves
        {0x98, 1},               // cooler boost
        {0xBF, 1},               // USB Power Share
        {0xC9, 5},               // fan1/fan2 speed probes (0xC9..0xCD)
        {0xD3, 5},               // kbd backlight / fan mode / battery threshold (0xD3..0xD7)
        {0xE8, 1},               // Fn/Super swap
        {0xEF, 1},               // battery threshold (0xEF)
        {0xF3, 2},               // kbd backlight / fan mode (0xF3..0xF4)
    };
    for (const auto &r : ranges) {
        ssize_t n = ::pread(fd, result.data() + r.offset, r.len, r.offset);
        (void) n;
    }
    ::close(fd);
    return result;
}

int ReadWrite::getFanSpeed(const int address) const {
    if (address <= 0)
        return 0;
    int fd = ::open(ioFile.toUtf8().constData(), O_RDONLY);
    if (fd >= 0) {
        unsigned char data[2] = {0, 0};
        ssize_t n = ::pread(fd, data, 2, address - 1);
        ::close(fd);
        if (n == 2) {
            int value0 = data[1];
            int value1 = data[0];
            int value = (value1 << 8) | value0;
            if (value > 0)
                return 480000 / value;
        }
    }
    return 0;
}

void ReadWrite::writeToFile(const int pos, BYTE value) const {
    std::ofstream file(ioFile.toStdString(), std::ios::in | std::ios::out | std::ios::binary);
    if (file.is_open()) {
        file.seekp(pos);
        file << value;
    }
}

bool ReadWrite::isAcpiEc() const {
    if (QFile::exists(acpi_ec_file)) {
        ioFile = acpi_ec_file;
        return true;
    }
    return false;
}

bool ReadWrite::isEcSys() const {
    if (QFile::exists(ec_sys_file)) {
        ioFile = ec_sys_file;
        return true;
    }
    return false;
}
