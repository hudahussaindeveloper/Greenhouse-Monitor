#ifndef GREENHOUSECONTROLLER_H
#define GREENHOUSECONTROLLER_H

#include <QObject>
#include "battery.h"
#include "monitoringsession.h"
#include <QVector>
#include <QPlainTextEdit>

class GreenhouseController : public QObject
{
    Q_OBJECT
public:
    GreenhouseController(QObject *parent = nullptr);
    ~GreenhouseController();
    Battery* getBattery();
    MonitoringSession* getSession();
    bool getSessionInProgress();

public slots:
    void newSession();
    void sessionCompleted();
    void pauseSession();
    void resumeSession();
    void contactLost();
    void contactEstablished();
    QString getDateTime();
    void logSession(std::map<QString, QString> sessionInfo);
    void allSensorsCompleted(float progress);
    QVector<QString> viewLogSession(bool);
    void displayLogsToPC(QPlainTextEdit *textBox);

    void setDate(QDate);
    void setTime(QTime);
    void shutDown();
    void stopSession();
    void usingBattery();
    QTime getTime();
    QDate getDate();

signals:
    void endSession(bool done);
    void all20SensorsCompleted(float progress);
    void measureProgress(float progress);
    void blinkBlueLight();
    void blinkRedLight(const QString &message);
    void turnOnGreenLight();
    void turnOffGreenLight();
    void sessionCompletedSignal();
    void forceStopSession();
    void applicationShutDown();
    void sensorReading(int, int, int);

private:
    Battery* battery;
    MonitoringSession* session;
    QVector<QMap<QString, QString>> sessionLog;
    QTimer* inactiveDuration;
    bool sessionInProgress;
    bool inContact;
};

#endif // GREENHOUSECONTROLLER_H
