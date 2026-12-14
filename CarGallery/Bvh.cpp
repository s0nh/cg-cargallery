// Author: 왕민
#include "Bvh.h"
#include <algorithm>
#include <cfloat>
#include <chrono>
#include <cmath>
#include <random>

static const int LEAF_SIZE = 4;

struct Bvh::BuildTri
{
    int part, tri;
    glm::vec3 bmin, bmax, centroid;
};

namespace {

// slab test. 반환값: 박스에 들어가는 t (못 맞으면 -1)
float slab(glm::vec3 bmin, glm::vec3 bmax, glm::vec3 o, glm::vec3 invD, float tMax)
{
    glm::vec3 t1 = (bmin - o) * invD, t2 = (bmax - o) * invD;
    glm::vec3 lo = glm::min(t1, t2), hi = glm::max(t1, t2);
    float tNear = std::max(std::max(lo.x, lo.y), std::max(lo.z, 0.0f));
    float tFar = std::min(std::min(hi.x, hi.y), std::min(hi.z, tMax));
    return tNear <= tFar ? tNear : -1.0f;
}

// Möller–Trumbore, 양면
bool rayTriangle(glm::vec3 o, glm::vec3 d, const glm::vec3* p, float& t, float& u, float& v)
{
    glm::vec3 e1 = p[1] - p[0], e2 = p[2] - p[0];
    glm::vec3 pv = glm::cross(d, e2);
    float det = glm::dot(e1, pv);
    if (det == 0.0f) return false;
    float inv = 1.0f / det;
    glm::vec3 s = o - p[0];
    u = glm::dot(s, pv) * inv;
    if (u < 0.0f || u > 1.0f) return false;
    glm::vec3 q = glm::cross(s, e1);
    v = glm::dot(d, q) * inv;
    if (v < 0.0f || u + v > 1.0f) return false;
    t = glm::dot(e2, q) * inv;
    return t > 1e-6f;
}

}

void Bvh::build(const std::vector<ObjPart>& parts)
{
    std::vector<BuildTri> items;
    for (size_t p = 0; p < parts.size(); p++) {
        const TriMesh* m = parts[p].mesh.get();
        meshes.push_back(m);
        for (int t = 0; t < (int)m->positions.size() / 3; t++) {
            const glm::vec3* v = &m->positions[3 * t];
            glm::vec3 lo = glm::min(v[0], glm::min(v[1], v[2])), hi = glm::max(v[0], glm::max(v[1], v[2]));
            items.push_back({ (int)p, t, lo, hi, (v[0] + v[1] + v[2]) / 3.0f });
        }
    }
    if (items.empty()) return;

    nodes.reserve(2 * items.size() / LEAF_SIZE);
    buildNode(items, 0, (int)items.size());
    tris.reserve(items.size());
    for (const BuildTri& t : items) tris.push_back({ t.part, t.tri });
}

int Bvh::buildNode(std::vector<BuildTri>& items, int first, int count)
{
    Node n;
    glm::vec3 cmin(FLT_MAX), cmax(-FLT_MAX);
    n.bmin = glm::vec3(FLT_MAX);
    n.bmax = glm::vec3(-FLT_MAX);
    for (int i = first; i < first + count; i++) {
        n.bmin = glm::min(n.bmin, items[i].bmin);
        n.bmax = glm::max(n.bmax, items[i].bmax);
        cmin = glm::min(cmin, items[i].centroid);
        cmax = glm::max(cmax, items[i].centroid);
    }
    n.first = first;
    n.count = count;
    int idx = (int)nodes.size();
    nodes.push_back(n);

    glm::vec3 ext = cmax - cmin;
    int axis = (ext.x > ext.y && ext.x > ext.z) ? 0 : (ext.y > ext.z ? 1 : 2);
    if (count <= LEAF_SIZE || ext[axis] <= 0.0f) return idx;

    int half = count / 2;
    std::nth_element(items.begin() + first, items.begin() + first + half, items.begin() + first + count,
                     [axis](const BuildTri& a, const BuildTri& b) { return a.centroid[axis] < b.centroid[axis]; });
    int l = buildNode(items, first, half);
    int r = buildNode(items, first + half, count - half);
    nodes[idx].left = l;
    nodes[idx].right = r;
    nodes[idx].count = 0;
    return idx;
}

bool Bvh::testTri(const TriRef& r, glm::vec3 o, glm::vec3 d, RayHit& hit) const
{
    float t, u, v;
    if (!rayTriangle(o, d, vertices(r), t, u, v) || t >= hit.t) return false;
    hit = { t, r.part, r.tri, u, v };
    return true;
}

bool Bvh::intersect(glm::vec3 o, glm::vec3 d, RayHit& hit) const
{
    hit.t = FLT_MAX;
    if (nodes.empty()) return false;
    glm::vec3 invD = 1.0f / d;

    struct Entry { int node; float t; };
    Entry stack[64];
    int sp = 0;
    float t0 = slab(nodes[0].bmin, nodes[0].bmax, o, invD, hit.t);
    if (t0 < 0) return false;
    stack[sp++] = { 0, t0 };

    bool found = false;
    while (sp > 0) {
        Entry e = stack[--sp];
        if (e.t > hit.t) continue;  // 이미 찾은 교점보다 먼 노드
        const Node& n = nodes[e.node];
        if (n.count > 0) {
            for (int i = n.first; i < n.first + n.count; i++)
                found |= testTri(tris[i], o, d, hit);
            continue;
        }
        float tl = slab(nodes[n.left].bmin, nodes[n.left].bmax, o, invD, hit.t);
        float tr = slab(nodes[n.right].bmin, nodes[n.right].bmax, o, invD, hit.t);
        // 가까운 자식이 먼저 pop 되도록 먼 쪽을 먼저 push
        if (tl >= 0 && tr >= 0) {
            if (tl < tr) { stack[sp++] = { n.right, tr }; stack[sp++] = { n.left, tl }; }
            else         { stack[sp++] = { n.left, tl }; stack[sp++] = { n.right, tr }; }
        }
        else if (tl >= 0) stack[sp++] = { n.left, tl };
        else if (tr >= 0) stack[sp++] = { n.right, tr };
    }
    return found;
}

bool Bvh::intersectBrute(glm::vec3 o, glm::vec3 d, RayHit& hit) const
{
    hit.t = FLT_MAX;
    bool found = false;
    for (int p = 0; p < (int)meshes.size(); p++)
        for (int t = 0; t < (int)meshes[p]->positions.size() / 3; t++)
            found |= testTri({ p, t }, o, d, hit);
    return found;
}

void Bvh::inSphere(glm::vec3 center, float radius, std::vector<TriRef>& out) const
{
    if (nodes.empty()) return;
    int stack[64];
    int sp = 0;
    stack[sp++] = 0;
    while (sp > 0) {
        const Node& n = nodes[stack[--sp]];
        // 박스에서 구 중심에 가장 가까운 점이 반지름 밖이면 겹치지 않는다
        glm::vec3 d = glm::clamp(center, n.bmin, n.bmax) - center;
        if (glm::dot(d, d) > radius * radius) continue;
        if (n.count > 0) {
            out.insert(out.end(), tris.begin() + n.first, tris.begin() + n.first + n.count);
            continue;
        }
        stack[sp++] = n.left;
        stack[sp++] = n.right;
    }
}

BvhTestResult Bvh::selfTest(int rays) const
{
    BvhTestResult res;
    if (nodes.empty()) return res;

    glm::vec3 lo = nodes[0].bmin, hi = nodes[0].bmax, c = (lo + hi) * 0.5f;
    float radius = glm::length(hi - lo);
    std::mt19937 rng(1234);
    std::uniform_real_distribution<float> uni(0.0f, 1.0f);

    std::vector<glm::vec3> origins, dirs;
    for (int i = 0; i < rays; i++) {
        float z = 2 * uni(rng) - 1, a = 6.2831853f * uni(rng), s = std::sqrt(1 - z * z);
        glm::vec3 o = c + radius * glm::vec3(s * std::cos(a), z, s * std::sin(a));
        glm::vec3 target = lo + (hi - lo) * glm::vec3(uni(rng), uni(rng), uni(rng));
        origins.push_back(o);
        dirs.push_back(target - o);
    }

    using clock = std::chrono::high_resolution_clock;
    std::vector<RayHit> a(rays), b(rays);
    std::vector<char> ha(rays), hb(rays);

    auto t0 = clock::now();
    for (int i = 0; i < rays; i++) ha[i] = intersect(origins[i], dirs[i], a[i]);
    auto t1 = clock::now();
    for (int i = 0; i < rays; i++) hb[i] = intersectBrute(origins[i], dirs[i], b[i]);
    auto t2 = clock::now();

    res.rays = rays;
    res.bvhMs = std::chrono::duration<double, std::milli>(t1 - t0).count();
    res.bruteMs = std::chrono::duration<double, std::milli>(t2 - t1).count();
    for (int i = 0; i < rays; i++) {
        if (hb[i]) res.hits++;
        bool same = ha[i] == hb[i] && (!ha[i] || (a[i].part == b[i].part && a[i].tri == b[i].tri) || a[i].t == b[i].t);
        if (!same) res.mismatches++;
    }
    return res;
}
