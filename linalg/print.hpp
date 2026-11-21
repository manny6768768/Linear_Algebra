#ifndef PRINT_HPP
#define PRINT_HPP

#include <iostream>

#include "vector2d.hpp"
#include "vector3d.hpp"
#include "matrix_2x2.hpp"
#include "matrix_3x3.hpp"

// Overloaded output stream operators for printing
std::ostream &operator<<(std::ostream &os, const Vector3D &v)
{
    os << "(" << v.get_x() << ", " << v.get_y() << ", " << v.get_z() << ")";
    return os;
}

std::ostream &operator<<(std::ostream &os, const Vector2D &v)
{
    os << "(" << v.get_x() << ", " << v.get_y() << ")";
    return os;
}

std::ostream &operator<<(std::ostream &os, const Matrix_2x2 &m)
{
    os << "[" << m.column1() << ", " << m.column2() << "]";
    return os;
}

std::ostream &operator<<(std::ostream &os, const Matrix_3x3 &m)
{
    os << "[" << m.column1() << ", " << m.column2() << ", " << m.column3() << "]";
    return os;
}

#endif // PRINT_HPP
