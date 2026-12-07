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

#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include "operate.h"
#include "powermonitor.h"
#include <QMainWindow>
#include <QCloseEvent>
#include <QSystemTrayIcon>
#include <QThread>
#include <QtWidgets>
#include <QDBusPendingCallWatcher>

struct TelemetrySnapshot {
    bool valid = false;
    quint64 generation = 0;
    bool msiEcLoaded = false;
    bool ecSysLoaded = false;
    int batteryCharge = -1;
    int batteryThreshold = -1;
    charging_state chargingStatus = charging_state::battery_unknown;
    int cpuTemp = -1;
    std::optional<int> gpuTemp;
    fan_mode fanMode = fan_mode::unknown_fan_mode;
    std::optional<int> fan2Speed;
    int keyboardBrightness = -1;
    bool webCamState = false;
    bool coolerBoostState = false;
};
Q_DECLARE_METATYPE(TelemetrySnapshot)

class TelemetryWorker : public QObject {
    Q_OBJECT
public slots:
    void poll(quint64 generation, bool pollKeyboardBrightness, bool hasEcSys);
signals:
    void snapshotReady(const TelemetrySnapshot &snapshot);
};

QT_BEGIN_NAMESPACE
namespace Ui { class MainWindow; }
QT_END_NAMESPACE

class MainWindow : public QMainWindow {
Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow();
    void updateData();
    static void setUpdateDataError(bool error);

private:
    Ui::MainWindow *ui;

    void setTabsEnabled(bool enabled);
    void startRealtimeUpdate() const;
    void stopRealtimeUpdate() const;
    void setUpdateInterval(int msec) const;
    void setModeFromSelection(PowerProfile profile);
    void realtimeUpdate();
    void loadConfigs();

    [[nodiscard]] QString intToQString(int value) const;
    void applyBatteryThresholdToUi(int batteryThreshold);
    void updateBatteryCharge();
    void updateBatteryThreshold();
    void updateChargingStatus();
    void updateCpuTemp();
    void updateGpuTemp();
    void updateFan1Speed();
    void updateFan2Speed();
    void updateKeyboardBacklightMode();
    void updateKeyboardBrightness() const;
    void updateUsbPowerShareState();
    void updateWebCamState() const;
    void updateFnSuperSwapState();
    void applyCoolerBoostToUi(bool enabled) const;
    void updateCoolerBoostState() const;
    void applyUserModeToUi(user_mode mode);
    void updateUserMode();
    void updateFanMode();
    void updateFanSpeedSettings();

    void setBestMobility();
    void setBalancedBattery();
    void setBestBattery();

    void setHighPerformanceMode();
    void setBalancedMode();
    void setSilentMode();
    void setSuperBatteryMode();

    void setCoolerBoostState(bool enabled) const;

    QVector<int> getFan1SpeedValues() const;
    QVector<int> getFan2SpeedValues() const;
    QVector<int> getFan1TempValues() const;
    QVector<int> getFan2TempValues() const;
    void setFanSpeedSettings();
    void setFanModeAdvanced(bool enabled) const;
    void checkFanSettingsChanged() const;

    void showEvent(QShowEvent *event);
    void closeEvent(QCloseEvent *event);
    void quitApp() const;

    QTimer timerSleepWatcher;
    qint64 timeLastWatcherInterval = 0;
    void timerSleepTimeout();

    QThread telemetryThread;
    TelemetryWorker *telemetryWorker = nullptr;
    bool isPollingTelemetry = false;
    mutable quint64 telemetryGeneration = 0;
    mutable qint64 toggleSyncIgnoreUntilMs = 0;
    bool ecSysLoadedCache = false;
    int cachedBatteryThreshold = -1;
    void onEcDataUpdated(bool success);
    void onFanSpeedUpdated(int speed);
    void onTelemetryReady(const TelemetrySnapshot &snapshot);
    static void setLabelTextIfChanged(QLabel *label, const QString &text);

    QTimer keyboardEffectTimer;
    int keyboardEffectStep = 0;
    int currentBacklightEffect = 0;
    int savedKeyboardBrightness = 3;
    void setBacklightEffect(int effect);
    void keyboardEffectTimerTimeout();

    void createTrayIcon();
    void createActions();
    void iconActivated(QSystemTrayIcon::ActivationReason reason);
    void saveStateRequest(QSessionManager &sessionManager);

    QSystemTrayIcon *trayIcon = nullptr;;
    QMenu *trayIconMenu = nullptr;
    QMenu *modeTrayMenu = nullptr;
    QMenu *fanTrayMenu = nullptr;
    QMenu *batteryTrayMenu = nullptr;

    QAction *coolerBoostAction = nullptr;

    QActionGroup *modeTrayActions = nullptr;
    QAction *highPerformanceMode = nullptr;
    QAction *balancedMode = nullptr;
    QAction *silentMode = nullptr;
    QAction *superBatteryMode = nullptr;

    QAction *bestMobilityAction = nullptr;
    QAction *balancedBatteryAction = nullptr;
    QAction *bestBatteryAction = nullptr;

    QAction *restoreAction = nullptr;
    QAction *quitAction = nullptr;

private slots:
    void on_ChargerStateChange(bool isCharging);
    void on_PowerProfileChange(const PowerProfile profile);

    void on_bestMobilityRadioButton_toggled(bool checked);
    void on_balancedBatteryRadioButton_toggled(bool checked);
    void on_bestBatteryRadioButton_toggled(bool checked);
    void on_customBatteryThresholdRadioButton_toggled(bool checked);
    void on_customBatteryThresholdSpinBox_valueChanged(int arg1);
    void on_customBatteryApplyButton_clicked();
    void on_ReadValueButton_clicked();

    void on_WriteValueButton_clicked() const;

    void on_usbPowerShareCheckBox_clicked(bool checked) const;
    void on_webCamCheckBox_clicked(bool checked) const;

    void on_fnSuperSwapCheckBox_clicked(bool checked) const;

    void on_coolerBoostCheckBox_clicked(bool checked) const;

    void on_keyboardBrightnessSlider_valueChanged(int value) const;

    void on_keyboardBacklightModeComboBox_currentIndexChanged(int index) const;
    void on_keyboardBacklightEffectComboBox_currentIndexChanged(int index);

    void on_userModeOnBatteryComboBox_currentIndexChanged(int index) const;
    void on_userModeOnChargerComboBox_currentIndexChanged(int index) const;
    void on_autoPPDCheckBox_toggled(bool checked);
    void on_autoAcDcProfilesGroupBox_toggled(bool active);

    void on_highPerformanceModeRadioButton_toggled(bool checked);
    void on_balancedModeRadioButton_toggled(bool checked);
    void on_silentModeRadioButton_toggled(bool checked);
    void on_superBatteryModeRadioButton_toggled(bool checked);
};
#endif // MAINWINDOW_H
