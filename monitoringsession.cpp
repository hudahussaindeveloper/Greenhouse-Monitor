#include "monitoringsession.h"
#include <QDateTime>

MonitoringSession::MonitoringSession() :
    sessionPaused(false),
    startDateTime(""),
    beforeCalibrationBaseline(""),
    afterCalibrationBaseline(""),
    endDateTime(""),
    sessionActive(false)
{
    sensorManager = new SensorManager();
    datetime = QDateTime::currentDateTime();
    dateTimeUpdateTimer = new QTimer();
    connect(this, &MonitoringSession::startMonitoring, sensorManager, &SensorManager::startMonitoring);
    connect(this, &MonitoringSession::pauseSession, sensorManager, &SensorManager::pauseMonitoring);
    connect(this, &MonitoringSession::unpauseSession, sensorManager, &SensorManager::unpauseMonitoring);
    connect(this, &MonitoringSession::forceStopSensorManager, sensorManager, &SensorManager::forceStop);
    connect(sensorManager, &SensorManager::calculatedBaseline, this, &MonitoringSession::calculatedBaseline);
    connect(dateTimeUpdateTimer, &QTimer::timeout, this, [this](){
        datetime = datetime.addMSecs(1000);
    });
    dateTimeUpdateTimer->start(1000);
}

MonitoringSession::~MonitoringSession()
{
    delete sensorManager;
    delete dateTimeUpdateTimer;
}

void MonitoringSession::newSession()
{
    startDateTime = datetime.toString("yyyy-MM-dd HH:mm:ss");
    beforeCalibrationBaseline = "";
    afterCalibrationBaseline = "";
    endDateTime = "";
    sessionActive = true;
    sessionPaused = false;
    qDebug() << "Starting monitoring";
    emit startMonitoring();
}

void MonitoringSession::sessionComplete()
{
    std::map<QString, QString> sessionInfo;

    sessionInfo["start_time"] = startDateTime;
    sessionInfo["end_time"] = endDateTime;
    sessionInfo["before_calibration_baseline"] = beforeCalibrationBaseline;
    sessionInfo["after_calibration_baseline"] = afterCalibrationBaseline;
    qDebug() << sessionInfo;
    emit sessionCompleted(sessionInfo);

    startDateTime = "";
    endDateTime = "";
    beforeCalibrationBaseline = "";
    afterCalibrationBaseline = "";
    sessionActive = false;
}

void MonitoringSession::calculatedBaseline(float baseline, bool beforeCalibration) {
    if (beforeCalibration) {
        beforeCalibrationBaseline = QString::number(baseline);
    } else {
        afterCalibrationBaseline = QString::number(baseline);
        endDateTime = datetime.toString("yyyy-MM-dd HH:mm:ss");
        sessionComplete();
    }
}

void MonitoringSession::setPauseSession(bool pause)
{
    sessionPaused = pause;

    if (pause) {
        emit pauseSession();
    } else {
        emit unpauseSession();
    }
}

void MonitoringSession::setDate(QDate date)
{
    if(!sessionActive) {
        datetime.setDate(date);
    }
}

void MonitoringSession::setTime(QTime time)
{
    if(!sessionActive) {
        datetime.setTime(time);
    }
}

QDate MonitoringSession::getDate()
{
    return datetime.date();
}

QTime MonitoringSession::getTime()
{
    return datetime.time();
}

void MonitoringSession::forceStop() {
    startDateTime = "";
    endDateTime = "";
    beforeCalibrationBaseline = "";
    afterCalibrationBaseline = "";
    sessionActive = false;
    sessionPaused = false;
    emit forceStopSensorManager();
}

SensorManager* MonitoringSession::getSensorManager() {
    return sensorManager;
}
