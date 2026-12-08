#include <chrono>
#include <thread>

#include "linalg/graphics.hpp"

int main()
{
    Canvas canvas(800, 600);
    Screen screen(canvas.get_width(), canvas.get_height(), L"Graphics Library");
    double theita = 0.0;
    auto next = std::chrono::steady_clock::now();

    while (screen.poll_events())
    {
        for (int i = -10; i < 10; i++){
            Shape circle(Vector2D(i*5, 0), 60.0, 100);
            circle.apply_transform(Matrix_2x2(Vector2D(0.5 * cos(theita), 0.01 * theita + i), Vector2D(0.01 * theita + i, 2 * sin(theita))));
            canvas.draw_shape(circle);
        }
        theita +=0.05;

        screen.render(canvas.get_pixels());
        canvas.clear();

        next += std::chrono::milliseconds(16);
        std::this_thread::sleep_until(next);
    }

    return 0;
}
