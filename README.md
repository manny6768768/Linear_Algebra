# Linear_Algebra

A small, header-only 2D/3D linear algebra and software-rendering library for C++,
with a Win32 display backend. Every pixel is drawn by hand — no SDL, no OpenGL,
no GDI drawing primitives beyond a single blit to get the finished buffer on screen.

## What it is

Two independent layers:

- **The maths and rasterizer** (`Vector2D`, `Vector3D`, `Matrix_2x2`, `Matrix_3x3`,
  `Shape`, `Canvas`) — plain portable C++ with no platform dependencies. It builds
  and runs anywhere, including Linux, and needs no window to work.
- **The display backend** (`Screen`) — a Win32 window that takes a finished pixel
  buffer and blits it with `StretchDIBits`. This is the only Windows-specific part.

They know nothing about each other. Your program owns both and hands the buffer
from one to the other, which means you can use the rasterizer entirely offscreen
(for tests, or to write frames to a file) without opening a window.

## Requirements

- A C++11 compiler or newer (C++11 is enough; C++14 and C++17 also work)
- For the display layer: Windows, and `gdi32`
- Built here with mingw-w64 (`x86_64-w64-mingw32-g++`), cross-compiling from WSL

## Build

```bash
x86_64-w64-mingw32-g++ -static -O2 main.cpp -o main.exe -lgdi32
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

## Quick start

```cpp
#include <chrono>
#include <thread>
#include "linalg/graphics.hpp"

int main()
{
    Canvas canvas(800, 600);
    Screen screen(canvas.get_width(), canvas.get_height(), L"My Window");

    while (screen.poll_events())          // false once the window is closed
    {
        Shape hexagon(Vector2D(0, 0), 200.0, 6);
        hexagon.rotate(30.0);
        canvas.draw_shape(hexagon);

        screen.render(canvas.get_pixels());   // paints immediately
        canvas.clear();

        std::this_thread::sleep_for(std::chrono::milliseconds(16));
    }
}
```

`#include "linalg/graphics.hpp"` pulls in the whole library. Include the
individual headers instead if you only want part of it — `canvas.hpp` and the
maths headers carry no Windows dependency.

### Frame pacing

`sleep_for(16ms)` is simple but drifts: it sleeps 16 ms *in addition* to however
long drawing took, and Windows rounds it up to the ~15.6 ms timer tick, so you
land nearer 45 fps than 60. For a steady rate, sleep until an absolute deadline:

```cpp
auto next = std::chrono::steady_clock::now();
while (screen.poll_events())
{
    // ... draw, render, clear ...
    next += std::chrono::milliseconds(16);
    std::this_thread::sleep_until(next);
}
```

That holds 62.5 fps regardless of how long a frame's drawing takes.

## Layout

| File | Contents |
|---|---|
| `linalg/graphics.hpp` | Umbrella header — includes everything below |
| `linalg/vector2d.hpp` | `Vector2D` |
| `linalg/vector3d.hpp` | `Vector3D` |
| `linalg/matrix_2x2.hpp` | `Matrix_2x2` |
| `linalg/matrix_3x3.hpp` | `Matrix_3x3` |
| `linalg/shape.hpp` | `Shape` — a regular polygon |
| `linalg/canvas.hpp` | `Canvas` — pixel buffer and drawing |
| `linalg/screen.hpp` | `Screen` — Win32 window and blit |
| `linalg/print.hpp` | `operator<<` for the vector and matrix types |
| `main.cpp` | Demo program |
| `linalg/test.cpp` | Scratch file for trying out Win32 pieces |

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
| `cross_prod(v)` | 2D only. Returns the scalar z-component |
| `add_vect(v)` | Returns a new vector |
| `scale_by(n)` | Returns a new vector |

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
Shape(Vector2D center, double radius, int no_corners);
```

Fewer than 2 corners throws `std::invalid_argument`; more than 100 is clamped
to 100. A high corner count is how you draw a circle.

| Method | Notes |
|---|---|
| `get_c_x()` `get_c_y()` | Centre. Returns `int` — the centre is truncated on construction |
| `get_radius()` | |
| `get_corners()` | Returns a **copy** of the corner list |
| `num_corners()` | |
| `rotate(degrees)` | **Mutates** the corners |
| `apply_transform(m)` | **Mutates** the corners |
| `set_corner(i, v)` | |
| `reset_corners()` | Appends a fresh ring rather than replacing — see limitations |

`rotate` and `apply_transform` both overwrite the stored corners, so they
accumulate: calling `rotate(10)` twice gives 20°, not 10°. There is no
separate transform to reset. To animate a shape, rebuild it each frame
(as `main.cpp` does) rather than transforming a long-lived one.

### Canvas

An offscreen buffer of 32-bit pixels. Knows nothing about windows.

```cpp
Canvas(int width, int height);
```

| Method | Notes |
|---|---|
| `get_width()` `get_height()` | |
| `get_pixels()` | The raw buffer, to hand to a `Screen` |
| `clear()` | Fills with 0 (black) |
| `draw_pixel(x, y)` | Buffer coordinates. Out-of-range is ignored, not an error |
| `draw_line(x0, y0, x1, y1)` | Bresenham. Buffer coordinates |
| `draw_shape(s)` | Centred coordinates — see below |

### Screen

A fixed-size Win32 window that displays a buffer.

```cpp
Screen(int width, int height, const wchar_t* className);
```

`width` and `height` are the **client area**, so a `Screen(800, 600, ...)` gives
you exactly 800x600 drawable pixels; the window itself is made larger to allow
for the border and title bar. `className` must be unique per window class.

| Method | Notes |
|---|---|
| `render(int* pixels)` | Points the window at a buffer and paints it immediately |
| `poll_events()` | Processes pending messages. Returns `false` once the window has been closed |

The buffer passed to `render` **must** be exactly `width * height` pixels, since
`Screen` describes the bitmap using the dimensions it was constructed with.

`Screen` only borrows the buffer — it never takes ownership and never frees it.
The window has no resize border, so the 1:1 pixel mapping cannot be broken by
the user dragging it.

## Coordinate systems

There are **two**, and they are not the same:

| | Origin | Y axis |
|---|---|---|
| `draw_pixel`, `draw_line` | Top-left of the buffer | Points **down** |
| `draw_shape` | Centre of the buffer | Points **up** |

`draw_shape` converts from the second to the first for you — it adds
`width/2`, `height/2` and flips Y — so shapes live in a conventional maths
space with the origin in the middle. The two lower-level calls do not do this
and operate on raw buffer indices. Mixing them without accounting for the
difference is the easiest way to get confusing output.

## Known limitations

- **Everything is drawn white.** `draw_pixel` writes `0xFFFFFFFF` unconditionally;
  there is no colour parameter anywhere in the drawing chain.
- **Outlines only.** No filled shapes, no anti-aliasing, no text.
- **No input.** `Screen` reports only "still open" / "closed". Keyboard and mouse
  messages are not surfaced.
- **No resize.** The window is deliberately fixed-size, because a resize would
  need the buffer to be reallocated to match.
- **`print.hpp`'s `operator<<` overloads are not `inline`**, so including it from
  more than one `.cpp` file will fail to link with duplicate-symbol errors. Add
  `inline` before adding a second translation unit.
- **`reset_corners()` appends** instead of resetting, so calling it a second time
  leaves the shape with two rings of corners. Only the constructor calls it today.
- **`Canvas` and `Screen` are freely copyable** but own a raw buffer and a window
  handle respectively. Copying either will cause problems; don't.
- 3D exists in the maths layer only — `Vector3D` and `Matrix_3x3` have no
  projection or rendering path yet.
