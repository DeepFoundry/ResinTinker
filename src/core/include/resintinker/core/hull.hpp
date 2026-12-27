#pragma once

// Convex hull of a mesh and the flat faces the mesh can rest on (Place on face, Lay flat). Faces are in mesh
// coordinates, so they follow any placement. Qt-free. See openspec change "add-place-on-face-and-sink".

#include "resintinker/core/mathd.hpp"
#include "resintinker/core/mesh.hpp"

#include <array>
#include <cstddef>
#include <span>
#include <stop_token>
#include <vector>

namespace resintinker::core {

struct HullMesh
{
    std::vector<std::array<int, 3>> triangles;  // indices into the input points, counter-clockwise from outside
    std::vector<std::array<int, 3>> neighbours; // triangle across edge (v[i], v[(i+1)%3])
};

// Quickhull over `points`. Points closer than `eps` to a face count as on it. Empty when the points are all
// (nearly) on one plane or fewer than four. Points whose visible region would not be a disk (numerical
// noise) are dropped, so the hull can miss points by about `eps`.
HullMesh convexHull(std::span<const Vec3d> points, double eps, const std::stop_token& stop = {});

struct RestingFace
{
    Vec3d normal;              // outward unit normal: the face points this way; placing it down turns it to -Z
    double offset = 0;         // plane: dot(normal, x) == offset, every vertex has dot(normal, v) <= offset
    double area = 0;           // mm² (mesh units)
    std::vector<Vec3d> outline; // convex polygon on the plane, counter-clockwise seen from outside
    bool stable = false;       // the centroid projects inside the outline
};

struct RestingFaces
{
    std::vector<RestingFace> faces; // stable faces large enough to rest on, largest first
    Vec3d centroid;                 // volume centroid of the mesh
};

// Volume centroid of a closed triangle soup (signed tetrahedra); surface-weighted when the volume is ~0.
Vec3d volumeCentroid(std::span<const float> positions);

// Flat faces of the mesh's convex hull it can rest on: coplanar hull facets (within 1°) merged, faces below 1%
// of the largest or below (1.5% of the bounding-box diagonal)² dropped, slivers narrower than 2% of the diagonal
// and unstable ones dropped, at most 64.
// Large meshes are reduced on a grid for the hull and every kept face is then refined against all vertices,
// so its plane is exact. Empty when cancelled.
RestingFaces restingFaces(std::span<const float> positions, const std::stop_token& stop = {});

} // namespace resintinker::core
