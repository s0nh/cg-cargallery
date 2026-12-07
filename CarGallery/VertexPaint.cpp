#include "VertexPaint.h"
#include <algorithm>
#include <climits>

void VertexPaint::init(const std::vector<ObjPart>& parts, const Bvh& carBvh)
{
    bvh = &carBvh;
    for (const ObjPart& part : parts) meshes.push_back(part.mesh.get());
    dirty.assign(meshes.size(), { INT_MAX, -1 });
}

void VertexPaint::stamp(glm::vec3 center, float radius, glm::vec3 color, bool erase)
{
    found.clear();
    bvh->inSphere(center, radius, found);
    for (const Bvh::TriRef& ref : found) {
        TriMesh& mesh = *meshes[ref.part];
        if (mesh.paint.empty()) continue;  // 도장이 아닌 파트
        for (int i = 3 * ref.tri; i < 3 * ref.tri + 3; i++) {
            float d = glm::length(mesh.positions[i] - center) / radius;
            float a = 1.0f - glm::smoothstep(0.6f, 1.0f, d);
            if (a <= 0.0f) continue;

            // rgb 에 a 를 곱해 둔 색이라 덧칠은 src + dst * (1 - a), 지우기는 dst * (1 - a)
            glm::vec4& p = mesh.paint[i];
            p *= 1.0f - a;
            if (!erase) p += glm::vec4(color * a, a);
            dirty[ref.part].lo = std::min(dirty[ref.part].lo, i);
            dirty[ref.part].hi = std::max(dirty[ref.part].hi, i);
        }
    }
}

void VertexPaint::clear()
{
    for (size_t i = 0; i < meshes.size(); i++) {
        if (meshes[i]->paint.empty()) continue;
        std::fill(meshes[i]->paint.begin(), meshes[i]->paint.end(), glm::vec4(0.0f));
        dirty[i] = { 0, (int)meshes[i]->paint.size() - 1 };
    }
}

void VertexPaint::flush()
{
    for (size_t i = 0; i < meshes.size(); i++) {
        if (dirty[i].lo > dirty[i].hi) continue;
        meshes[i]->uploadPaint(dirty[i].lo, dirty[i].hi - dirty[i].lo + 1);
        dirty[i] = { INT_MAX, -1 };
    }
}
