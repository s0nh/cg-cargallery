// Author: 왕민 (shadow mapping)
#pragma once

#include "Lighting.h"
#include <functional>
#include <vector>

// 스포트라이트마다 depth 레이어 하나 (GL_TEXTURE_2D_ARRAY)
// 차와 조명이 고정이라 시작할 때 한 번만 굽는다
class ShadowMaps
{
public:
    std::vector<glm::mat4> lightSpace;

    // spot light에 shadowLayer를 채워 넣는다. drawScene(depthProgram)은 model만 설정하고 그리면 됨
    void bake(std::vector<Light>& lights, int size, GLuint depthProgram, const std::function<void(GLuint)>& drawScene);
    void bind(int unit) const;

private:
    GLuint tex = 0;
};
