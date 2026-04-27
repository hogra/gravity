#ifndef STAR_H
#define STAR_H

#include <QColor>
#include <QPointF>
#include <QDataStream>
#include <QTextStream>
#include <cmath>

// для удобства физики
struct Vector2D {
    double x = 0;
    double y = 0;
};

class Star {
public:
    Star();
    Star(double m, double x, double y, double vx, double vy);

    double getMass() const { return mass; }
    Vector2D getPos() const { return pos; }
    Vector2D getVel() const { return vel; }
    double getRadius() const { return radius; }
    QColor getColor() const { return color; }

    void setMass(double m);
    void setPos(double x, double y) { pos.x = x; pos.y = y; }
    void setVel(double vx, double vy) { vel.x = vx; vel.y = vy; }

    void updatePosition(double dt);
    void addForce(Vector2D force);
    void resetForce();

    // для слияния
    Star operator+(const Star& other) const;

    friend QTextStream& operator<<(QTextStream& out, const Star& star);
    friend QTextStream& operator>>(QTextStream& in, Star& star);

    void addTrailPoint(double x, double y);
    const std::vector<QPointF>& getTrail() const { return orbitTrail; }
    static constexpr size_t MAX_TRAIL_POINTS = 100;

    Vector2D force = {0, 0};

    void clearTrail() { orbitTrail.clear(); }

private:
    double mass;
    Vector2D pos;
    Vector2D vel;
    double radius;
    QColor color;

    void updateVisuals();

    std::vector<QPointF> orbitTrail;
};

#endif // STAR_H