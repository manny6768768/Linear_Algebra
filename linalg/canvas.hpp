#ifndef CANVAS_HPP
#define CANVAS_HPP

#include <algorithm>
#include <cmath>

#include "vector2d.hpp"
#include "shape.hpp"
#include "viewport.hpp"

// Makes a buffer of pixels and manually draws pixels.This is a simple implementation and can be improved in many ways.
class Canvas
{
public:
    Canvas(int width, int height, int background_color = 0xFF000000) : width(width), height(height), background_color(background_color), vp(width, height)
    {
        pixels = new int[width * height];
        clear();
    }

    int get_width() const { return width; }
    int get_height() const { return height; }
    int *get_pixels() { return pixels; }
    Viewport &get_viewport() { return vp; }
    const Viewport &get_viewport() const { return vp; }
    void clear() { std::fill(pixels, pixels + (width * height), background_color); }

    void draw_pixel(int x, int y, int color = 0xFFFFFFFF)
    {
        if (x < 0 || x >= width || y < 0 || y >= height) return;
        pixels[x + y * width] = color;
    }

    
    void draw_line(int x0, int y0, int x1, int y1, int color)
    {
        int dx = std::abs(x1 - x0), dy = -std::abs(y1 - y0);
        int sx = x0 < x1 ? 1 : -1, sy = y0 < y1 ? 1 : -1;
        int err = dx + dy;
        while (true)
        {
            draw_pixel(x0, y0, color);
            if (x0 == x1 && y0 == y1)
                break;
            int e2 = 2 * err;
            if (e2 >= dy)
            {
                err += dy;
                x0 += sx;
            }
            if (e2 <= dx)
            {
                err += dx;
                y0 += sy;
            }
        }
    }


    void draw_shape(Shape &s, bool fill = false)
    {
        const std::vector<Vector2D> &c = s.get_corners();
        int corns = s.num_corners();
        if (fill) {
            for (int y = 0; y < height; ++y) {
                std::vector<int> intersections;

                for (int i = 0; i < corns; ++i) {
                    Vector2D a = c[i], b = c[(i + 1) % corns];

                    double ay = vp.to_px_y(a.get_y() + s.get_c_y());
                    double by = vp.to_px_y(b.get_y() + s.get_c_y());

                    double ax = vp.to_px_x(a.get_x() + s.get_c_x());
                    double bx = vp.to_px_x(b.get_x() + s.get_c_x());

                    if (std::min(ay, by) <= y && y < std::max(ay, by)) {
                        double t = (y - ay) / (by - ay);

                        int x = std::lround(ax + (bx - ax) * t);
                        intersections.push_back(x);
                    }
                }

                std::sort(intersections.begin(), intersections.end());

                for (size_t i = 0; i + 1 < intersections.size(); i += 2) {
                    draw_line(
                        intersections[i], y,
                        intersections[i + 1], y,
                        s.get_fill_color()
                    );
                }
            }
        }
        for (int i = 0; i < corns; ++i)
        {
            Vector2D a = c[i], b = c[(i + 1) % corns];

            draw_line(
                (int)std::lround(vp.to_px_x(a.get_x() + s.get_c_x())),
                (int)std::lround(vp.to_px_y(a.get_y() + s.get_c_y())),
                (int)std::lround(vp.to_px_x(b.get_x() + s.get_c_x())),
                (int)std::lround(vp.to_px_y(b.get_y() + s.get_c_y())),
                s.get_outline_color()
            );
        }
    }

    ~Canvas()
    {
        delete[] pixels;
    }

private:
    int width;
    int height;
    int background_color;
    int *pixels;
    Viewport vp;
};

#endif // CANVAS_HPP
