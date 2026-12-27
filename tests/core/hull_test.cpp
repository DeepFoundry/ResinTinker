#include "mesh_generators.hpp"
#include "test_env.hpp"

#include "resintinker/core/hull.hpp"

#include <gtest/gtest.h>

#include <chrono>
#include <cmath>
#include <cstdio>

using namespace resintinker::core;

namespace {

std::vector<float> boxSoup(Vec3 lo, Vec3 hi)
{
    return resintinker::test::makeBox(lo, hi).positions();
}

void append(std::vector<float>& to, const std::vector<float>& from)
{
    to.insert(to.end(), from.begin(), from.end());
}

// Prism over a polygon in XZ (counter-clockwise), extruded along Y from 0 to `depth`.
std::vector<float> prismXZ(const std::vector<Vec2d>& poly, float depth)
{
    std::vector<float> pos;
    auto put = [&](Vec2d a, float y) { pos.insert(pos.end(), {float(a.x), y, float(a.y)}); };
    const std::size_t n = poly.size();
    for (std::size_t i = 0; i < n; ++i) {
        const Vec2d a = poly[i];
        const Vec2d b = poly[(i + 1) % n];
        put(a, 0), put(a, depth), put(b, depth);
        put(a, 0), put(b, depth), put(b, 0);
    }
    for (std::size_t i = 1; i + 1 < n; ++i) {
        put(poly[0], 0), put(poly[i], 0), put(poly[i + 1], 0);
        put(poly[0], depth), put(poly[i + 1], depth), put(poly[i], depth);
    }
    return pos;
}

// Box whose every side is a grid of `cells`×`cells` quads (many coplanar vertices).
std::vector<float> tessellatedBox(Vec3 lo, Vec3 hi, int cells)
{
    std::vector<float> pos;
    const float l[3] = {lo.x, lo.y, lo.z};
    const float h[3] = {hi.x, hi.y, hi.z};
    for (int axis = 0; axis < 3; ++axis) {
        const int u = (axis + 1) % 3;
        const int v = (axis + 2) % 3;
        for (int side = 0; side < 2; ++side) {
            for (int i = 0; i < cells; ++i) {
                for (int j = 0; j < cells; ++j) {
                    auto corner = [&](int di, int dj) {
                        float c[3];
                        c[axis] = side ? h[axis] : l[axis];
                        c[u] = l[u] + (h[u] - l[u]) * float(i + di) / float(cells);
                        c[v] = l[v] + (h[v] - l[v]) * float(j + dj) / float(cells);
                        pos.insert(pos.end(), {c[0], c[1], c[2]});
                    };
                    corner(0, 0), corner(1, 0), corner(1, 1);
                    corner(0, 0), corner(1, 1), corner(0, 1);
                }
            }
        }
    }
    return pos;
}

const RestingFace* faceWithNormal(const RestingFaces& r, Vec3d n, double cosTol = 0.9999)
{
    for (const RestingFace& f : r.faces) {
        if (dot(f.normal, n) > cosTol) {
            return &f;
        }
    }
    return nullptr;
}

} // namespace

TEST(Hull, TetrahedronAndDegenerateInput)
{
    const std::vector<Vec3d> tet{{0, 0, 0}, {1, 0, 0}, {0, 1, 0}, {0, 0, 1}, {0.1, 0.1, 0.1}, {0.2, 0.2, 0.2}};
    const HullMesh h = convexHull(tet, 1e-9);
    EXPECT_EQ(h.triangles.size(), 4u);
    for (const auto& nb : h.neighbours) {
        for (const int t : nb) {
            EXPECT_GE(t, 0);
        }
    }
    const std::vector<Vec3d> flat{{0, 0, 0}, {1, 0, 0}, {0, 1, 0}, {1, 1, 0}, {0.5, 0.5, 0}};
    EXPECT_TRUE(convexHull(flat, 1e-9).triangles.empty());
}

TEST(Hull, BoxHasSixStableFaces)
{
    const auto pos = boxSoup({0, 0, 0}, {10, 20, 30});
    const RestingFaces r = restingFaces(pos);
    ASSERT_EQ(r.faces.size(), 6u);
    EXPECT_NEAR(r.centroid.x, 5.0, 1e-9);
    EXPECT_NEAR(r.centroid.y, 10.0, 1e-9);
    EXPECT_NEAR(r.centroid.z, 15.0, 1e-9);
    EXPECT_NEAR(r.faces[0].area, 600.0, 1e-6); // the largest first: 20 × 30
    EXPECT_NEAR(std::abs(r.faces[0].normal.x), 1.0, 1e-12);
    const RestingFace* bottom = faceWithNormal(r, {0, 0, -1});
    ASSERT_NE(bottom, nullptr);
    EXPECT_NEAR(bottom->offset, 0.0, 1e-9);
    EXPECT_NEAR(bottom->area, 200.0, 1e-6);
    EXPECT_EQ(bottom->outline.size(), 4u);
    for (const RestingFace& f : r.faces) {
        EXPECT_TRUE(f.stable);
    }
}

TEST(Hull, CylinderEndsAreFaces)
{
    std::vector<Vec2d> circle;
    for (int i = 0; i < 96; ++i) {
        const double a = 2 * kPiD * i / 96;
        circle.push_back({20 * std::cos(a), 20 * std::sin(a)});
    }
    // The prism's axis is Y: its ends point to ±Y.
    const auto pos = prismXZ(circle, 10);
    const RestingFaces r = restingFaces(pos);
    const RestingFace* end = faceWithNormal(r, {0, -1, 0});
    ASSERT_NE(end, nullptr);
    EXPECT_NEAR(end->area, kPiD * 400, 15.0);
    ASSERT_NE(faceWithNormal(r, {0, 1, 0}), nullptr);
}

TEST(Hull, FaceInARecessIsNotOffered)
{
    // L shape: a low slab and a tall wall at x 0..2. The slab's top (z = 2, x 2..10) is inside the hull.
    auto pos = boxSoup({0, 0, 0}, {10, 10, 2});
    append(pos, boxSoup({0, 0, 0}, {2, 10, 10}));
    const RestingFaces r = restingFaces(pos);
    for (const RestingFace& f : r.faces) {
        EXPECT_FALSE(dot(f.normal, {0, 0, 1}) > 0.9999 && std::abs(f.offset - 2.0) < 1e-6);
    }
    // The slanted hull face from the slab's edge to the wall's top is offered instead.
    bool slanted = false;
    for (const RestingFace& f : r.faces) {
        slanted = slanted || (f.normal.x > 0.5 && f.normal.z > 0.5);
    }
    EXPECT_TRUE(slanted);
}

TEST(Hull, UnstableFaceIsDropped)
{
    // Obtuse triangle in XZ: the short face from (100,0) to (95,5) does not hold the centroid (x ≈ 65).
    const auto pos = prismXZ({{0, 0}, {100, 0}, {95, 5}}, 10);
    const RestingFaces r = restingFaces(pos);
    ASSERT_NE(faceWithNormal(r, {0, 0, -1}), nullptr);
    EXPECT_EQ(faceWithNormal(r, normalize(Vec3d{1, 0, 1})), nullptr);
    EXPECT_NE(faceWithNormal(r, normalize(Vec3d{-5, 0, 95})), nullptr); // the long slanted face holds it
}

TEST(Hull, LargeMeshFacesAreRefinedToExactPlanes)
{
    // 6 × 2 × 200² = 480k triangles, 1.44 M vertex entries: reduced on a grid, then refined.
    const auto pos = tessellatedBox({-7.3f, 1.1f, 0.25f}, {12.9f, 31.7f, 18.6f}, 200);
    const RestingFaces r = restingFaces(pos);
    ASSERT_EQ(r.faces.size(), 6u);
    const RestingFace* bottom = faceWithNormal(r, {0, 0, -1}, 1 - 1e-12);
    ASSERT_NE(bottom, nullptr);
    EXPECT_NEAR(bottom->offset, -0.25, 1e-5);
    EXPECT_NEAR(bottom->area, (12.9 + 7.3) * (31.7 - 1.1), 1e-3);
    const RestingFace* top = faceWithNormal(r, {0, 0, 1}, 1 - 1e-12);
    ASSERT_NE(top, nullptr);
    EXPECT_NEAR(top->offset, 18.6, 1e-5);
}

TEST(HullPerf, SphereWithHandleTwoMillionTriangles)
{
    const Mesh mesh = resintinker::test::makeSphereWithHandle(2'000'000);
    const auto t0 = std::chrono::steady_clock::now();
    const RestingFaces r = restingFaces(mesh.positions());
    const auto ms = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count();
    std::printf("[ perf ] restingFaces: %zu triangles, %zu faces in %.1f ms\n", mesh.triangleCount(),
                r.faces.size(), ms);
    RecordProperty("resting_faces_ms", std::to_string(ms));
    EXPECT_FALSE(r.faces.empty()); // the handle's box sides
}
