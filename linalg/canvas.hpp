#ifndef CANVAS_HPP
#define CANVAS_HPP

#include <algorithm>
#include <cmath>

#include "graphics.hpp"
#include "vector2d.hpp"
#include "square.hpp"

class Canvas
{
public:
    Canvas(int width, int height) : width(width), height(height)
    {
        pixels = new int[width * height];
        clear();
    }

    int get_width() const { return width; }
    int get_height() const { return height; }
    void clear() { std::fill(pixels, pixels + (width * height), 0); }

    void initialize()
    {
        SDL_Init(SDL_INIT_VIDEO);
        window = SDL_CreateWindow("Canvas", SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, width, height, SDL_WINDOW_SHOWN);
        renderer = SDL_CreateRenderer(window, -1, 0);
        texture = SDL_CreateTexture(renderer, SDL_PIXELFORMAT_ARGB8888, SDL_TEXTUREACCESS_STREAMING, width, height);
    }

    void draw_pixel(int x, int y)
    {
        if (x < 0 || x >= width || y < 0 || y >= height) return;
        pixels[x + y * width] = 0xFFFFFFFF;
    }

    void render()
    {
        SDL_UpdateTexture(texture, NULL, pixels, width * sizeof(int));
        SDL_RenderClear(renderer);
        SDL_RenderCopy(renderer, texture, NULL, NULL);
        SDL_RenderPresent(renderer);
        clear(); // Clear the pixel buffer after rendering
    }

    // THIS IS TEMPORARY FOR FUTURE CHANGE TO SHAPE
    void draw_line(int x0, int y0, int x1, int y1)
    {
        int dx = std::abs(x1 - x0), dy = -std::abs(y1 - y0);
        int sx = x0 < x1 ? 1 : -1, sy = y0 < y1 ? 1 : -1;
        int err = dx + dy;
        while (true)
        {
            draw_pixel(x0, y0);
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

    void draw_shape(Shape &s)
    {
        std::vector<Vector2D>c = s.get_corners();
        int corns = s.num_corners();
        int center_x = width / 2;
        int center_y = height / 2;
        for (int i = 0; i < corns; ++i)
        {
            Vector2D a = c[i], b = c[(i + 1) % corns];

            draw_line(
                std::lround(a.get_x() + s.get_c_x()) + center_x,
                center_y - std::lround(a.get_y() + s.get_c_y()),
                std::lround(b.get_x() + s.get_c_x()) + center_x,
                center_y - std::lround(b.get_y() + s.get_c_y())
            );
        }
        // transfer the pixel data to the SDL texture and render it
    }

    ~Canvas()
    {
        if (texture) {
            SDL_DestroyTexture(texture);
        }

        if (renderer) {
            SDL_DestroyRenderer(renderer);
        }

        if (window) {
            SDL_DestroyWindow(window);
        }

        delete[] pixels;
    }

private:
    int width;
    int height;
    int *pixels;
    SDL_Window *window = nullptr;
    SDL_Renderer *renderer = nullptr;
    SDL_Texture *texture = nullptr;
};

#endif // CANVAS_HPP
