#ifndef SENSORSIMULATOR_H
#define SENSORSIMULATOR_H

#include <QObject>
#include <QRandomGenerator>
#include <QPair>
#include <QDebug>

class SensorSimulator : public QObject
{
    Q_OBJECT
public:
    SensorSimulator(int, int);
    ~SensorSimulator();
    QPair<int,int> readSensorData();
private:
    QRandomGenerator* generator;
    int startRange;
    int endRange;
};

#endif // SENSORSIMULATOR_H
