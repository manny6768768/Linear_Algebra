// ---------------------------------------------------------------------------
// Asteroids - a showcase for the Linear_Algebra library.
//
// Everything on screen is a polygon drawn by the library: the ship, the rocks,
// the bullets, and the score (a seven-segment font built from draw_line).
// Rocks get their craggy outline from set_corner, the camera kick comes from
// Viewport, and the whole thing is driven by Screen's event queue.
// ---------------------------------------------------------------------------
#include <chrono>
#include <thread>
#include <cmath>
#include <cstdlib>
#include <ctime>
#include <vector>

#include "linalg/graphics.hpp"

static const double WX  = 400.0;      // world half-width  (800 px at scale 1)
static const double WY  = 300.0;      // world half-height (600 px)
static const double TAU = 6.283185307179586;

// ---------------------------------------------------------------- entities --
// A Rock owns its Shape. The craggy outline is baked into the shape's
// reference corners once, at spawn; after that the rock only ever calls
// change_position and rotate, so no trigonometry runs per frame.
struct Rock {
    double x, y, vx, vy, spin, radius;
    bool   alive;
    Shape  shape;
    Rock(const Shape &s)
        : x(0), y(0), vx(0), vy(0), spin(0), radius(0), alive(false), shape(s) {}
};
struct Bullet { double x, y, vx, vy; int life; bool alive; };
struct Ship   { double x, y, vx, vy, ang; int lives, invuln; bool dead; };

static std::vector<Rock>   rocks;
static std::vector<Bullet> bullets;
static Ship  ship;
static int   score = 0, level = 1;
static bool  game_over = false;
static double shake = 0.0;
static int   cooldown = 0;

// ------------------------------------------------------------------ helpers --
static double frand()                 { return (double)rand() / (double)RAND_MAX; }
static double frand(double a, double b){ return a + (b - a) * frand(); }

static void wrap(double &x, double &y)
{
    if (x >  WX) x -= 2.0 * WX;
    if (x < -WX) x += 2.0 * WX;
    if (y >  WY) y -= 2.0 * WY;
    if (y < -WY) y += 2.0 * WY;
}

static void spawn_rock(double x, double y, double radius)
{
    int corners = 8 + (rand() % 5);               // 8..12
    Shape s(Vector2D(x, y), radius, corners, 0xFF9AA7C7, 0xFF1C2238);

    // Carve the outline into the reference, centre-relative and once only.
    // set_corner writes the reference, so this survives every later rotate().
    double a0 = frand(0.0, TAU);
    for (int k = 0; k < corners; ++k) {
        double t  = TAU * k / corners + a0;
        double rr = radius * frand(0.68, 1.26);   // per-vertex radius multiplier
        s.set_corner(k, Vector2D(std::cos(t) * rr, std::sin(t) * rr));
    }

    Rock r(s);
    r.x = x; r.y = y;
    double a = frand(0.0, TAU);
    double sp = frand(0.6, 2.4) * (40.0 / (radius + 10.0));
    r.vx = std::cos(a) * sp;
    r.vy = std::sin(a) * sp;
    r.spin = frand(-1.7, 1.7);                    // degrees per frame; rotate() takes degrees
    r.radius = radius;
    r.alive = true;

    for (size_t i = 0; i < rocks.size(); ++i)     // reuse a dead slot
        if (!rocks[i].alive) { rocks[i] = r; return; }
    rocks.push_back(r);
}

static void fire()
{
    Bullet b;
    b.x = ship.x + std::cos(ship.ang) * 15.0;
    b.y = ship.y + std::sin(ship.ang) * 15.0;
    b.vx = ship.vx + std::cos(ship.ang) * 9.5;
    b.vy = ship.vy + std::sin(ship.ang) * 9.5;
    b.life = 62;
    b.alive = true;
    for (size_t i = 0; i < bullets.size(); ++i)
        if (!bullets[i].alive) { bullets[i] = b; return; }
    bullets.push_back(b);
}

static void new_level()
{
    for (int i = 0; i < 3 + level; ++i) {
        double x, y;
        do {                                      // not on top of the ship
            x = frand(-WX, WX);
            y = frand(-WY, WY);
        } while ((x - ship.x) * (x - ship.x) + (y - ship.y) * (y - ship.y) < 150.0 * 150.0);
        spawn_rock(x, y, frand(42.0, 58.0));
    }
}

static void reset_game()
{
    rocks.clear(); bullets.clear();
    ship.x = ship.y = ship.vx = ship.vy = 0.0;
    ship.ang = TAU * 0.25;
    ship.lives = 3; ship.invuln = 90; ship.dead = false;
    score = 0; level = 1; game_over = false; shake = 0.0; cooldown = 0;
    new_level();
}

static void split_rock(size_t i)
{
    // Copy first: spawn_rock can push_back and reallocate the vector, which
    // would leave a reference into rocks[i] dangling.
    double rx = rocks[i].x, ry = rocks[i].y, rr = rocks[i].radius;
    rocks[i].alive = false;
    shake += rr * 0.10;
    if (shake > 9.0) shake = 9.0;

    if      (rr > 34.0) { score +=  20; spawn_rock(rx, ry, rr * 0.58); spawn_rock(rx, ry, rr * 0.58); }
    else if (rr > 17.0) { score +=  50; spawn_rock(rx, ry, rr * 0.52); spawn_rock(rx, ry, rr * 0.52); }
    else                { score += 100; }
}

static void kill_ship()
{
    shake = 9.0;
    if (--ship.lives <= 0) { game_over = true; ship.dead = true; return; }
    ship.x = ship.y = ship.vx = ship.vy = 0.0;
    ship.ang = TAU * 0.25;
    ship.invuln = 90;
}

// -------------------------------------------------------------- simulation --
static void update(bool left, bool right, bool thrust, bool shooting)
{
    if (!game_over) {
        if (left)  ship.ang += 0.075;
        if (right) ship.ang -= 0.075;
        if (thrust) {
            ship.vx += std::cos(ship.ang) * 0.22;
            ship.vy += std::sin(ship.ang) * 0.22;
        }
        ship.vx *= 0.991; ship.vy *= 0.991;
        double sp = std::sqrt(ship.vx * ship.vx + ship.vy * ship.vy);
        if (sp > 7.0) { ship.vx = ship.vx / sp * 7.0; ship.vy = ship.vy / sp * 7.0; }
        ship.x += ship.vx; ship.y += ship.vy;
        wrap(ship.x, ship.y);
        if (ship.invuln > 0) --ship.invuln;

        if (cooldown > 0) --cooldown;
        if (shooting && cooldown == 0) { fire(); cooldown = 8; }
    }

    for (size_t i = 0; i < bullets.size(); ++i) {
        if (!bullets[i].alive) continue;
        bullets[i].x += bullets[i].vx;
        bullets[i].y += bullets[i].vy;
        wrap(bullets[i].x, bullets[i].y);
        if (--bullets[i].life <= 0) bullets[i].alive = false;
    }

    for (size_t i = 0; i < rocks.size(); ++i) {
        if (!rocks[i].alive) continue;
        rocks[i].x += rocks[i].vx;
        rocks[i].y += rocks[i].vy;
        wrap(rocks[i].x, rocks[i].y);
        rocks[i].shape.rotate(rocks[i].spin);                       // accumulates
        rocks[i].shape.change_position(rocks[i].x, rocks[i].y);
    }

    for (size_t b = 0; b < bullets.size(); ++b) {
        if (!bullets[b].alive) continue;
        for (size_t r = 0; r < rocks.size(); ++r) {
            if (!rocks[r].alive) continue;
            double dx = bullets[b].x - rocks[r].x, dy = bullets[b].y - rocks[r].y;
            if (dx * dx + dy * dy < rocks[r].radius * rocks[r].radius) {
                bullets[b].alive = false;
                split_rock(r);
                break;
            }
        }
    }

    if (!game_over && ship.invuln == 0) {
        for (size_t r = 0; r < rocks.size(); ++r) {
            if (!rocks[r].alive) continue;
            double dx = ship.x - rocks[r].x, dy = ship.y - rocks[r].y;
            double rr = rocks[r].radius + 11.0;
            if (dx * dx + dy * dy < rr * rr) { kill_ship(); break; }
        }
    }

    int live = 0;
    for (size_t r = 0; r < rocks.size(); ++r) if (rocks[r].alive) ++live;
    if (live == 0 && !game_over) { ++level; new_level(); }

    shake *= 0.86;
}

// ----------------------------------------------------------- vector digits --
// A seven-segment font, drawn with draw_line. The library has no text, so the
// score is geometry like everything else.
static void draw_digit(Canvas &c, int x, int y, int w, int h, int d, int col)
{
    static const int seg[10] = { 63, 6, 91, 79, 102, 109, 125, 7, 127, 111 };
    int m = seg[d % 10], hh = h / 2;
    if (m &  1) c.draw_line(x,     y,      x + w, y,      col);   // top
    if (m &  2) c.draw_line(x + w, y,      x + w, y + hh, col);   // upper right
    if (m &  4) c.draw_line(x + w, y + hh, x + w, y + h,  col);   // lower right
    if (m &  8) c.draw_line(x,     y + h,  x + w, y + h,  col);   // bottom
    if (m & 16) c.draw_line(x,     y + hh, x,     y + h,  col);   // lower left
    if (m & 32) c.draw_line(x,     y,      x,     y + hh, col);   // upper left
    if (m & 64) c.draw_line(x,     y + hh, x + w, y + hh, col);   // middle
}

static void draw_number(Canvas &c, int x, int y, int w, int h, int gap, int n, int col)
{
    if (n <= 0) { draw_digit(c, x, y, w, h, 0, col); return; }
    int d[12], k = 0;
    while (n > 0 && k < 12) { d[k++] = n % 10; n /= 10; }
    for (int i = k - 1; i >= 0; --i) { draw_digit(c, x, y, w, h, d[i], col); x += w + gap; }
}

// ------------------------------------------------------------------ drawing --
// A dart. The constructor already gives a regular triangle with corner 0 at
// the top, so stretching that one corner is the entire shape.
static Shape make_dart(double r, int outline, int fill)
{
    Shape s(Vector2D(0.0, 0.0), r, 3, outline, fill);
    s.set_corner(0, Vector2D(0.0, r * 1.55));        // pull the nose out
    return s;
}

// A temporary rotation is taken from the rest pose, so passing the heading
// every frame simply points the dart there - no reset, no stored angle. The
// rest nose points up, hence the 90 degrees taken off.
static void draw_dart(Canvas &canvas, Shape &s, double x, double y, double ang)
{
    s.rotate(ang * (180.0 / 3.14159265358979324) - 90.0, false);
    s.change_position(x, y);
    canvas.draw_shape(s, true);
}

int main()
{
    srand((unsigned)std::time(0));

    Canvas canvas(800, 600, 0xFF08080E);
    Screen screen(canvas.get_width(), canvas.get_height(), L"Asteroids Showcase");
    screen.title(L"GRAPHICS V0.1.0: Asteroids Showcase");

    // Three darts, each built once: the ship, its thrust flame, and the little
    // icon used for the remaining-lives row. Each remembers its own heading.
    Shape  ship_body  = make_dart(14.0, 0xFFE8F2FF, 0xFF27406B);
    Shape  ship_flame = make_dart( 7.0, 0xFFFF9340, 0xFFFF5B1E);
    Shape  life_icon  = make_dart(10.0, 0xFF8FA0C0, 0xFF1C2238);

    bool keys[256] = { false };
    reset_game();

    bool running = true;
    int  frame = 0;
    auto next = std::chrono::steady_clock::now();

    while (running)
    {
        Event e;
        while (screen.next_event(e))
        {
            if (e.message == WM_QUIT) running = false;
            else if (e.message == WM_KEYDOWN) {
                if (e.key >= 0 && e.key < 256) keys[e.key] = true;
                if (e.key == 'Q' || e.key == VK_ESCAPE) running = false;
                if (e.key == 'R' && game_over) reset_game();
            }
            else if (e.message == WM_KEYUP) {
                if (e.key >= 0 && e.key < 256) keys[e.key] = false;
            }
        }

        update(keys[VK_LEFT]  || keys['A'],
               keys[VK_RIGHT] || keys['D'],
               keys[VK_UP]    || keys['W'],
               keys[VK_SPACE]);

        Viewport &vp = canvas.get_viewport();
        vp.set_camera(std::sin(frame * 1.7) * shake, std::cos(frame * 2.3) * shake);

        // rocks - position and spin already live in the Shape
        for (size_t i = 0; i < rocks.size(); ++i)
            if (rocks[i].alive) canvas.draw_shape(rocks[i].shape, true);

        // bullets, as short streaks along their own velocity
        for (size_t i = 0; i < bullets.size(); ++i) {
            if (!bullets[i].alive) continue;
            const Bullet &b = bullets[i];
            canvas.draw_line((int)std::lround(vp.to_px_x(b.x)),
                             (int)std::lround(vp.to_px_y(b.y)),
                             (int)std::lround(vp.to_px_x(b.x - b.vx * 0.45)),
                             (int)std::lround(vp.to_px_y(b.y - b.vy * 0.45)),
                             0xFFFFE9A0);
        }

        // ship, blinking while it has spawn protection
        if (!game_over && (ship.invuln == 0 || (frame / 4) % 2 == 0)) {
            if (keys[VK_UP] || keys['W'])          // thrust flame
                draw_dart(canvas, ship_flame,
                          ship.x - std::cos(ship.ang) * 11.0,
                          ship.y - std::sin(ship.ang) * 11.0,
                          ship.ang + 3.14159265358979324);
            draw_dart(canvas, ship_body, ship.x, ship.y, ship.ang);
        }

        // HUD, in pixel space so the camera shake does not move it
        draw_number(canvas, 16, 14, 12, 22, 7, score, 0xFFE8F2FF);
        for (int i = 0; i < ship.lives; ++i) {
            // All of these point straight up, so the dart is turned once and
            // then only moved along the row.
            draw_dart(canvas, life_icon,
                      -WX + 28.0 + i * 26.0, WY - 34.0, TAU * 0.25);
        }
        if (game_over)
            draw_number(canvas, 800 / 2 - 60, 600 / 2 - 20, 26, 44, 12, score, 0xFFFF7A5B);

        screen.render(canvas.get_pixels());
        canvas.clear();
        ++frame;

        next += std::chrono::milliseconds(16);
        std::this_thread::sleep_until(next);
    }

    return 0;
}
