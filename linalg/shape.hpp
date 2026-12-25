#ifndef SHAPE_HPP
#define SHAPE_HPP

#include <cmath>
#include <vector>
#include "vector2d.hpp"
#include "matrix_2x2.hpp"

//change to shape, it will be an aobject based in the amount of corners the user wants 
class Shape
{
public:
    Shape(Vector2D center, double radius, int no_corners, int outline_color = 0xFFFFFFFF, int fill_color = 0xFFFFFFFF) : c_x(center.get_x()), c_y(center.get_y()), radius(radius) , no_corners(no_corners), fill_color(fill_color), outline_color(outline_color){
        if (no_corners >= 100) {this->no_corners = 100; no_corners = 100;}
        if (no_corners < 2) {throw std::invalid_argument("Number of corners must be at least 2"); }
        corners.reserve(no_corners);
        reset_corners();
    }
    int get_fill_color() const { return fill_color; }
    int get_outline_color() const { return outline_color; }
    int get_c_x() const { return c_x; }
    int get_c_y() const { return c_y; }
    double get_radius() const {return radius;}
    std::vector<Vector2D> get_corners() const { return corners; }
    int num_corners() const {return no_corners;}

    void rotate(double angle)
    {
        double rad = angle * (std::acos(-1.0) / 180.0);
        double c = std::cos(rad);
        double s = std::sin(rad);

        Matrix_2x2 rot_mat(
            Vector2D(c, s),
            Vector2D(-s, c)
        );

        for (int i = 0; i < no_corners; ++i)
        {
            corners[i] = rot_mat.transform(corners[i]);
        }
    }

    void apply_transform(Matrix_2x2 m)
    {
        for (int i = 0; i < no_corners; ++i)
        {
            corners[i] = m.transform(corners[i]);
        }
    }
    
    void set_corner(int index, Vector2D new_corner){
        if (index < 0 || index >= no_corners) {
            throw std::out_of_range("Corner index out of range");
        }
        corners[index] = new_corner;
    }

    void reset_corners(){        
        double ang_bet = (std::acos(-1.0)*2)/(double)no_corners;
        double ang;
        if  (no_corners % 2 == 0) ang = (std::acos(-1.0))/(double)no_corners;
        else ang = (std::acos(-1.0))/2;
        
        for (int i = 0; i < no_corners; ++i){
            Vector2D corner(
                std::cos(ang) * radius,
                std::sin(ang) * radius
            );

            corners.push_back(corner);
            ang += ang_bet;
        }
    }

private:
    const int c_x;
    const int c_y;
    const int radius;
    int no_corners;
    const int fill_color;
    const int outline_color;
    std::vector<Vector2D> corners;
    
};


#endif // SQUARE_HPP
