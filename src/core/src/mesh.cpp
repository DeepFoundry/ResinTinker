#include "resintinker/core/mesh.hpp"

#include <algorithm>
#include <cmath>
#include <utility>

namespace resintinker::core {

void Aabb::extend(Vec3 p)
{
    if (!valid) {
        min = max = p;
        valid = true;
        return;
    }
    min = {std::min(min.x, p.x), std::min(min.y, p.y), std::min(min.z, p.z)};
    max = {std::max(max.x, p.x), std::max(max.y, p.y), std::max(max.z, p.z)};
}

void Aabb::merge(const Aabb& other)
{
    if (other.valid) {
        extend(other.min);
        extend(other.max);
    }
}

Mesh::Mesh(std::vector<float> positions) : m_positions(std::move(positions))
{
    m_positions.resize(m_positions.size() / 9 * 9);
    recomputeBounds();
}

void Mesh::recomputeBounds()
{
    m_bounds = {};
    for (std::size_t i = 0; i + 2 < m_positions.size(); i += 3) {
        m_bounds.extend({m_positions[i], m_positions[i + 1], m_positions[i + 2]});
    }
}

void Mesh::translate(Vec3 offset)
{
    for (std::size_t i = 0; i + 2 < m_positions.size(); i += 3) {
        m_positions[i] += offset.x;
        m_positions[i + 1] += offset.y;
        m_positions[i + 2] += offset.z;
    }
    if (m_bounds.valid) {
        m_bounds.min += offset;
        m_bounds.max += offset;
    }
}

void Mesh::placeOnPlate()
{
    if (!m_bounds.valid) {
        return;
    }
    const Vec3 c = m_bounds.center();
    translate({-c.x, -c.y, -m_bounds.min.z});
}

std::uint32_t packNormal(double x, double y, double z)
{
    // Octahedral mapping onto [-1, 1]^2, then 16 bits per axis in [1, 65535] (0 is "no normal").
    const double l1 = std::abs(x) + std::abs(y) + std::abs(z);
    double u = x / l1, v = y / l1;
    if (z < 0) {
        const double ou = u;
        u = (1.0 - std::abs(v)) * (ou >= 0 ? 1.0 : -1.0);
        v = (1.0 - std::abs(ou)) * (v >= 0 ? 1.0 : -1.0);
    }
    auto q = [](double c) {
        return static_cast<std::uint32_t>(std::clamp(std::lround((c * 0.5 + 0.5) * 65534.0) + 1L, 1L, 65535L));
    };
    return q(u) | (q(v) << 16);
}

Vec3 unpackNormal(std::uint32_t packed)
{
    if (packed == 0) {
        return {};
    }
    const double u = (double(packed & 0xFFFFu) - 1.0) / 65534.0 * 2.0 - 1.0;
    const double v = (double(packed >> 16) - 1.0) / 65534.0 * 2.0 - 1.0;
    double x = u, y = v;
    const double z = 1.0 - std::abs(u) - std::abs(v);
    if (z < 0) {
        x = (1.0 - std::abs(v)) * (u >= 0 ? 1.0 : -1.0);
        y = (1.0 - std::abs(u)) * (v >= 0 ? 1.0 : -1.0);
    }
    const double len = std::sqrt(x * x + y * y + z * z);
    return {float(x / len), float(y / len), float(z / len)};
}

std::vector<std::uint32_t> packedVertexNormals(const Mesh& mesh)
{
    const std::vector<float>& p = mesh.positions();
    std::vector<std::uint32_t> out(p.size() / 3);
    for (std::size_t t = 0; t < mesh.triangleCount(); ++t) {
        const float* v = &p[t * 9];
        const double ax = double(v[3]) - v[0], ay = double(v[4]) - v[1], az = double(v[5]) - v[2];
        const double bx = double(v[6]) - v[0], by = double(v[7]) - v[1], bz = double(v[8]) - v[2];
        const double nx = ay * bz - az * by, ny = az * bx - ax * bz, nz = ax * by - ay * bx;
        const double len = std::sqrt(nx * nx + ny * ny + nz * nz);
        const std::uint32_t packed = len > 0.0 && std::isfinite(len) ? packNormal(nx, ny, nz) : 0u;
        out[t * 3] = out[t * 3 + 1] = out[t * 3 + 2] = packed;
    }
    return out;
}

} // namespace resintinker::core
