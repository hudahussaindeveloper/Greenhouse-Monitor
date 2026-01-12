#include "sensorsimulator.h"

SensorSimulator::SensorSimulator(int signalRangeStart, int signalRangeEnd)
{
    generator = new QRandomGenerator;
    if(signalRangeStart <= signalRangeEnd) {
        startRange = signalRangeStart;
        endRange = signalRangeEnd;
    } else {
        startRange = 0;
        endRange = 0;
    }
}

QPair<int,int> SensorSimulator::readSensorData() {
    QPair<int,int> result;
    result.first = QRandomGenerator::global()->bounded(startRange,endRange+1);
    result.second = QRandomGenerator::global()->bounded(startRange,endRange+1);
    return result;
}

SensorSimulator::~SensorSimulator() {
    delete generator;
}
