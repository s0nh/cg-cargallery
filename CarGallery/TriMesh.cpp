#include "TriMesh.h"

#define BUFFER_OFFSET(x)  ((const void*) (x))

void TriMesh::subdivide(float maxEdge)
{
    struct Tri { glm::vec3 p[3], n[3]; };
    std::vector<glm::vec3> oldPositions, oldNormals;
    oldPositions.swap(positions);
    oldNormals.swap(normals);

    std::vector<Tri> stack;
    for (size_t t = 0; t + 2 < oldPositions.size(); t += 3) {
        Tri first;
        for (int k = 0; k < 3; k++) {
            first.p[k] = oldPositions[t + k];
            first.n[k] = oldNormals[t + k];
        }
        stack.push_back(first);
        while (!stack.empty()) {
            Tri tri = stack.back();
            stack.pop_back();

            // longest edge: from corner a to corner b
            int a = 0;
            float longest = 0.0f;
            for (int k = 0; k < 3; k++) {
                glm::vec3 e = tri.p[(k + 1) % 3] - tri.p[k];
                float len2 = glm::dot(e, e);
                if (len2 > longest) { longest = len2; a = k; }
            }
            if (!(longest > maxEdge * maxEdge)) {
                for (int k = 0; k < 3; k++) {
                    positions.push_back(tri.p[k]);
                    normals.push_back(tri.n[k]);
                }
                continue;
            }

            int b = (a + 1) % 3, c = (a + 2) % 3;
            glm::vec3 midP = (tri.p[a] + tri.p[b]) * 0.5f;
            glm::vec3 midN = tri.n[a] + tri.n[b];
            float len = glm::length(midN);
            midN = len > 0.0f ? midN / len : tri.n[a];
            // (a, mid, c) and (mid, b, c) keep the winding of (a, b, c)
            stack.push_back({ { tri.p[a], midP, tri.p[c] }, { tri.n[a], midN, tri.n[c] } });
            stack.push_back({ { midP, tri.p[b], tri.p[c] }, { midN, tri.n[b], tri.n[c] } });
        }
    }
}

void TriMesh::upload(GLuint program)
{
    size_t posBytes = positions.size() * sizeof(glm::vec3);
    size_t normBytes = normals.size() * sizeof(glm::vec3);
    size_t paintBytes = paint.size() * sizeof(glm::vec4);

    glGenVertexArrays(1, &vao);
    glBindVertexArray(vao);

    glGenBuffers(1, &buffer);
    glBindBuffer(GL_ARRAY_BUFFER, buffer);
    glBufferData(GL_ARRAY_BUFFER, posBytes + normBytes + paintBytes, NULL, paintBytes > 0 ? GL_DYNAMIC_DRAW : GL_STATIC_DRAW);
    glBufferSubData(GL_ARRAY_BUFFER, 0, posBytes, positions.data());
    glBufferSubData(GL_ARRAY_BUFFER, posBytes, normBytes, normals.data());
    if (paintBytes > 0) {
        glBufferSubData(GL_ARRAY_BUFFER, posBytes + normBytes, paintBytes, paint.data());
        GLuint vPaint = glGetAttribLocation(program, "vPaint");
        glEnableVertexAttribArray(vPaint);
        glVertexAttribPointer(vPaint, 4, GL_FLOAT, GL_FALSE, 0, BUFFER_OFFSET(posBytes + normBytes));
    }

    // 3 floats per position; the shader's vec4 vPosition gets w = 1 automatically
    GLuint vPos = glGetAttribLocation(program, "vPosition");
    glEnableVertexAttribArray(vPos);
    glVertexAttribPointer(vPos, 3, GL_FLOAT, GL_FALSE, 0, BUFFER_OFFSET(0));

    GLuint vNorm = glGetAttribLocation(program, "vNormal");
    glEnableVertexAttribArray(vNorm);
    glVertexAttribPointer(vNorm, 3, GL_FLOAT, GL_FALSE, 0, BUFFER_OFFSET(posBytes));

    glBindVertexArray(0);
}

void TriMesh::uploadPaint(int first, int count)
{
    size_t start = (positions.size() + normals.size()) * sizeof(glm::vec3);
    glBindBuffer(GL_ARRAY_BUFFER, buffer);
    glBufferSubData(GL_ARRAY_BUFFER, start + first * sizeof(glm::vec4), count * sizeof(glm::vec4), &paint[first]);
}

void TriMesh::draw() const
{
    glBindVertexArray(vao);
    glDrawArrays(GL_TRIANGLES, 0, (GLsizei)positions.size());
    glBindVertexArray(0);
}
