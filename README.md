# Linear_Algebra

A small, header-only 2D linear algebra and software-rendering library for C++,
with a Win32 display backend. Every pixel is drawn by hand — no SDL, no OpenGL,
no GDI drawing primitives beyond a single blit to get the finished buffer on screen.

## What it is

Three layers, each usable without the one above it:

- **The maths** (`Vector2D`, `Vector3D`, `Matrix_2x2`, `Matrix_3x3`) — plain
  portable C++, no platform dependencies.
- **The rasterizer** (`Shape`, `Canvas`, `Viewport`) — draws lines and filled
  polygons into an offscreen pixel buffer. Also fully portable: it builds and
  runs on Linux and needs no window to work.
- **The display backend** (`Screen`) — a Win32 window that takes a finished
  pixel buffer and blits it. This is the only Windows-specific part.

`Canvas` and `Screen` know nothing about each other. Your program owns both and
hands the buffer from one to the other, so you can use the rasterizer entirely
offscreen — for tests, or to write frames to a file — without opening a window.

## Requirements

- A C++11 compiler or newer
- For the display layer: Windows, and `gdi32`
- Built here with mingw-w64 (`x86_64-w64-mingw32-g++`), cross-compiling from WSL

## Build

```bash
x86_64-w64-mingw32-g++ -std=c++11 -O2 -static main.cpp -o main.exe -lgdi32
```

**`-static` is not optional.** Without it the executable depends on
`libstdc++-6.dll` and `libgcc_s_seh-1.dll`, which live with the compiler rather
than on Windows. The program then fails to launch with no message at all —
exit code `0xC0000135` (`STATUS_DLL_NOT_FOUND`) — before `main()` is ever
reached. `-static-libgcc -static-libstdc++` works too if you prefer.

To build only the maths/rasterizer layer (no Windows needed):

```bash
g++ -std=c++11 -O2 -I. your_program.cpp -o your_program
```

### Build time

`<windows.h>` dominates it. `screen.hpp` defines `WIN32_LEAN_AND_MEAN` before
including it, which drops 65 headers the project never uses (COM/OLE, RPC,
winsock, multimedia, shell, crypto, printing) and cuts a full build from about
1620 ms to 1260 ms. Even trimmed, `windows.h` is roughly 66,000 of the ~116,000
preprocessed lines in a build, and because `graphics.hpp` includes `screen.hpp`,
every file that uses the library pays for it. Including the individual maths or
rasterizer headers instead avoids that entirely.

## Quick start

```cpp
#include <chrono>
#include <thread>
#include "linalg/graphics.hpp"

int main()
{
    Canvas canvas(800, 600, 0xFF000000);                    // black background
    Screen screen(canvas.get_width(), canvas.get_height(), L"My Window");

    auto next = std::chrono::steady_clock::now();
    bool running = true;

    while (running)
    {
        Event e;
        while (screen.next_event(e))          // drains the queue each frame
        {
            if (e.message == WM_QUIT) running = false;
            else if (e.message == WM_KEYDOWN && e.key == 'Q') running = false;
        }

        Shape hexagon(Vector2D(0, 0), 200.0, 6, 0xFF00FF00, 0xFF004400);
        hexagon.rotate(30.0);
        canvas.draw_shape(hexagon, true);                   // true = fill it

        screen.render(canvas.get_pixels());                 // paints immediately
        canvas.clear();

        next += std::chrono::milliseconds(16);
        std::this_thread::sleep_until(next);
    }
}
```

`#include "linalg/graphics.hpp"` pulls in the whole library. Include the
individual headers instead if you only want part of it — everything except
`screen.hpp` is free of any Windows dependency.

### The main loop

`next_event` answers exactly one question — *is there another event?* It pumps
the OS message queue, then returns:

- **`true`** — `e` holds an event.
- **`false`** — nothing left this frame; `e` is cleared.

It says nothing about whether the program should keep running. The window
closing arrives as an ordinary event with `message == WM_QUIT`, and what to do
about it is yours to decide — keep your own flag, as above. This is the same
split SDL uses, where `SDL_QUIT` is just another event.

**Run the inner loop to exhaustion.** Handling one event per frame would cap
input at 60/s, and anything arriving faster — mouse movement, most obviously —
would back up without bound and arrive seconds late.

Pumping every frame is mandatory. A program that stops calling `next_event`
never drains its message queue, so the window cannot be moved or closed and
Windows marks it "Not Responding" after about five seconds — while still
drawing, because `render` paints synchronously and bypasses the queue.

### Frame pacing

`sleep_for(16ms)` drifts: it sleeps 16 ms *in addition* to however long drawing
took, and Windows rounds it up to the ~15.6 ms timer tick, so you land nearer
45 fps than 60. `sleep_until` with an absolute deadline, as above, holds
62.5 fps regardless of how long a frame takes to draw.

## Showcase: Asteroids

`asteroids.cpp` is a complete game built only from this library and the standard
library. It is the best single demonstration of what the thing can do.

```bash
x86_64-w64-mingw32-g++ -std=c++11 -O2 -static asteroids.cpp -o asteroids.exe -lgdi32
```

| Key | |
|---|---|
| `A` / `D`, or arrow keys | Rotate |
| `W` / up arrow | Thrust |
| `Space` | Fire |
| `R` | Restart, once you are out of lives |
| `Q` / `Esc` | Quit |

Everything on screen is geometry drawn by the library:

- **The rocks** are polygons of 8–12 corners whose vertices are each pushed in
  or out by a per-rock random factor through `set_corner`. That outline is baked
  into the shape's reference corners once at spawn, so each rock afterwards needs
  only `rotate` and `change_position` — no trigonometry per frame.
  They are filled and outlined in one `draw_shape` call.
- **The ship** is a three-corner `Shape` built once as a dart, then turned to
  the heading with a temporary `rotate` and placed with `change_position`. The thrust flame and the remaining-lives
  icons are the same dart at different sizes, so each is built once too. The
  constructor already supplies a regular triangle with corner 0 at the top, so
  the dart is one `set_corner` that stretches that corner outwards — no
  trigonometry in its definition at all.
- **The score** is a seven-segment font built from `draw_line` — the library
  has no text, so the digits are line segments like everything else.
- **The camera kick** when a rock breaks is `Viewport::set_camera`. The HUD is
  drawn in pixel coordinates so it stays put while the world shakes.
- **Input** is `Screen`'s event queue, with `WM_KEYDOWN` / `WM_KEYUP` tracked
  into a key-state array so that holding a key works properly.

Rocks split twice before being destroyed, wrap at every edge, and the level
refills with one more rock each time you clear it.

## Layout

| File | Contents |
|---|---|
| `linalg/graphics.hpp` | Umbrella header — includes everything below |
| `linalg/vector2d.hpp` | `Vector2D` |
| `linalg/vector3d.hpp` | `Vector3D` |
| `linalg/matrix_2x2.hpp` | `Matrix_2x2` |
| `linalg/matrix_3x3.hpp` | `Matrix_3x3` |
| `linalg/shape.hpp` | `Shape` — a regular polygon |
| `linalg/viewport.hpp` | `Viewport` — world/pixel coordinate mapping, camera |
| `linalg/canvas.hpp` | `Canvas` — pixel buffer and drawing |
| `linalg/screen.hpp` | `Screen`, `Event` — Win32 window, input and blit |
| `linalg/print.hpp` | `operator<<` for the vector and matrix types |
| `asteroids.cpp` | Showcase game — see above |
| `main.cpp` | Shape API demo: spinning polygons, a deformed gear, click to move |
| `linalg/test.cpp` | Scratch file for trying out Win32 pieces |
| `linalg/3dModel/model1.cpp` | Early `Mesh` sketch — not part of the build yet |

## Colour

Every colour is a 32-bit `int` in `0xAARRGGBB` order. The alpha byte is carried
through the buffer but ignored by the blit, which uses `BI_RGB`; there is no
blending anywhere — drawing a pixel overwrites it.

## API

### Vector2D / Vector3D

```cpp
Vector2D(double x, double y);
Vector3D(double x, double y, double z);
```

| Method | Notes |
|---|---|
| `get_x()` `get_y()` `get_z()` | `get_z()` is 3D only |
| `set_x()` `set_y()` `set_z()` | |
| `get_length()` | Euclidean length |
| `get_angle()` | 2D only. Angle from +x axis, **in degrees** |
| `get_angle_with(v)` | Angle between two vectors, **in degrees** |
| `dot(v)` | Scalar product |
| `cross_prod(v)` | Returns a `Vector3D`. For 2D the result is `(0, 0, z)` |
| `add_vect(v)` | Returns a new vector |
| `scale_by(n)` | Returns a new vector |

`Vector2D::cross_prod` returns a `Vector3D` rather than a scalar, so that the 2D
and 3D cross products have the same shape — the 2D result is the z-component of
the 3D one. `vector2d.hpp` includes `vector3d.hpp` for this reason.

### Matrix_2x2 / Matrix_3x3

Constructed **column by column**, which is also how `transform` reads them:

```cpp
Matrix_2x2(Vector2D col1, Vector2D col2);
Matrix_3x3(Vector3D col1, Vector3D col2, Vector3D col3);
```

| Method | Notes |
|---|---|
| `column1()` `column2()` `column3()` | `column3()` is 3x3 only |
| `transform(v)` | Applies the matrix to a vector |
| `det()` | Determinant |
| `inverse()` | Throws `std::runtime_error` if the determinant is 0 |
| `scale_by(n)` | Scales every column |
| `matrix_multiply(m)` | Returns `[m][this]` — note the order |

### Shape

A regular polygon of `no_corners` corners, inscribed in a circle of `radius`.

```cpp
Shape(Vector2D center, double radius, int no_corners,
      int outline_color = 0xFFFFFFFF, int fill_color = 0xFFFFFFFF);
```

Fewer than 2 corners throws `std::invalid_argument`; more than 100 is clamped
to 100. A high corner count is how you draw a circle.

| Method | Notes |
|---|---|
| `get_c_x()` `get_c_y()` | Centre, as `double` |
| `change_position(x, y)` | Moves the shape. Corners are centre-relative, so this is all a move needs |
| `get_radius()` | |
| `get_outline_color()` `get_fill_color()` | |
| `get_corners()` | `const` reference to the drawn corners — no copy |
| `num_corners()` | |
| `rotate(degrees, permanent = true)` | Turns the shape by a delta — see below |
| `apply_transform(m, permanent = true)` | Applies any 2×2 matrix |
| `set_corner(i, v)` | Writes a **reference** corner. Throws `std::out_of_range` on a bad index |
| `reset_corners()` | Rebuilds the regular ring |

#### Reference corners

A shape keeps two corner lists. `reference_corners` is its identity — the rest
shape, which `set_corner` and permanent transforms edit. `corners` is what gets
drawn, rebuilt from the reference whenever the shape changes. Both are
**centre-relative**: the centre is added once, at rasterisation, so a shape is
positioned with `change_position` rather than by baking world coordinates into
its corners.

That split is what makes deformation and rotation compose. A rock's craggy
outline goes into the reference once at spawn, and spinning it afterwards never
flattens it back to a regular polygon.

The two modes differ in what they read as well as what they write:

- **`permanent = true`** (the default) transforms the reference, so it
  **accumulates**. `rotate(10)` twice gives 20°, and a sequence of
  `apply_transform` calls composes in order. This is the mode for a shape that
  is genuinely being changed — a rock tumbling, a shape squashed for good.
- **`permanent = false`** transforms the *reference* into the drawn corners
  without touching the reference itself, so it is **absolute and replaces**
  rather than accumulating. Calling `rotate(h, false)` every frame with a
  heading simply points the shape at `h` — nothing to reset, no angle to track.
  Verified to 3 × 10⁻¹⁴ degrees across a full turn.

`asteroids.cpp` uses the temporary mode for the ship, whose heading is absolute,
and the permanent mode for the rocks, which only ever turn by a delta.
`main.cpp` uses both at once: a permanent spin with a temporary wobble on top,
which works because the permanent turn is already baked into the reference the
temporary one reads from.

A shape stores no angle of its own. Its orientation *is* the position of its
reference corners, so there is nothing to read back and nothing to keep in sync
— which is why a shape whose heading comes from outside, like the ship, is drawn
with the temporary mode rather than by tracking a delta.

### Viewport

Owned by `Canvas`, reachable through `canvas.get_viewport()`. Every conversion
between world and pixel space goes through it, so the outline and the fill can
never disagree about where a corner lands — and pan and zoom come for free,
because no drawing code knows how the mapping works.

```cpp
Viewport(int width, int height);
```

| Method | Notes |
|---|---|
| `to_px_x(wx)` `to_px_y(wy)` | World → pixel. Returns `double`; the caller rounds |
| `to_world_x(px)` `to_world_y(py)` | Pixel → world. Use this on mouse coordinates |
| `set_scale(s)` | Zoom. Values ≤ 0 are ignored |
| `set_camera(x, y)` `move_camera(dx, dy)` | Pan |
| `get_scale()` `get_cam_x()` `get_cam_y()` | |

### Canvas

An offscreen buffer of 32-bit pixels. Knows nothing about windows.

```cpp
Canvas(int width, int height, int background_color = 0xFF000000);
```

| Method | Notes |
|---|---|
| `get_width()` `get_height()` | |
| `get_pixels()` | The raw buffer, to hand to a `Screen` |
| `get_viewport()` | The `Viewport`, for camera control and mouse picking |
| `clear()` | Fills with `background_color` |
| `draw_pixel(x, y, color = 0xFFFFFFFF)` | Pixel coordinates. Out-of-range is ignored, not an error |
| `draw_line(x0, y0, x1, y1, color)` | Bresenham, all octants. Pixel coordinates. `color` is required |
| `draw_shape(s, fill = false)` | World coordinates, via the `Viewport` |

`draw_shape` fills first and outlines second, so the outline is always visible
even when the two colours differ. The fill is a scanline polygon fill: for each
row it computes where the row crosses each edge, sorts the crossings and fills
between alternate pairs. Crossings come from the edge list, not from reading
the buffer back, which is what lets two overlapping shapes fill independently.

`draw_shape` takes its `Shape` by non-const reference, so it cannot be given a
temporary — name the shape first.

### Screen

A fixed-size Win32 window that displays a buffer.

```cpp
Screen(int width, int height, const wchar_t* className);
```

`width` and `height` are the **client area**, so `Screen(800, 600, ...)` gives
you exactly 800x600 drawable pixels; the window itself is made larger to allow
for the border and title bar. `className` must be unique per window class.

| Method | Notes |
|---|---|
| `render(int* pixels)` | Points the window at a buffer and paints it immediately |
| `next_event(Event&)` | Pumps messages and hands back the next one. Returns `false` when none are left this frame |
| `get_mouse_position(int& x, int& y)` | Where the cursor is **now**, in client pixels |

The buffer passed to `render` **must** be exactly `width * height` pixels, since
`Screen` describes the bitmap using the dimensions it was constructed with.
`Screen` only borrows the buffer — it never takes ownership and never frees it.
The window has no resize border, so the 1:1 pixel mapping cannot be broken by
the user dragging it.

### Event

```cpp
struct Event {
    UINT message = 0;   // 0 means "no event"
    int  key     = 0;   // virtual-key code, not a character
    int  x = 0, y = 0;  // client-space position, for mouse events
};
```

`message` is a raw `WM_*` constant. `WM_KEYDOWN`, `WM_KEYUP` and
`WM_LBUTTONDOWN` are the input messages reported; `WM_QUIT` also arrives this
way when the window is closed.

Because both halves of a keystroke are reported, you can keep a
`bool keys[256]` array indexed by virtual-key code and test it each frame.
That is what real-time input needs — auto-repeat does not begin for about
250 ms and then runs at roughly 31/s, far too coarse to steer with.

`key` is a **virtual-key code**, not a character. For letters these are the
*uppercase* ASCII values, and they do not change with Shift or Caps Lock, so
test `event.key == 'Q'` — `'q'` never matches.

`x` and `y` come from the click message itself and are in pixel space. Run them
through `canvas.get_viewport().to_world_x/y()` to get world coordinates.
`get_mouse_position` is different: it reports where the cursor is at the moment
you ask, which is at least a frame after the click that queued the event.

## Coordinate systems

There are **two**, and they are not the same:

| | Origin | Y axis | Type |
|---|---|---|---|
| `draw_pixel`, `draw_line`, `Event::x/y` | Top-left of the buffer | Points **down** | `int` |
| `draw_shape`, `Shape` corners | Centre of the buffer | Points **up** | `double` |

`Viewport` converts between them, and `draw_shape` applies it for you. The two
lower-level calls operate on raw buffer indices and do not. Mixing them without
accounting for the difference is the easiest way to get confusing output.

## Known limitations

- **Limited input coverage.** `Event` reports key down/up and the left mouse
  button. There is no mouse move, no right or middle button, and no scroll.
- **Event names are Win32's.** `Event::message` is a raw `WM_*` constant and
  `Event::key` a virtual-key code, so a program using input is tied to Windows
  even though nothing else in the library is.
- **No anti-aliasing and no text.**
- **No blending.** Drawing a pixel overwrites it; the alpha byte is ignored.
- **No resize.** The window is deliberately fixed-size, because a resize would
  need the buffer to be reallocated to match. `WM_PAINT` uses
  `SetDIBitsToDevice`, which does not scale, so a resize would need
  `StretchDIBits` instead.
- **`print.hpp`'s `operator<<` overloads are not `inline`**, so including it from
  more than one `.cpp` file will fail to link with duplicate-symbol errors. Add
  `inline` before adding a second translation unit.
- **`set_corner` rebuilds every corner**, so rewriting all *N* corners costs
  *N²* writes. Measured at 0.37 µs per frame for a 36-corner shape, which is
  0.02 ms per second at 60 fps — not worth a dirty flag.
- **`set_corner` can break convexity**, and the scanline fill assumes nothing
  about convexity but the bounding logic does — a self-intersecting shape will
  fill oddly.
- **`Canvas` and `Screen` are freely copyable** but own a raw buffer and a window
  handle respectively. Copying either will cause problems; don't.
- **No build script.** The `-static` requirement lives only in this file.
- 3D exists in the maths layer only — `Vector3D` and `Matrix_3x3` have no
  projection or rendering path yet. `linalg/3dModel/model1.cpp` is a `Mesh`
  sketch and is not compiled by anything.
