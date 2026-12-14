#pragma once

#include <glad/glad.h>

// What a surface is made of (PBR metallic-roughness); its color stays in objectColor.
//   metallic:  0 = paint/plastic, 1 = bare metal (the reflection takes the color)
//   roughness: 0 = mirror-smooth (gloss), 1 = rough (matte)
//   transparency: 0 = opaque, 1 = see-through (glass)
class PbrMaterial
{
public:
    float metallic;
    float roughness;
    float transparency;

    PbrMaterial(float metallic = 0.9f, float roughness = 0.3f, float transparency = 0.0f)
        : metallic(metallic), roughness(roughness), transparency(transparency) {}

    // switch the shader to the PBR path with these values; disable() returns it to Phong
    void apply(GLuint program) const;
    static void disable(GLuint program);

    // finishes offered in the Customize panel
    static PbrMaterial gloss() { return PbrMaterial(0.0f, 0.15f); }
    static PbrMaterial matte() { return PbrMaterial(0.0f, 0.85f); }
    static PbrMaterial metal() { return PbrMaterial(0.9f, 0.30f); }
    static PbrMaterial chrome() { return PbrMaterial(1.0f, 0.05f); }
};
