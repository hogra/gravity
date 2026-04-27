#include "simulationwidget.h"
#include <QPainter>
#include <QFile>
#include <QMessageBox>
#include <QWheelEvent>
#include <QMouseEvent>
#include <QInputDialog>
#include <cmath>
#include <random>
#include <QRandomGenerator>
#include <algorithm>
#include <QPainterPath>
#include <QDebug>

// диапазона масс новых планет
const double NEW_PLANET_MIN_MASS = 3.285e23;
const double NEW_PLANET_MAX_MASS = 5.972e24;

SimulationWidget::SimulationWidget(QWidget *parent) : QWidget(parent) {
    timer = new QTimer(this);
    connect(timer, &QTimer::timeout, this, &SimulationWidget::updatePhysics);

    QPalette pal = palette();
    pal.setColor(QPalette::Window, Qt::black);
    setAutoFillBackground(true);
    setPalette(pal);

    setMouseTracking(true);

    hoveredStarIndex = -1;
    reset();
}

void SimulationWidget::reset() {
    stars.clear();
    stepCount = 0;
    simulationTime = 0;
    hoveredStarIndex = -1;
    anchorIndex = 0;
    update();
    emit statsUpdated();
}

void SimulationWidget::startSimulation() {
    timer->start(16);
}

void SimulationWidget::stopSimulation() {
    timer->stop();
}

void SimulationWidget::updatePhysics() {
    size_t n = stars.size();
    if (n == 0) return;

    updateAnchor();

    for (size_t i = 0; i < n; ++i) {
        stars[i].resetForce();
        for (size_t j = 0; j < n; ++j) {
            if (i == j) continue;
            double dx = stars[j].getPos().x - stars[i].getPos().x;
            double dy = stars[j].getPos().y - stars[i].getPos().y;
            double distSq = dx*dx + dy*dy;
            if (distSq < 1.0) distSq = 1.0;
            double F = (G * stars[i].getMass() * stars[j].getMass()) / distSq;
            double dist = std::sqrt(distSq);
            stars[i].addForce({F * (dx / dist), F * (dy / dist)});
        }
    }

    for (size_t i = 0; i < n; ++i) {
        if (i != anchorIndex) {
            stars[i].updatePosition(dt);
        }
        double speed = sqrt(stars[i].getVel().x * stars[i].getVel().x +
                           stars[i].getVel().y * stars[i].getVel().y);
        if (speed > 1.0) {
            stars[i].addTrailPoint(stars[i].getPos().x, stars[i].getPos().y);
        }
    }
    //  Слияние с CCD
    for (size_t i = 0; i < stars.size(); ++i) {
        for (size_t j = i + 1; j < stars.size(); ) {
            double dx = stars[j].getPos().x - stars[i].getPos().x;
            double dy = stars[j].getPos().y - stars[i].getPos().y;
            double currentDistSq = dx*dx + dy*dy;

            Vector2D old_i = {stars[i].getPos().x - stars[i].getVel().x * dt,
                              stars[i].getPos().y - stars[i].getVel().y * dt};
            Vector2D old_j = {stars[j].getPos().x - stars[j].getVel().x * dt,
                              stars[j].getPos().y - stars[j].getVel().y * dt};
            double oldDx = old_j.x - old_i.x;
            double oldDy = old_j.y - old_i.y;
            double oldDistSq = oldDx*oldDx + oldDy*oldDy;

            bool wasApproaching = oldDistSq > currentDistSq;
            bool isCloseEnough = currentDistSq < mergeDistance * mergeDistance;

            if ((wasApproaching && isCloseEnough) || isCloseEnough) {
                // Сохраняем параметры до изменений
                double m1 = stars[i].getMass();
                double m2 = stars[j].getMass();
                Vector2D v1 = stars[i].getVel();
                Vector2D v2 = stars[j].getVel();
                Vector2D p1 = stars[i].getPos();
                Vector2D p2 = stars[j].getPos();

                bool iAbsorbs = (m1 >= m2);
                size_t absorberIdx = iAbsorbs ? i : j;
                size_t victimIdx = iAbsorbs ? j : i;

                if (absorberIdx == anchorIndex) {
                    stars[absorberIdx].setMass(stars[absorberIdx].getMass() + stars[victimIdx].getMass());
                } else {
                    double newMass = m1 + m2;
                    stars[absorberIdx].setMass(newMass);
                    stars[absorberIdx].setVel(
                        (m1 * v1.x + m2 * v2.x) / newMass,
                        (m1 * v1.y + m2 * v2.y) / newMass
                    );
                    stars[absorberIdx].setPos(
                        (m1 * p1.x + m2 * p2.x) / newMass,
                        (m1 * p1.y + m2 * p2.y) / newMass
                    );

                    if (newMass > stars[anchorIndex].getMass() && absorberIdx != anchorIndex) {
                        anchorIndex = absorberIdx;
                    }
                }

                stars.erase(stars.begin() + victimIdx);

                if (victimIdx < anchorIndex) anchorIndex--;
                if (victimIdx < i) i--;
            } else {
                ++j;
            }
        }
    }

    stepCount++;
    simulationTime += dt;

    if (stepCount % 5 == 0) {
        emit statsUpdated();
        update();
    }
}

// Статистика
double SimulationWidget::getTotalMass() const {
    double total = 0;
    for (const auto& s : stars) total += s.getMass();
    return total;
}

double SimulationWidget::getMomentum() const {
    double p = 0;
    for (const auto& s : stars) {
        double v = std::sqrt(s.getVel().x*s.getVel().x + s.getVel().y*s.getVel().y);
        p += s.getMass() * v;
    }
    return p;
}

double SimulationWidget::getAngularMomentum() const {
    double L = 0;
    // L = m * (x*vy - y*vx) относительно (0,0)
    for (const auto& s : stars) {
        L += s.getMass() * (s.getPos().x * s.getVel().y - s.getPos().y * s.getVel().x);
    }
    return std::abs(L);
}

double SimulationWidget::getKineticEnergy() const {
    double Ek = 0;
    for (const auto& s : stars) {
        double vSq = s.getVel().x*s.getVel().x + s.getVel().y*s.getVel().y;
        Ek += 0.5 * s.getMass() * vSq;
    }
    return Ek;
}

double SimulationWidget::getPotentialEnergy() const {
    double Ep = 0;
    size_t n = stars.size();
    for (size_t i = 0; i < n; ++i) {
        for (size_t j = i + 1; j < n; ++j) {
             double dx = stars[j].getPos().x - stars[i].getPos().x;
             double dy = stars[j].getPos().y - stars[i].getPos().y;
             double r = std::sqrt(dx*dx + dy*dy);
             if (r > 1.0) {
                Ep -= (G * stars[i].getMass() * stars[j].getMass()) / r;
             }
        }
    }
    return Ep;
}

double SimulationWidget::getTotalEnergy() const {
    return getKineticEnergy() + getPotentialEnergy();
}

void SimulationWidget::saveToFile(const QString& filename) {
    QFile file(filename);
    if (file.open(QIODevice::WriteOnly | QIODevice::Text)) {
        QTextStream out(&file);
        out << stars.size() << " " << mergeDistance << "\n";
        for (const auto& s : stars) {
            out << s << "\n";
        }
    }
}

void SimulationWidget::loadFromFile(const QString& filename) {
    QFile file(filename);
    if (file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        QTextStream in(&file);
        int count;
        in >> count >> mergeDistance;
        stars.clear();
        for (int i = 0; i < count; ++i) {
            Star s;
            in >> s;
            stars.push_back(s);
        }
        update();
        emit statsUpdated();
    }
}

void SimulationWidget::createSolarSystem() {
    reset();
    mergeDistance = 1e10;
    anchorIndex = 0;


    stars.emplace_back(1.989e30, 0, 0, 0, 0);



    struct PlanetData {
        double m;
        double distKm;
        double vKmS;
    };

    std::vector<PlanetData> planets = {
        {3.285e23, 57.9e6, 47.4},   // Меркурий
        {4.867e24, 108.2e6, 35.0},  // Венера
        {5.972e24, 149.6e6, 29.8},  // Земля
        {6.39e23, 227.9e6, 24.1},   // Марс
        {1.898e27, 778.6e6, 13.1},  // Юпитер
        {5.683e26, 1433.5e6, 9.7},  // Сатурн
        {8.681e25, 2872.5e6, 6.8},  // Уран
        {1.024e26, 4495.1e6, 5.4}   // Нептун
    };

    double sunMass = 1.989e30;
    double totalMomentumY = 0;

    for (const auto& p : planets) {
        double dist = p.distKm * 1000.0;
        double v = p.vKmS * 1000.0;
        stars.emplace_back(p.m, dist, 0, 0, v);
        totalMomentumY += p.m * v;
    }

    double sunVy = -totalMomentumY / sunMass;

    scale = 2.5e-10;
}

void SimulationWidget::createRandomChaos(int count, double areaSize) {
    reset();
    std::mt19937 gen(12345);
    std::uniform_real_distribution<> distPos(-areaSize/2, areaSize/2);
    std::uniform_real_distribution<> distVel(-30000, 30000);
    std::uniform_real_distribution<> distMass(3e23, 6e24);

    stars.emplace_back(1.989e30, 0, 0, 0, 0);

    for(int i=0; i<count; ++i) {
        stars.emplace_back(distMass(gen), distPos(gen), distPos(gen), distVel(gen), distVel(gen));
    }
    scale = 2.5e-10;
}

// Отрисовка
void SimulationWidget::paintEvent(QPaintEvent *) {
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);

    int w = width();
    int h = height();
    QPoint center(w/2, h/2);

    const double baseScale = 2.5e-10;
    double zoomFactor = scale / baseScale;

    // рисуем траектории
    for (const auto& s : stars) {
        const auto& trail = s.getTrail();
        if (trail.size() < 2) continue;

        QPainterPath path;
        QPointF firstPoint = trail[0];
        path.moveTo(center.x() + (firstPoint.x() * scale) + offset.x(),
                    center.y() + (firstPoint.y() * scale) + offset.y());

        for (size_t i = 1; i < trail.size(); ++i) {
            double alpha = (double)(i + 1) / trail.size(); // От 0 до 1
            p.setPen(QPen(QColor(255, 255, 255, alpha * 80), 1));

            QPointF point = trail[i];
            p.drawLine(
                center.x() + (trail[i-1].x() * scale) + offset.x(),
                center.y() + (trail[i-1].y() * scale) + offset.y(),
                center.x() + (point.x() * scale) + offset.x(),
                center.y() + (point.y() * scale) + offset.y()
            );
        }
        p.setPen(Qt::NoPen);
    }

    //  звезды
    for (const auto& s : stars) {
        double screenX = center.x() + (s.getPos().x * scale) + offset.x();
        double screenY = center.y() + (s.getPos().y * scale) + offset.y();

        p.setBrush(s.getColor());

        double r = s.getRadius() * zoomFactor;
        if (r < 2.0) r = 2.0;

        p.drawEllipse(QPointF(screenX, screenY), r, r);
    }

    if (hoveredStarIndex >= 0 && hoveredStarIndex < stars.size()) {
        const Star& s = stars[hoveredStarIndex];

        double v = sqrt(s.getVel().x * s.getVel().x + s.getVel().y * s.getVel().y);

        QStringList infoLines;
        infoLines << QString("Масса: %1 кг").arg(s.getMass(), 0, 'e', 2);
        infoLines << QString("Скорость: %1 км/с").arg(v / 1000.0, 0, 'f', 2);
        infoLines << QString("Радиус: %1 км").arg(s.getRadius() * 1000.0, 0, 'f', 1);
        infoLines << QString("Координаты: %1; %2").arg(s.getPos().x, 0, 'e', 2).arg(s.getPos().y, 0, 'e', 2);

        QFontMetrics fm(p.font());
        int maxWidth = 0;
        int lineHeight = fm.height();
        for (const QString& line : infoLines) {
            maxWidth = qMax(maxWidth, fm.horizontalAdvance(line));
        }

        int boxW = maxWidth + 20;
        int boxH = lineHeight * infoLines.size() + 15;
        int boxX = mousePos.x() + 15;
        int boxY = mousePos.y() + 15;

        if (boxX + boxW > w) boxX = mousePos.x() - boxW - 10;
        if (boxY + boxH > h) boxY = mousePos.y() - boxH - 10;

        p.setBrush(QColor(0, 0, 0, 200));
        p.setPen(QPen(Qt::white, 1));
        p.drawRoundedRect(boxX, boxY, boxW, boxH, 5, 5);

        p.setPen(Qt::white);
        for (int i = 0; i < infoLines.size(); ++i) {
            p.drawText(boxX + 10, boxY + 15 + i * lineHeight, infoLines[i]);
        }
    }
}



void SimulationWidget::wheelEvent(QWheelEvent *event) {
    if (event->angleDelta().y() > 0) scale *= 1.1;
    else scale /= 1.1;
    update();
}

void SimulationWidget::mousePressEvent(QMouseEvent *event) {
    int w = width();
    int h = height();
    QPoint center(w/2, h/2);
    QPoint clickPos = event->pos();

    double worldX = (double)(clickPos.x() - center.x() - offset.x()) / scale;
    double worldY = (double)(clickPos.y() - center.y() - offset.y()) / scale;

    if (event->button() == Qt::LeftButton) {
        double massRange = NEW_PLANET_MAX_MASS - NEW_PLANET_MIN_MASS;
        double randomMass = NEW_PLANET_MIN_MASS + (QRandomGenerator::global()->generateDouble() * massRange);

        stars.emplace_back(randomMass, worldX, worldY, 0, 0);
        updateAnchor();
        emit statsUpdated();

    } else if (event->button() == Qt::RightButton) {
        // Правая кнопка - диалог ввода массы и скорости

        bool ok;
        QString text = QInputDialog::getText(this, tr("Создать планету"),
                                             tr("Масса (кг, e-нотация):"),
                                             QLineEdit::Normal,
                                             "5.972e24", &ok);
        if (!ok || text.isEmpty()) return;

        double mass = text.toDouble(&ok);
        if (!ok || mass <= 0) {
            QMessageBox::warning(this, "Ошибка", "Некорректное значение массы");
            return;
        }

        QString speedText = QInputDialog::getText(this, tr("Создать планету"),
                                                  tr("Скорость (км/с, например 29.8):"),
                                                  QLineEdit::Normal,
                                                  "0", &ok);
        if (!ok) return;

        double speedKms = speedText.toDouble(&ok);
        if (!ok) speedKms = 0;

        double speed = speedKms * 1000.0;

        // Направляем скорость перпендикулярно радиусу для орбиты
        double dx = worldX;
        double dy = worldY;
        double dist = sqrt(dx*dx + dy*dy);

        // Нормализуем и поворачиваем на 90 градусов для орбитальной скорости
        Vector2D orbitalVel = {0, 0};
        if (dist > 1.0) {
            orbitalVel.x = -dy / dist * speed;
            orbitalVel.y = dx / dist * speed;
        }

        stars.emplace_back(mass, worldX, worldY, orbitalVel.x, orbitalVel.y);
        updateAnchor();
        emit statsUpdated();

    }

    update();
    emit statsUpdated();
}


// Обработка движения мыши для поиска объекта под курсором
void SimulationWidget::mouseMoveEvent(QMouseEvent *event) {
    mousePos = event->pos();

    int w = width();
    int h = height();
    QPoint center(w/2, h/2);

    const double baseScale = 2.5e-10;
    double zoomFactor = scale / baseScale;

    int foundIndex = -1;

    // Перебираем планеты С конца чтобы верхние были приоритетнее
    for (int i = stars.size() - 1; i >= 0; --i) {
        const auto& s = stars[i];

        //учитываем offset
        double screenX = center.x() + (s.getPos().x * scale) + offset.x();
        double screenY = center.y() + (s.getPos().y * scale) + offset.y();

        double r = s.getRadius() * zoomFactor;
        if (r < 2.0) r = 2.0;

        double hitRadius = r + 10.0;

        double dx = mousePos.x() - screenX;
        double dy = mousePos.y() - screenY;
        double distSq = dx*dx + dy*dy;

        if (distSq <= hitRadius * hitRadius) {
            foundIndex = i;
            break;
        }
    }

    if (hoveredStarIndex != foundIndex) {
        hoveredStarIndex = foundIndex;
        update(); // вызываем repaint
    }
}

void SimulationWidget::updateAnchor() {
    if (stars.empty()) return;

    size_t heaviestIndex = 0;
    double maxMass = stars[0].getMass();

    for (size_t i = 1; i < stars.size(); ++i) {
        if (stars[i].getMass() > maxMass) {
            maxMass = stars[i].getMass();
            heaviestIndex = i;
        }
    }

    if (heaviestIndex != anchorIndex || stars[heaviestIndex].getVel().x != 0 || stars[heaviestIndex].getVel().y != 0) {
        anchorIndex = heaviestIndex;
        stars[anchorIndex].setVel(0, 0); // Обнуляем скорость
        qDebug() << "Новый якорь:" << anchorIndex << "масса:" << stars[anchorIndex].getMass();
    }
}