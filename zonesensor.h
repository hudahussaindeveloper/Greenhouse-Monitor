#ifndef ZONESENSOR_H
#define ZONESENSOR_H

#include <QObject>
#include <QThread>
#include <QTimer>
#include <QMutex>
#include <memory>
#include "sensorsimulator.h"
#include <QPair>

class ZoneSensor : public QObject
{
    Q_OBJECT
private:
    int index;
    int currentReadingTotal;
    int currentReadingCount;
    QThread* _thread = nullptr;
    QTimer* _baselineTimer = nullptr;
    SensorSimulator* sensor = nullptr;
    bool calibrationActive;
    bool calibrationPaused;
    bool calculatingBaseline;
    bool calculateBaselinePaused;
    bool sensorPaused;
    int detectCurrentReading();
    void applyAdjustment(float);
    void runCalibration(float);
    bool connected;

    QTimer* detectReading;
    QPair<int,int> currentReading;

public:
    ZoneSensor(int);
    ~ZoneSensor();
    void cleanup();

public slots:
    void startCalibration();
    void calculateEnvironmentalBaseline();
    void pauseSensor();
    void unPauseSensor();
    void forceStop();
    bool getConnected();
    void setConnection(bool);
signals:
    void debugMessage(const QString& message);

    void calculatedBaseline(float);
    int completedCalibration(int);
    void turnOnFlash();
    void turnOffFlash();
    void connectionLost();
    void emitCurrentReading(int, int);
};

#endif // ZONESENSOR_H
