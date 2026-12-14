#pragma once

#include "ObjLoader.h"
#include "PbrMaterial.h"
#include <glm/glm.hpp>
#include <map>
#include <string>

// What a part is, decided from its OBJ material name. Each kind has a fixed look (Car.cpp);
// only the paint is the user's choice.
enum PartKind { Paint, Glass, LampCover, RedLens, Metal, Carbon, Tire, Lamp, Interior, Trim, PartKindCount };

// What the user can change (more fields later: wheel color, spoke count, ...)
struct CarConfig
{
    glm::vec3 bodyColor = glm::vec3(0.8f, 0.1f, 0.1f);
    PbrMaterial finish = PbrMaterial::metal();  // of the body paint
    // one-way windows: opaque from outside, still see-through for a player sitting inside
    bool privacyGlass = false;
};

// One car model standing on a spot in the hall.
// The OBJ gives only the shape; every color is decided here, by what each part is.
class Car
{
public:
    std::string name;
    CarConfig config;
    bool viewerInside = false;  // set by DriverSeat while the player sits in this car

    // paintMaterial: name of the OBJ material ("usemtl") that is the body paint
    // yawDegrees: turn around the vertical axis (0 = front faces +z)
    // length: real length of the car in meters; the model is scaled to it
    Car(const std::string& name, const std::string& objPath, const std::string& paintMaterial,
        glm::vec3 standOn, float yawDegrees, float length, GLuint program);

    bool loaded() const { return !obj.parts.empty(); }
    // for models whose material names say nothing: state what a material is
    void setKind(const std::string& material, PartKind kind) { namedKinds[material] = kind; }
    void draw(GLuint program) const;

    const std::vector<ObjPart>& parts() const { return obj.parts; }
    const glm::mat4& modelMatrix() const { return model; }
    float modelScale() const { return scale; }  // meters per model unit
    bool isPaint(const std::string& material) const { return material == paintMaterial; }

    // world position of the driver's eyes, and the direction the car faces
    glm::vec3 driverEye() const { return glm::vec3(model * glm::vec4(seat, 1.0f)); }
    glm::vec3 front() const { return glm::normalize(glm::vec3(model[2])); }

private:
    ObjLoader obj;
    std::string paintMaterial;
    glm::mat4 model = glm::mat4(1.0f);
    float scale = 1.0f;
    glm::vec3 seat = glm::vec3(0.0f);  // driver's eyes in model space
    std::map<std::string, PartKind> namedKinds;  // from setKind; checked before the name rules

    PartKind kindOf(const std::string& material) const;
    glm::vec3 partColor(PartKind kind) const;
    PbrMaterial partFinish(PartKind kind) const;
    // window glass and lamp covers often share one material; give the lamp covers their own part
    void splitLampCovers();
    // opaque parts and see-through parts are drawn in separate passes
    void drawParts(GLuint program, bool transparent) const;
};
