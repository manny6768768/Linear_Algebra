#ifndef VECTOR3D_HPP
#define VECTOR3D_HPP

#include <cmath>

class Vector3D
{
public:
    Vector3D(double x_value, double y_value, double z_value)
        : x(x_value), y(y_value), z(z_value) {}

    void set_x(double val) {x = val;}
    void set_y(double val) {y = val;}
    void set_z(double val) {z = val;}
    double get_x() const { return x; }
    double get_y() const { return y; }
    double get_z() const { return z; }
    double get_length() const { return std::sqrt(x * x + y * y + z * z); }
    Vector3D cross_prod(Vector3D V) const {return Vector3D(y * V.z - z * V.y, z * V.x - x * V.z, x * V.y - y * V.x);}

    double get_angle_with(Vector3D v) { return std::acos(this->dot(v) / (this->get_length() * v.get_length())) * (180 / std::acos(-1.0)); }

    Vector3D add_vect(Vector3D v)
    {
        return Vector3D(x + v.x, y + v.y, z + v.z);
    }

    Vector3D scale_by(double n)
    {
        return Vector3D(x * n, y * n, z * n);
    }

    double dot(Vector3D v)
    const {
        return (v.x * x) + (v.y * y) + (v.z * z);
    }

private:
    double x;
    double y;
    double z;
};

#endif // VECTOR3D_HPP
