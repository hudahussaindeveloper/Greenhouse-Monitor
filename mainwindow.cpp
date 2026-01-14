#include "mainwindow.h"
#include "ui_mainwindow.h"
#include <QStandardPaths>
#include <QFile>
#include <QTextStream>
#include <QStyle>
#include <QApplication>
#include <QFrame>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent), ui(new Ui::MainWindow)
{
    ui->setupUi(this);
    setupModernUi();
    widgets = ui->menuStack;
    menuItemCount = 4;
    selectedMainMenuIndex = 0;
    selectedDateTimeIndex = 0;
    editingDateTime = false;
    selectedDateIndex = 0;
    selectedTimeIndex = 0;
    selectedSensorWaveFormIndex = 0;
    widgets->setCurrentIndex(4);
    powerOn = false;

    series = new QLineSeries;
    series->append(20, 20);
    chart = new QChart;
    chart->addSeries(series);
    chart->createDefaultAxes();
    chartView = new QChartView(chart);
    chartView->setRenderHint(QPainter::Antialiasing);
    chartView->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    chart->axes(Qt::Vertical).at(0)->setRange(-20, 20);
    chart->axes(Qt::Horizontal).at(0)->setVisible(false);
    timePassed = 0.0;
    ui->waveFormLayout->addWidget(chartView);
}

void MainWindow::repolish(QWidget *w)
{
    if (!w)
        return;
    w->style()->unpolish(w);
    w->style()->polish(w);
    w->update();
}

void MainWindow::appendDebugOutput(const QString &text)
{
    if (!ui->debugOutput)
        return;

    ui->debugOutput->appendPlainText(text);

    // Auto-scroll to bottom (important for logs)
    QTextCursor c = ui->debugOutput->textCursor();
    c.movePosition(QTextCursor::End);
    ui->debugOutput->setTextCursor(c);
}

void MainWindow::setupModernUi()
{
    // Lightweight modern theme (keeps your existing per-widget styles working)
    ui->label_5->setStyleSheet("");
    ui->label_2->setStyleSheet("");
    ui->contactLostButton->setStyleSheet("");
    ui->contactFoundButton->setStyleSheet("");
    ui->scrollArea->setStyleSheet("");
    ui->scrollAreaWidgetContents->setStyleSheet("");
    ui->session->setStyleSheet("");
    ui->scrollArea->setPalette(QPalette());
    ui->scrollArea->widget()->setPalette(QPalette());

    qApp->setStyleSheet(R"QSS(
        QMainWindow { background: #121212; }

        /* Device screen */
        #menuStack {
            background: #1a1a1a;
            border: 1px solid #2a2a2a;
            border-radius: 14px;
        }

        QPushButton {
            background: #262626;
            color: #e6e6e6;
            border: 1px solid #343434;
            border-radius: 10px;
            padding: 6px 10px;
        }
        QPushButton:hover { background: #2f2f2f; }
        QPushButton:pressed { background: #1f1f1f; }

        QProgressBar {
            background: #242424;
            border: 1px solid #343434;
            border-radius: 8px;
            text-align: center;
        }
        QProgressBar::chunk {
            background: #2d7dff;
            border-radius: 7px;
        }

        QPlainTextEdit, QTextEdit {
            background: #161616;
            color: #e6e6e6;
            border: 1px solid #343434;
            border-radius: 10px;
            padding: 6px;
        }

        QLabel {
            color: #e6e6e6;
        }

        /* Menu selection highlight (only for labels you mark selected=true in code) */
        QLabel[selected="true"] {
            background: #2d7dff;
            color: white;
            border-radius: 8px;
            padding: 6px 6px;
        }

        /* ---------- Session Log (QListWidget) ---------- */
        QListWidget#sessionLog {
            background: #070b10;
            border: 1px solid rgba(255,255,255,0.12);
            border-radius: 14px;
            padding: 8px;
            color: #d7dde6;
        }

        QListWidget#sessionLog::item {
            background: transparent;
            padding: 6px 8px;
            border-radius: 8px;
        }

        QListWidget#sessionLog::item:selected {
            background: rgba(74, 134, 255, 0.22);
            color: #eef4ff;
        }

        QListWidget#sessionLog::item:hover {
            background: rgba(255,255,255,0.06);
        }

        QScrollArea#scrollArea {
            background: transparent;
            border: 1px solid rgba(255,255,255,0.12);
            border-radius: 14px;
        }

        QScrollArea#scrollArea QWidget#scrollAreaWidgetContents {
            background: #070b10;
            border-radius: 14px;
            padding: 10px;
        }
            
        QScrollArea#scrollArea QLabel {
                background: transparent;
                color: #d7dde6;
                padding: 4px 0;
        }

        QScrollArea#scrollArea QLabel[autoFillBackground="true"] {
        background: transparent;
        }
    )QSS");

    // Icons (uses built-in Qt icons, so no image assets needed)
    ui->up_btn->setText("▲");
    ui->down_btn->setText("▼");

    ui->home->setText("≡");

    ui->start->setText("▷");
    ui->pause->setText("||");
    ui->stop->setText("□");
}

void MainWindow::connectToController(GreenhouseController *control)
{
    connect(ui->pushButton_showLogs, &QPushButton::clicked, this, &MainWindow::on_pushButton_showLogs_clicked);
    connect(this, &MainWindow::displayLogsOnPC, control, &GreenhouseController::displayLogsToPC);
    connect(ui->pushButton_DisconnectPC, &QPushButton::clicked, this, &MainWindow::on_pushButton_DisconnectPC_clicked);
    connect(control->getBattery(), &Battery::batteryLevelChange, ui->progressBar, &QProgressBar::setValue);
    connect(ui->onCharge, &QPushButton::pressed, control->getBattery(), &Battery::onCharge);
    connect(ui->onBattery, &QPushButton::pressed, control->getBattery(), &Battery::onBattery);
    connect(control, &GreenhouseController::all20SensorsCompleted, ui->sessionProgress, &QProgressBar::setValue);
    connect(control->getSession()->getSensorManager(), &SensorManager::estimatedTimeRemaining, ui->sessionTimeRemaining, &QLabel::setText);
    connect(control, &GreenhouseController::sessionCompletedSignal, this, [this]()
            { ui->session->setText("New Session"); });
    createMainMenu(control);

    connect(control->getSession()->getSensorManager(),
            &SensorManager::debugMessage,
            this,
            &MainWindow::appendDebugOutput);

    connect(control->getSession()->getSensorManager(), &SensorManager::turnOnGreenLight, this, [this]()
            { ui->treatmentLight->setStyleSheet("background-color: rgb(88,240,0);"); });
    connect(control->getSession()->getSensorManager(), &SensorManager::turnOffGreenLight, this, [this]()
            { ui->treatmentLight->setStyleSheet("background-color: rgb(0,0,0);"); });
    connect(ui->home, &QPushButton::pressed, this, [this, control]()
            {
        if(powerOn) {
            editingDateTime = false;
            selectedDateIndex = 0;
            selectedTimeIndex = 0;
            widgets->setCurrentIndex(0);
        } });
    connect(ui->pause, &QPushButton::pressed, control, &GreenhouseController::pauseSession);
    connect(ui->stop, &QPushButton::pressed, this, [this, control]()
            {
        if(powerOn && control->getSessionInProgress()) {
            control->stopSession();
            ui->session->setText("New Session");
            ui->sessionProgress->setValue(0);
            widgets->setCurrentIndex(0);
        } });
    ui->scrollArea->setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    ui->scrollArea->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    ui->contactFoundLight->setStyleSheet("background-color: rgb(0,212,240);");
    connect(ui->contactLostButton, &QPushButton::pressed, control->getSession()->getSensorManager(), &SensorManager::simulateDisconnection);
    connect(control, &GreenhouseController::blinkBlueLight, this, [this]()
            {
        this->ui->contactLostLight->setStyleSheet("background-color: rgb(0,0,0);");
        this->ui->contactFoundLight->setStyleSheet("background-color: rgb(0,212,240);"); });
    connect(control, &GreenhouseController::blinkRedLight, this, [this]()
            {
        ui->contactFoundLight->setStyleSheet("background-color: rgb(0,0,0);");
        ui->contactLostLight->setStyleSheet("background-color: rgb(240,64,0);"); });
    connect(ui->contactFoundButton, &QPushButton::pressed, this, [control]() {
        control->getSession()->getSensorManager()->simulateReconnection();
        control->contactEstablished();
    });
    connect(ui->powerButton, &QPushButton::pressed, this, [this, control]()
            {
        if(powerOn) {
            powerOn = false;
            widgets->setCurrentIndex(4);
            control->shutDown();
        } else {
            powerOn = true;
            widgets->setCurrentIndex(0);
            control->usingBattery();
        } });

    connect(control, &GreenhouseController::sensorReading, this, [this](int index, int first, int second)
            {
        if(index == selectedSensorWaveFormIndex && powerOn) {
            timePassed += 0.1;
            double y = first * qSin(2 * M_PI * second * 0.1 * timePassed);
            series->append(timePassed, y);
            chartView->chart()->axes(Qt::Horizontal).at(0)->setRange(timePassed - 3, timePassed);
            chartView->repaint();
            chartView->update();
        } });

    connect(this, &MainWindow::setDate, control, &GreenhouseController::setDate);
    connect(this, &MainWindow::setTime, control, &GreenhouseController::setTime);
    connect(control, &GreenhouseController::applicationShutDown, this, [this]()
            {
        powerOn = false;
        widgets->setCurrentIndex(4); });
}

void MainWindow::createMainMenu(GreenhouseController *control)
{
    mainMenu = ui->mainMenuWidget;

    connect(ui->up_btn, &QPushButton::clicked, this, [this]()
            {
        if(powerOn) {
            switch(widgets->currentIndex()) {
            case 0:
                mainMenuMoveUp();
                break;
            case 2:
                ui->scrollArea->verticalScrollBar()->setValue(ui->scrollArea->verticalScrollBar()->value() - 20);
                break;
            case 3:
                if(!editingDateTime) {
                     dateTimeMoveUp();
                }
                else {
                    incrementDateTime();
                }
                break;
            case 5:
                if(selectedSensorWaveFormIndex < 19) {
                    selectedSensorWaveFormIndex += 1;
                    ui->currentElectrodeWaveView->setText(QString::number(selectedSensorWaveFormIndex));
                }
            default:
                break;
            }
        } });
    connect(ui->down_btn, &QPushButton::clicked, this, [this]()
            {
        if(powerOn) {
            switch(widgets->currentIndex()) {
            case 0:
                mainMenuMoveDown();
                break;
            case 2:
                ui->scrollArea->verticalScrollBar()->setValue(ui->scrollArea->verticalScrollBar()->value() + 20);
                break;
            case 3:
                if(!editingDateTime) {
                     dateTimeMoveDown();
                }
                else {
                    decrementDateTime();
                }
                break;
            case 5:
                if(selectedSensorWaveFormIndex > 0) {
                    selectedSensorWaveFormIndex -= 1;
                    ui->currentElectrodeWaveView->setText(QString::number(selectedSensorWaveFormIndex));
                }
            default:
                break;
            }
        } });

    connect(ui->start, &QPushButton::clicked, this, [this, control]()
            {
        if (powerOn) {
            switch(widgets->currentIndex()) {
            case 0:
                switch(selectedMainMenuIndex) {
                    case 2:
                          setFocusDateTimeSelection(selectedDateTimeIndex);
                          ui->timeEdit->setTime(control->getTime());
                          ui->dateEdit->setDate(control->getDate());
                          widgets->setCurrentIndex(3);
                        break;
                    case 3:
                        widgets->setCurrentIndex(5);
                        break;
                    case 0:
                        if(!control->getSessionInProgress()) {
                            control->newSession();
                            ui->session->setText("View session progress");
                        }
                        widgets->setCurrentIndex(1);
                        break;
                    case 1:
                        qDebug() << "in the session log";
                        QVector<QString> entries;
                        QWidget *labels = new QWidget;
                        labels->setObjectName("scrollAreaWidgetContents");   // <-- critical
                        labels->setAutoFillBackground(false);

                        QVBoxLayout *labels_layout = new QVBoxLayout(labels);
                        labels_layout->setContentsMargins(10, 10, 10, 10);
                        labels_layout->setSpacing(8);
                        labels->setLayout(labels_layout);

                        QString path = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
                        QString sessionLogFilePath = path + "/History.log";
                        QFile file(sessionLogFilePath);

                        if (file.open(QIODevice::ReadOnly | QIODevice::Text)) {
                            QTextStream in(&file);
                            while (!in.atEnd()) {
                                QString line = in.readLine();

                                QLabel *label = new QLabel(line);
                                label->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
                                label->setWordWrap(true);

                                // CRITICAL: prevent QLabel from painting a white background
                                label->setAutoFillBackground(false);
                                label->setStyleSheet("background: transparent; color: #d7dde6;");

                                labels_layout->addWidget(label);
                            }
                            file.close();
                        } else {
                            qDebug() << "MainWindow: not able to open file";
                        }

                        ui->scrollArea->setWidget(labels);

                        // Optional but helps prevent weird â€œwhite viewportâ€ behavior
                        ui->scrollArea->setFrameShape(QFrame::NoFrame);
                        ui->scrollArea->viewport()->setAutoFillBackground(false);

                        widgets->setCurrentIndex(2);
                        break;
                    }
                break;
            case 1:
                control->resumeSession();
                break;
            case 3:
                if(!editingDateTime) {
                    editingDateTime = true;
                } else {
                    if(selectedDateIndex < 2 || selectedTimeIndex < 1) {
                        selectedDateIndex += 1;
                        selectedTimeIndex += 1;
                    }else  {
                        selectedDateIndex = 0;
                        selectedTimeIndex = 0;
                        emit setDate(ui->dateEdit->date());
                        emit setTime(ui->timeEdit->time());
                        editingDateTime = false;
                    }
                }
            default:
                break;
            }
        } });

    setFocusMenuSelection(selectedMainMenuIndex);
}

void MainWindow::mainMenuMoveUp()
{
    if (selectedMainMenuIndex > 0)
    {
        setFocusMenuSelection(selectedMainMenuIndex - 1);
    }
}

void MainWindow::mainMenuMoveDown()
{
    if (selectedMainMenuIndex < menuItemCount - 1)
    {
        setFocusMenuSelection(selectedMainMenuIndex + 1);
    }
}

void MainWindow::setFocusMenuSelection(int index)
{
    for (int i = 0; i < menuItemCount; i++)
    {
        QLabel *option = qobject_cast<QLabel *>(ui->mainMenuLayout->itemAt(i)->widget());
        if (option)
        {
            option->setProperty("selected", false);
            repolish(option);
        }
    }
    QLabel *selectedOption = qobject_cast<QLabel *>(ui->mainMenuLayout->itemAt(index)->widget());
    if (selectedOption)
    {
        selectedOption->setProperty("selected", true);
        repolish(selectedOption);
    }
    selectedMainMenuIndex = index;
}

void MainWindow::dateTimeMoveUp()
{
    if (selectedDateTimeIndex > 0)
    {
        setFocusDateTimeSelection(selectedDateTimeIndex - 1);
    }
}

void MainWindow::dateTimeMoveDown()
{
    if (selectedDateTimeIndex < 1)
    {
        setFocusDateTimeSelection(selectedDateTimeIndex + 1);
    }
}

void MainWindow::setFocusDateTimeSelection(int index)
{
    for (int i = 0; i < 2; i++)
    {
        QLabel *option = qobject_cast<QLabel *>(ui->dateTimeLayout->itemAt(i)->widget());
        if (option)
        {
            option->setProperty("selected", false);
            repolish(option);
        }
    }
    QLabel *selectedOption = qobject_cast<QLabel *>(ui->dateTimeLayout->itemAt(index)->widget());
    if (selectedOption)
    {
        selectedOption->setProperty("selected", true);
        repolish(selectedOption);
    }
    selectedDateTimeIndex = index;
}

void MainWindow::incrementDateTime()
{
    if (selectedDateTimeIndex == 0)
    {
        selectedDateIndex = 2;
        switch (selectedTimeIndex)
        {
        case 0:
            ui->timeEdit->setTime(QTime(ui->timeEdit->time().hour() + 1, ui->timeEdit->time().minute(), ui->timeEdit->time().second()));
            break;
        case 1:
            ui->timeEdit->setTime(QTime(ui->timeEdit->time().hour(), ui->timeEdit->time().minute() + 1, ui->timeEdit->time().second()));
            break;
        }
    }
    else
    {
        selectedTimeIndex = 1;
        switch (selectedDateIndex)
        {
        case 0:
            ui->dateEdit->setDate(ui->dateEdit->date().addYears(1));
            break;
        case 1:
            ui->dateEdit->setDate(ui->dateEdit->date().addMonths(1));
            break;
        case 2:
            ui->dateEdit->setDate(ui->dateEdit->date().addDays(1));
            break;
        }
    }
}

void MainWindow::decrementDateTime()
{
    if (selectedDateTimeIndex == 0)
    {
        selectedDateIndex = 2;
        qDebug() << "in here";
        switch (selectedTimeIndex)
        {
        case 0:
            ui->timeEdit->setTime(QTime(ui->timeEdit->time().hour() - 1, ui->timeEdit->time().minute(), ui->timeEdit->time().second()));
            break;
        case 1:
            ui->timeEdit->setTime(QTime(ui->timeEdit->time().hour(), ui->timeEdit->time().minute() - 1, ui->timeEdit->time().second()));
            break;
        }
    }
    else
    {
        selectedTimeIndex = 1;
        switch (selectedDateIndex)
        {
        case 0:
            ui->dateEdit->setDate(ui->dateEdit->date().addYears(-1));
            break;
        case 1:
            ui->dateEdit->setDate(ui->dateEdit->date().addMonths(-1));
            break;
        case 2:
            ui->dateEdit->setDate(ui->dateEdit->date().addDays(-1));
            break;
        }
    }
}

MainWindow::~MainWindow()
{
    delete series;
    delete chart;
    delete ui;
}

void MainWindow::on_pushButton_showLogs_clicked()
{
    emit displayLogsOnPC(ui->plainTextEdit_PC);
}

void MainWindow::on_pushButton_DisconnectPC_clicked()
{
    ui->plainTextEdit_PC->setPlainText("");
}
