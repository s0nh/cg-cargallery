#include "PbrMaterial.h"

void PbrMaterial::apply(GLuint program) const
{
    glUniform1i(glGetUniformLocation(program, "usePBR"), 1);
    glUniform1f(glGetUniformLocation(program, "metallic"), metallic);
    glUniform1f(glGetUniformLocation(program, "roughness"), roughness);
    glUniform1f(glGetUniformLocation(program, "transparency"), transparency);
}

void PbrMaterial::disable(GLuint program)
{
    glUniform1i(glGetUniformLocation(program, "usePBR"), 0);
}
