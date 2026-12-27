#include "mesh_generators.hpp"

#include "resintinker/core/mesh.hpp"

#include <gtest/gtest.h>

#include <algorithm>
#include <cmath>
#include <cstdint>

using namespace resintinker::core;

TEST(Mesh, EmptyHasInvalidBounds)
{
    const Mesh m;
    EXPECT_TRUE(m.empty());
    EXPECT_EQ(m.triangleCount(), 0u);
    EXPECT_FALSE(m.bounds().valid);
}

TEST(Mesh, BoundsOfSingleTriangle)
{
    const Mesh m({1, 2, 3, -4, 5, 6, 7, -8, 9});
    ASSERT_EQ(m.triangleCount(), 1u);
    ASSERT_TRUE(m.bounds().valid);
    EXPECT_EQ(m.bounds().min, (Vec3{-4, -8, 3}));
    EXPECT_EQ(m.bounds().max, (Vec3{7, 5, 9}));
}

TEST(Mesh, IncompleteTrailingTriangleIsDropped)
{
    const Mesh m({0, 0, 0, 1, 0, 0, 0, 1, 0, 5, 5});
    EXPECT_EQ(m.triangleCount(), 1u);
    EXPECT_EQ(m.bounds().max, (Vec3{1, 1, 0}));
}

TEST(Mesh, PlaceOnPlateCentersXYAndDropsToZeroZ)
{
    Mesh m = resintinker::test::makeTetrahedron();
    m.translate({100, -50, 20});
    m.placeOnPlate();
    const Aabb& b = m.bounds();
    EXPECT_FLOAT_EQ(b.min.z, 0.0f);
    EXPECT_FLOAT_EQ(b.center().x, 0.0f);
    EXPECT_FLOAT_EQ(b.center().y, 0.0f);
    EXPECT_FLOAT_EQ(b.max.z, 10.0f);
}

TEST(Aabb, MergeAndRadius)
{
    Aabb a;
    a.extend({0, 0, 0});
    Aabb b;
    b.extend({2, 2, 1});
    a.merge(b);
    EXPECT_EQ(a.size(), (Vec3{2, 2, 1}));
    EXPECT_FLOAT_EQ(a.radius(), 1.5f);
}


TEST(Mesh, PackedVertexNormalsPerTriangle)
{
    // Up-facing triangle, a down-facing one, and a degenerate one.
    const Mesh m({0, 0, 0, 1, 0, 0, 0, 1, 0, //
                  0, 0, 1, 0, 1, 1, 1, 0, 1, //
                  0, 0, 0, 1, 1, 1, 2, 2, 2});
    const auto n = packedVertexNormals(m);
    ASSERT_EQ(n.size(), 9u);
    for (int i = 0; i < 3; ++i) {
        EXPECT_EQ(n[static_cast<std::size_t>(i)], n[0]);
    }
    EXPECT_NEAR(unpackNormal(n[0]).z, 1.0f, 0.01f);
    EXPECT_NEAR(unpackNormal(n[3]).z, -1.0f, 0.01f);
    EXPECT_NE(n[0], 0u);
    EXPECT_EQ(n[6], 0u) << "degenerate triangle has no normal";
}

TEST(Mesh, PackedVertexNormalsOfSliverAreExact)
{
    // A 6 mm long, 0.00005 mm wide triangle in a horizontal face far from the origin (seen in real models).
    const Mesh m({63.19999694824219f, 35.51499938964844f, 4.0f, 63.1999397277832f, 35.519386291503906f, 4.0f,
                  63.19038772583008f, 35.88426208496094f, 4.0f});
    const Vec3 n = unpackNormal(packedVertexNormals(m)[0]);
    EXPECT_NEAR(std::abs(n.z), 1.0f, 0.01f);
    EXPECT_NEAR(n.x, 0.0f, 0.01f);
    EXPECT_NEAR(n.y, 0.0f, 0.01f);
}

TEST(Mesh, PackedNormalRoundTripIsPrecise)
{
    // Faces at the overhang threshold must not flip from quantization: well below 0.01°.
    double worst = 0;
    for (int i = 0; i < 2000; ++i) {
        const double th = std::acos(1.0 - 2.0 * ((i * 0.618034) - std::floor(i * 0.618034)));
        const double ph = i * 2.399963;
        const Vec3 n{float(std::sin(th) * std::cos(ph)), float(std::sin(th) * std::sin(ph)), float(std::cos(th))};
        const Vec3 back = unpackNormal(packNormal(n.x, n.y, n.z));
        // atan2(|n × b|, n · b) in double: acos of a float dot product near 1 is itself off by ~0.02°.
        const double ax = n.x, ay = n.y, az = n.z, bx = back.x, by = back.y, bz = back.z;
        const double cx = ay * bz - az * by, cy = az * bx - ax * bz, cz = ax * by - ay * bx;
        const double angle = std::atan2(std::sqrt(cx * cx + cy * cy + cz * cz), ax * bx + ay * by + az * bz);
        worst = std::max(worst, angle * 180.0 / 3.14159265358979);
    }
    EXPECT_LT(worst, 0.01);
}
