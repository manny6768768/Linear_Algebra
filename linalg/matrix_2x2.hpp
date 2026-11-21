#ifndef MATRIX_2X2_HPP
#define MATRIX_2X2_HPP

#include <stdexcept>

#include "vector2d.hpp"

// Simple 2x2 and 3x3 Matrix class
class Matrix_2x2
{
public:
    Matrix_2x2(Vector2D col1, Vector2D col2)
        : c1(col1), c2(col2) {}

    Vector2D column1() const
    {
        return c1;
    }

    Vector2D column2() const
    {
        return c2;
    }

    Vector2D transform(const Vector2D& v) const
    {
        return Vector2D(
            c1.get_x() * v.get_x() + c2.get_x() * v.get_y(),
            c1.get_y() * v.get_x() + c2.get_y() * v.get_y()
        );
    }

    double det()
    {
        return c1.get_x() * c2.get_y() - c1.get_y() * c2.get_x();
    }

    Matrix_2x2 matrix_multiply(Matrix_2x2 m)
    {
        // Multiply this matrix with another matrix m so that [m][this] is returned
        Vector2D col1 = this->column1();
        Vector2D col2 = this->column2();
        Vector2D b1 = m.transform(col1);
        Vector2D b2 = m.transform(col2);
        return Matrix_2x2(b1, b2);
    }

    Matrix_2x2 scale_by(double n)
    {
        Vector2D col1 = this->column1().scale_by(n);
        Vector2D col2 = this->column2().scale_by(n);
        return Matrix_2x2(col1, col2);
    }

    Matrix_2x2 inverse()
    {
        double determinant = this->det();
        if (determinant == 0)
        {
            throw std::runtime_error("Matrix is singular and cannot be inverted.");
        }
        double inv_det = 1.0 / determinant;
        Vector2D new_col1(c2.get_y() * inv_det, -c1.get_y() * inv_det);
        Vector2D new_col2(-c2.get_x() * inv_det, c1.get_x() * inv_det);
        return Matrix_2x2(new_col1, new_col2);
    }

private:
    Vector2D c1;
    Vector2D c2;
};

#endif // MATRIX_2X2_HPP
