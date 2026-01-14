#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include "greenhousecontroller.h"
#include "zonesensor.h"
#include "monitoringsession.h"
#include "sensormanager.h"
#include <QDebug>
#include <QPushButton>
#include <QVBoxLayout>
#include <QVector>
#include <QString>
#include <QStackedWidget>
#include <QLabel>
#include <QScrollBar>
#include <QtCharts>
#include <QLineSeries>

QT_BEGIN_NAMESPACE
namespace Ui
{
    class MainWindow;
}
QT_END_NAMESPACE

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    MainWindow(QWidget *parent = nullptr);
    ~MainWindow();
    void connectToController(GreenhouseController *);
    void connectToSensor(ZoneSensor *);

private:
    Ui::MainWindow *ui;

    void setupModernUi();
    static void repolish(QWidget *w);
    QStackedWidget *widgets;

    void createMainMenu(GreenhouseController *);
    int selectedMainMenuIndex = 0;
    QWidget *mainMenu;
    QVBoxLayout *mainMenuLayout;
    int menuItemCount;
    void mainMenuMoveUp();
    void mainMenuMoveDown();
    void setFocusMenuSelection(int);
    bool powerOn;
    void dateTimeMoveUp();
    void dateTimeMoveDown();
    void setFocusDateTimeSelection(int);
    int selectedDateTimeIndex;
    int selectedDateIndex;
    int selectedTimeIndex;
    bool editingDateTime;
    int selectedSensorWaveFormIndex;
    void incrementDateTime();
    void decrementDateTime();
    void appendDebugOutput(const QString& text);
    QLineSeries *series;
    QChart *chart;
    QChartView *chartView;
    double timePassed;

signals:
    void setDate(QDate);
    void setTime(QTime);
    void viewLogsOnPC(bool shortened);
    void displayLogsOnPC(QPlainTextEdit *textBox);

private slots:
    void on_pushButton_showLogs_clicked();
    void on_pushButton_DisconnectPC_clicked();
};
#endif // MAINWINDOW_H
