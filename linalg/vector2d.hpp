#ifndef VECTOR2D_HPP
#define VECTOR2D_HPP

#include <cmath>
#include "vector3d.hpp"

// Simple 2D and 3D Vector class
// Assumes a basis of (1, 0),(0, 1) and (1, 0, 0),(0, 1, 0),(0, 0, 1) for 2D and 3D respectively


class Vector2D
{
public:
    Vector2D(double x_value, double y_value)
        : x(x_value), y(y_value) {}

    void set_x(double val) {x = val;}
    void set_y(double val) {y = val;}
    double get_x() const { return x; }
    double get_y() const { return y; }
    double get_length() const { return std::sqrt(x * x + y * y); }
    double get_angle() const { return std::atan2(y, x) * (180 / std::acos(-1.0)); }
    double get_angle_with(Vector2D v) { return std::acos(this->dot(v) / (this->get_length() * v.get_length())) * (180 / std::acos(-1.0)); }
    Vector3D cross_prod(Vector2D v) const {return Vector3D(0, 0, x * v.y - y * v.x);}
    Vector2D add_vect(Vector2D v) {return Vector2D(x + v.x, y + v.y);}
    Vector2D scale_by(double n){return Vector2D(x * n, y * n);}
    double dot(Vector2D v) const {return (v.x * x) + (v.y * y);}

private:
    double x;
    double y;
};

#endif // VECTOR2D_HPP
