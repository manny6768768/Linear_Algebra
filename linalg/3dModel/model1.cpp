#include <vector>

#include "../vector3d.hpp"
#include "../viewport.hpp"

struct Mesh {
    std::vector<Vector3D> vertecies;
    std::vector<std::vector<int>> triangles; // Each triangle is represented by a vector of 3 indices into the vertecies vector
};

