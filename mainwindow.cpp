#include "mainwindow.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QPushButton>
#include <QGroupBox>
#include <QFileDialog>
#include <QInputDialog>
#include <QHeaderView>
#include <QMessageBox>
#include <QDockWidget>
#include <QDebug>
#include <iostream>

MainWindow::MainWindow(QWidget *parent) : QMainWindow(parent) {
    
    btnLayout = nullptr;
    setupUi();
    
    connect(simWidget, &SimulationWidget::statsUpdated, this, &MainWindow::updateStats);
    
    resize(1200, 800);
}

MainWindow::~MainWindow() {}

void MainWindow::setupUi() {
    // Центральный виджет
    simWidget = new SimulationWidget(this);
    setCentralWidget(simWidget);

    // правая панель
    QWidget *controlPanel = new QWidget(this);
    QVBoxLayout *layout = new QVBoxLayout(controlPanel);

    // Информация
    QGroupBox *infoGroup = new QGroupBox("Информация", this);
    QVBoxLayout *infoLayout = new QVBoxLayout(infoGroup);
    timeLabel = new QLabel("Время: 0 дней", this);
    stepLabel = new QLabel("Шаги: 0", this);
    infoLayout->addWidget(timeLabel);
    infoLayout->addWidget(stepLabel);
    layout->addWidget(infoGroup);

    // Система
    QGroupBox *sysGroup = new QGroupBox("Система", this);
    QVBoxLayout *sysLayout = new QVBoxLayout(sysGroup);
    totalMassLabel = new QLabel("Масса: 0", this);
    totalEnergyLabel = new QLabel("Энергия: 0", this);
    momentumLabel = new QLabel("Импульс: 0", this);
    sysLayout->addWidget(totalMassLabel);
    sysLayout->addWidget(totalEnergyLabel);
    sysLayout->addWidget(momentumLabel);
    layout->addWidget(sysGroup);

    //  топ 3
    QGroupBox *topGroup = new QGroupBox("Все объекты (по массе)", this);
    QVBoxLayout *topLayout = new QVBoxLayout(topGroup);

    topObjectsTable = new QTableWidget(0, 3, this);
    topObjectsTable->setHorizontalHeaderLabels({"Масса", "Скор.", "Коорд."});
    topObjectsTable->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);

    topObjectsTable->setMinimumHeight(200);
    topObjectsTable->setMaximumHeight(400);

    topObjectsTable->setSelectionBehavior(QAbstractItemView::SelectRows);
    topObjectsTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
    topObjectsTable->setFocusPolicy(Qt::StrongFocus);

    connect(topObjectsTable, &QTableWidget::cellClicked, this, &MainWindow::onTableCellClicked);

    topLayout->addWidget(topObjectsTable);
    layout->addWidget(topGroup);

    // управление
    QGroupBox *ctrlGroup = new QGroupBox("Управление", this);
    btnLayout = new QVBoxLayout(ctrlGroup); // для кнопок

    // КНОПКИ
    QPushButton *btnStart = new QPushButton("Старт", this);
    btnLayout->addWidget(btnStart);
    connect(btnStart, &QPushButton::clicked, simWidget, &SimulationWidget::startSimulation);

    QPushButton *btnStop = new QPushButton("Стоп", this);
    btnLayout->addWidget(btnStop);
    connect(btnStop, &QPushButton::clicked, simWidget, &SimulationWidget::stopSimulation);

    QPushButton *btnSolar = new QPushButton("Тест: Солнечная система", this);
    btnLayout->addWidget(btnSolar);
    connect(btnSolar, &QPushButton::clicked, simWidget, &SimulationWidget::createSolarSystem);


    QPushButton *btnSave = new QPushButton("Сохранить", this);
    btnLayout->addWidget(btnSave);
    connect(btnSave, &QPushButton::clicked, [this](){
        QString fn = QFileDialog::getSaveFileName(this, "Сохранить", "", "Txt (*.txt)");
        if(!fn.isEmpty()) simWidget->saveToFile(fn);
    });

    QPushButton *btnLoad = new QPushButton("Загрузить", this);
    btnLayout->addWidget(btnLoad);
    connect(btnLoad, &QPushButton::clicked, [this](){
        QString fn = QFileDialog::getOpenFileName(this, "Загрузить", "", "Txt (*.txt)");
        if(!fn.isEmpty()) simWidget->loadFromFile(fn);
    });

    QPushButton *btnClearTrails = new QPushButton("Очистить траектории", this);
    btnLayout->addWidget(btnClearTrails);
    connect(btnClearTrails, &QPushButton::clicked, simWidget, &SimulationWidget::clearTrails);

    layout->addWidget(ctrlGroup);

    // шаг времени
    QGroupBox *timeGroup = new QGroupBox("Шаг времени", this);
    QVBoxLayout *timeLayout = new QVBoxLayout(timeGroup);

    dtSlider = new QSlider(Qt::Horizontal, this);
    dtSlider->setRange(1, 86400);
    dtSlider->setValue(21600);

    dtSpinBox = new QDoubleSpinBox(this);
    dtSpinBox->setRange(1.0, 86400.0);
    dtSpinBox->setValue(21600.0);
    dtSpinBox->setSuffix(" сек");
    dtSpinBox->setDecimals(0);

    dtLabel = new QLabel("Текущее dt: 21600 сек (6 часов)", this);

    connect(dtSlider, &QSlider::valueChanged, [this](int value) {
        dtSpinBox->setValue(value);
        simWidget->setTimeStep(value);
        dtLabel->setText(QString("Текущее dt: %1 сек").arg(value));
    });

    connect(dtSpinBox, QOverload<double>::of(&QDoubleSpinBox::valueChanged),
            [this](double value) {
        dtSlider->setValue((int)value);
        simWidget->setTimeStep(value);
        dtLabel->setText(QString("Текущее dt: %1 сек").arg(value));
    });



    timeLayout->addWidget(dtSlider);
    timeLayout->addWidget(dtSpinBox);
    timeLayout->addWidget(dtLabel);
    layout->addWidget(timeGroup);

    QDockWidget *dock = new QDockWidget("Меню", this);
    dock->setWidget(controlPanel);
    addDockWidget(Qt::RightDockWidgetArea, dock);
}

void MainWindow::updateStats() {
    // Время и шаги
    stepLabel->setText(QString("Шаги: %1").arg(simWidget->getStepCount()));
    double days = simWidget->getSimulationTime() / (3600*24);
    timeLabel->setText(QString("Время: %1 дн.").arg(QString::number(days, 'f', 1)));

    totalMassLabel->setText(QString("Масса: %1").arg(simWidget->getTotalMass(), 0, 'e', 2));
    totalEnergyLabel->setText(QString("Энергия: %1").arg(simWidget->getTotalEnergy(), 0, 'e', 2));
    momentumLabel->setText(QString("Импульс: %1").arg(simWidget->getMomentum(), 0, 'e', 2));
    
    // Все объекты, отсортированные по массе
    std::vector<Star> starsCopy = simWidget->getStars();

    std::sort(starsCopy.begin(), starsCopy.end(),
        [](const Star& a, const Star& b){
            return a.getMass() > b.getMass();
        });

    topObjectsTable->clearContents();
    topObjectsTable->setRowCount(starsCopy.size());

    for (size_t i = 0; i < starsCopy.size(); ++i) {
        const Star& s = starsCopy[i];

        topObjectsTable->setItem(i, 0, new QTableWidgetItem(QString::number(s.getMass(), 'e', 2)));

        double v = std::sqrt(s.getVel().x*s.getVel().x + s.getVel().y*s.getVel().y);
        topObjectsTable->setItem(i, 1, new QTableWidgetItem(QString::number(v / 1000.0, 'f', 1)));

        QString coord = QString("(%1;%2)")
            .arg(QString::number(s.getPos().x, 'e', 1))
            .arg(QString::number(s.getPos().y, 'e', 1));
        topObjectsTable->setItem(i, 2, new QTableWidgetItem(coord));
    }

}

void MainWindow::onTableCellClicked(int row, int column) {
    qDebug() << "СЛОТ ВЫЗВАН: Строка" << row << "Столбец" << column;

    std::vector<Star> starsCopy = simWidget->getStars();
    if (row < 0 || row >= (int)starsCopy.size()) {
        qDebug() << "Неверный индекс строки:" << row;
        return;
    }

    std::sort(starsCopy.begin(), starsCopy.end(),
        [](const Star& a, const Star& b) { return a.getMass() > b.getMass(); });

    const Star& star = starsCopy[row];
    double worldX = star.getPos().x;
    double worldY = star.getPos().y;

    qDebug() << " Координаты объекта:" << worldX << worldY;

    int newOffsetX = -(worldX * simWidget->getScale());
    int newOffsetY = -(worldY * simWidget->getScale());

    qDebug() << "Новое смещение:" << newOffsetX << newOffsetY;

    simWidget->setOffset(QPoint(newOffsetX, newOffsetY));
    simWidget->clearTrails();
}