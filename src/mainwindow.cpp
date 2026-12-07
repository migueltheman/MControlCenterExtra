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

#include "mainwindow.h"
#include "./ui_mainwindow.h"
#include "helper.h"
#include "operate.h"
#include "settings.h"
#include <QFile>
#include <QTimer>
#include <QMessageBox>

static inline QString readSysfsDirect(const QString &path) {
    if (QFile file(path); file.open(QIODevice::ReadOnly))
        return QString::fromUtf8(file.readAll()).trimmed();
    return QString();
}

void TelemetryWorker::poll(quint64 generation, bool pollKeyboardBrightness, bool hasEcSys) {
    TelemetrySnapshot snap;
    snap.generation = generation;
    snap.ecSysLoaded = hasEcSys;
    snap.msiEcLoaded = QFile::exists("/sys/devices/platform/msi-ec/fw_version");

    if (snap.msiEcLoaded) {
        if (QString cap = readSysfsDirect("/sys/class/power_supply/BAT1/capacity"); !cap.isEmpty())
            snap.batteryCharge = cap.toInt();

        if (QString thr = readSysfsDirect("/sys/class/power_supply/BAT1/charge_control_end_threshold"); !thr.isEmpty())
            snap.batteryThreshold = thr.toInt();

        QString status = readSysfsDirect("/sys/class/power_supply/BAT1/status");
        if (status == "Charging")
            snap.chargingStatus = charging_state::battery_charging;
        else if (status == "Discharging")
            snap.chargingStatus = charging_state::battery_discharging;
        else if (status == "Not charging")
            snap.chargingStatus = charging_state::battery_not_charging;
        else if (status == "Full")
            snap.chargingStatus = charging_state::battery_fully_charged;

        if (QString cpuTemp = readSysfsDirect("/sys/devices/platform/msi-ec/cpu/realtime_temperature"); !cpuTemp.isEmpty())
            snap.cpuTemp = cpuTemp.toInt();

        if (QFile::exists("/sys/devices/platform/msi-ec/gpu/realtime_temperature")) {
            if (QString gpuTemp = readSysfsDirect("/sys/devices/platform/msi-ec/gpu/realtime_temperature"); !gpuTemp.isEmpty())
                snap.gpuTemp = gpuTemp.toInt();
        }

        QString fanModeStr = readSysfsDirect("/sys/devices/platform/msi-ec/fan_mode");
        if (fanModeStr == "auto")
            snap.fanMode = fan_mode::auto_fan_mode;
        else if (fanModeStr == "silent")
            snap.fanMode = fan_mode::silent_fan_mode;
        else if (fanModeStr == "basic")
            snap.fanMode = fan_mode::basic_fan_mode;
        else if (fanModeStr == "advanced")
            snap.fanMode = fan_mode::advanced_fan_mode;

        if (QFile::exists("/sys/devices/platform/msi-ec/gpu/realtime_fan_speed")) {
            if (QString gpuFan = readSysfsDirect("/sys/devices/platform/msi-ec/gpu/realtime_fan_speed"); !gpuFan.isEmpty())
                snap.fan2Speed = gpuFan.toInt();
        }

        if (pollKeyboardBrightness && QFile::exists("/sys/class/leds/msiacpi::kbd_backlight/brightness")) {
            if (QString kb = readSysfsDirect("/sys/class/leds/msiacpi::kbd_backlight/brightness"); !kb.isEmpty())
                snap.keyboardBrightness = kb.toInt();
        }

        if (QFile::exists("/sys/devices/platform/msi-ec/webcam"))
            snap.webCamState = (readSysfsDirect("/sys/devices/platform/msi-ec/webcam") == "on");

        if (QFile::exists("/sys/devices/platform/msi-ec/cooler_boost"))
            snap.coolerBoostState = (readSysfsDirect("/sys/devices/platform/msi-ec/cooler_boost") == "on");
    }

    snap.valid = true;
    emit snapshotReady(snap);
}

Operate operate;
PowerMonitor powerMonitor;

bool isActive = false;
bool isUpdateDataError = false;

QTimer *realtimeUpdateTimer = new QTimer;

MainWindow::MainWindow(QWidget *parent)
        : QMainWindow(parent), ui(new Ui::MainWindow) {
    ui->setupUi(this);

    connect(ui->advancedFanControlCheckBox, &QCheckBox::toggled, this, &MainWindow::setFanModeAdvanced);

    connect(ui->fan1Speed1Slider, &QSlider::valueChanged, this, [this]() {
        ui->fan1Speed1Label->setText(QString("%1%").arg(ui->fan1Speed1Slider->value()));
        checkFanSettingsChanged();
    });
    connect(ui->fan1Speed2Slider, &QSlider::valueChanged, this, [this]() {
        ui->fan1Speed2Label->setText(QString("%1%").arg(ui->fan1Speed2Slider->value()));
        checkFanSettingsChanged();
    });
    connect(ui->fan1Speed3Slider, &QSlider::valueChanged, this, [this]() {
        ui->fan1Speed3Label->setText(QString("%1%").arg(ui->fan1Speed3Slider->value()));
        checkFanSettingsChanged();
    });
    connect(ui->fan1Speed4Slider, &QSlider::valueChanged, this, [this]() {
        ui->fan1Speed4Label->setText(QString("%1%").arg(ui->fan1Speed4Slider->value()));
        checkFanSettingsChanged();
    });
    connect(ui->fan1Speed5Slider, &QSlider::valueChanged, this, [this]() {
        ui->fan1Speed5Label->setText(QString("%1%").arg(ui->fan1Speed5Slider->value()));
        checkFanSettingsChanged();
    });
    connect(ui->fan1Speed6Slider, &QSlider::valueChanged, this, [this]() {
        ui->fan1Speed6Label->setText(QString("%1%").arg(ui->fan1Speed6Slider->value()));
        checkFanSettingsChanged();
    });
    connect(ui->fan1Speed7Slider, &QSlider::valueChanged, this, [this]() {
        ui->fan1Speed7Label->setText(QString("%1%").arg(ui->fan1Speed7Slider->value()));
        checkFanSettingsChanged();
    });

    connect(ui->fan1Speed2TempSpinBox, &QSpinBox::textChanged, this, [this]() {
        ui->fan1Speed1TempLabel->setText(QString("< %1 °C").arg(ui->fan1Speed2TempSpinBox->value()));
        checkFanSettingsChanged();
    });
    connect(ui->fan1Speed3TempSpinBox, &QSpinBox::textChanged, this, [this]() {
        checkFanSettingsChanged();
    });
    connect(ui->fan1Speed4TempSpinBox, &QSpinBox::textChanged, this, [this]() {
        checkFanSettingsChanged();
    });
    connect(ui->fan1Speed5TempSpinBox, &QSpinBox::textChanged, this, [this]() {
        checkFanSettingsChanged();
    });
    connect(ui->fan1Speed6TempSpinBox, &QSpinBox::textChanged, this, [this]() {
        checkFanSettingsChanged();
    });
    connect(ui->fan1Speed7TempSpinBox, &QSpinBox::textChanged, this, [this]() {
        checkFanSettingsChanged();
    });

    connect(ui->fan2Speed1Slider, &QSlider::valueChanged, this, [this]() {
        ui->fan2Speed1Label->setText(QString("%1%").arg(ui->fan2Speed1Slider->value()));
        checkFanSettingsChanged();
    });
    connect(ui->fan2Speed2Slider, &QSlider::valueChanged, this, [this]() {
        ui->fan2Speed2Label->setText(QString("%1%").arg(ui->fan2Speed2Slider->value()));
        checkFanSettingsChanged();
    });
    connect(ui->fan2Speed3Slider, &QSlider::valueChanged, this, [this]() {
        ui->fan2Speed3Label->setText(QString("%1%").arg(ui->fan2Speed3Slider->value()));
        checkFanSettingsChanged();
    });
    connect(ui->fan2Speed4Slider, &QSlider::valueChanged, this, [this]() {
        ui->fan2Speed4Label->setText(QString("%1%").arg(ui->fan2Speed4Slider->value()));
        checkFanSettingsChanged();
    });
    connect(ui->fan2Speed5Slider, &QSlider::valueChanged, this, [this]() {
        ui->fan2Speed5Label->setText(QString("%1%").arg(ui->fan2Speed5Slider->value()));
        checkFanSettingsChanged();
    });
    connect(ui->fan2Speed6Slider, &QSlider::valueChanged, this, [this]() {
        ui->fan2Speed6Label->setText(QString("%1%").arg(ui->fan2Speed6Slider->value()));
        checkFanSettingsChanged();
    });
    connect(ui->fan2Speed7Slider, &QSlider::valueChanged, this, [this]() {
        ui->fan2Speed7Label->setText(QString("%1%").arg(ui->fan2Speed7Slider->value()));
        checkFanSettingsChanged();
    });

    connect(ui->fan2Speed2TempSpinBox, &QSpinBox::textChanged, this, [this]() {
        ui->fan2Speed1TempLabel->setText(QString("< %1 °C").arg(ui->fan2Speed2TempSpinBox->value()));
        checkFanSettingsChanged();
    });
    connect(ui->fan2Speed3TempSpinBox, &QSpinBox::textChanged, this, [this]() {
        checkFanSettingsChanged();
    });
    connect(ui->fan2Speed4TempSpinBox, &QSpinBox::textChanged, this, [this]() {
        checkFanSettingsChanged();
    });
    connect(ui->fan2Speed5TempSpinBox, &QSpinBox::textChanged, this, [this]() {
        checkFanSettingsChanged();
    });
    connect(ui->fan2Speed6TempSpinBox, &QSpinBox::textChanged, this, [this]() {
        checkFanSettingsChanged();
    });
    connect(ui->fan2Speed7TempSpinBox, &QSpinBox::textChanged, this, [this]() {
        checkFanSettingsChanged();
    });

    connect(ui->fanSpeedResetButton, &QPushButton::clicked, this, &MainWindow::updateFanSpeedSettings);
    connect(ui->fanSpeedApplyButton, &QPushButton::clicked, this, &MainWindow::setFanSpeedSettings);
    connect(&powerMonitor, &PowerMonitor::currentChargerState, this, &MainWindow::on_ChargerStateChange);
    connect(&powerMonitor, &PowerMonitor::currentPowerProfile, this, &MainWindow::on_PowerProfileChange);

    connect(qApp, &QGuiApplication::saveStateRequest, this, &MainWindow::saveStateRequest);

    MainWindow::setWindowIcon(QIcon(":/images/AppIcon"));
    Settings s;
    if (s.isValueExist("MainWindow/Width") && s.isValueExist("MainWindow/Height"))
        MainWindow::resize(s.getValue("MainWindow/Width").toInt(), s.getValue("MainWindow/Height").toInt());

    createTrayIcon();

    ui->tabWidget->tabBar()->setExpanding(true);
    // Disable debug tab
    ui->tabWidget->setTabVisible(5, false);
    setTabsEnabled(false);

    if (!operate.isMsiEcLoaded()) {
        QMessageBox::critical(nullptr, this->windowTitle(), tr("The msi-ec module is not loaded/installed.\n"
                                                               "Check the <About> page for more info."));
    }

    ecSysLoadedCache = operate.isEcSysModuleLoaded();
    if (!ecSysLoadedCache) {
        ecSysLoadedCache = operate.loadEcSysModule();
        if (!ecSysLoadedCache)
            QMessageBox::critical(nullptr, this->windowTitle(), tr("The ec_sys module couldn't be detected, it might be required to control the fans."));
    }

    operate.attachMuteLed();

    qRegisterMetaType<TelemetrySnapshot>("TelemetrySnapshot");
    telemetryWorker = new TelemetryWorker;
    telemetryWorker->moveToThread(&telemetryThread);
    connect(&telemetryThread, &QThread::finished, telemetryWorker, &QObject::deleteLater);
    connect(telemetryWorker, &TelemetryWorker::snapshotReady, this, &MainWindow::onTelemetryReady);
    telemetryThread.start();

    connect(operate.getHelper(), &Helper::ecDataUpdated, this, &MainWindow::onEcDataUpdated);
    connect(operate.getHelper(), &Helper::fanSpeedUpdated, this, &MainWindow::onFanSpeedUpdated);

    operate.updateEcDataAsync(operate.isMsiEcLoaded());

    connect(realtimeUpdateTimer, &QTimer::timeout, this, &MainWindow::realtimeUpdate);
    setUpdateInterval(1000);

    // Timer to detect sleep and reapply Advanced Mode Fan if necessary
    connect(&timerSleepWatcher, &QTimer::timeout, this, &MainWindow::timerSleepTimeout);
    timerSleepWatcher.setInterval(10 * 1000);
    timerSleepWatcher.start();

    connect(&keyboardEffectTimer, &QTimer::timeout, this, &MainWindow::keyboardEffectTimerTimeout);

    ui->QtVersionValue->setText(QT_VERSION_STR);
    ui->versionValueLabel->setText(MControlCenter_VERSION);
    ui->autoAcDcProfilesGroupBox->setChecked(s.getValue("Settings/autoAcDcProfilesState").toBool());
    ui->userModeOnBatteryComboBox->setCurrentIndex(s.getValue("Settings/UserModeOnBattery").toInt());
    ui->userModeOnChargerComboBox->setCurrentIndex(s.getValue("Settings/UserModeOnCharger").toInt());
    ui->autoPPDCheckBox->setChecked(s.getValue("Settings/autoPPDstate").toBool());
}

MainWindow::~MainWindow() {
    realtimeUpdateTimer->stop();
    timerSleepWatcher.stop();
    keyboardEffectTimer.stop();
    telemetryThread.quit();
    telemetryThread.wait();
    if (currentBacklightEffect != 0) {
        operate.setKeyboardBrightness(savedKeyboardBrightness);
    }
    delete ui;
}

void MainWindow::setUpdateDataError(bool error) {
    isUpdateDataError = error;
}

void MainWindow::setTabsEnabled(bool enabled) {
    ui->overviewTab->setEnabled(enabled);
    ui->modeFormWidget->setEnabled(enabled);
    ui->batteryTab->setEnabled(enabled);
    ui->fanControlTab->setEnabled(enabled);
    ui->keyboardTab->setEnabled(enabled);
    ui->debugTab->setEnabled(enabled);

    if (modeTrayMenu)
        modeTrayMenu->setEnabled(enabled);
    if (batteryTrayMenu)
        batteryTrayMenu->setEnabled(enabled);
}

void MainWindow::startRealtimeUpdate() const {
    realtimeUpdateTimer->start();
}

void MainWindow::stopRealtimeUpdate() const {
    realtimeUpdateTimer->stop();
}

void MainWindow::setUpdateInterval(int msec) const {
    realtimeUpdateTimer->setInterval(msec);
}

void MainWindow::realtimeUpdate() {
    if (!isActive)
        return;

    operate.updateFanSpeedAsync();
    if (!operate.isMsiEcLoaded()) {
        operate.updateEcDataAsync(false);
        return;
    }

    if (!isPollingTelemetry) {
        isPollingTelemetry = true;
        QMetaObject::invokeMethod(
            telemetryWorker,
            "poll",
            Qt::QueuedConnection,
            Q_ARG(quint64, telemetryGeneration),
            Q_ARG(bool, currentBacklightEffect == 0 && !ui->keyboardBrightnessSlider->isSliderDown()),
            Q_ARG(bool, ecSysLoadedCache)
        );
    }
}

void MainWindow::setLabelTextIfChanged(QLabel *label, const QString &text) {
    if (label && label->text() != text)
        label->setText(text);
}

void MainWindow::onEcDataUpdated(bool success) {
    if (success) {
        if (!isActive || !operate.isMsiEcLoaded())
            updateData();
        if (isVisible())
            operate.updateFanSpeedAsync();
    } else if (!isActive) {
        setTabsEnabled(false);
        setLabelTextIfChanged(ui->MsiEcStatusLabel, tr("Failed to load both msi-ec/ec_sys"));
    }
}

void MainWindow::onFanSpeedUpdated(int speed) {
    if (!isActive)
        return;
    setLabelTextIfChanged(ui->fan1ValueLabel,
                          speed != 0 ? (intToQString(speed) + " " + tr("rpm")) : tr("OFF"));
}

void MainWindow::onTelemetryReady(const TelemetrySnapshot &snap) {
    isPollingTelemetry = false;
    if (!snap.valid || !isActive || snap.generation != telemetryGeneration)
        return;

    if (snap.msiEcLoaded || snap.ecSysLoaded) {
        setLabelTextIfChanged(ui->BatteryChargeValueLabel, intToQString(snap.batteryCharge) + " %");

        QString chargingStatus;
        switch (snap.chargingStatus) {
            case charging_state::battery_charging: chargingStatus = tr("Charging"); break;
            case charging_state::battery_discharging: chargingStatus = tr("Discharging"); break;
            case charging_state::battery_not_charging: chargingStatus = tr("Not charging"); break;
            case charging_state::battery_fully_charged: chargingStatus = tr("Fully charged"); break;
            default: chargingStatus = tr("Unknown"); break;
        }
        setLabelTextIfChanged(ui->chargingStatusValueLabel, chargingStatus);
        setLabelTextIfChanged(ui->cpuTempValueLabel, intToQString(snap.cpuTemp) + " °C");

        if (snap.gpuTemp.has_value()) {
            ui->gpuTempValueLabel->setVisible(true);
            ui->gpuTempLabel->setVisible(true);
            setLabelTextIfChanged(ui->gpuTempValueLabel,
                                  snap.gpuTemp.value() != 0 ? (intToQString(snap.gpuTemp.value()) + " °C") : tr("OFF"));
        } else {
            ui->gpuTempValueLabel->setVisible(false);
            ui->gpuTempLabel->setVisible(false);
        }

        QString fanMode;
        switch (snap.fanMode) {
            case fan_mode::auto_fan_mode: fanMode = tr("Auto"); break;
            case fan_mode::silent_fan_mode: fanMode = tr("Silent"); break;
            case fan_mode::basic_fan_mode: fanMode = tr("Basic"); break;
            case fan_mode::advanced_fan_mode: fanMode = tr("Advanced"); break;
            default: fanMode = tr("Unknown"); break;
        }
        setLabelTextIfChanged(ui->fanModeValueLabel, fanMode);

        if (snap.fan2Speed.has_value()) {
            ui->fan2ValueLabel->setVisible(true);
            ui->gpuFanLabel->setVisible(true);
            setLabelTextIfChanged(ui->fan2ValueLabel,
                                  snap.fan2Speed.value() != 0 ? (intToQString(snap.fan2Speed.value()) + " " + tr("rpm")) : tr("OFF"));
        } else {
            ui->fan2ValueLabel->setVisible(false);
            ui->gpuFanLabel->setVisible(false);
            ui->fanControlTabWidget->setTabEnabled(1, false);
        }

        if (snap.keyboardBrightness >= 0 && currentBacklightEffect == 0 && !ui->keyboardBrightnessSlider->isSliderDown())
            ui->keyboardBrightnessSlider->setSliderPosition(snap.keyboardBrightness);

        if (QDateTime::currentMSecsSinceEpoch() >= toggleSyncIgnoreUntilMs) {
            if (snap.batteryThreshold >= 0)
                cachedBatteryThreshold = snap.batteryThreshold;
            if (ui->webCamCheckBox->isChecked() != snap.webCamState) {
                QSignalBlocker blocker(ui->webCamCheckBox);
                ui->webCamCheckBox->setChecked(snap.webCamState);
            }
            if (QFile::exists("/sys/devices/platform/msi-ec/cooler_boost"))
                applyCoolerBoostToUi(snap.coolerBoostState);
        }

        setLabelTextIfChanged(ui->MsiEcStatusLabel,
                              snap.msiEcLoaded ? tr("Loaded") : tr("Fallback: Only ec_sys is loaded"));
    }
}

void MainWindow::updateData() {
    if (!isUpdateDataError && (operate.isMsiEcLoaded() || ecSysLoadedCache)) {
        if (!isActive) {
            operate.doProbe();
            setTabsEnabled(true);
            loadConfigs();
            isActive = true;
        }
        updateBatteryCharge();
        updateChargingStatus();
        updateCpuTemp();
        updateGpuTemp();
        updateFanMode();
        updateFan1Speed();
        updateFan2Speed();
        updateKeyboardBrightness();
        updateWebCamState();

        if (operate.isMsiEcLoaded()) {
            setLabelTextIfChanged(ui->MsiEcStatusLabel, tr("Loaded"));
        } else {
            setLabelTextIfChanged(ui->MsiEcStatusLabel, tr("Fallback: Only ec_sys is loaded"));
        }
    } else {
        setTabsEnabled(false);
        setLabelTextIfChanged(ui->MsiEcStatusLabel, tr("Failed to load both msi-ec/ec_sys"));
        isActive = false;
    }
}

void MainWindow::loadConfigs() {
    ui->ecVersionValueLabel->setText(QString::fromStdString(operate.getEcVersion()));
    ui->ecBuildValueLabel->setText(QString::fromStdString(operate.getEcBuild()));

    operate.loadSettings();
    updateUserMode();
    updateCoolerBoostState();

    if (operate.isBatteryThresholdSupport()) {
        updateBatteryThreshold();
    } else {
        ui->batteryTab->setEnabled(false);
        if (batteryTrayMenu)
            batteryTrayMenu->setEnabled(false);
    }

    updateFanSpeedSettings();

    if (operate.isKeyboardBacklightModeSupport()) {
        updateKeyboardBacklightMode();
    } else {
        ui->keyboardBacklightModeComboBox->setEnabled(false);
    }

    if (operate.isKeyboardBacklightSupport()) {
        updateKeyboardBrightness();
        Settings s;
        if (s.isValueExist("Settings/KeyboardBacklightEffect")) {
            int savedEffect = s.getValue("Settings/KeyboardBacklightEffect").toInt();
            ui->keyboardBacklightEffectComboBox->setCurrentIndex(savedEffect);
            setBacklightEffect(savedEffect);
        }
    } else {
        ui->keyboardBrightnessSlider->setEnabled(false);
        ui->tabWidget->removeTab(3);
    }

    if (operate.isUsbPowerShareSupport()) {
        updateUsbPowerShareState();
    } else {
        ui->usbPowerShareCheckBox->setEnabled(false);
    }

    if (operate.isWebCamOffSupport()) {
        updateWebCamState();
    } else {
        ui->webCamCheckBox->setEnabled(false);
    }

    updateFnSuperSwapState();
}

QString MainWindow::intToQString(int value) const {
    if (value < 0)
        return "-";
    return QString::number(value);
}

void MainWindow::updateBatteryCharge() {
    ui->BatteryChargeValueLabel->setText(intToQString(operate.getBatteryCharge()) + " %");
}

void MainWindow::applyBatteryThresholdToUi(int batteryThreshold) {
    cachedBatteryThreshold = batteryThreshold;
    if (batteryThreshold == 0)
        ui->batteryThresholdValueLabel->setText("100 %");
    else
        ui->batteryThresholdValueLabel->setText(QString::number(batteryThreshold) + " %");

    QSignalBlocker b1(ui->bestMobilityRadioButton);
    QSignalBlocker b2(ui->bestBatteryRadioButton);
    QSignalBlocker b3(ui->balancedBatteryRadioButton);
    QSignalBlocker b4(ui->customBatteryThresholdRadioButton);
    QSignalBlocker b5(ui->customBatteryThresholdSpinBox);

    switch (batteryThreshold) {
        case 0:
        case 100:
            ui->bestMobilityRadioButton->setChecked(true);
            batteryThreshold = 100;
            break;
        case 60:
            ui->bestBatteryRadioButton->setChecked(true);
            break;
        case 80:
            ui->balancedBatteryRadioButton->setChecked(true);
            break;
        default:
            ui->customBatteryThresholdRadioButton->setChecked(true);
            ui->customBatteryThresholdSpinBox->setEnabled(true);
            ui->customBatteryApplyButton->setEnabled(
                    batteryThreshold != ui->customBatteryThresholdSpinBox->value());
            break;
    }

    if (batteryThreshold == 100 || batteryThreshold == 60 || batteryThreshold == 80) {
        ui->customBatteryThresholdSpinBox->setEnabled(false);
        ui->customBatteryApplyButton->setEnabled(false);
    }

    ui->customBatteryThresholdSpinBox->setValue(batteryThreshold);
}

void MainWindow::updateBatteryThreshold() {
    applyBatteryThresholdToUi(operate.getBatteryThreshold());
}

void MainWindow::updateChargingStatus() {
    QString chargingStatus;
    switch (operate.getChargingStatus()) {
        case charging_state::battery_charging:
            chargingStatus = tr("Charging");
            break;
        case charging_state::battery_discharging:
            chargingStatus = tr("Discharging");
            break;
        case charging_state::battery_not_charging:
            chargingStatus = tr("Not charging");
            break;
        case charging_state::battery_fully_charged:
            chargingStatus = tr("Fully charged");
            break;
        default:
            chargingStatus = tr("Unknown");
            break;
    }
    ui->chargingStatusValueLabel->setText(chargingStatus);
}

void MainWindow::updateCpuTemp() {
    ui->cpuTempValueLabel->setText(intToQString(operate.getCpuTemp()) + " °C");
}

void MainWindow::updateGpuTemp() {
    std::optional<int> temp = operate.getGpuTemp();
    if (temp.has_value()) {
        ui->gpuTempValueLabel->setVisible(true);
        ui->gpuTempLabel->setVisible(true);
        if (temp.value() != 0)
            ui->gpuTempValueLabel->setText(intToQString(temp.value()) + " °C");
        else
            ui->gpuTempValueLabel->setText(tr("OFF"));
    } else {
        ui->gpuTempValueLabel->setVisible(false);
        ui->gpuTempLabel->setVisible(false);
    }
}

void MainWindow::updateFan1Speed() {
    int speed = operate.getFan1Speed();
    if (speed != 0)
        ui->fan1ValueLabel->setText(intToQString(speed) + " " + tr("rpm"));
    else
        ui->fan1ValueLabel->setText(tr("OFF"));
}

void MainWindow::updateFan2Speed() {
    std::optional<int> speed = operate.getFan2Speed();
    if (speed.has_value()) {
        ui->fan2ValueLabel->setVisible(true);
        ui->gpuFanLabel->setVisible(true);
        if (speed.value() != 0)
            ui->fan2ValueLabel->setText(intToQString(speed.value()) + " " + tr("rpm"));
        else
            ui->fan2ValueLabel->setText(tr("OFF"));
    } else {
        ui->fan2ValueLabel->setVisible(false);
        ui->gpuFanLabel->setVisible(false);
        ui->fanControlTabWidget->setTabEnabled(1, false);
    }
}

void MainWindow::updateKeyboardBacklightMode() {
    ui->keyboardBacklightModeComboBox->setCurrentIndex(operate.getKeyboardBacklightMode());
}

void MainWindow::updateKeyboardBrightness() const {
    if (currentBacklightEffect == 0) {
        ui->keyboardBrightnessSlider->setSliderPosition(operate.getKeyboardBrightness());
    }
}

void MainWindow::updateUsbPowerShareState() {
    ui->usbPowerShareCheckBox->setChecked(operate.getUsbPowerShareState());
}

void MainWindow::updateWebCamState() const {
    QSignalBlocker blocker(ui->webCamCheckBox);
    ui->webCamCheckBox->setChecked(operate.getWebCamState());
}

void MainWindow::updateFnSuperSwapState() {
    QSignalBlocker blocker(ui->fnSuperSwapCheckBox);
    ui->fnSuperSwapCheckBox->setChecked(operate.getFnSuperSwapState());
}

void MainWindow::applyCoolerBoostToUi(bool enabled) const {
    if (ui->coolerBoostCheckBox->isChecked() != enabled) {
        QSignalBlocker blocker(ui->coolerBoostCheckBox);
        ui->coolerBoostCheckBox->setChecked(enabled);
    }
    if (coolerBoostAction && coolerBoostAction->isChecked() != enabled) {
        QSignalBlocker blocker(coolerBoostAction);
        coolerBoostAction->setChecked(enabled);
    }
}

void MainWindow::updateCoolerBoostState() const {
    applyCoolerBoostToUi(operate.getCoolerBoostState());
}

void MainWindow::applyUserModeToUi(user_mode mode) {
    QSignalBlocker b1(ui->balancedModeRadioButton);
    QSignalBlocker b2(ui->highPerformanceModeRadioButton);
    QSignalBlocker b3(ui->silentModeRadioButton);
    QSignalBlocker b4(ui->superBatteryModeRadioButton);
    QSignalBlocker a1(balancedMode);
    QSignalBlocker a2(highPerformanceMode);
    QSignalBlocker a3(silentMode);
    QSignalBlocker a4(superBatteryMode);

    switch (mode) {
        case user_mode::balanced_mode:
            ui->balancedModeRadioButton->setChecked(true);
            balancedMode->setChecked(true);
            break;
        case user_mode::performance_mode:
            ui->highPerformanceModeRadioButton->setChecked(true);
            highPerformanceMode->setChecked(true);
            break;
        case user_mode::silent_mode:
            ui->silentModeRadioButton->setChecked(true);
            silentMode->setChecked(true);
            break;
        case user_mode::super_battery_mode:
            ui->superBatteryModeRadioButton->setChecked(true);
            superBatteryMode->setChecked(true);
            break;
        case user_mode::unknown_mode:
            //fall to default, happens on some models after booting
        default:
            if (!operate.isMsiEcLoaded()){
                ui->modeFormWidget->setDisabled(true);
                if (modeTrayMenu)
                    modeTrayMenu->setDisabled(true);
            } else {
                ui->superBatteryModeRadioButton->setChecked(false);
                ui->silentModeRadioButton->setChecked(false);
                ui->balancedModeRadioButton->setChecked(false);
                ui->highPerformanceModeRadioButton->setChecked(false);
            }
            break;
    }
}

void MainWindow::updateUserMode() {
    applyUserModeToUi(operate.getUserMode());
}

void MainWindow::updateFanMode() {
    QString fanMode;
    switch (operate.getFanMode()) {
        case fan_mode::auto_fan_mode:
            fanMode = tr("Auto");
            break;
        case fan_mode::silent_fan_mode:
            fanMode = tr("Silent");
            break;
        case fan_mode::basic_fan_mode:
            fanMode = tr("Basic");
            break;
        case fan_mode::advanced_fan_mode:
            fanMode = tr("Advanced");
            break;
        default:
            fanMode = tr("Unknown");
            break;
    }
    ui->fanModeValueLabel->setText(fanMode);
}

void MainWindow::updateFanSpeedSettings() {
    ui->advancedFanControlCheckBox->setChecked(operate.getFanMode() == fan_mode::advanced_fan_mode);

    QVector fan1SpeedSettings = operate.getFan1SpeedSettings();
    QVector fan1TempSettings = operate.getFan1TempSettings();
    QVector fan2SpeedSettings = operate.getFan2SpeedSettings();
    QVector fan2TempSettings = operate.getFan2TempSettings();

    ui->fan1Speed1Slider->setValue(fan1SpeedSettings[0]);
    ui->fan1Speed2Slider->setValue(fan1SpeedSettings[1]);
    ui->fan1Speed3Slider->setValue(fan1SpeedSettings[2]);
    ui->fan1Speed4Slider->setValue(fan1SpeedSettings[3]);
    ui->fan1Speed5Slider->setValue(fan1SpeedSettings[4]);
    ui->fan1Speed6Slider->setValue(fan1SpeedSettings[5]);
    ui->fan1Speed7Slider->setValue(fan1SpeedSettings[6]);

    ui->fan1Speed1TempLabel->setText(QString("< %1 °C").arg(fan1TempSettings[0]));
    ui->fan1Speed2TempSpinBox->setValue(fan1TempSettings[0]);
    ui->fan1Speed3TempSpinBox->setValue(fan1TempSettings[1]);
    ui->fan1Speed4TempSpinBox->setValue(fan1TempSettings[2]);
    ui->fan1Speed5TempSpinBox->setValue(fan1TempSettings[3]);
    ui->fan1Speed6TempSpinBox->setValue(fan1TempSettings[4]);
    ui->fan1Speed7TempSpinBox->setValue(fan1TempSettings[5]);

    ui->fan2Speed1Slider->setValue(fan2SpeedSettings[0]);
    ui->fan2Speed2Slider->setValue(fan2SpeedSettings[1]);
    ui->fan2Speed3Slider->setValue(fan2SpeedSettings[2]);
    ui->fan2Speed4Slider->setValue(fan2SpeedSettings[3]);
    ui->fan2Speed5Slider->setValue(fan2SpeedSettings[4]);
    ui->fan2Speed6Slider->setValue(fan2SpeedSettings[5]);
    ui->fan2Speed7Slider->setValue(fan2SpeedSettings[6]);

    ui->fan2Speed1TempLabel->setText(QString("< %1 °C").arg(fan2TempSettings[0]));
    ui->fan2Speed2TempSpinBox->setValue(fan2TempSettings[0]);
    ui->fan2Speed3TempSpinBox->setValue(fan2TempSettings[1]);
    ui->fan2Speed4TempSpinBox->setValue(fan2TempSettings[2]);
    ui->fan2Speed5TempSpinBox->setValue(fan2TempSettings[3]);
    ui->fan2Speed6TempSpinBox->setValue(fan2TempSettings[4]);
    ui->fan2Speed7TempSpinBox->setValue(fan2TempSettings[5]);

    checkFanSettingsChanged();
}

void MainWindow::setBestMobility() {
    ++telemetryGeneration;
    toggleSyncIgnoreUntilMs = QDateTime::currentMSecsSinceEpoch() + 500;
    operate.setBatteryThreshold(100);
    applyBatteryThresholdToUi(100);
}

void MainWindow::setBalancedBattery() {
    ++telemetryGeneration;
    toggleSyncIgnoreUntilMs = QDateTime::currentMSecsSinceEpoch() + 500;
    operate.setBatteryThreshold(80);
    applyBatteryThresholdToUi(80);
}

void MainWindow::setBestBattery() {
    ++telemetryGeneration;
    toggleSyncIgnoreUntilMs = QDateTime::currentMSecsSinceEpoch() + 500;
    operate.setBatteryThreshold(60);
    applyBatteryThresholdToUi(60);
}

void MainWindow::setHighPerformanceMode() {
    ++telemetryGeneration;
    operate.setUserMode(user_mode::performance_mode);
    applyUserModeToUi(user_mode::performance_mode);
}

void MainWindow::setBalancedMode() {
    ++telemetryGeneration;
    operate.setUserMode(user_mode::balanced_mode);
    applyUserModeToUi(user_mode::balanced_mode);
}

void MainWindow::setSilentMode() {
    ++telemetryGeneration;
    operate.setUserMode(user_mode::silent_mode);
    applyUserModeToUi(user_mode::silent_mode);
}

void MainWindow::setSuperBatteryMode() {
    ++telemetryGeneration;
    operate.setUserMode(user_mode::super_battery_mode);
    applyUserModeToUi(user_mode::super_battery_mode);
}

void MainWindow::setCoolerBoostState(bool enabled) const {
    ++telemetryGeneration;
    toggleSyncIgnoreUntilMs = QDateTime::currentMSecsSinceEpoch() + 500;
    operate.setCoolerBoostState(enabled);
    applyCoolerBoostToUi(enabled);
}

QVector<int> MainWindow::getFan1SpeedValues() const {
    QVector<int> fan1SpeedSettings;

    fan1SpeedSettings.push_back(ui->fan1Speed1Slider->value());
    fan1SpeedSettings.push_back(ui->fan1Speed2Slider->value());
    fan1SpeedSettings.push_back(ui->fan1Speed3Slider->value());
    fan1SpeedSettings.push_back(ui->fan1Speed4Slider->value());
    fan1SpeedSettings.push_back(ui->fan1Speed5Slider->value());
    fan1SpeedSettings.push_back(ui->fan1Speed6Slider->value());
    fan1SpeedSettings.push_back(ui->fan1Speed7Slider->value());

    return fan1SpeedSettings;
}

QVector<int> MainWindow::getFan2SpeedValues() const {
    QVector<int> fan2SpeedSettings;

    fan2SpeedSettings.push_back(ui->fan2Speed1Slider->value());
    fan2SpeedSettings.push_back(ui->fan2Speed2Slider->value());
    fan2SpeedSettings.push_back(ui->fan2Speed3Slider->value());
    fan2SpeedSettings.push_back(ui->fan2Speed4Slider->value());
    fan2SpeedSettings.push_back(ui->fan2Speed5Slider->value());
    fan2SpeedSettings.push_back(ui->fan2Speed6Slider->value());
    fan2SpeedSettings.push_back(ui->fan2Speed7Slider->value());

    return fan2SpeedSettings;
}

QVector<int> MainWindow::getFan1TempValues() const {
    QVector<int> fan1TempSettings;

    fan1TempSettings.push_back(ui->fan1Speed2TempSpinBox->value());
    fan1TempSettings.push_back(ui->fan1Speed3TempSpinBox->value());
    fan1TempSettings.push_back(ui->fan1Speed4TempSpinBox->value());
    fan1TempSettings.push_back(ui->fan1Speed5TempSpinBox->value());
    fan1TempSettings.push_back(ui->fan1Speed6TempSpinBox->value());
    fan1TempSettings.push_back(ui->fan1Speed7TempSpinBox->value());

    return fan1TempSettings;
}

QVector<int> MainWindow::getFan2TempValues() const {
    QVector<int> fan2TempSettings;

    fan2TempSettings.push_back(ui->fan2Speed2TempSpinBox->value());
    fan2TempSettings.push_back(ui->fan2Speed3TempSpinBox->value());
    fan2TempSettings.push_back(ui->fan2Speed4TempSpinBox->value());
    fan2TempSettings.push_back(ui->fan2Speed5TempSpinBox->value());
    fan2TempSettings.push_back(ui->fan2Speed6TempSpinBox->value());
    fan2TempSettings.push_back(ui->fan2Speed7TempSpinBox->value());

    return fan2TempSettings;
}

void MainWindow::setFanSpeedSettings() {
    operate.setFan1SpeedSettings(getFan1SpeedValues());
    operate.setFan1TempSettings(getFan1TempValues());
    if (operate.hasGpuTempSupport()) {
        operate.setFan2SpeedSettings(getFan2SpeedValues());
        operate.setFan2TempSettings(getFan2TempValues());
    }
    checkFanSettingsChanged();
}

void MainWindow::setFanModeAdvanced(bool enabled) const {
    operate.setFanModeAdvanced(enabled);
    ui->fanControlTabWidget->setEnabled(enabled);
    ui->fanSpeedResetButton->setEnabled(enabled);
    ui->fanSpeedApplyButton->setEnabled(enabled);
}

void MainWindow::checkFanSettingsChanged() const {
    bool hasGpu = operate.hasGpuTempSupport();
    bool fanSettingChanged = (getFan1SpeedValues() != operate.getFan1SpeedSettings() ||
                              getFan1TempValues() != operate.getFan1TempSettings());
    if (hasGpu) {
        fanSettingChanged = fanSettingChanged ||
                            (getFan2SpeedValues() != operate.getFan2SpeedSettings() ||
                             getFan2TempValues() != operate.getFan2TempSettings());
    }
    ui->fanSpeedApplyButton->setEnabled(fanSettingChanged);
    ui->fanSpeedResetButton->setEnabled(fanSettingChanged);
}

void MainWindow::showEvent(QShowEvent *event) {
    QMainWindow::showEvent(event);
    startRealtimeUpdate();
    realtimeUpdate();
    activateWindow();
}

void MainWindow::closeEvent(QCloseEvent *event) {
    if (trayIcon && trayIcon->isVisible()) {
        stopRealtimeUpdate();
        MainWindow::hide();
        event->ignore();
        return;
    }
    quitApp();
}

void MainWindow::quitApp() const {
    if (currentBacklightEffect != 0) {
        operate.setKeyboardBrightness(savedKeyboardBrightness);
    }
    operate.closeHelperApp();
    Settings::setValue("MainWindow/Width", MainWindow::width());
    Settings::setValue("MainWindow/Height", MainWindow::height());
    (void) QCoreApplication::quit();
}

void MainWindow::timerSleepTimeout() {
    qint64 timeNow = QDateTime::currentMSecsSinceEpoch();
    if (timeLastWatcherInterval == 0) {
        timeLastWatcherInterval = timeNow;
        return;
    }
    qint64 msecsSinceTimeout = timeNow - timeLastWatcherInterval;
    timeLastWatcherInterval = timeNow;
    if (msecsSinceTimeout > timerSleepWatcher.interval() + 5000) {
        // Went to sleep for at least 5 seconds
        operate.handleWakeEvent();
        if (currentBacklightEffect != 0) {
            setBacklightEffect(currentBacklightEffect);
        }
    }
}

void MainWindow::setModeFromSelection(PowerProfile profile) {
    switch (profile) {
    case PowerProfile::Performance:
        setHighPerformanceMode();
        break;
    case PowerProfile::Balanced:
        setBalancedMode();
        break;
    case PowerProfile::Silent:
        setSilentMode();
        break;
    case PowerProfile::PowerSaver:
        setSuperBatteryMode();
        break;
    case PowerProfile::Unknown:
    default:;
    }
}

void MainWindow::on_ChargerStateChange(bool isCharging) {
    if (ui->autoAcDcProfilesGroupBox->isChecked()) {
        Settings s;
        int SelectedModeOnBattery = s.getValue("Settings/UserModeOnBattery").toInt();
        int SelectedModeOnCharger = s.getValue("Settings/UserModeOnCharger").toInt();

        PowerProfile batteryProfile = static_cast<PowerProfile>(SelectedModeOnBattery);
        PowerProfile chargerProfile = static_cast<PowerProfile>(SelectedModeOnCharger);

        if (isCharging) {
            setModeFromSelection(chargerProfile);
        } else {
            setModeFromSelection(batteryProfile);
        }
    } else {
        ui->autoPPDCheckBox->setEnabled(1);
    }
}

void MainWindow::on_PowerProfileChange(const PowerProfile profile) {
    if (ui->autoPPDCheckBox->isChecked()) {
        switch (profile) {
        case PowerProfile::Performance:
            setHighPerformanceMode();
            ui->highPerformanceModeRadioButton->setChecked(true);
            break;
        case PowerProfile::Balanced:
            setBalancedMode();
            ui->balancedModeRadioButton->setChecked(true);
            break;
        case PowerProfile::PowerSaver:
            setSuperBatteryMode();
            ui->superBatteryModeRadioButton->setChecked(true);
            break;
        case PowerProfile::Unknown:
            default:;
        }
    }
}

void MainWindow::on_bestMobilityRadioButton_toggled(bool checked) {
    if (checked)
        setBestMobility();
}

void MainWindow::on_balancedBatteryRadioButton_toggled(bool checked) {
    if (checked)
        setBalancedBattery();
}

void MainWindow::on_bestBatteryRadioButton_toggled(bool checked) {
    if (checked)
        setBestBattery();
}

void MainWindow::on_customBatteryThresholdRadioButton_toggled(bool checked) {
    if (checked) {
        ui->customBatteryThresholdSpinBox->setEnabled(true);
    } else {
        ui->customBatteryThresholdSpinBox->setEnabled(false);
        ui->customBatteryApplyButton->setEnabled(false);
    }
}

void MainWindow::on_customBatteryThresholdSpinBox_valueChanged(int arg1) {
    ui->customBatteryApplyButton->setEnabled(
            ui->customBatteryThresholdRadioButton->isChecked() && cachedBatteryThreshold != arg1);
}

void MainWindow::on_customBatteryApplyButton_clicked() {
    int value = ui->customBatteryThresholdSpinBox->value();
    ++telemetryGeneration;
    toggleSyncIgnoreUntilMs = QDateTime::currentMSecsSinceEpoch() + 500;
    operate.setBatteryThreshold(value);
    applyBatteryThresholdToUi(value);
}

void MainWindow::on_ReadValueButton_clicked() {
    QString text = ui->addressEdit->displayText();
    int value = operate.getValue(text.toInt());
    ui->ValueSpinBox->setValue(value);
}

void MainWindow::on_WriteValueButton_clicked() const {
    QString text = ui->addressEdit->displayText();
    int address = text.toInt();
    operate.setValue(address, ui->ValueSpinBox->value());
}

void MainWindow::on_usbPowerShareCheckBox_clicked(bool checked) const {
    operate.setUsbPowerShareState(checked);
}

void MainWindow::on_webCamCheckBox_clicked(bool checked) const {
    ++telemetryGeneration;
    toggleSyncIgnoreUntilMs = QDateTime::currentMSecsSinceEpoch() + 500;
    operate.setWebCamState(checked);
}

void MainWindow::on_fnSuperSwapCheckBox_clicked(bool checked) const {
    operate.setFnSuperSwapState(checked);
}

void MainWindow::on_coolerBoostCheckBox_clicked(bool checked) const {
    setCoolerBoostState(checked);
}

void MainWindow::on_keyboardBrightnessSlider_valueChanged(int value) const {
    if (currentBacklightEffect == 0) {
        operate.setKeyboardBrightness(value);
    }
}

void MainWindow::on_keyboardBacklightModeComboBox_currentIndexChanged(int index) const {
    operate.setKeyboardBacklightMode(index);
}

void MainWindow::on_keyboardBacklightEffectComboBox_currentIndexChanged(int index) {
    setBacklightEffect(index);
}

void MainWindow::setBacklightEffect(int effect) {
    currentBacklightEffect = effect;
    keyboardEffectStep = 0;
    Settings::setValue("Settings/KeyboardBacklightEffect", effect);

    if (effect == 0) { // Static (Manual)
        keyboardEffectTimer.stop();
        ui->keyboardBrightnessSlider->setEnabled(true);
        operate.setKeyboardBrightness(savedKeyboardBrightness);
        ui->keyboardBrightnessSlider->setValue(savedKeyboardBrightness);
    } else {
        savedKeyboardBrightness = ui->keyboardBrightnessSlider->value();
        ui->keyboardBrightnessSlider->setEnabled(false);
        if (effect == 1) { // Breathing
            keyboardEffectTimer.start(450);
        } else if (effect == 2) { // Heartbeat
            keyboardEffectTimer.start(220);
        } else if (effect == 3) { // Blink
            keyboardEffectTimer.start(600);
        }
    }
}

void MainWindow::keyboardEffectTimerTimeout() {
    switch (currentBacklightEffect) {
    case 1: { // Breathing: 0 -> 0 -> 1 -> 2 -> 3 -> 3 -> 2 -> 1
        static const int breathingSteps[] = {0, 0, 1, 2, 3, 3, 2, 1};
        constexpr int numSteps = sizeof(breathingSteps) / sizeof(breathingSteps[0]);
        operate.setKeyboardBrightness(breathingSteps[keyboardEffectStep]);
        keyboardEffectStep = (keyboardEffectStep + 1) % numSteps;
        break;
    }
    case 2: { // Heartbeat: 2 -> 0 -> 3 -> 0 -> 0 -> 0 -> 0
        static const int heartbeatSteps[] = {2, 0, 3, 0, 0, 0, 0};
        constexpr int numSteps = sizeof(heartbeatSteps) / sizeof(heartbeatSteps[0]);
        operate.setKeyboardBrightness(heartbeatSteps[keyboardEffectStep]);
        keyboardEffectStep = (keyboardEffectStep + 1) % numSteps;
        break;
    }
    case 3: { // Blink: 3 -> 0
        static const int blinkSteps[] = {3, 0};
        constexpr int numSteps = sizeof(blinkSteps) / sizeof(blinkSteps[0]);
        operate.setKeyboardBrightness(blinkSteps[keyboardEffectStep]);
        keyboardEffectStep = (keyboardEffectStep + 1) % numSteps;
        break;
    }
    default:
        keyboardEffectTimer.stop();
        break;
    }
}

void MainWindow::on_userModeOnBatteryComboBox_currentIndexChanged(int index) const {
    Settings::setValue("Settings/UserModeOnBattery", index);
    powerMonitor.queryChargerState();
}

void MainWindow::on_userModeOnChargerComboBox_currentIndexChanged(int index) const {
    Settings::setValue("Settings/UserModeOnCharger", index);
    powerMonitor.queryChargerState();
}

void MainWindow::on_autoAcDcProfilesGroupBox_toggled(bool checked) {
    if(checked) {
        if (!powerMonitor.connectToUpower()) {
            QMessageBox::critical(nullptr, this->windowTitle(), tr("Couldn't connect to UPower to get charger status.\n"
                                                                   "Make sure that UPower is installed and running then restart the system."));
            ui->autoAcDcProfilesGroupBox->setChecked(0);
            ui->autoAcDcProfilesGroupBox->setEnabled(0);
            return;
        }

        powerMonitor.disconnectFromPowerProfiles();
        ui->autoPPDCheckBox->setChecked(0);
        ui->autoPPDCheckBox->setEnabled(0);
        powerMonitor.queryChargerState();
    } else {
        ui->autoPPDCheckBox->setEnabled(1);
        powerMonitor.disconnectFromUpower();
    }

    Settings::setValue("Settings/autoAcDcProfilesState", checked);
}

void MainWindow::on_autoPPDCheckBox_toggled(bool checked) {
    if (checked) {

        if (!powerMonitor.connectToPowerProfiles()) {
            QMessageBox::critical(nullptr, this->windowTitle(), tr("Couldn't connect to Power Profiles Daemon.\n"
                                                                   "Make sure that either Power Profiles Daemon or TuneD is installed and restart the system."));
            ui->autoPPDCheckBox->setChecked(0);
            return;
        }

        powerMonitor.disconnectFromUpower();
        ui->highPerformanceModeRadioButton->setEnabled(0);
        ui->balancedModeRadioButton->setEnabled(0);
        ui->silentModeRadioButton->setEnabled(0);
        ui->superBatteryModeRadioButton->setEnabled(0);
        ui->autoAcDcProfilesGroupBox->setChecked(0);
        ui->autoAcDcProfilesGroupBox->setEnabled(0);
        powerMonitor.queryPowerProfile();
    } else {
        ui->highPerformanceModeRadioButton->setEnabled(1);
        ui->balancedModeRadioButton->setEnabled(1);
        ui->silentModeRadioButton->setEnabled(1);
        ui->superBatteryModeRadioButton->setEnabled(1);
        ui->autoAcDcProfilesGroupBox->setEnabled(1);
    }
    Settings::setValue("Settings/autoPPDstate", checked);
}

void MainWindow::on_highPerformanceModeRadioButton_toggled(bool checked) {
    if (checked)
        setHighPerformanceMode();
}

void MainWindow::on_balancedModeRadioButton_toggled(bool checked) {
    if (checked)
        setBalancedMode();
}

void MainWindow::on_silentModeRadioButton_toggled(bool checked) {
    if (checked)
        setSilentMode();
}

void MainWindow::on_superBatteryModeRadioButton_toggled(bool checked) {
    if (checked)
        setSuperBatteryMode();
}

void MainWindow::iconActivated(QSystemTrayIcon::ActivationReason reason) {
    switch (reason) {
        case QSystemTrayIcon::Trigger:
        case QSystemTrayIcon::DoubleClick:
            if (!MainWindow::isHidden()) {
                MainWindow::close();
            } else {
                MainWindow::showNormal();
            }
            break;
        case QSystemTrayIcon::MiddleClick:
            break;
        default:;
    }
}

void MainWindow::createTrayIcon() {
    createActions();

    modeTrayMenu = new QMenu(tr("Mode"));
    modeTrayActions = new QActionGroup(this);
    modeTrayActions->setExclusive(true);


    modeTrayActions->addAction(highPerformanceMode);
    modeTrayActions->addAction(balancedMode);
    modeTrayActions->addAction(silentMode);
    modeTrayActions->addAction(superBatteryMode);

    modeTrayMenu->addAction(highPerformanceMode);
    modeTrayMenu->addAction(balancedMode);
    modeTrayMenu->addAction(silentMode);
    modeTrayMenu->addAction(superBatteryMode);

    fanTrayMenu = new QMenu(tr("Cooling"));
    fanTrayMenu->addAction(coolerBoostAction);

    batteryTrayMenu = new QMenu(tr("Charge limit"));
    batteryTrayMenu->addAction(bestMobilityAction);
    batteryTrayMenu->addAction(balancedBatteryAction);
    batteryTrayMenu->addAction(bestBatteryAction);

    trayIconMenu = new QMenu(this);
    trayIconMenu->addAction(restoreAction);
    trayIconMenu->addSeparator();
    trayIconMenu->addMenu(modeTrayMenu);
    trayIconMenu->addMenu(fanTrayMenu);
    trayIconMenu->addMenu(batteryTrayMenu);
    trayIconMenu->addSeparator();
    trayIconMenu->addAction(quitAction);

    trayIcon = new QSystemTrayIcon(this);
    trayIcon->setContextMenu(trayIconMenu);
    auto icon = QIcon(":/images/AppIcon");
    trayIcon->setIcon(icon);
    trayIcon->setToolTip("MControlCenter Extra");

    trayIcon->show();

    connect(trayIcon, &QSystemTrayIcon::activated, this, &MainWindow::iconActivated);
}

void MainWindow::createActions() {
    restoreAction = new QAction(tr("Show"), this);
    connect(restoreAction, &QAction::triggered, this, &MainWindow::showNormal);

    highPerformanceMode = new QAction(ui->highPerformanceModeRadioButton->text(), this);
    highPerformanceMode->setCheckable(true);

    balancedMode = new QAction(ui->balancedModeRadioButton->text(), this);
    balancedMode->setCheckable(true);

    silentMode = new QAction(ui->silentModeRadioButton->text(), this);
    silentMode->setCheckable(true);

    superBatteryMode = new QAction(ui->superBatteryModeRadioButton->text(), this);
    superBatteryMode->setCheckable(true);

    connect(highPerformanceMode, &QAction::triggered, this, &MainWindow::setHighPerformanceMode);
    connect(balancedMode, &QAction::triggered, this, &MainWindow::setBalancedMode);
    connect(silentMode, &QAction::triggered, this, &MainWindow::setSilentMode);
    connect(superBatteryMode, &QAction::triggered, this, &MainWindow::setSuperBatteryMode);

    coolerBoostAction = new QAction(tr("Cooler Boost"), this);
    coolerBoostAction->setCheckable(true);

    connect(coolerBoostAction, &QAction::triggered, this, &MainWindow::setCoolerBoostState);

    bestMobilityAction = new QAction(ui->bestMobilityRadioButton->text() + " (100%)", this);
    balancedBatteryAction = new QAction(ui->balancedBatteryRadioButton->text() + " (80%)", this);
    bestBatteryAction = new QAction(ui->bestBatteryRadioButton->text() + " (60%)", this);

    connect(bestMobilityAction, &QAction::triggered, this, &MainWindow::setBestMobility);
    connect(balancedBatteryAction, &QAction::triggered, this, &MainWindow::setBalancedBattery);
    connect(bestBatteryAction, &QAction::triggered, this, &MainWindow::setBestBattery);

    quitAction = new QAction(tr("Quit"), this);
    connect(quitAction, &QAction::triggered, this, &MainWindow::quitApp);
}

void MainWindow::saveStateRequest(QSessionManager &sessionManager) {
    sessionManager.setRestartHint(QSessionManager::RestartNever);
}
