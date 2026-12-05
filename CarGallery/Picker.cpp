// Author: 왕민
#include "Picker.h"

Ray screenRay(glm::vec2 ndc, const glm::mat4& proj, const glm::mat4& view)
{
    glm::mat4 inv = glm::inverse(proj * view);
    glm::vec4 nearP = inv * glm::vec4(ndc, -1.0f, 1.0f);
    glm::vec4 farP = inv * glm::vec4(ndc, 1.0f, 1.0f);
    glm::vec3 a = glm::vec3(nearP) / nearP.w, b = glm::vec3(farP) / farP.w;
    return { a, glm::normalize(b - a) };
}

PickHit pickCars(const Ray& ray, const std::vector<Car>& cars, const std::vector<Bvh>& bvhs, bool brute)
{
    PickHit best;
    for (size_t i = 0; i < cars.size(); i++) {
        // 방향을 정규화하지 않아야 모델 공간 t == 월드 공간 t
        glm::mat4 inv = glm::inverse(cars[i].modelMatrix());
        glm::vec3 o = glm::vec3(inv * glm::vec4(ray.origin, 1.0f));
        glm::vec3 d = glm::vec3(inv * glm::vec4(ray.dir, 0.0f));

        RayHit h;
        bool ok = brute ? bvhs[i].intersectBrute(o, d, h) : bvhs[i].intersect(o, d, h);
        if (ok && (!best.valid() || h.t < best.t)) {
            best.car = (int)i;
            best.part = h.part;
            best.tri = h.tri;
            best.t = h.t;
            best.u = h.u;
            best.v = h.v;
        }
    }
    return best;
}
