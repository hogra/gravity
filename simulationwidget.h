#ifndef SIMULATIONWIDGET_H
#define SIMULATIONWIDGET_H

#include <QWidget>
#include <QTimer>
#include <vector>
#include "star.h"
#include <QDebug>

// Этот класс отвечает за отрисовку и физику
class SimulationWidget : public QWidget {
    Q_OBJECT

public:
    explicit SimulationWidget(QWidget *parent = nullptr);

    void startSimulation();
    void stopSimulation();
    void reset();

    void saveToFile(const QString& filename);
    void loadFromFile(const QString& filename);

    void setMergeDistance(double dist) { mergeDistance = dist; }

    void createSolarSystem();
    void createCollisionScenario();
    void createRandomChaos(int count, double areaSize);

    const std::vector<Star>& getStars() const { return stars; }
    long long getStepCount() const { return stepCount; }
    double getSimulationTime() const { return simulationTime; }
    double getTotalMass() const;
    double getTotalEnergy() const;
    double getKineticEnergy() const;
    double getPotentialEnergy() const;
    double getMomentum() const;
    double getAngularMomentum() const;
    void setTimeStep(double dt) { this->dt = dt; }
    void clearTrails() {
        for (auto& s : stars) {
            s.clearTrail();
        }
        update();
    }

    double getScale() const { return scale; }
    void setOffset(const QPoint& newOffset) {
        qDebug() << "📷 setOffset вызван:" << newOffset;
        offset = newOffset;
        update();
    }


signals:
    void statsUpdated(); // для обновления GUI

protected:
    void paintEvent(QPaintEvent *event) override;
    void wheelEvent(QWheelEvent *event) override;
    void mousePressEvent(QMouseEvent *event) override; // Для перемещения

    // для тултипов
    void mouseMoveEvent(QMouseEvent *event) override;

private slots:
    void updatePhysics();

private:
    std::vector<Star> stars;
    QTimer *timer;
    long long stepCount;
    double simulationTime;

    double dt = 3600.0 * 6;
    double mergeDistance = 1e10;
    const double G = 6.67430e-11;

    double scale = 1e-9;
    QPoint offset = {0, 0};

    int hoveredStarIndex = -1;
    QPoint mousePos;

    size_t anchorIndex = 0;
    void updateAnchor();
};

#endif // SIMULATIONWIDGET_H