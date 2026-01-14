#include "sensormanager.h"
#include <QTime>

SensorManager::SensorManager(QObject *parent)
    : QObject(parent),
      monitoringActive(false),
      calculatingBaseline(false),
      sensorTotalBaseline(0),
      sensorCount(0),
      currentSensor(0) {
    monitoringPaused = false;
    _thread = new QThread;
    moveToThread(_thread);
    _thread->start();

    countdownTimer = new QTimer(this);
    countdownTimer->setInterval(1000);
    connect(countdownTimer, &QTimer::timeout, this, [this](){
        if(timeRemaining > 0 && !monitoringPaused) {
            timeRemaining--;
            timeRemainingToString();
        }
    });

    sensors.resize(20);
    for (int i = 0; i < sensors.size(); ++i) {
        sensors[i] = new ZoneSensor(i);
        connect(this, &SensorManager::calculateEnvironmentalBaseline, sensors[i], &ZoneSensor::calculateEnvironmentalBaseline);
        connect(sensors[i], &ZoneSensor::calculatedBaseline, this, &SensorManager::handleCalculatedBaseline);
        connect(sensors[i], &ZoneSensor::completedCalibration, this, &SensorManager::calibrationCompletedSlot);
        connect(this, &SensorManager::pauseSensorCalibration, sensors[i], &ZoneSensor::pauseSensor);
        connect(this, &SensorManager::unpauseSensorCalibration, sensors[i], &ZoneSensor::unPauseSensor);
        connect(sensors[i], &ZoneSensor::turnOnFlash, this, [this](){emit turnOnGreenLight();});
        connect(sensors[i], &ZoneSensor::turnOffFlash, this, [this](){emit turnOffGreenLight();});
        connect(this, &SensorManager::forceStopSensor, sensors[i], &ZoneSensor::forceStop);
        connect(sensors[i], &ZoneSensor::connectionLost, this, [this](){emit connectionLost();});
        connect(sensors[i], &ZoneSensor::emitCurrentReading, this, [this, i](int first, int second){emit sensorReading(i, first, second);});
        connect(sensors[i], &ZoneSensor::debugMessage,this, &SensorManager::debugMessage);
    }
}

void SensorManager::cleanup() {
    qDeleteAll(sensors);
    if(countdownTimer) {
        countdownTimer->stop();
        delete countdownTimer;
    }
    _thread->quit();
}

SensorManager::~SensorManager() {
    QMetaObject::invokeMethod(this, "cleanup");
    _thread->wait();
    delete _thread;
}

void SensorManager::startMonitoring() {
    monitoringActive = true;
    beforeCalibration = true;
    // 5 sec initial baseline + (20 sensors * 6 sec each) + 5 sec final baseline
    timeRemaining = (5*2 + 20*6);
    timeRemainingToString();
    countdownTimer->start();
    emit debugMessage("Starting monitoring session");
    calculateBaseline();
}

void SensorManager::pauseMonitoring() {
    monitoringPaused = true;
    countdownTimer->stop();
    emit pauseSensorCalibration();
    qDebug() << "Pausing monitoring - Sensor Manager";
    emit debugMessage("Pausing monitoring - Sensor Manager");
}

void SensorManager::unpauseMonitoring() {
    if (monitoringPaused) {
        monitoringPaused = false;
        countdownTimer->start();
        if(calculatingBaseline) {
            calculateBaseline();
        }
        emit unpauseSensorCalibration();
        emit debugMessage("Resuming monitoring - Sensor Manager");
    }
}

void SensorManager::calculateBaseline() {
    calculatingBaseline = true;
    sensorTotalBaseline = 0;
    sensorCount = 0;
    emit debugMessage("Calculating environmental baseline across all sensors");
    if(!monitoringPaused) {
        emit calculateEnvironmentalBaseline();
    }
}

float SensorManager::calculateSensorAverage() {
    return sensorTotalBaseline / static_cast<float>(sensorCount);
}

void SensorManager::handleCalculatedBaseline(float frequency) {
    if(calculatingBaseline && !monitoringPaused) {
        sensorTotalBaseline += frequency;
        ++sensorCount;

        if (sensorCount == sensors.size()) {
            qDebug() << "All sensors accounted for" << sensorTotalBaseline;

            float averageBaseline = calculateSensorAverage();
            calculatingBaseline = false;
            qDebug() << sensorCount;
            qDebug() << "Emitting";
            emit debugMessage(QString("Baseline calculated: %1 (avg from %2 sensors)")
                             .arg(averageBaseline).arg(sensorCount));
            emit calculatedBaseline(averageBaseline, beforeCalibration);
            if (beforeCalibration) {
                beforeCalibration = false;
                currentSensor = 0;
                monitoringActive = true;
                emit debugMessage("Starting calibration cycle");
                sensors[currentSensor]->startCalibration();
            } else {
                qDebug() << "Monitoring cycle is now completed";
                emit debugMessage("Monitoring cycle completed");
            }
        }
    }
}

void SensorManager::calibrationCompletedSlot(int sensorIndex) {
    if (sensorIndex < sensors.size() - 1 && monitoringActive) {
        float percent = (static_cast<float>(sensorIndex)/static_cast<float>(20))*100;
        emit updateProgress(percent);
        sensors[++currentSensor]->startCalibration();
    } else {
        monitoringActive = false;
        countdownTimer->stop();
        timeRemaining = 0;
        timeRemainingToString();
        emit updateProgress(100.0f);
        calculateBaseline();
    }
}

void SensorManager::timeRemainingToString() {
    QTime time(0,0,0);
    time = time.addSecs(timeRemaining);
    QString estimatedTime = time.toString("hh:mm:ss");
    emit estimatedTimeRemaining(estimatedTime);
}

void SensorManager::forceStop() {
    monitoringActive = false;
    calculatingBaseline = false;
    currentSensor = 0;
    monitoringPaused = false;
    countdownTimer->stop();
    timeRemaining = 0;
    timeRemainingToString();
    emit debugMessage("Force stopping all sensors");
    emit forceStopSensor();
}

bool SensorManager::checkAllConnected() {
    int count = 0;
    for (int i = 0; i < sensors.size() - 1; i++) {
        if(sensors.at(i)->getConnected()) {
            count += 1;
        }
    }
    if(count == 20) {
        return true;
    }
    return false;
}

void SensorManager::simulateDisconnection() {
    emit debugMessage("SIMULATION: Disconnecting sensor 10");
    if(sensors.size() > 10) {
        sensors[10]->setConnection(false);
        // The sensor will emit connectionLost which gets forwarded
    }
}

void SensorManager::simulateReconnection() {
    emit debugMessage("SIMULATION: Reconnecting sensor 10");
    if(sensors.size() > 10) {
        sensors[10]->setConnection(true);
    }
}

QVector<ZoneSensor*>* SensorManager::getZoneSensors() {
    return &sensors;
}
