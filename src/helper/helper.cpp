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

#include "helper.h"
#include "msi-ec.h"
#include "readwrite.h"
#include <QCoreApplication>
#include <QDBusConnection>
#include <QDBusError>
#include <QDir>
#include <QFile>
#include <QProcess>
#include <QTimer>

ReadWrite rw;

void Helper::quit() const {
    QTimer::singleShot(0, QCoreApplication::instance(), &QCoreApplication::quit);
}

QByteArray Helper::getData() const {
    return rw.readFromFile();
}

QByteArray Helper::getEssentialData() const {
    return rw.readEssentialData();
}

int Helper::getFanSpeed(const int &address) const {
    return rw.getFanSpeed(address);
}

void Helper::putValue(const int &address, const int &value) const {
    if (value >= 0 && value <= 255)
        rw.writeToFile(address, value);
    else
        fprintf(stderr, "tried to input invalid value. Address: %d, value: %d\n", address, value);
}

bool Helper::isEcSysModuleLoaded() const {
    if (rw.isEcSys()) {
        QFile wsFile("/sys/module/ec_sys/parameters/write_support");
        if (wsFile.exists()) {
            if (wsFile.open(QIODevice::ReadWrite)) {
                QByteArray val = wsFile.readAll().trimmed();
                if (val == "N" || val == "0") {
                    wsFile.seek(0);
                    wsFile.write("Y\n");
                    wsFile.flush();
                }
                wsFile.close();
            }
        }
        return true;
    }
    if (rw.isAcpiEc()) {
        fprintf(stderr, "%s\n", qPrintable("The acpi_ec kernel module is loaded"));
        return true;
    }
    fprintf(stderr, "%s\n", qPrintable("The ec_sys kernel module is not loaded"));
    return false;
}

bool Helper::loadEcSysModule() const {
    fprintf(stderr, "%s\n", qPrintable("Trying to load the ec_sys kernel module"));
    auto *process = new QProcess();
    process->start("sh", QStringList() << "-c" << "/usr/sbin/modprobe ec_sys write_support=1 2>&1");
    process->waitForFinished(1000);
    if (QByteArray output = process->readAllStandardOutput(); output != "")
        fprintf(stderr, "%s", qPrintable(output));
    QFile wsFile("/sys/module/ec_sys/parameters/write_support");
    if (wsFile.exists()) {
        if (wsFile.open(QIODevice::ReadWrite)) {
            QByteArray val = wsFile.readAll().trimmed();
            if (val == "N" || val == "0") {
                wsFile.seek(0);
                wsFile.write("Y\n");
                wsFile.flush();
            }
            wsFile.close();
        }
    }
    if (isEcSysModuleLoaded())
        return true;
    return false;
}

static void setupMuteLed() {
    for (const QString &type : { "speaker", "mic" }) {
        QDir dir(QString("/sys/class/sound/ctl-led/%1").arg(type));
        if (!dir.exists())
            continue;

        const QString controlName = (type == "speaker") ? "Master Playback Switch" : "Capture Switch";
        const QStringList cards = dir.entryList(QStringList() << "card*", QDir::Dirs);
        for (const QString &card : cards) {
            QString listPath = dir.filePath(card + "/list");
            QFile listFile(listPath);
            if (listFile.open(QIODevice::ReadOnly)) {
                QByteArray content = listFile.readAll().trimmed();
                listFile.close();
                if (!content.isEmpty())
                    continue;
            }

            QString attachPath = dir.filePath(card + "/attach");
            QFile attachFile(attachPath);
            if (attachFile.open(QIODevice::WriteOnly)) {
                attachFile.write(controlName.toUtf8() + "\n");
                attachFile.close();
                fprintf(stderr, "MControlCenter Helper: Attached %s to %s\n", qPrintable(controlName), qPrintable(attachPath));
            }
        }
    }
}

void Helper::attachMuteLed() const {
    setupMuteLed();
}

int main(int argc, char *argv[]) {
    QCoreApplication a(argc, argv);

    setupMuteLed();

    QObject obj;
    auto *helper = new Helper(&obj);
    QObject::connect(&a, &QCoreApplication::aboutToQuit, helper, &Helper::aboutToQuit);
    helper->setProperty("value", "initial value");
    QDBusConnection::systemBus().registerObject("/", &obj);

    QObject objMsiEc;
    auto *helperMsiEc = new MsiEc(&objMsiEc);
    QDBusConnection::systemBus().registerObject("/msi_ec", &objMsiEc);

    if (!QDBusConnection::systemBus().registerService(SERVICE_NAME)) {
        fprintf(stderr, "%s\n", qPrintable(QDBusConnection::systemBus().lastError().message()));
        exit(1);
    }

    return QCoreApplication::exec();
}
