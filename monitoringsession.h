#ifndef MONITORINGSESSION_H
#define MONITORINGSESSION_H

#include "sensormanager.h"
#include <QString>
#include <map>
#include <QDateTime>
#include <QObject>

class MonitoringSession : public QObject
{
    Q_OBJECT
public:
    MonitoringSession();
    ~MonitoringSession();

    void newSession();
    SensorManager* getSensorManager();

    void setPauseSession(bool pause);
    void getDateTime();
    void setDate(QDate);
    void setTime(QTime);

public slots:
    void calculatedBaseline(float, bool);
    void sessionComplete();
    void forceStop();
    QTime getTime();
    QDate getDate();

signals:
    void startMonitoring();
    void sessionCompleted(std::map<QString,QString>);
    void pauseSession();
    void unpauseSession();
    void forceStopSensorManager();

private:
    SensorManager* sensorManager;
    bool sessionPaused;
    QString startDateTime;
    QString beforeCalibrationBaseline;
    QString afterCalibrationBaseline;
    QString endDateTime;
    bool sessionActive;
    QDateTime datetime;
    QTimer* dateTimeUpdateTimer;
};

#endif // MONITORINGSESSION_H
