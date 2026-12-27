#include "resintinker/core/hull.hpp"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <limits>
#include <numeric>
#include <thread>
#include <unordered_map>

namespace resintinker::core {

namespace {

struct Face
{
    std::array<int, 3> v{};
    std::array<int, 3> nb{-1, -1, -1};
    Vec3d n;
    double d = 0;
    bool degenerate = false;
    bool alive = true;
    bool visible = false;
    unsigned visit = 0;
    std::vector<int> outside;
    int furthest = -1;
    double furthestDist = 0;
};

void setPlane(Face& f, std::span<const Vec3d> p)
{
    const Vec3d a = p[std::size_t(f.v[0])];
    const Vec3d b = p[std::size_t(f.v[1])];
    const Vec3d c = p[std::size_t(f.v[2])];
    const Vec3d cr = cross(b - a, c - a);
    const double len = length(cr);
    if (!(len > 0.0)) {
        f.degenerate = true;
        f.n = {};
        f.d = 0;
        return;
    }
    f.degenerate = false;
    f.n = cr * (1.0 / len);
    f.d = dot(f.n, (a + b + c) * (1.0 / 3.0));
}

double distance(const Face& f, Vec3d q)
{
    return f.degenerate ? -std::numeric_limits<double>::infinity() : dot(f.n, q) - f.d;
}

void addOutside(Face& f, int point, double dist)
{
    f.outside.push_back(point);
    if (f.furthest < 0 || dist > f.furthestDist) {
        f.furthest = point;
        f.furthestDist = dist;
    }
}

void recomputeFurthest(Face& f, std::span<const Vec3d> p)
{
    f.furthest = -1;
    f.furthestDist = 0;
    for (const int q : f.outside) {
        const double dist = distance(f, p[std::size_t(q)]);
        if (f.furthest < 0 || dist > f.furthestDist) {
            f.furthest = q;
            f.furthestDist = dist;
        }
    }
}

struct Horizon
{
    int a, b;  // edge a -> b of a visible face
    int other; // the non-visible face across it
    int otherEdge;
};

} // namespace

HullMesh convexHull(std::span<const Vec3d> p, double eps, const std::stop_token& stop)
{
    HullMesh out;
    const int n = int(p.size());
    if (n < 4) {
        return out;
    }
    // Initial tetrahedron from the extreme points.
    std::array<int, 6> ext{};
    for (int i = 0; i < n; ++i) {
        for (int k = 0; k < 3; ++k) {
            if (p[std::size_t(i)][k] < p[std::size_t(ext[std::size_t(2 * k)])][k]) {
                ext[std::size_t(2 * k)] = i;
            }
            if (p[std::size_t(i)][k] > p[std::size_t(ext[std::size_t(2 * k + 1)])][k]) {
                ext[std::size_t(2 * k + 1)] = i;
            }
        }
    }
    int i0 = 0;
    int i1 = 0;
    double best = -1;
    for (std::size_t a = 0; a < 6; ++a) {
        for (std::size_t b = a + 1; b < 6; ++b) {
            const double dd = length(p[std::size_t(ext[a])] - p[std::size_t(ext[b])]);
            if (dd > best) {
                best = dd;
                i0 = ext[a];
                i1 = ext[b];
            }
        }
    }
    if (best <= eps) {
        return out;
    }
    const Vec3d dir = normalize(p[std::size_t(i1)] - p[std::size_t(i0)]);
    int i2 = -1;
    best = eps;
    for (int i = 0; i < n; ++i) {
        const Vec3d w = p[std::size_t(i)] - p[std::size_t(i0)];
        const double dl = length(w - dir * dot(w, dir));
        if (dl > best) {
            best = dl;
            i2 = i;
        }
    }
    if (i2 < 0) {
        return out;
    }
    const Vec3d pn = normalize(cross(p[std::size_t(i1)] - p[std::size_t(i0)], p[std::size_t(i2)] - p[std::size_t(i0)]));
    int i3 = -1;
    best = eps;
    for (int i = 0; i < n; ++i) {
        const double dd = std::abs(dot(pn, p[std::size_t(i)] - p[std::size_t(i0)]));
        if (dd > best) {
            best = dd;
            i3 = i;
        }
    }
    if (i3 < 0) {
        return out;
    }

    std::vector<Face> faces;
    faces.reserve(std::size_t(std::min(n, 1 << 16)) * 2);
    std::vector<int> freeList;
    const Vec3d center = (p[std::size_t(i0)] + p[std::size_t(i1)] + p[std::size_t(i2)] + p[std::size_t(i3)]) * 0.25;
    const std::array<std::array<int, 3>, 4> tet{{{i0, i1, i2}, {i0, i3, i1}, {i1, i3, i2}, {i2, i3, i0}}};
    for (const auto& t : tet) {
        Face f;
        f.v = t;
        setPlane(f, p);
        if (dot(f.n, center) - f.d > 0) {
            std::swap(f.v[1], f.v[2]);
            setPlane(f, p);
        }
        faces.push_back(std::move(f));
    }
    for (int fi = 0; fi < 4; ++fi) {
        for (int e = 0; e < 3; ++e) {
            const int a = faces[std::size_t(fi)].v[std::size_t(e)];
            const int b = faces[std::size_t(fi)].v[std::size_t((e + 1) % 3)];
            for (int fj = 0; fj < 4; ++fj) {
                for (int e2 = 0; fj != fi && e2 < 3; ++e2) {
                    if (faces[std::size_t(fj)].v[std::size_t(e2)] == b &&
                        faces[std::size_t(fj)].v[std::size_t((e2 + 1) % 3)] == a) {
                        faces[std::size_t(fi)].nb[std::size_t(e)] = fj;
                    }
                }
            }
        }
    }
    for (int i = 0; i < n; ++i) {
        if (i == i0 || i == i1 || i == i2 || i == i3) {
            continue;
        }
        for (Face& f : faces) {
            const double dist = distance(f, p[std::size_t(i)]);
            if (dist > eps) {
                addOutside(f, i, dist);
                break;
            }
        }
    }

    std::vector<int> stack;
    for (int fi = 0; fi < 4; ++fi) {
        if (!faces[std::size_t(fi)].outside.empty()) {
            stack.push_back(fi);
        }
    }
    unsigned stamp = 0;
    std::vector<int> visible;
    std::vector<int> dfs;
    std::vector<Horizon> horizon;
    std::vector<int> newFaces;
    std::unordered_map<int, int> byStart;
    std::unordered_map<int, int> byEnd;
    std::size_t iterations = 0;
    auto alloc = [&]() -> int {
        if (!freeList.empty()) {
            const int fi = freeList.back();
            freeList.pop_back();
            Face& f = faces[std::size_t(fi)];
            f.nb = {-1, -1, -1};
            f.alive = true;
            f.visible = false;
            f.visit = 0;
            f.outside.clear();
            f.furthest = -1;
            f.furthestDist = 0;
            return fi;
        }
        faces.emplace_back();
        return int(faces.size()) - 1;
    };

    while (!stack.empty()) {
        if ((++iterations & 255u) == 0 && stop.stop_requested()) {
            return {};
        }
        const int fi = stack.back();
        stack.pop_back();
        if (!faces[std::size_t(fi)].alive || faces[std::size_t(fi)].outside.empty()) {
            continue;
        }
        const int eye = faces[std::size_t(fi)].furthest;
        const Vec3d e = p[std::size_t(eye)];
        ++stamp;
        visible.clear();
        horizon.clear();
        dfs.assign(1, fi);
        faces[std::size_t(fi)].visit = stamp;
        faces[std::size_t(fi)].visible = true;
        while (!dfs.empty()) {
            const int x = dfs.back();
            dfs.pop_back();
            visible.push_back(x);
            for (int k = 0; k < 3; ++k) {
                const int y = faces[std::size_t(x)].nb[std::size_t(k)];
                Face& fy = faces[std::size_t(y)];
                if (fy.visit != stamp) {
                    fy.visit = stamp;
                    fy.visible = fy.degenerate || distance(fy, e) > eps;
                    if (fy.visible) {
                        dfs.push_back(y);
                    }
                }
                if (!fy.visible) {
                    const int a = faces[std::size_t(x)].v[std::size_t(k)];
                    const int b = faces[std::size_t(x)].v[std::size_t((k + 1) % 3)];
                    int back = -1;
                    for (int j = 0; j < 3; ++j) {
                        if (fy.nb[std::size_t(j)] == x && fy.v[std::size_t(j)] == b) {
                            back = j;
                        }
                    }
                    horizon.push_back({a, b, y, back});
                }
            }
        }
        // The horizon must be one simple loop; otherwise (noise around eps) the point is dropped.
        bool valid = horizon.size() >= 3;
        byStart.clear();
        byEnd.clear();
        for (std::size_t h = 0; valid && h < horizon.size(); ++h) {
            valid = horizon[h].otherEdge >= 0 && byStart.emplace(horizon[h].a, int(h)).second &&
                    byEnd.emplace(horizon[h].b, int(h)).second;
        }
        if (valid) {
            std::size_t steps = 0;
            int at = horizon[0].b;
            while (steps < horizon.size()) {
                const auto it = byStart.find(at);
                if (it == byStart.end()) {
                    break;
                }
                at = horizon[std::size_t(it->second)].b;
                ++steps;
                if (at == horizon[0].b) {
                    break;
                }
            }
            valid = steps == horizon.size() && at == horizon[0].b;
        }
        if (!valid) {
            Face& f = faces[std::size_t(fi)];
            f.outside.erase(std::find(f.outside.begin(), f.outside.end(), eye));
            recomputeFurthest(f, p);
            if (!f.outside.empty()) {
                stack.push_back(fi);
            }
            continue;
        }
        newFaces.clear();
        byStart.clear();
        byEnd.clear();
        for (const Horizon& h : horizon) {
            const int nf = alloc();
            Face& f = faces[std::size_t(nf)];
            f.v = {h.a, h.b, eye};
            setPlane(f, p);
            f.nb[0] = h.other;
            faces[std::size_t(h.other)].nb[std::size_t(h.otherEdge)] = nf;
            byStart[h.a] = nf;
            byEnd[h.b] = nf;
            newFaces.push_back(nf);
        }
        for (const int nf : newFaces) {
            Face& f = faces[std::size_t(nf)];
            f.nb[1] = byStart[f.v[1]];
            f.nb[2] = byEnd[f.v[0]];
        }
        for (const int x : visible) {
            for (const int q : faces[std::size_t(x)].outside) {
                if (q == eye) {
                    continue;
                }
                const Vec3d pq = p[std::size_t(q)];
                for (const int nf : newFaces) {
                    const double dist = distance(faces[std::size_t(nf)], pq);
                    if (dist > eps) {
                        addOutside(faces[std::size_t(nf)], q, dist);
                        break;
                    }
                }
            }
            Face& fx = faces[std::size_t(x)];
            fx.outside.clear();
            fx.outside.shrink_to_fit();
            fx.alive = false;
            freeList.push_back(x);
        }
        for (const int nf : newFaces) {
            if (!faces[std::size_t(nf)].outside.empty()) {
                stack.push_back(nf);
            }
        }
    }

    std::vector<int> remap(faces.size(), -1);
    for (std::size_t fi = 0; fi < faces.size(); ++fi) {
        if (faces[fi].alive) {
            remap[fi] = int(out.triangles.size());
            out.triangles.push_back(faces[fi].v);
        }
    }
    out.neighbours.reserve(out.triangles.size());
    for (std::size_t fi = 0; fi < faces.size(); ++fi) {
        if (faces[fi].alive) {
            const auto& nb = faces[fi].nb;
            out.neighbours.push_back({remap[std::size_t(nb[0])], remap[std::size_t(nb[1])], remap[std::size_t(nb[2])]});
        }
    }
    return out;
}

Vec3d volumeCentroid(std::span<const float> pos)
{
    const std::size_t tris = pos.size() / 9;
    if (tris == 0) {
        return {};
    }
    const Vec3d o{pos[0], pos[1], pos[2]};
    double volume = 0;
    Vec3d moment{};
    double area = 0;
    Vec3d surface{};
    for (std::size_t t = 0; t < tris; ++t) {
        const float* q = pos.data() + t * 9;
        const Vec3d a = Vec3d{q[0], q[1], q[2]} - o;
        const Vec3d b = Vec3d{q[3], q[4], q[5]} - o;
        const Vec3d c = Vec3d{q[6], q[7], q[8]} - o;
        const double v = dot(a, cross(b, c)) / 6.0;
        volume += v;
        moment = moment + (a + b + c) * (v / 4.0);
        const double ar = 0.5 * length(cross(b - a, c - a));
        area += ar;
        surface = surface + (a + b + c) * (ar / 3.0);
    }
    if (std::abs(volume) > 1e-9 * std::pow(std::max(area, 1e-30), 1.5)) {
        return o + moment * (1.0 / volume);
    }
    return area > 0 ? o + surface * (1.0 / area) : o;
}

namespace {

struct Group
{
    Vec3d normal;
    double area = 0;
    std::vector<int> verts;
};

std::vector<Group> mergeFacets(std::span<const Vec3d> p, const HullMesh& h, double cosTol)
{
    const std::size_t m = h.triangles.size();
    std::vector<Vec3d> fn(m);
    std::vector<double> fa(m);
    for (std::size_t t = 0; t < m; ++t) {
        const auto& tri = h.triangles[t];
        const Vec3d a = p[std::size_t(tri[0])];
        const Vec3d cr = cross(p[std::size_t(tri[1])] - a, p[std::size_t(tri[2])] - a);
        fa[t] = 0.5 * length(cr);
        fn[t] = normalize(cr);
    }
    std::vector<std::size_t> order(m);
    std::iota(order.begin(), order.end(), std::size_t{0});
    std::sort(order.begin(), order.end(), [&](std::size_t x, std::size_t y) { return fa[x] > fa[y]; });
    std::vector<int> group(m, -1);
    std::vector<Group> groups;
    std::vector<std::size_t> queue;
    for (const std::size_t seed : order) {
        if (group[seed] >= 0) {
            continue;
        }
        const int gi = int(groups.size());
        Group g;
        Vec3d sum = fn[seed] * fa[seed];
        queue.assign(1, seed);
        group[seed] = gi;
        while (!queue.empty()) {
            const std::size_t t = queue.back();
            queue.pop_back();
            g.area += fa[t];
            for (const int v : h.triangles[t]) {
                g.verts.push_back(v);
            }
            for (const int u : h.neighbours[t]) {
                if (u < 0 || group[std::size_t(u)] >= 0) {
                    continue;
                }
                // Against the seed's normal, not the running mean: a mean drifts along a curved surface and would
                // merge a whole band of it.
                if (fa[std::size_t(u)] <= 0.0 || dot(fn[std::size_t(u)], fn[seed]) >= cosTol) {
                    group[std::size_t(u)] = gi;
                    sum = sum + fn[std::size_t(u)] * fa[std::size_t(u)];
                    queue.push_back(std::size_t(u));
                }
            }
        }
        g.normal = normalize(sum);
        std::sort(g.verts.begin(), g.verts.end());
        g.verts.erase(std::unique(g.verts.begin(), g.verts.end()), g.verts.end());
        groups.push_back(std::move(g));
    }
    return groups;
}

double cross2(Vec2d o, Vec2d a, Vec2d b)
{
    return (a.x - o.x) * (b.y - o.y) - (a.y - o.y) * (b.x - o.x);
}

// Counter-clockwise convex hull (monotone chain), collinear points dropped.
std::vector<Vec2d> hull2d(std::vector<Vec2d> pts)
{
    std::sort(pts.begin(), pts.end(), [](Vec2d a, Vec2d b) { return a.x < b.x || (a.x == b.x && a.y < b.y); });
    pts.erase(std::unique(pts.begin(), pts.end(), [](Vec2d a, Vec2d b) { return a.x == b.x && a.y == b.y; }),
              pts.end());
    if (pts.size() < 3) {
        return pts;
    }
    std::vector<Vec2d> h(2 * pts.size());
    std::size_t k = 0;
    for (const Vec2d& q : pts) {
        while (k >= 2 && cross2(h[k - 2], h[k - 1], q) <= 0) {
            --k;
        }
        h[k++] = q;
    }
    for (std::size_t i = pts.size() - 1, t = k + 1; i-- > 0;) {
        while (k >= t && cross2(h[k - 2], h[k - 1], pts[i]) <= 0) {
            --k;
        }
        h[k++] = pts[i];
    }
    h.resize(k - 1);
    return h;
}

// Face on the plane with `normal` through the points `verts` (the outermost along the normal).
RestingFace makeFace(Vec3d normal, std::span<const Vec3d> p, const std::vector<int>& verts, Vec3d centroid)
{
    RestingFace f;
    f.normal = normal;
    f.offset = -std::numeric_limits<double>::infinity();
    for (const int v : verts) {
        f.offset = std::max(f.offset, dot(normal, p[std::size_t(v)]));
    }
    const Vec3d u = normalize(cross(normal, std::abs(normal.x) < 0.9 ? Vec3d{1, 0, 0} : Vec3d{0, 1, 0}));
    const Vec3d w = cross(normal, u);
    std::vector<Vec2d> pts;
    pts.reserve(verts.size());
    for (const int v : verts) {
        pts.push_back({dot(p[std::size_t(v)], u), dot(p[std::size_t(v)], w)});
    }
    const std::vector<Vec2d> poly = hull2d(std::move(pts));
    if (poly.size() < 3) {
        return f;
    }
    double area2 = 0;
    for (std::size_t i = 0; i < poly.size(); ++i) {
        const Vec2d a = poly[i];
        const Vec2d b = poly[(i + 1) % poly.size()];
        area2 += a.x * b.y - a.y * b.x;
    }
    f.area = 0.5 * area2;
    f.outline.reserve(poly.size());
    for (const Vec2d& q : poly) {
        f.outline.push_back(u * q.x + w * q.y + normal * f.offset);
    }
    const Vec2d c{dot(centroid, u), dot(centroid, w)};
    f.stable = true;
    for (std::size_t i = 0; i < poly.size() && f.stable; ++i) {
        f.stable = cross2(poly[i], poly[(i + 1) % poly.size()], c) > 0;
    }
    return f;
}

template <class Fn>
void parallelChunks(std::size_t count, Fn fn)
{
    const unsigned hw = std::max(1u, std::thread::hardware_concurrency());
    const std::size_t chunks = count < 200'000 ? 1 : std::min<std::size_t>(hw, count / 50'000);
    if (chunks <= 1) {
        fn(std::size_t{0}, count, std::size_t{0});
        return;
    }
    const std::size_t per = (count + chunks - 1) / chunks;
    std::vector<std::thread> threads;
    threads.reserve(chunks - 1);
    for (std::size_t c = 1; c < chunks; ++c) {
        threads.emplace_back([&, c] { fn(c * per, std::min(count, (c + 1) * per), c); });
    }
    fn(0, std::min(count, per), 0);
    for (auto& t : threads) {
        t.join();
    }
}

RestingFace faceFromPoints(Vec3d normal, std::vector<Vec3d>& pts, Vec3d centroid)
{
    const auto less = [](const Vec3d& a, const Vec3d& b) {
        return a.x < b.x || (a.x == b.x && (a.y < b.y || (a.y == b.y && a.z < b.z)));
    };
    std::sort(pts.begin(), pts.end(), less);
    pts.erase(std::unique(pts.begin(), pts.end()), pts.end());
    std::vector<int> all(pts.size());
    std::iota(all.begin(), all.end(), 0);
    return makeFace(normal, pts, all, centroid);
}

// Exact faces for those found on the reduced points (the reduction keeps real vertices, but drops some). One
// pass for all faces: the largest distance along each normal and the vertices on each plane. A plane no vertex
// lies outside of is exact: its face is rebuilt from all vertices on it. Otherwise the plane is refined from the
// hull of the vertices within `band` of it, unless there are too many of them (a curved region, not a flat face:
// dropped), and checked again.
void refine(std::vector<RestingFace>& faces, std::span<const float> pos, double band, double eps, Vec3d centroid)
{
    const std::size_t nv = pos.size() / 3;
    const std::size_t k = faces.size();
    if (k == 0) {
        return;
    }
    constexpr double kInf = std::numeric_limits<double>::infinity();
    const double tol = std::max(10 * eps, 1e-5);
    const unsigned hw = std::max(1u, std::thread::hardware_concurrency());
    struct Part
    {
        std::vector<double> max;
        std::vector<std::vector<Vec3d>> points;
        std::vector<char> overflow;
    };
    const auto makeParts = [&] {
        std::vector<Part> parts(hw);
        for (Part& part : parts) {
            part.max.assign(k, -kInf);
            part.points.resize(k);
            part.overflow.assign(k, 0);
        }
        return parts;
    };
    // Pass 1: support along each normal and the vertices on each plane.
    std::vector<Vec3d> normal(k);
    std::vector<double> offset(k);
    for (std::size_t f = 0; f < k; ++f) {
        normal[f] = faces[f].normal;
        offset[f] = faces[f].offset;
    }
    std::vector<Part> parts = makeParts();
    parallelChunks(nv, [&](std::size_t begin, std::size_t end, std::size_t c) {
        Part& part = parts[c];
        for (std::size_t i = begin; i < end; ++i) {
            const Vec3d v{pos[3 * i], pos[3 * i + 1], pos[3 * i + 2]};
            for (std::size_t f = 0; f < k; ++f) {
                const double d = dot(normal[f], v);
                part.max[f] = std::max(part.max[f], d);
                if (d >= offset[f] - tol) {
                    part.points[f].push_back(v);
                }
            }
        }
    });
    std::vector<std::size_t> inexact;
    for (std::size_t f = 0; f < k; ++f) {
        double mx = -kInf;
        std::vector<Vec3d> pts;
        for (Part& part : parts) {
            mx = std::max(mx, part.max[f]);
            pts.insert(pts.end(), part.points[f].begin(), part.points[f].end());
            std::vector<Vec3d>().swap(part.points[f]);
        }
        if (mx <= offset[f] + tol) {
            RestingFace exact = faceFromPoints(normal[f], pts, centroid);
            if (exact.outline.size() >= 3) {
                faces[f] = std::move(exact);
            }
        } else {
            inexact.push_back(f);
        }
    }
    if (inexact.empty()) {
        return;
    }
    // Pass 2: the vertices within `band` of the remaining planes, at most kMaxBand per face.
    constexpr std::size_t kMaxBand = 120'000;
    const std::size_t perThread = kMaxBand / hw + 1;
    parts = makeParts();
    parallelChunks(nv, [&](std::size_t begin, std::size_t end, std::size_t c) {
        Part& part = parts[c];
        for (std::size_t i = begin; i < end; ++i) {
            const Vec3d v{pos[3 * i], pos[3 * i + 1], pos[3 * i + 2]};
            for (const std::size_t f : inexact) {
                if (!part.overflow[f] && dot(normal[f], v) >= offset[f] - band) {
                    part.points[f].push_back(v);
                    part.overflow[f] = part.points[f].size() > perThread;
                }
            }
        }
    });
    std::vector<std::size_t> refined;
    std::vector<std::vector<Vec3d>> subs(k);
    std::vector<Vec3d> n1(normal);
    std::vector<double> top(k, -kInf);
    for (const std::size_t f : inexact) {
        bool overflow = false;
        std::vector<Vec3d>& sub = subs[f];
        for (Part& part : parts) {
            overflow = overflow || part.overflow[f];
            sub.insert(sub.end(), part.points[f].begin(), part.points[f].end());
            std::vector<Vec3d>().swap(part.points[f]);
        }
        faces[f].stable = false; // dropped unless refined below
        if (overflow) {
            continue;
        }
        const auto less = [](const Vec3d& a, const Vec3d& b) {
            return a.x < b.x || (a.x == b.x && (a.y < b.y || (a.y == b.y && a.z < b.z)));
        };
        std::sort(sub.begin(), sub.end(), less);
        sub.erase(std::unique(sub.begin(), sub.end()), sub.end());
        const HullMesh h = convexHull(sub, eps);
        if (h.triangles.empty()) {
            continue;
        }
        double bestArea = 0;
        for (const Group& g : mergeFacets(sub, h, std::cos(degToRadD(1.0)))) {
            if (dot(g.normal, normal[f]) >= std::cos(degToRadD(5.0)) && g.area > bestArea) {
                bestArea = g.area;
                n1[f] = g.normal;
            }
        }
        if (bestArea <= 0) {
            continue;
        }
        for (const Vec3d& v : sub) {
            top[f] = std::max(top[f], dot(n1[f], v));
        }
        refined.push_back(f);
    }
    if (refined.empty()) {
        return;
    }
    // Pass 3: no vertex outside a refined plane.
    parts = makeParts();
    parallelChunks(nv, [&](std::size_t begin, std::size_t end, std::size_t c) {
        Part& part = parts[c];
        for (std::size_t i = begin; i < end; ++i) {
            const double x = pos[3 * i], y = pos[3 * i + 1], z = pos[3 * i + 2];
            for (const std::size_t f : refined) {
                part.max[f] = std::max(part.max[f], n1[f].x * x + n1[f].y * y + n1[f].z * z);
            }
        }
    });
    for (const std::size_t f : refined) {
        double mx = -kInf;
        for (const Part& part : parts) {
            mx = std::max(mx, part.max[f]);
        }
        if (mx > top[f] + tol) {
            continue;
        }
        std::vector<Vec3d> onPlane;
        for (const Vec3d& v : subs[f]) {
            if (dot(n1[f], v) >= top[f] - tol) {
                onPlane.push_back(v);
            }
        }
        RestingFace exact = faceFromPoints(n1[f], onPlane, centroid);
        if (exact.outline.size() >= 3) {
            faces[f] = std::move(exact);
        }
    }
}

// First vertex in every grid cell (keeps a vertex itself, so points on a plane stay on it).
std::vector<Vec3d> reduceOnGrid(std::span<const float> pos, Vec3d lo, double cell)
{
    const std::size_t nv = pos.size() / 3;
    std::size_t cap = 1u << 20;
    std::vector<std::uint64_t> table(cap, 0);
    std::size_t used = 0;
    std::vector<Vec3d> out;
    const double inv = 1.0 / cell;
    for (std::size_t i = 0; i < nv; ++i) {
        const Vec3d v{pos[3 * i], pos[3 * i + 1], pos[3 * i + 2]};
        const auto cx = std::uint64_t(std::max(0.0, (v.x - lo.x) * inv)) & 0x1FFFFF;
        const auto cy = std::uint64_t(std::max(0.0, (v.y - lo.y) * inv)) & 0x1FFFFF;
        const auto cz = std::uint64_t(std::max(0.0, (v.z - lo.z) * inv)) & 0x1FFFFF;
        const std::uint64_t key = ((cx << 42) | (cy << 21) | cz) + 1;
        std::uint64_t hsh = key * 0x9E3779B97F4A7C15ull;
        std::size_t slot = std::size_t(hsh >> 20) & (cap - 1);
        while (table[slot] != 0 && table[slot] != key) {
            slot = (slot + 1) & (cap - 1);
        }
        if (table[slot] == key) {
            continue;
        }
        table[slot] = key;
        out.push_back(v);
        if (++used * 2 > cap) {
            std::vector<std::uint64_t> old(cap * 2, 0);
            old.swap(table);
            cap *= 2;
            for (const std::uint64_t k : old) {
                if (k == 0) {
                    continue;
                }
                std::size_t s = std::size_t((k * 0x9E3779B97F4A7C15ull) >> 20) & (cap - 1);
                while (table[s] != 0) {
                    s = (s + 1) & (cap - 1);
                }
                table[s] = k;
            }
        }
    }
    return out;
}

// Smallest width of a convex outline: over its edges, the largest distance of a vertex from the edge's line.
double outlineWidth(const std::vector<Vec3d>& outline)
{
    double width = std::numeric_limits<double>::infinity();
    for (std::size_t i = 0; i < outline.size(); ++i) {
        const Vec3d a = outline[i];
        const Vec3d e = outline[(i + 1) % outline.size()] - a;
        const double len = length(e);
        if (!(len > 0.0)) {
            continue;
        }
        double far = 0;
        for (const Vec3d& q : outline) {
            far = std::max(far, length(cross(e, q - a)) / len);
        }
        width = std::min(width, far);
    }
    return std::isfinite(width) ? width : 0.0;
}

} // namespace

RestingFaces restingFaces(std::span<const float> pos, const std::stop_token& stop)
{
    RestingFaces out;
    const std::size_t nv = pos.size() / 3;
    if (nv < 4) {
        return out;
    }
    out.centroid = volumeCentroid(pos);
    Vec3d lo{pos[0], pos[1], pos[2]};
    Vec3d hi = lo;
    for (std::size_t i = 0; i < nv; ++i) {
        for (int k = 0; k < 3; ++k) {
            lo[k] = std::min(lo[k], double(pos[3 * i + std::size_t(k)]));
            hi[k] = std::max(hi[k], double(pos[3 * i + std::size_t(k)]));
        }
    }
    const double diag = length(hi - lo);
    if (!(diag > 0.0)) {
        return out;
    }
    double scale = 0;
    for (int k = 0; k < 3; ++k) {
        scale = std::max({scale, std::abs(lo[k]), std::abs(hi[k])});
    }
    const double eps = 1e-6 * std::max(scale, diag);
    constexpr std::size_t kReduceAbove = 300'000;
    const bool reduced = nv > kReduceAbove;
    const double cell = diag / 250.0;
    std::vector<Vec3d> pts;
    if (reduced) {
        pts = reduceOnGrid(pos, lo, cell);
    } else {
        pts.reserve(nv);
        for (std::size_t i = 0; i < nv; ++i) {
            pts.push_back({pos[3 * i], pos[3 * i + 1], pos[3 * i + 2]});
        }
    }
    if (stop.stop_requested()) {
        return {};
    }
    const HullMesh h = convexHull(pts, eps, stop);
    if (stop.stop_requested()) {
        return {};
    }
    const std::vector<Group> groups = mergeFacets(pts, h, std::cos(degToRadD(1.0)));
    std::vector<RestingFace> faces;
    double largest = 0;
    for (const Group& g : groups) {
        if (g.verts.size() < 3) {
            continue;
        }
        RestingFace f = makeFace(g.normal, pts, g.verts, out.centroid);
        double deviation = 0;
        for (const int v : g.verts) {
            deviation = std::max(deviation, f.offset - dot(g.normal, pts[std::size_t(v)]));
        }
        if (reduced && deviation > 1e-4 * diag) {
            continue; // a curved patch merged within 1°, not a flat face
        }
        if (f.outline.size() >= 3) {
            largest = std::max(largest, f.area);
            faces.push_back(std::move(f));
        }
    }
    const double minArea = std::max(0.01 * largest, (0.015 * diag) * (0.015 * diag));
    // Slivers (hull faces bridging an edge and a curved surface) are not faces to put a model on.
    const double minWidth = 0.02 * diag;
    const auto keep = [&](const RestingFace& f) {
        return f.stable && f.area >= minArea && outlineWidth(f.outline) >= minWidth;
    };
    std::erase_if(faces, [&](const RestingFace& f) { return !keep(f); });
    std::sort(faces.begin(), faces.end(), [](const RestingFace& a, const RestingFace& b) { return a.area > b.area; });
    constexpr std::size_t kMaxFaces = 64;
    if (faces.size() > kMaxFaces) {
        faces.resize(kMaxFaces);
    }
    if (reduced) {
        if (stop.stop_requested()) {
            return {};
        }
        refine(faces, pos, 3.0 * cell, eps, out.centroid);
        std::erase_if(faces, [&](const RestingFace& f) { return !keep(f); });
        std::sort(faces.begin(), faces.end(),
                  [](const RestingFace& a, const RestingFace& b) { return a.area > b.area; });
    }
    out.faces = std::move(faces);
    return out;
}

} // namespace resintinker::core
