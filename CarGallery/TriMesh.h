#pragma once

#include <glad/glad.h>
#include <glm/glm.hpp>
#include <vector>

// Triangle list (every 3 positions = 1 triangle), drawn with the same
// vPosition/vNormal attributes as Room
class TriMesh
{
public:
    std::vector<glm::vec3> positions;
    std::vector<glm::vec3> normals;
    // brushed-on paint of each vertex: rgb = color times a, a = how much it covers (see VertexPaint).
    // empty = no vPaint attribute
    std::vector<glm::vec4> paint;

    // cuts every triangle in two at the middle of its longest edge until no edge is longer than
    // maxEdge. An edge shared by two triangles is cut at the same point in both, so no gaps open.
    // call before upload
    void subdivide(float maxEdge);

    // needs a current GL context and the program whose vPosition/vNormal it feeds
    void upload(GLuint program);
    // sends paint[first .. first + count) again after it changed
    void uploadPaint(int first, int count);
    void draw() const;

private:
    GLuint vao = 0;
    GLuint buffer = 0;
};
