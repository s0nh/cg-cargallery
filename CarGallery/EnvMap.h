// Author: 왕민 (environment cube map)
#pragma once

#include <glad/glad.h>
#include <glm/glm.hpp>
#include <functional>

// 홀 중앙에서 한 번 구운 큐브맵. 밉맵이 있어서 textureLod로 거친 반사도 가능
class EnvMap
{
public:
    void bake(glm::vec3 center, int size, const std::function<void(const glm::mat4& view, const glm::mat4& proj)>& drawScene);
    void bind(int unit) const;
    int maxLod() const { return levels - 1; }

private:
    GLuint tex = 0;
    int levels = 1;
};
