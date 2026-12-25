#include <chrono>
#include <thread>
#include <cmath>

#include "linalg/graphics.hpp"

// ---------------------------------------------------------------------------
// A pressure soft body: a ring of point masses with three forces acting on it.
// Nothing here is animated. The squash you see is what falls out of the
// simulation when some of the nodes hit the floor and the rest keep moving.
// ---------------------------------------------------------------------------

static const int    N        = 36;      // nodes around the ring
static const double R        = 55.0;    // undeformed radius
static const double GRAVITY  = 0.45;
static const double FLOOR_Y  = -250.0;
static const double WALL_X   = 360.0;

static const int    SUBSTEPS = 16;      // springs are stiff; Euler needs the help
static const double K_EDGE   = 0.90;    // perimeter springs, resist stretching
static const double K_PRESS  = 10.0;    // inflation, resists being squeezed flat
static const double K_RADIAL = 6.00;    // shape memory, resists being a pancake
static const double DAMP     = 0.992;   // per FRAME, not per substep
static const double BOUNCE   = 0.30;    // per-node restitution at the floor
static const double FRICTION = 0.88;    // tangential loss on contact

struct Node { double x, y, vx, vy, fx, fy; };

static Node  nd[N];
static double rest_len, rest_area, damp_sub;
static double impact_accum = 0.0;       // fed to the camera shake

static double polygon_area()
{
    double a = 0.0;
    for (int i = 0; i < N; ++i) {
        int j = (i + 1) % N;
        a += nd[i].x * nd[j].y - nd[j].x * nd[i].y;
    }
    return a * 0.5;                     // signed; positive while wound CCW
}

static void spawn(double cx, double cy, double vx)
{
    const double TAU = 2.0 * std::acos(-1.0);
    for (int i = 0; i < N; ++i) {
        double t = TAU * i / N;
        nd[i].x = cx + std::cos(t) * R;
        nd[i].y = cy + std::sin(t) * R;
        nd[i].vx = vx;
        nd[i].vy = 0.0;
    }
    rest_len  = 2.0 * R * std::sin(std::acos(-1.0) / N);
    rest_area = polygon_area();
}

static void step(double h)
{
    for (int i = 0; i < N; ++i) { nd[i].fx = 0.0; nd[i].fy = -GRAVITY; }

    // 1. perimeter springs: hold neighbouring nodes at their rest spacing
    for (int i = 0; i < N; ++i) {
        int j = (i + 1) % N;
        double dx = nd[j].x - nd[i].x, dy = nd[j].y - nd[i].y;
        double len = std::sqrt(dx * dx + dy * dy);
        if (len < 1e-9) continue;
        double f = K_EDGE * (len - rest_len) / len;
        nd[i].fx += f * dx; nd[i].fy += f * dy;
        nd[j].fx -= f * dx; nd[j].fy -= f * dy;
    }

    // 2. pressure: push every edge outward along its normal, harder the more
    //    the enclosed area has been squeezed below its rest value.
    double a = polygon_area();
    if (std::fabs(a) < 1e-6) a = 1e-6;
    double p = K_PRESS * (rest_area / a - 1.0);
    for (int i = 0; i < N; ++i) {
        int j = (i + 1) % N;
        double dx = nd[j].x - nd[i].x, dy = nd[j].y - nd[i].y;
        double len = std::sqrt(dx * dx + dy * dy);
        if (len < 1e-9) continue;
        double nx = dy / len, ny = -dx / len;   // outward for CCW winding
        double s = p * len * 0.5;
        nd[i].fx += s * nx; nd[i].fy += s * ny;
        nd[j].fx += s * nx; nd[j].fy += s * ny;
    }

    // 3. shape memory: pull each node back toward radius R from the centroid.
    //    Edges and pressure alone have no memory of being round, so without
    //    this the body settles into a permanent pancake.
    {
        double cx = 0.0, cy = 0.0;
        for (int i = 0; i < N; ++i) { cx += nd[i].x; cy += nd[i].y; }
        cx /= N; cy /= N;
        for (int i = 0; i < N; ++i) {
            double dx = nd[i].x - cx, dy = nd[i].y - cy;
            double d = std::sqrt(dx * dx + dy * dy);
            if (d < 1e-9) continue;
            double f = K_RADIAL * (d - R) / d;
            nd[i].fx -= f * dx; nd[i].fy -= f * dy;
        }
    }

    // integrate, then collide each node on its own - which is the whole trick:
    // the nodes that touch stop, the ones that do not keep going, and the
    // shape between them deforms because the springs have to absorb it.
    for (int i = 0; i < N; ++i) {
        nd[i].vx = (nd[i].vx + nd[i].fx * h) * damp_sub;
        nd[i].vy = (nd[i].vy + nd[i].fy * h) * damp_sub;
        nd[i].x += nd[i].vx * h;
        nd[i].y += nd[i].vy * h;

        if (nd[i].y < FLOOR_Y) {
            nd[i].y = FLOOR_Y;
            if (nd[i].vy < 0.0) { impact_accum += -nd[i].vy; nd[i].vy = -nd[i].vy * BOUNCE; }
            nd[i].vx *= FRICTION;
        }
        if (nd[i].x > WALL_X) {
            nd[i].x = WALL_X;
            if (nd[i].vx > 0.0) { impact_accum += nd[i].vx; nd[i].vx = -nd[i].vx * BOUNCE; }
            nd[i].vy *= FRICTION;
        }
        if (nd[i].x < -WALL_X) {
            nd[i].x = -WALL_X;
            if (nd[i].vx < 0.0) { impact_accum += -nd[i].vx; nd[i].vx = -nd[i].vx * BOUNCE; }
            nd[i].vy *= FRICTION;
        }
    }
}

int main()
{
    Canvas canvas(800, 600, 0xFF101018);
    Screen screen(canvas.get_width(), canvas.get_height(), L"Soft Body");

    damp_sub = std::pow(DAMP, 1.0 / SUBSTEPS);
    spawn(-250.0, 220.0, 3.4);

    double shake = 0.0;
    bool running = true;
    auto next = std::chrono::steady_clock::now();

    while (running)
    {
        Event e;
        while (screen.next_event(e))
        {
            if (e.message == WM_QUIT) running = false;
            else if (e.message == WM_KEYDOWN && e.key == 'Q') running = false;
            else if (e.message == WM_KEYDOWN && e.key == 'R') spawn(-250.0, 220.0, 3.4);
            else if (e.message == WM_LBUTTONDOWN) {
                const Viewport &vp = canvas.get_viewport();
                spawn(vp.to_world_x(e.x), vp.to_world_y(e.y), 3.4);
            }
        }

        impact_accum = 0.0;
        for (int s = 0; s < SUBSTEPS; ++s) step(1.0 / SUBSTEPS);

        // camera shake, driven by how hard the nodes actually hit
        if (impact_accum > 12.0) shake = impact_accum * 0.045;
        shake *= 0.80;
        Viewport &vp = canvas.get_viewport();
        vp.set_camera(std::sin(shake * 7.0) * shake, std::cos(shake * 11.0) * shake);

        // floor and walls
        int py = (int)std::lround(vp.to_px_y(FLOOR_Y));
        int pl = (int)std::lround(vp.to_px_x(-WALL_X));
        int pr = (int)std::lround(vp.to_px_x( WALL_X));
        int pt = (int)std::lround(vp.to_px_y(360.0));
        canvas.draw_line(pl, py, pr, py, 0xFF50506A);
        canvas.draw_line(pl, py, pl, pt, 0xFF34344A);
        canvas.draw_line(pr, py, pr, pt, 0xFF34344A);

        // Centre the Shape on the origin and write absolute world positions
        // into its corners, so no rounding happens through get_c_x/get_c_y.
        Shape ball(Vector2D(0.0, 0.0), R, N, 0xFF8FD6FF, 0xFF2E7BB8);
        for (int i = 0; i < N; ++i)
            ball.set_corner(i, Vector2D(nd[i].x, nd[i].y));
        canvas.draw_shape(ball, true);

        screen.render(canvas.get_pixels());
        canvas.clear();

        next += std::chrono::milliseconds(16);
        std::this_thread::sleep_until(next);
    }

    return 0;
}
