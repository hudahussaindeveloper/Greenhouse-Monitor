#include "zonesensor.h"
#include <QDebug>
#include <QElapsedTimer>

ZoneSensor::ZoneSensor(int index)
{
    _thread = new QThread;
    moveToThread(_thread);
    _thread->start();

    this->index = index;

    this->sensor = new SensorSimulator(1,20);

    this->calibrationActive = false;
    this->sensorPaused = false;
    calculatingBaseline = false;
    connected = true;

    detectReading = new QTimer(_thread);
    detectReading->start(100);

    connect(this, &ZoneSensor::calculatedBaseline, this, [this](float currentBaseline){
        if(this->calibrationActive && !sensorPaused) {
            this->runCalibration(currentBaseline);
        };
    });
    connect(detectReading, &QTimer::timeout, this, [this](){
        currentReading = sensor->readSensorData();
        emitCurrentReading(currentReading.first, currentReading.second);
    });
}

void ZoneSensor::startCalibration() {
    this->calibrationActive = true;
    calculatingBaseline = true;
    if(!sensorPaused) {
         this->calculateEnvironmentalBaseline();
    }
}

void ZoneSensor::runCalibration(float currentBaseline) {
    if (!sensorPaused) {
        qDebug() << "Started Calibration" << index;
        emit debugMessage(QString("Started Calibration %1").arg(index));
        emit turnOnFlash();
        int application_count = 0;
        while (application_count < 16 && !sensorPaused && calibrationActive) {
            currentBaseline += 5;
            applyAdjustment(currentBaseline);
            application_count += 1;
            QElapsedTimer timer;
            timer.start();
            while(timer.elapsed() < 62) {};
        }
        if(!sensorPaused) {
            qDebug() << "Completed Calibration" << index;
            emit debugMessage(QString("Completed Calibration %1").arg(index));
            emit turnOffFlash();
            emit completedCalibration(index);
            calibrationActive = false;
        }
    }
}

void ZoneSensor::calculateEnvironmentalBaseline() {
    calculatingBaseline = true;
    float currentReadingCount = 0;
    float currentReadingTotal = 0;
    QElapsedTimer elapsedTime;
    elapsedTime.start();
    // 5 second baseline calculation
    while(elapsedTime.elapsed() < 5000 && !sensorPaused) {
        currentReadingTotal += (currentReading.first * currentReading.second);
        currentReadingCount += (currentReading.second);
    }
    if(!sensorPaused) {
        float baseline = currentReadingTotal/currentReadingCount;
        calculatingBaseline = false;
        emit calculatedBaseline(baseline);
    }
}

void ZoneSensor::pauseSensor() {
    qDebug() << "Pausing zone sensor" << index;
    emit debugMessage(QString("Pausing zone sensor %1").arg(index));
    sensorPaused = true;
    emit turnOffFlash();
}

void ZoneSensor::unPauseSensor() {
    emit debugMessage(QString("Unpausing zone sensor %1").arg(index));
    sensorPaused = false;
    if(calibrationActive) {
        this->startCalibration();
    }
    else if(calculatingBaseline) {
        this->calculateEnvironmentalBaseline();
    }
}

void ZoneSensor::applyAdjustment(float value) {
}

void ZoneSensor::cleanup() {
    delete this->sensor;
    delete this->detectReading;
    _thread->quit();
}

ZoneSensor::~ZoneSensor() {
    QMetaObject::invokeMethod(this, "cleanup");
    _thread->wait();
    delete _thread;
}

void ZoneSensor::forceStop() {
    calibrationActive = false;
    sensorPaused = false;
}

void ZoneSensor::setConnection(bool value) {
    connected = value;
    if(!connected) {
        emit debugMessage(QString("Sensor %1 disconnected").arg(index));
        pauseSensor();
        emit connectionLost();
    } else {
        emit debugMessage(QString("Sensor %1 reconnected").arg(index));
    }
}

bool ZoneSensor::getConnected() {
    return connected;
}
