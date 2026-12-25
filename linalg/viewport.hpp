#ifndef VIEWPORT_HPP
#define VIEWPORT_HPP

// Translates between the two coordinate systems in this library:
//
//   world space  - origin at the centre, +y points up,   doubles.
//                  Where Shape corners, matrices and physics live.
//   pixel space  - origin top-left,      +y points down, ints.
//                  Where the Canvas buffer lives.
//
// Every conversion between the two goes through here, so the outline and
// the fill can never disagree about where a corner lands. It also means
// zoom and pan exist for free: change the camera, and every draw call
// follows, because none of them know how the mapping works.
class Viewport
{
public:
    Viewport(int width, int height)
        : width(width), height(height), scale(1.0), cam_x(0.0), cam_y(0.0) {}

    // --- world -> pixel ---
    // Returns double on purpose. The outline rounds to an int because
    // Bresenham needs whole pixels; the fill keeps the fraction because it
    // interpolates edge crossings and rounds only at the ends of a span.
    double to_px_x(double wx) const { return (wx - cam_x) * scale + width / 2; }
    double to_px_y(double wy) const { return height / 2 - (wy - cam_y) * scale; }

    // --- pixel -> world ---
    // The inverse. Needed the moment you want to know what the mouse is
    // pointing at, or whether a click landed inside a shape.
    double to_world_x(double px) const { return (px - width / 2) / scale + cam_x; }
    double to_world_y(double py) const { return (height / 2 - py) / scale + cam_y; }

    // --- camera controls ---
    void set_scale(double s)               { if (s > 0.0) scale = s; }
    void set_camera(double x, double y)    { cam_x = x; cam_y = y; }
    void move_camera(double dx, double dy) { cam_x += dx; cam_y += dy; }

    double get_scale() const { return scale; }
    double get_cam_x() const { return cam_x; }
    double get_cam_y() const { return cam_y; }

private:
    int width;
    int height;
    double scale;
    double cam_x;
    double cam_y;
};

class Viewport3D{};
#endif // VIEWPORT_HPP
