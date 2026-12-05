// Author: 왕민
#include "DecalMask.h"
#include <algorithm>
#include <cmath>

void DecalMask::init()
{
    pixels.assign(SIZE * SIZE * 4, 0);
    glGenTextures(1, &tex);
    glBindTexture(GL_TEXTURE_2D, tex);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, SIZE, SIZE, 0, GL_RGBA, GL_UNSIGNED_BYTE, pixels.data());
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
}

void DecalMask::stamp(glm::vec2 uv, float uvRadius, glm::vec3 color, bool erase)
{
    glm::vec2 c = (uv - glm::floor(uv)) * (float)SIZE;
    float r = std::max(uvRadius * SIZE, 1.0f);
    int x0 = std::max(0, (int)(c.x - r)), x1 = std::min(SIZE - 1, (int)(c.x + r));
    int y0 = std::max(0, (int)(c.y - r)), y1 = std::min(SIZE - 1, (int)(c.y + r));
    if (x0 > x1 || y0 > y1) return;

    for (int y = y0; y <= y1; y++)
        for (int x = x0; x <= x1; x++) {
            float d = glm::length(glm::vec2(x + 0.5f, y + 0.5f) - c) / r;
            float a = 1.0f - glm::smoothstep(0.6f, 1.0f, d);
            if (a <= 0.0f) continue;

            unsigned char* p = &pixels[(y * SIZE + x) * 4];
            float oldA = p[3] / 255.0f;
            if (erase) {
                p[3] = (unsigned char)(oldA * (1.0f - a) * 255.0f + 0.5f);
                continue;
            }
            float newA = a + oldA * (1.0f - a);
            for (int k = 0; k < 3; k++) {
                float rgb = (color[k] * a + p[k] / 255.0f * oldA * (1.0f - a)) / newA;
                p[k] = (unsigned char)(glm::clamp(rgb, 0.0f, 1.0f) * 255.0f + 0.5f);
            }
            p[3] = (unsigned char)(newA * 255.0f + 0.5f);
        }
    upload(x0, y0, x1, y1);
}

void DecalMask::clear()
{
    std::fill(pixels.begin(), pixels.end(), 0);
    upload(0, 0, SIZE - 1, SIZE - 1);
}

void DecalMask::upload(int x0, int y0, int x1, int y1)
{
    glBindTexture(GL_TEXTURE_2D, tex);
    glPixelStorei(GL_UNPACK_ROW_LENGTH, SIZE);
    glTexSubImage2D(GL_TEXTURE_2D, 0, x0, y0, x1 - x0 + 1, y1 - y0 + 1, GL_RGBA, GL_UNSIGNED_BYTE,
                    &pixels[(y0 * SIZE + x0) * 4]);
    glPixelStorei(GL_UNPACK_ROW_LENGTH, 0);
}

void DecalMask::bind(int unit) const
{
    glActiveTexture(GL_TEXTURE0 + unit);
    glBindTexture(GL_TEXTURE_2D, tex);
    glActiveTexture(GL_TEXTURE0);
}

glm::vec2 hitUV(const TriMesh& mesh, int tri, float u, float v)
{
    const glm::vec2* t = &mesh.uvs[3 * tri];
    return t[0] * (1.0f - u - v) + t[1] * u + t[2] * v;
}

float uvRadius(const TriMesh& mesh, int tri, const glm::mat4& model, float worldRadius)
{
    const glm::vec3* p = &mesh.positions[3 * tri];
    const glm::vec2* t = &mesh.uvs[3 * tri];
    glm::vec3 a = glm::vec3(model * glm::vec4(p[0], 1)), b = glm::vec3(model * glm::vec4(p[1], 1)), c = glm::vec3(model * glm::vec4(p[2], 1));
    float worldArea = glm::length(glm::cross(b - a, c - a));
    glm::vec2 e1 = t[1] - t[0], e2 = t[2] - t[0];
    float uvArea = std::fabs(e1.x * e2.y - e1.y * e2.x);
    if (worldArea <= 0.0f || uvArea <= 0.0f) return 0.0f;
    return worldRadius * std::sqrt(uvArea / worldArea);
}
