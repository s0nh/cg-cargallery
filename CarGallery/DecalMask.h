// Author: 왕민 (decal painting)
#pragma once

#include "TriMesh.h"
#include <vector>

// 차 한 대의 데칼 마스크 (RGBA: rgb = 데칼 색, a = 덮인 정도). CPU 배열과 GPU 텍스처를 같이 유지
class DecalMask
{
public:
    static const int SIZE = 1024;

    void init();
    void stamp(glm::vec2 uv, float uvRadius, glm::vec3 color, bool erase);
    void clear();
    void bind(int unit) const;

private:
    std::vector<unsigned char> pixels;
    GLuint tex = 0;

    void upload(int x0, int y0, int x1, int y1);
};

glm::vec2 hitUV(const TriMesh& mesh, int tri, float u, float v);

// 맞은 삼각형의 (월드 면적 / UV 면적)으로 월드 반지름을 UV 반지름으로 환산
float uvRadius(const TriMesh& mesh, int tri, const glm::mat4& model, float worldRadius);
