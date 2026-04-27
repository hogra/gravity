#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QLabel>
#include <QTableWidget>
#include <QSlider>
#include <QDoubleSpinBox>
#include "simulationwidget.h"
#include <QVBoxLayout>

class MainWindow : public QMainWindow {
    Q_OBJECT

public:
    MainWindow(QWidget *parent = nullptr);
    ~MainWindow();


private slots:
    void updateStats();
    void onTableCellClicked(int row, int column);

private:
    SimulationWidget *simWidget;

    QLabel *timeLabel;
    QLabel *stepLabel;
    QLabel *totalMassLabel;
    QLabel *totalEnergyLabel;
    QLabel *momentumLabel;
    QTableWidget *topObjectsTable;

    QSlider *dtSlider;
    QDoubleSpinBox *dtSpinBox;
    QLabel *dtLabel;
    QVBoxLayout *btnLayout;

    void setupUi();
};

#endif