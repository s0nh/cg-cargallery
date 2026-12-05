// Author: 왕민
#include "Lighting.h"
#include <algorithm>
#include <string>
#include <glm/gtc/type_ptr.hpp>

void uploadLights(GLuint program, const std::vector<Light>& lights, const std::vector<glm::mat4>& lightSpace)
{
    int n = (int)std::min(lights.size(), (size_t)MAX_LIGHTS);
    glUniform1i(glGetUniformLocation(program, "numLights"), n);
    for (int i = 0; i < n; i++) {
        std::string l = "lights[" + std::to_string(i) + "].";
        glUniform3fv(glGetUniformLocation(program, (l + "position").c_str()), 1, glm::value_ptr(lights[i].position));
        glUniform3fv(glGetUniformLocation(program, (l + "color").c_str()), 1, glm::value_ptr(lights[i].color));
        glUniform3fv(glGetUniformLocation(program, (l + "direction").c_str()), 1, glm::value_ptr(lights[i].direction));
        glUniform1f(glGetUniformLocation(program, (l + "cosInner").c_str()), lights[i].cosInner);
        glUniform1f(glGetUniformLocation(program, (l + "cosOuter").c_str()), lights[i].cosOuter);
        glUniform1i(glGetUniformLocation(program, (l + "shadowLayer").c_str()), lights[i].shadowLayer);
    }
    if (!lightSpace.empty())
        glUniformMatrix4fv(glGetUniformLocation(program, "lightSpace"), (GLsizei)lightSpace.size(), GL_FALSE, glm::value_ptr(lightSpace[0]));
}

void setMaterial(GLuint program, float shininess, float specular, float reflectivity)
{
    glUniform1f(glGetUniformLocation(program, "shininess"), shininess);
    glUniform1f(glGetUniformLocation(program, "specularStrength"), specular);
    glUniform1f(glGetUniformLocation(program, "reflectivity"), reflectivity);
}
