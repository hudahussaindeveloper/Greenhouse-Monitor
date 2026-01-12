#include "battery.h"
#include <QDebug>

Battery::Battery()
{
    batteryPercentage = 100;
    usingBattery = false;
    charging = false;
    timer = new QTimer();
    timer->start(5000);
    connect(timer, &QTimer::timeout, this, [&](){
        if(usingBattery && !charging) {
            if(batteryPercentage > 0) {
                batteryPercentage -= 5;
                emit batteryLevelChange(batteryPercentage);
            }

            if (batteryPercentage <= 10 && !batteryLow) {
                batteryLow = true;
                emit pause();
                qDebug() << "Pausing Session";
            }
            if (batteryPercentage == 0) {
                emit shutDown();
                qDebug() << "Shutting Down";
            }
        } else if (charging) {
            if (batteryPercentage < 100) {
                batteryPercentage += 5;
                if(usingBattery) {
                    emit batteryLevelChange(batteryPercentage);
                }
            }
            if (batteryLow) {
                batteryLow = false;
                if(usingBattery) {
                    emit unPause();
                }
            }
        }
    });
}

void Battery::onCharge() {
    charging = true;
}

void Battery::onBattery() {
    charging = false;
}

void Battery::setUsingBattery(bool value) {
    usingBattery = value;
}

Battery::~Battery() {
    delete timer;
}
