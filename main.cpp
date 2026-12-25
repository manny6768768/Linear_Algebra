// ---------------------------------------------------------------------------
// A small demo of the Shape API: permanent rotation, temporary rotation,
// per-vertex deformation, and change_position.
//
// Click anywhere to move the gear. Q or Escape quits.
// ---------------------------------------------------------------------------
#include <chrono>
#include <thread>
#include <cmath>
#include <vector>

#include "linalg/graphics.hpp"

static const double TAU = 6.283185307179586;

int main()
{
    Canvas canvas(800, 600, 0xFF08080E);
    Screen screen(canvas.get_width(), canvas.get_height(), L"GRAPHICS V0.1.0");
    screen.title(L"GRAPHICS V0.1.0: Shapes");

    // A ring of regular polygons, 3..10 corners, each spinning at its own rate.
    // Built once; from here on they only ever get rotate() called on them.
    std::vector<Shape>  ring;
    std::vector<double> spin;
    for (int n = 3; n <= 10; ++n) {
        double t = TAU * (n - 3) / 8.0;
        ring.push_back(Shape(Vector2D(std::cos(t) * 190.0, std::sin(t) * 190.0),
                             46.0, n, 0xFF8FD6FF, 0xFF2E7BB8));
        spin.push_back(0.40 + (n - 3) * 0.22);
    }

    // A deformed shape: alternate corners pulled in, so it reads as a gear.
    // set_corner writes the reference corners, so the teeth survive every
    // later rotate() instead of being flattened back to a regular polygon.
    Shape gear(Vector2D(0.0, 0.0), 70.0, 16, 0xFFFFE9A0, 0xFF6B5420);
    for (int i = 0; i < gear.num_corners(); ++i) {
        double t = TAU * i / gear.num_corners();
        double r = (i % 2 == 0) ? 70.0 : 44.0;
        gear.set_corner(i, Vector2D(std::cos(t) * r, std::sin(t) * r));
    }

    bool running = true;
    int  frame   = 0;
    auto next    = std::chrono::steady_clock::now();

    while (running)
    {
        Event e;
        while (screen.next_event(e))
        {
            if (e.message == WM_QUIT) running = false;
            else if (e.message == WM_KEYDOWN &&
                     (e.key == 'Q' || e.key == VK_ESCAPE)) running = false;
            else if (e.message == WM_LBUTTONDOWN) {
                // Event coordinates are client pixels; the viewport converts.
                const Viewport &vp = canvas.get_viewport();
                gear.change_position(vp.to_world_x(e.x), vp.to_world_y(e.y));
            }
        }

        for (size_t i = 0; i < ring.size(); ++i) {
            ring[i].rotate(spin[i]);                  // permanent: accumulates
            canvas.draw_shape(ring[i], true);
        }

        // Permanent spin first: it rebuilds the drawn corners from the
        // reference, which clears last frame's temporary wobble. Then the
        // wobble goes on top, affecting only what gets drawn this frame.
        gear.rotate(0.9);
        gear.rotate(std::sin(frame * 0.05) * 14.0, false);
        canvas.draw_shape(gear, true);

        screen.render(canvas.get_pixels());
        canvas.clear();
        ++frame;

        next += std::chrono::milliseconds(16);        // ~60 fps, instead of
        std::this_thread::sleep_until(next);          // spinning a whole core
    }

    return 0;
}
