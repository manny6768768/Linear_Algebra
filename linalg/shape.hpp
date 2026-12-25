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
        reference_corners.resize(no_corners, Vector2D(0.0, 0.0));
        corners.resize(no_corners, Vector2D(0.0, 0.0));
        // resize, not reserve: reset_corners assigns by index, which needs
        // size() to be set, not just capacity. The fill value is required
        // because Vector2D has no default constructor.
        reset_corners();
    }
    int get_fill_color() const { return fill_color; }
    int get_outline_color() const { return outline_color; }
    double get_c_x() const { return c_x; }
    double get_c_y() const { return c_y; }
    void change_position(double new_c_x, double new_c_y) {c_x = new_c_x; c_y = new_c_y;}
    double get_radius() const {return radius;}
    const std::vector<Vector2D>& get_corners() const { return corners; }
    int num_corners() const {return no_corners;}




    void rotate(double angle_deg, bool permanent = true)
    {
        double rad = angle_deg * (std::acos(-1.0) / 180.0);
        double c = std::cos(rad);
        double s = std::sin(rad);

        Matrix_2x2 rot_mat(
            Vector2D(c, s),
            Vector2D(-s, c)
        );
        // A temporary turn is a one-off view of the rest pose, so it reads from
        // the reference rather than from last frame's corners. That makes it
        // absolute and self-replacing: calling it every frame with the heading
        // points the shape there, with nothing to reset and nothing to track.
        if (!permanent) {
            for (int i = 0; i < no_corners; ++i)
            {
                corners[i] = rot_mat.transform(reference_corners[i]);
            }
            return;
        }
        else{
        for (int i = 0; i < no_corners; ++i)
        { 
            reference_corners[i] = rot_mat.transform(reference_corners[i]);
        }
        if (permanent) {
            rebuild_corners();
        }
        }
    }

    void apply_transform(Matrix_2x2 m, bool permanent = true)
    {
        for (int i = 0; i < no_corners; ++i)
        {
            if (!permanent) {
                corners[i] = m.transform(reference_corners[i]);   // from the rest pose
                continue;
            }
            else{
                reference_corners[i] = m.transform(reference_corners[i]);
            }
        }
        if (permanent) {
            rebuild_corners();
        }
    }
    
    void set_corner(int index, Vector2D new_corner){
        if (index < 0 || index >= no_corners) {
            throw std::out_of_range("Corner index out of range");
        }
        reference_corners[index] = new_corner;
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

            reference_corners[i] = corner;  
            ang += ang_bet;
        }
        rebuild_corners();
    }

private:
    double c_x;
    double c_y;
    double radius;
    int no_corners;
    int fill_color;
    int outline_color;
    std::vector<Vector2D> reference_corners;
    std::vector<Vector2D> corners;

    void rebuild_corners(){
    for (int i = 0; i < no_corners; ++i){
        corners[i] = Vector2D(
            reference_corners[i].get_x(),
            reference_corners[i].get_y()
        );
        }
    }
};

#endif // SQUARE_HPP
