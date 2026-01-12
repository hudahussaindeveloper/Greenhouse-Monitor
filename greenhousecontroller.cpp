#include "greenhousecontroller.h"
#include "QDateTime"
#include <QMap>
#include <QStandardPaths>
#include <QFile>
#include <QDir>
#include <QTextStream>

GreenhouseController::GreenhouseController(QObject *parent): QObject(parent), battery(nullptr), session(nullptr)
{
    battery = new Battery();
    session = new MonitoringSession();
    sessionInProgress = false;
    inContact = true;
    connect(session, &MonitoringSession::sessionCompleted, this, &GreenhouseController::logSession);
    connect(session->getSensorManager(), &SensorManager::updateProgress, this, &GreenhouseController::allSensorsCompleted);
    connect(session->getSensorManager(), &SensorManager::connectionLost, this, &GreenhouseController::contactLost);
    connect(battery, &Battery::pause, this, &GreenhouseController::pauseSession);
    connect(battery, &Battery::unPause, this, &GreenhouseController::resumeSession);
    connect(battery, &Battery::shutDown, this, &GreenhouseController::shutDown);
    connect(session->getSensorManager(), &SensorManager::sensorReading, this, [this](int index, int first, int second){emit sensorReading(index, first, second);});

    inactiveDuration = new QTimer(this);
    inactiveDuration->setSingleShot(true);
    connect(inactiveDuration, &QTimer::timeout, this, &GreenhouseController::shutDown);
}

GreenhouseController::~GreenhouseController()
{
    delete session;
    delete battery;
    delete inactiveDuration;
}

Battery* GreenhouseController::getBattery() {
    return battery;
}

MonitoringSession* GreenhouseController::getSession() {
    return session;
}

void GreenhouseController::usingBattery()
{
    battery->setUsingBattery(true);
}

void GreenhouseController::newSession()
{
    if(!sessionInProgress && inContact){
        session->newSession();
        emit blinkBlueLight();
        sessionInProgress = true;
    }
}

void GreenhouseController::sessionCompleted()
{
    if(sessionInProgress){
        sessionInProgress = false;
        emit sessionCompletedSignal();
    }
}

void GreenhouseController::pauseSession()
{
    if(sessionInProgress){
        session->setPauseSession(true);
    }
    if(!inactiveDuration->isActive()) {
        inactiveDuration->start(300000);
    }
}

void GreenhouseController::resumeSession()
{
    if(sessionInProgress && inContact){
        session->setPauseSession(false);
        if(inactiveDuration->isActive()) {
            inactiveDuration->stop();
        }
    }
}

void GreenhouseController::contactLost()
{
    if(sessionInProgress) {
         pauseSession();
    }
    inContact = false;
    QString message = "WARNING: SENSOR DISCONNECTED";
    emit blinkRedLight(message);
    if(!inactiveDuration->isActive()) {
        inactiveDuration->start(300000);
    }
}

void GreenhouseController::contactEstablished()
{
    inContact = true;
    if(sessionInProgress) {
        resumeSession();
        if(inactiveDuration->isActive()) {
            inactiveDuration->stop();
        }
    }
    emit blinkBlueLight();
}

QString GreenhouseController::getDateTime()
{
    QDateTime currentDateTime = QDateTime::currentDateTime();
    return currentDateTime.toString(Qt::ISODate);
}

void GreenhouseController::logSession(std::map<QString, QString> sessionInfo)
{
    QMap<QString,QString> sessionEntry;

    for(const auto &sessionDetail:sessionInfo){
        sessionEntry[sessionDetail.first] = sessionDetail.second;
    }
    sessionLog.push_back(sessionEntry);
    sessionCompleted();
    viewLogSession(false);
    emit endSession(true);
}

void GreenhouseController::allSensorsCompleted(float progress)
{
    emit all20SensorsCompleted(progress);
}

bool GreenhouseController::getSessionInProgress() {
    return sessionInProgress;
}

QVector<QString> GreenhouseController::viewLogSession(bool shortened) {
    QVector<QString> result;
    QString path = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    QString sessionLogFilePath = path + "/greenhouse.log";
    QString dateHistoryFilePath = path + "/History.log";
    QFile file(sessionLogFilePath);
    QFile file2(dateHistoryFilePath);
    QDir dir(path);
    if(!dir.exists()){
        if(!dir.mkpath(path)){
            qDebug() << "Error in creating directory" << path;
        }else{
            qDebug() << "Directory created" << path;
        }
    }
    if(file.open(QIODevice::Append | QIODevice::Text)){
        QTextStream out(&file);

        for(int i = 0; i < sessionLog.size(); i++) {
            QMap<QString, QString> entries = sessionLog.at(i);
            QString detail_log_entry = QString("Start Time: %1, End Time: %2, Before Calibration Baseline: %3, After Calibration Baseline: %4").arg(entries["start_time"], entries["end_time"], entries["before_calibration_baseline"], entries["after_calibration_baseline"]);
            out << detail_log_entry << "\n";
            if(shortened) {
                QString log_entry = QString("Start Time: %1, End Time: %2").arg(entries["start_time"], entries["end_time"]);
                result.append(log_entry);
            } else {
                QString log_entry = QString("Start Time: %1, End Time: %2, Before Calibration Baseline: %3, After Calibration Baseline: %4").arg(entries["start_time"], entries["end_time"], entries["before_calibration_baseline"], entries["after_calibration_baseline"], "\n");
                result.append(log_entry);
                out << "\n";
            }
        }

        file.close();
    }else{
        qDebug() << "could not open file " << sessionLogFilePath;
        qDebug() << "Error:  " << file.errorString();
    }

    if(file2.open(QIODevice::Append | QIODevice::Text)){
        QTextStream out(&file2);

        for(int i = 0; i < sessionLog.size(); i++) {
            QMap<QString, QString> entries = sessionLog.at(i);

            QString log_entry = QString("Start Time: %1, End Time: %2").arg(entries["start_time"], entries["end_time"]);
            out << log_entry << "\n";
        }

        file2.close();
    }else{
        qDebug() << "could not open file " << sessionLogFilePath;
        qDebug() << "Error:  " << file.errorString();
    }
    qDebug() << result;
    return result;
}

void GreenhouseController::displayLogsToPC(QPlainTextEdit *textBox)
{
    qDebug() << "Displaying logs in PC";
    QString path = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    QString sessionLogFilePath = path + "/greenhouse.log";
    QFile file(sessionLogFilePath);
    if(file.open(QIODevice::ReadOnly | QIODevice::Text)){
        QTextStream in(&file);
        QString logContents = in.readAll();
        textBox->setPlainText(logContents);
        file.close();
    }else{
        qDebug() << "not able to open file";
    }
}

void GreenhouseController::setDate(QDate date) {
    if(!sessionInProgress) {
        session->setDate(date);
    }
}

void GreenhouseController::setTime(QTime time) {
    if(!sessionInProgress) {
        session->setTime(time);
    }
}

QDate GreenhouseController::getDate()
{
    return session->getDate();
}

QTime GreenhouseController::getTime()
{
    return session->getTime();
}

void GreenhouseController::shutDown() {
    if(sessionInProgress) {
        session->forceStop();
        sessionInProgress = false;
    }
    battery->setUsingBattery(false);
    emit applicationShutDown();
}

void GreenhouseController::stopSession() {
    if(sessionInProgress) {
        session->forceStop();
        sessionInProgress = false;
        emit sessionCompletedSignal();
    }
}
