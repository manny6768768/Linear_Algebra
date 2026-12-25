#ifndef GRAPHICS_HPP
#define GRAPHICS_HPP

// Graphics backend. Everything that needs the graphics library includes this
// header instead of pulling in SDL directly.
// SDL must come first: the headers below include this file back, and the guard
// above makes that a no-op, so SDL has to be visible before they are pulled in.

#include <iostream>
#include <stdexcept>
#include <algorithm>

#include "vector2d.hpp"
#include "vector3d.hpp"
#include "matrix_2x2.hpp"
#include "matrix_3x3.hpp"
#include "shape.hpp"
#include "viewport.hpp"
#include "canvas.hpp"
#include "print.hpp"
#include "screen.hpp"

#endif // GRAPHICS_HPP
