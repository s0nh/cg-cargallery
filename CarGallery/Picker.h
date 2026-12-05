// Author: 왕민 (ray picking)
#pragma once

#include "Bvh.h"
#include "Car.h"
#include <vector>

struct Ray
{
    glm::vec3 origin, dir;
};

struct PickHit
{
    int car = -1;
    int part = -1;
    int tri = -1;
    float t = 0, u = 0, v = 0;

    bool valid() const { return car >= 0; }
};

// ndc: (-1,-1) 왼쪽 아래 ~ (1,1) 오른쪽 위
Ray screenRay(glm::vec2 ndc, const glm::mat4& proj, const glm::mat4& view);

// bvhs[i]는 cars[i]의 모델 공간 BVH. t는 월드 광선 기준이라 차끼리 비교 가능
PickHit pickCars(const Ray& ray, const std::vector<Car>& cars, const std::vector<Bvh>& bvhs, bool brute = false);
