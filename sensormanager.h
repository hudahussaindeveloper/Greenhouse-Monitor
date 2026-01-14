#ifndef SENSORMANAGER_H
#define SENSORMANAGER_H

#include <QObject>
#include <QVector>
#include <QDateTime>
#include <QPair>
#include "zonesensor.h"

class SensorManager : public QObject {
    Q_OBJECT

public:
    explicit SensorManager(QObject *parent = nullptr);
    ~SensorManager();

    void startMonitoring();
    void pauseMonitoring();
    void unpauseMonitoring();
    QVector<ZoneSensor*>* getZoneSensors();

signals:
    void debugMessage(const QString& message);

    void updateProgress(float progress);
    void calculatedBaseline(float averageBaseline, bool beforeCalibration);
    void monitoringCompleted(float baseline);
    void calculateEnvironmentalBaseline();
    void pauseSensorCalibration();
    void unpauseSensorCalibration();
    void estimatedTimeRemaining(QString);
    void turnOnGreenLight();
    void turnOffGreenLight();
    void forceStopSensor();
    void connectionLost();
    void sensorReading(int,int,int);

public slots:
    void calculateBaseline();
    void handleCalculatedBaseline(float frequency);
    void calibrationCompletedSlot(int sensorIndex);
    void forceStop();
    bool checkAllConnected();
    void simulateDisconnection();
    void simulateReconnection();

private:
    QVector<ZoneSensor*> sensors;
    QThread* _thread = nullptr;
    bool monitoringActive;
    bool beforeCalibration;
    bool calculatingBaseline;
    float sensorTotalBaseline;
    int sensorCount;
    int currentSensor;
    int timeRemaining;
    int monitoringPaused;
    QTimer* countdownTimer;
    float calculateSensorAverage();
    void timeRemainingToString();
    void cleanup();
};

#endif // SENSORMANAGER_H
