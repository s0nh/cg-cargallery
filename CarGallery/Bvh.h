// Author: 왕민 (BVH build/traversal)
#pragma once

#include "ObjLoader.h"
#include <vector>

struct RayHit
{
    float t;
    int part;   // ObjPart 번호
    int tri;    // 그 파트 안의 삼각형 번호
    float u, v; // 무게중심 좌표 (a*(1-u-v) + b*u + c*v)
};

struct BvhTestResult
{
    int rays = 0, hits = 0, mismatches = 0;
    double bvhMs = 0, bruteMs = 0;
};

// 차 한 대의 모델 공간 BVH. 가장 긴 축에서 centroid 중앙값으로 분할, 리프당 삼각형 4개 이하
class Bvh
{
public:
    void build(const std::vector<ObjPart>& parts);

    bool intersect(glm::vec3 origin, glm::vec3 dir, RayHit& hit) const;
    bool intersectBrute(glm::vec3 origin, glm::vec3 dir, RayHit& hit) const;

    // 구와 겹치는 리프의 삼각형을 out 에 모은다 (구 밖의 삼각형도 조금 섞인다)
    struct TriRef { int part, tri; };
    void inSphere(glm::vec3 center, float radius, std::vector<TriRef>& out) const;

    // bbox 주변에서 bbox 안쪽으로 쏘는 무작위 광선으로 전수 검사와 비교
    BvhTestResult selfTest(int rays) const;

    int nodeCount() const { return (int)nodes.size(); }
    int triCount() const { return (int)tris.size(); }

private:
    struct Node
    {
        glm::vec3 bmin, bmax;
        int left = -1, right = -1;
        int first = 0, count = 0;  // count > 0 이면 리프
    };
    struct BuildTri;

    std::vector<Node> nodes;
    std::vector<TriRef> tris;
    std::vector<const TriMesh*> meshes;

    int buildNode(std::vector<BuildTri>& items, int first, int count);
    const glm::vec3* vertices(const TriRef& r) const { return &meshes[r.part]->positions[3 * r.tri]; }
    bool testTri(const TriRef& r, glm::vec3 o, glm::vec3 d, RayHit& hit) const;
};
