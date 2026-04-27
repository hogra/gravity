#include "star.h"
#include <algorithm>

const double MAX_MASS_SCALE = 1e30;
const double MIN_MASS_SCALE = 1e23;
const int MIN_RADIUS = 2;
    const int MAX_RADIUS = 20;

    Star::Star() : mass(0), pos{0,0}, vel{0,0}, radius(2), color(Qt::white) {}

Star::Star(double m, double x, double y, double vx, double vy) {
    pos = {x, y};
    vel = {vx, vy};
    setMass(m);
}

void Star::setMass(double m) {
    mass = m;
    updateVisuals();
}



// Обновление цвета и размера в зависимости от массы
void Star::updateVisuals() {
    // Размер
    double logMass = std::log10(mass + 1);
    int sizeStep = static_cast<int>(logMass) % 20; 
    if (sizeStep < MIN_RADIUS) sizeStep = MIN_RADIUS;
    radius = sizeStep;

    double minLog = std::log10(MIN_MASS_SCALE);
    double maxLog = std::log10(MAX_MASS_SCALE);
    double currentLog = std::log10(mass);
    
    double t = (currentLog - minLog) / (maxLog - minLog);
    t = std::clamp(t, 0.0, 1.0);

    t = std::floor(t * 10.0) / 10.0;

    int hue = static_cast<int>((1.0 - t) * 240); 
    color = QColor::fromHsl(hue, 255, 128);
}

void Star::updatePosition(double dt) {
    // F = ma -> a = F/m
    if (mass <= 0) return;
    double ax = force.x / mass;
    double ay = force.y / mass;

    vel.x += ax * dt;
    vel.y += ay * dt;

    pos.x += vel.x * dt;
    pos.y += vel.y * dt;
}

void Star::addForce(Vector2D f) {
    force.x += f.x;
    force.y += f.y;
}

void Star::resetForce() {
    force = {0, 0};
}

Star Star::operator+(const Star& other) const {
    double newMass = this->mass + other.mass;

    double newVx = (this->mass * this->vel.x + other.mass * other.vel.x) / newMass;
    double newVy = (this->mass * this->vel.y + other.mass * other.vel.y) / newMass;

    double newX = (this->mass * this->pos.x + other.mass * other.pos.x) / newMass;
    double newY = (this->mass * this->pos.y + other.mass * other.pos.y) / newMass;

    return Star(newMass, newX, newY, newVx, newVy);
}

//  Вывод в поток
QTextStream& operator<<(QTextStream& out, const Star& star) {
    out << star.mass << " " << star.pos.x << " " << star.pos.y << " " 
        << star.vel.x << " " << star.vel.y;
    return out;
}

//  Ввод из потока
QTextStream& operator>>(QTextStream& in, Star& star) {
    double m, x, y, vx, vy;
    in >> m >> x >> y >> vx >> vy;
    star.setPos(x, y);
    star.setVel(vx, vy);
    star.setMass(m);
    return in;
}

void Star::addTrailPoint(double x, double y) {
    orbitTrail.push_back(QPointF(x, y));

    if (orbitTrail.size() > MAX_TRAIL_POINTS) {
        orbitTrail.erase(orbitTrail.begin())
    }
}