// Author: 왕민 (light array, material uniforms)
#pragma once

#include <glad/glad.h>
#include <glm/glm.hpp>
#include <vector>

const int MAX_LIGHTS = 8;

// cosOuter <= -1 이면 점광원
struct Light
{
    glm::vec3 position;
    glm::vec3 color;
    glm::vec3 direction = glm::vec3(0, -1, 0);
    float cosInner = -2.0f;
    float cosOuter = -2.0f;
    int shadowLayer = -1;

    bool isSpot() const { return cosOuter > -1.0f; }
};

void uploadLights(GLuint program, const std::vector<Light>& lights, const std::vector<glm::mat4>& lightSpace);
void setMaterial(GLuint program, float shininess, float specular, float reflectivity);
