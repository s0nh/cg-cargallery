#include "Car.h"
#include <algorithm>
#include <cctype>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>

// longest edge of a body paint triangle, in meters: how fine a brush stroke can be
static const float PAINT_EDGE = 0.02f;

Car::Car(const std::string& name, const std::string& objPath, const std::string& paintMaterial,
         glm::vec3 standOn, float yawDegrees, float length, GLuint program)
    : name(name), paintMaterial(paintMaterial)
{
    if (!obj.load(objPath)) return;
    splitLampCovers();

    // downloaded models come in any unit and origin: scale the longer side (x or z) to `length`
    // meters, and put the bottom center of the bounding box on standOn.
    // read right to left: center at origin -> scale -> turn -> move onto the stand
    glm::vec3 size = obj.bboxMax - obj.bboxMin;
    glm::vec3 bottomCenter((obj.bboxMin.x + obj.bboxMax.x) / 2, obj.bboxMin.y, (obj.bboxMin.z + obj.bboxMax.z) / 2);
    scale = length / glm::max(size.x, size.z);
    model = glm::translate(glm::mat4(1.0f), standOn)
          * glm::rotate(glm::mat4(1.0f), glm::radians(yawDegrees), glm::vec3(0, 1, 0))
          * glm::scale(glm::mat4(1.0f), glm::vec3(scale))
          * glm::translate(glm::mat4(1.0f), -bottomCenter);

    // no seat in the file, so guess from the bounding box: left of center (+x when the front
    // faces +z), 3/4 of the way up, in the middle of the length
    seat = bottomCenter + glm::vec3(0.2f * size.x, 0.75f * size.y, 0.0f);

    for (ObjPart& part : obj.parts) {
        // brushed-on paint is kept per vertex (VertexPaint), so the body needs a vertex every few cm
        if (isPaint(part.material)) {
            part.mesh->subdivide(PAINT_EDGE / scale);
            part.mesh->paint.assign(part.mesh->positions.size(), glm::vec4(0.0f));
        }
        if (!part.mesh->positions.empty()) part.mesh->upload(program);
    }
}

// the look of each kind: color, then finish (metallic, roughness, transparency)
struct PartLook
{
    glm::vec3 color;
    PbrMaterial finish;
};
static const PartLook LOOKS[PartKindCount] = {
    { glm::vec3(0.0f), PbrMaterial() },                                         // Paint: from CarConfig instead
    { glm::vec3(0.10f, 0.12f, 0.15f), PbrMaterial(0.0f, 0.05f, 0.7f) },         // Glass: tinted
    { glm::vec3(0.85f, 0.87f, 0.90f), PbrMaterial(0.0f, 0.05f, 0.85f) },        // LampCover: clear
    { glm::vec3(0.60f, 0.02f, 0.02f), PbrMaterial(0.0f, 0.10f, 0.3f) },         // RedLens: tail lamps
    { glm::vec3(0.70f, 0.70f, 0.72f), PbrMaterial(1.0f, 0.20f) },               // Metal
    { glm::vec3(0.06f), PbrMaterial(0.0f, 0.25f) },                             // Carbon: dark and glossy
    { glm::vec3(0.05f), PbrMaterial(0.0f, 0.90f) },                             // Tire
    { glm::vec3(0.95f, 0.95f, 0.90f), PbrMaterial(0.0f, 0.10f) },               // Lamp
    { glm::vec3(0.12f), PbrMaterial(0.0f, 0.85f) },                             // Interior: leather, fabric
    { glm::vec3(0.15f), PbrMaterial(0.0f, 0.60f) },                             // Trim: dark plastic
};

// the material name only tells what a part is
PartKind Car::kindOf(const std::string& material) const
{
    if (material == paintMaterial) return Paint;
    auto named = namedKinds.find(material);
    if (named != namedKinds.end()) return named->second;

    std::string m = material;
    std::transform(m.begin(), m.end(), m.begin(), ::tolower);
    auto has = [&m](const char* word) { return m.find(word) != std::string::npos; };

    if (has("glass") || has("window")) {
        if (has("red")) return RedLens;
        bool lamp = has("light") || has("lamp") || has("orange") || has("amber");
        return lamp ? LampCover : Glass;
    }
    if (has("interior") || has("seat") || has("leather") || has("alcantara") || has("steering")) return Interior;
    if (has("tire") || has("thread") || has("sidewall")) return Tire;
    if (has("carbon")) return Carbon;
    if (has("chrome") || has("rim") || has("metal") || has("mirror") || has("brake") || has("badg") || has("logo")) return Metal;
    if (has("light")) return Lamp;
    return Trim;
}

glm::vec3 Car::partColor(PartKind kind) const
{
    return kind == Paint ? config.bodyColor : LOOKS[kind].color;
}

PbrMaterial Car::partFinish(PartKind kind) const
{
    PbrMaterial finish = kind == Paint ? config.finish : LOOKS[kind].finish;
    if (kind == Glass && config.privacyGlass && !viewerInside) finish.transparency = 0.0f;
    return finish;
}

// In every model the windows sit above 60% of the car's height and the lamps below it, so the
// glass triangles under that line move to a new part named "..._lamp".
void Car::splitLampCovers()
{
    float beltline = obj.bboxMin.y + 0.6f * (obj.bboxMax.y - obj.bboxMin.y);
    size_t count = obj.parts.size();  // parts added below are not visited
    for (size_t i = 0; i < count; i++) {
        if (kindOf(obj.parts[i].material) != Glass) continue;

        TriMesh window, lamp;
        const TriMesh& all = *obj.parts[i].mesh;
        for (size_t t = 0; t + 2 < all.positions.size(); t += 3) {
            float centerY = (all.positions[t].y + all.positions[t + 1].y + all.positions[t + 2].y) / 3.0f;
            TriMesh& side = centerY < beltline ? lamp : window;
            for (size_t k = t; k < t + 3; k++) {
                side.positions.push_back(all.positions[k]);
                side.normals.push_back(all.normals[k]);
            }
        }
        if (lamp.positions.empty()) continue;

        ObjPart lampPart;
        lampPart.material = obj.parts[i].material + "_lamp";
        lampPart.mesh.reset(new TriMesh(lamp));
        *obj.parts[i].mesh = window;
        obj.parts.push_back(std::move(lampPart));
    }
}

void Car::draw(GLuint program) const
{
    glUniformMatrix4fv(glGetUniformLocation(program, "model"), 1, GL_FALSE, glm::value_ptr(model));

    // downloaded models often have faces wound the wrong way; don't let culling punch holes in them
    glDisable(GL_CULL_FACE);
    drawParts(program, false);

    // see-through parts go last and blend over what is behind them; they don't write depth,
    // so one pane never hides another
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glDepthMask(GL_FALSE);
    drawParts(program, true);
    glDepthMask(GL_TRUE);
    glDisable(GL_BLEND);

    glUniform1i(glGetUniformLocation(program, "useDecal"), 0);
    PbrMaterial::disable(program);
    glEnable(GL_CULL_FACE);
}

void Car::drawParts(GLuint program, bool transparent) const
{
    GLint colorLoc = glGetUniformLocation(program, "objectColor");
    GLint decalLoc = glGetUniformLocation(program, "useDecal");

    for (const ObjPart& part : obj.parts) {
        if (part.mesh->positions.empty()) continue;  // e.g. the "default" part when every face has a usemtl
        PartKind kind = kindOf(part.material);
        PbrMaterial finish = partFinish(kind);
        if ((finish.transparency > 0.0f) != transparent) continue;

        glUniform3fv(colorLoc, 1, glm::value_ptr(partColor(kind)));
        glUniform1i(decalLoc, !part.mesh->paint.empty());
        finish.apply(program);
        part.mesh->draw();
    }
}
