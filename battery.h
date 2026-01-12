#ifndef BATTERY_H
#define BATTERY_H
#include <QObject>
#include <QTimer>

class Battery: public QObject
{
    Q_OBJECT
private:
    int batteryPercentage;
    bool usingBattery;
    QTimer* timer;
    bool batteryLow;
    bool charging;
public:
    Battery();
    ~Battery();
signals:
    void batteryLevelChange(int);
    void pause();
    void unPause();
    void shutDown();
public slots:
    void onCharge();
    void onBattery();
    void setUsingBattery(bool);
};

#endif // BATTERY_H
