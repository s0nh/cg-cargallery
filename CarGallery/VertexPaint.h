#pragma once

#include "Bvh.h"
#include <vector>

// 차 한 대의 붓 칠. 도장 파트(TriMesh::paint 가 있는 파트)의 꼭짓점마다 색을 두고,
// 붓이 닿는 꼭짓점은 BVH 로 찾는다. UV 를 쓰지 않아서 어떤 모델이든 칠한 자리에만 칠해진다
class VertexPaint
{
public:
    // parts 와 bvh 는 같은 차의 것. 둘 다 이 객체보다 오래 살아야 한다
    void init(const std::vector<ObjPart>& parts, const Bvh& bvh);

    // center, radius 는 차의 모델 공간. 반지름 안의 꼭짓점을 가운데는 진하게, 가장자리는 옅게 칠한다
    void stamp(glm::vec3 center, float radius, glm::vec3 color, bool erase);
    void clear();
    // stamp 로 바뀐 꼭짓점을 GPU 로 보낸다. 프레임마다 한 번
    void flush();

private:
    struct Range { int lo, hi; };  // 파트별로 바뀐 꼭짓점 구간. lo > hi 면 없음

    const Bvh* bvh = nullptr;
    std::vector<TriMesh*> meshes;  // ObjPart 번호 순서
    std::vector<Range> dirty;
    std::vector<Bvh::TriRef> found;
};
