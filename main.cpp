#include <SDL.h>
#include "linalg/canvas.hpp"
#include "linalg/square.hpp"

int main()
{
    Canvas canvas(800, 600);
    canvas.initialize();
    bool running = true;
    SDL_Event event;
    double theita = 0.0;

    while (running)
    {
        while (SDL_PollEvent(&event))
        {
            if (event.type == SDL_QUIT)
                running = false;
        }
        for (int i = -10; i < 10; i++){
        Shape circle(Vector2D(i*5, 0), 60.0, 100);
        circle.apply_transform(Matrix_2x2(Vector2D(0.5 * cos(theita), 0.01 * theita + i), Vector2D(0.01 * theita + i, 2 * sin(theita))));
        canvas.draw_shape(circle);
        }
        theita +=0.05;

        canvas.render();
        SDL_Delay(16);
    }

    return 0;
}