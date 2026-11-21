#ifndef MATRIX_3X3_HPP
#define MATRIX_3X3_HPP

#include <stdexcept>

#include "vector3d.hpp"

class Matrix_3x3
{
public:
    Matrix_3x3(Vector3D col1, Vector3D col2, Vector3D col3)
        : c1(col1), c2(col2), c3(col3) {}

    Vector3D column1() const
    {
        return c1;
    }

    Vector3D column2() const
    {
        return c2;
    }

    Vector3D column3() const
    {
        return c3;
    }

    Vector3D transform(const Vector3D& v) const
    {
        return Vector3D(
            c1.get_x() * v.get_x() +
            c2.get_x() * v.get_y() +
            c3.get_x() * v.get_z(),

            c1.get_y() * v.get_x() +
            c2.get_y() * v.get_y() +
            c3.get_y() * v.get_z(),

            c1.get_z() * v.get_x() +
            c2.get_z() * v.get_y() +
            c3.get_z() * v.get_z()
        );
    }

    Matrix_3x3 scale_by(double n)
    {
        Vector3D col1 = this->column1().scale_by(n);
        Vector3D col2 = this->column2().scale_by(n);
        Vector3D col3 = this->column3().scale_by(n);
        return Matrix_3x3(col1, col2, col3);
    }

    Matrix_3x3 matrix_multiply(Matrix_3x3 m)
    {
        // Multiply this matrix with another matrix m so that [m][this] is returned
        Vector3D col1 = this->column1();
        Vector3D col2 = this->column2();
        Vector3D col3 = this->column3();
        Vector3D b1 = m.transform(col1);
        Vector3D b2 = m.transform(col2);
        Vector3D b3 = m.transform(col3);
        return Matrix_3x3(b1, b2, b3);
    }

    double det()
    {
        double a = c1.get_x();
        double b = c2.get_x();
        double c = c3.get_x();
        double d = c1.get_y();
        double e = c2.get_y();
        double f = c3.get_y();
        double g = c1.get_z();
        double h = c2.get_z();
        double i = c3.get_z();
        return a * (e * i - f * h) - b * (d * i - f * g) + c * (d * h - e * g);
    }

    Matrix_3x3 inverse()
    {
        double determinant = this->det();
        if (determinant == 0)
        {
            throw std::runtime_error("Matrix is singular and cannot be inverted.");
        }
        double inv_det = 1.0 / determinant;

        // Calculate the cofactor matrix
        double a = c1.get_x();
        double b = c2.get_x();
        double c = c3.get_x();
        double d = c1.get_y();
        double e = c2.get_y();
        double f = c3.get_y();
        double g = c1.get_z();
        double h = c2.get_z();
        double i = c3.get_z();

        Vector3D new_col1((e * i - f * h) * inv_det, (f * g - d * i) * inv_det, (d * h - e * g) * inv_det);
        Vector3D new_col2((c * h - b * i) * inv_det, (a * i - c * g) * inv_det, (b * g - a * h) * inv_det);
        Vector3D new_col3((b * f - c * e) * inv_det, (c * d - a * f) * inv_det, (a * e - b * d) * inv_det);

        return Matrix_3x3(new_col1, new_col2, new_col3);
    }

private:
    Vector3D c1;
    Vector3D c2;
    Vector3D c3;
};

#endif // MATRIX_3X3_HPP
