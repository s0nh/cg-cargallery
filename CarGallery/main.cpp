#include <glad/glad.h>
#include <GLFW/glfw3.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>
#include "InitShader.h"
#include "imgui.h"
#include "imgui_impl_glfw.h"
#include "imgui_impl_opengl3.h"
#include <algorithm>
#include <chrono>
#include <cmath>
#include <iostream>
#include <vector>
#include "Camera.h"
#include "Room.h"
#include "Pedestal.h"
#include "Car.h"
#include "CustomizePanel.h"
#include "Lighting.h"
#include "ShadowMaps.h"
#include "EnvMap.h"
#include "Bvh.h"
#include "Picker.h"
#include "VertexPaint.h"
#include "DriverSeat.h"

using Clock = std::chrono::high_resolution_clock;
static double msSince(Clock::time_point t) { return std::chrono::duration<double, std::milli>(Clock::now() - t).count(); }

const unsigned int SCR_WIDTH = 1280;
const unsigned int SCR_HEIGHT = 720;
int fbWidth = SCR_WIDTH, fbHeight = SCR_HEIGHT;  // current framebuffer size, for the projection aspect

void framebuffer_size_callback(GLFWwindow* window, int width, int height);
void mouse_callback(GLFWwindow* window, double xpos, double ypos);
void key_callback(GLFWwindow* window, int key, int scancode, int action, int mods);
void processInput(GLFWwindow* window, float dt);

Camera camera(glm::vec3(0.0f, 1.7f, 10.0f));  // 1.7 = eye height; near the open front of the hall, looking at the bays

// mouse state: the first event only records the position, otherwise the view jumps
bool firstMouse = true;
float lastX = SCR_WIDTH / 2.0f, lastY = SCR_HEIGHT / 2.0f;

// Tab toggles UI mode: the cursor is freed so ImGui can be clicked, and the view stops turning
bool uiMode = false;

// E gets into / out of the nearest car; the key callback only records the press
bool seatKeyPressed = false;

// the walker's size on the floor plan for collision: a circle this wide around the camera
const float BODY_RADIUS = 0.3f;

int main()
{
    glfwInit();
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

    GLFWwindow* window = glfwCreateWindow(SCR_WIDTH, SCR_HEIGHT, "CarGallery", NULL, NULL);
    if (window == NULL) {
        std::cout << "Failed to create GLFW window" << std::endl;
        glfwTerminate();
        return -1;
    }
    glfwMakeContextCurrent(window);
    if (!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress)) {
        std::cout << "Failed to initialize GLAD" << std::endl;
        return -1;
    }

    // register our callbacks BEFORE ImGui init: ImGui chains to callbacks that already exist
    glfwSetFramebufferSizeCallback(window, framebuffer_size_callback);
    glfwSetCursorPosCallback(window, mouse_callback);
    glfwSetKeyCallback(window, key_callback);
    glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_DISABLED);

    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGui_ImplGlfw_InitForOpenGL(window, true);
    ImGui_ImplOpenGL3_Init("#version 330");

    GLuint program = InitShader("vshader.glsl", "fshader.glsl");
    GLint viewLoc = glGetUniformLocation(program, "view");
    GLint projLoc = glGetUniformLocation(program, "projection");

    // round hall: 14 m radius, 6 m to the flat ceiling.
    // 5 bays 54 degrees apart around the back half (-90 = straight back); the front (+z) stays open
    // as the entrance side. Listed left to right as seen from the entrance.
    Room room(14.0f, 6.0f, { 162.0f, -144.0f, -90.0f, -36.0f, 18.0f }, program);

    // one pedestal per bay (radius 3 m, 30 cm high), in the middle of the bay's round end
    std::vector<Pedestal> pedestals;
    for (const Bay& bay : room.bays())
        pedestals.emplace_back(bay.center, 3.0f, 0.3f, program);

    // each car faces the hall center, then turns 30 degrees more so the visitor sees front and side.
    // a turn of y degrees points the car's front (+z) at (sin y, 0, cos y)
    std::vector<float> carYaw;
    for (const Bay& bay : room.bays())
        carYaw.push_back(glm::degrees(atan2(bay.inward.x, bay.inward.z)) + 30.0f);

    // arguments: name, OBJ file (made by tools/gltf2obj.py), paint material name, where to stand,
    // turn in degrees, real length (m)
    std::vector<Car> cars;
    cars.emplace_back("Lamborghini Countach", "assets/cars/countach.obj", "lLamborghini_CountachLPI8004_2022Paint_Material1", pedestals[0].top(), carYaw[0], 4.9f, program);
    cars.emplace_back("Tesla Roadster", "assets/cars/roadster.obj", "car_main_paint", pedestals[1].top(), carYaw[1], 4.6f, program);
    cars.emplace_back("Mercedes-Benz S65", "assets/cars/s65.obj", "sw222_paint", pedestals[2].top(), carYaw[2], 5.1f, program);
    cars.emplace_back("Jeep Gladiator", "assets/cars/gladiator.obj", "Jeep_GladiatorRewardRecycled_2019Paint_Material", pedestals[3].top(), carYaw[3], 5.5f, program);
    cars.emplace_back("Kia Optima K5", "assets/cars/optima.obj", "insta_ua1k.006", pedestals[4].top(), carYaw[4], 4.9f, program);
    // the Optima's material names say nothing; these come from its original glTF materials
    cars[4].setKind("insta_ua1k.007", Glass);      // windows
    cars[4].setKind("insta_ua1k.008", LampCover);  // headlamp covers
    cars[4].setKind("insta_ua1k", RedLens);        // tail lamps
    cars[4].setKind("insta_ua1k.004", Metal);      // chrome trim

    // starting paint, left to right in rainbow order; the Customize panel can change each one
    const glm::vec3 rainbow[5] = {
        glm::vec3(0.85f, 0.10f, 0.10f),  // red
        glm::vec3(0.95f, 0.45f, 0.05f),  // orange
        glm::vec3(0.95f, 0.80f, 0.10f),  // yellow
        glm::vec3(0.15f, 0.60f, 0.20f),  // green
        glm::vec3(0.10f, 0.30f, 0.90f),  // blue
    };
    for (int i = 0; i < 5; i++)
        cars[i].config.bodyColor = rainbow[i];
    CustomizePanel customizePanel;
    DriverSeat driverSeat;

    glEnable(GL_DEPTH_TEST);
    glEnable(GL_CULL_FACE);  // a room face with the wrong winding disappears, so mistakes are visible

    // 천장 가운데 점광원 1개 + 베이마다 차를 비추는 스포트라이트
    std::vector<Light> lights;
    Light centerLight;
    centerLight.position = glm::vec3(0.0f, 5.5f, 0.0f);
    centerLight.color = glm::vec3(0.8f, 0.8f, 0.85f);
    lights.push_back(centerLight);
    for (const Bay& bay : room.bays()) {
        Light s;
        s.position = bay.center + bay.inward * 2.5f + glm::vec3(0.0f, 5.6f, 0.0f);
        s.direction = glm::normalize(bay.center + glm::vec3(0.0f, 0.8f, 0.0f) - s.position);
        s.color = glm::vec3(1.5f, 1.4f, 1.25f);
        s.cosInner = cos(glm::radians(24.0f));
        s.cosOuter = cos(glm::radians(36.0f));
        lights.push_back(s);
    }

    std::vector<Bvh> bvhs(cars.size());
    for (size_t i = 0; i < cars.size(); i++) {
        auto t0 = Clock::now();
        bvhs[i].build(cars[i].parts());
        std::cout << cars[i].name << " BVH: " << bvhs[i].triCount() << " tris, " << bvhs[i].nodeCount()
                  << " nodes, " << msSince(t0) << " ms" << std::endl;
    }

    std::vector<VertexPaint> paints(cars.size());
    for (size_t i = 0; i < cars.size(); i++)
        paints[i].init(cars[i].parts(), bvhs[i]);

    GLuint depthProgram = InitShader("shadow_v.glsl", "shadow_f.glsl");
    glUseProgram(program);
    glUniform1i(glGetUniformLocation(program, "marbleTex"), 0);
    glUniform1i(glGetUniformLocation(program, "shadowMaps"), 1);
    glUniform1i(glGetUniformLocation(program, "envMap"), 2);
    glUniform3f(glGetUniformLocation(program, "ambient"), 0.2f, 0.2f, 0.21f);
    GLint viewPosLoc = glGetUniformLocation(program, "viewPos");
    GLint envStrengthLoc = glGetUniformLocation(program, "envStrength");

    // 차마다 자기 큐브맵. 굽는 동안 그 차(skipCar)는 빼고 그린다
    std::vector<EnvMap> envMaps(cars.size());
    auto drawSceneSkip = [&](GLuint prog, int skipCar) {
        room.draw(prog);
        for (const Pedestal& p : pedestals) p.draw(prog);
        setMaterial(prog, 48.0f, 0.6f, 0.0f);
        for (size_t i = 0; i < cars.size(); i++) {
            if ((int)i == skipCar) continue;
            envMaps[i].bind(2);
            cars[i].draw(prog);
        }
    };
    auto drawScene = [&](GLuint prog) { drawSceneSkip(prog, -1); };
    auto setCamera = [&](const glm::mat4& view, const glm::mat4& proj, glm::vec3 eye) {
        glUniformMatrix4fv(viewLoc, 1, GL_FALSE, glm::value_ptr(view));
        glUniformMatrix4fv(projLoc, 1, GL_FALSE, glm::value_ptr(proj));
        glUniform3fv(viewPosLoc, 1, glm::value_ptr(eye));
    };

    // 차와 스포트라이트는 움직이지 않으므로 그림자 맵과 큐브맵은 한 번만 굽는다
    auto bakeStart = Clock::now();
    ShadowMaps shadows;
    shadows.bake(lights, 2048, depthProgram, drawScene);
    glUseProgram(program);
    shadows.bind(1);
    uploadLights(program, lights, shadows.lightSpace);

    glUniform1f(envStrengthLoc, 0.0f);  // 굽는 동안 자기 자신을 샘플링하지 않게
    for (size_t i = 0; i < cars.size(); i++) {
        const glm::vec3 envCenter = pedestals[i].top() + glm::vec3(0.0f, 0.7f, 0.0f);
        envMaps[i].bake(envCenter, 256, [&](const glm::mat4& view, const glm::mat4& proj) {
            setCamera(view, proj, envCenter);
            drawSceneSkip(program, (int)i);
        });
    }
    glUniform1f(envStrengthLoc, 1.0f);
    std::cout << "shadow + env bake: " << msSince(bakeStart) << " ms" << std::endl;

    // 클릭 피킹 / 데칼 상태
    PickHit lastPick;
    double pickMs = 0, bruteMs = 0;
    BvhTestResult bvhTest;
    bool mouseWasDown = false;
    bool paintMode = false, eraser = false;
    glm::vec3 decalColor(1.0f, 1.0f, 1.0f);
    float brushSize = 0.08f;
    struct { bool active = false; int car; glm::vec3 pos; } stroke;

    float lastFrame = 0.0f;
    while (!glfwWindowShouldClose(window)) {
        float now = (float)glfwGetTime();
        float dt = now - lastFrame;
        lastFrame = now;

        glfwPollEvents();
        processInput(window, dt);

        // collision after moving: out of the stands (and so the cars on them), then back inside the walls
        for (const Pedestal& p : pedestals)
            camera.position = p.pushOut(camera.position, BODY_RADIUS);
        camera.position = room.collide(camera.position, BODY_RADIUS);

        if (seatKeyPressed) driverSeat.toggle(camera, cars);
        seatKeyPressed = false;
        driverSeat.hold(camera, cars);

        glm::mat4 projMat = glm::perspective(glm::radians(60.0f), (float)fbWidth / fbHeight, 0.1f, 100.0f);
        glm::mat4 viewMat = camera.getViewMatrix();

        // 왼쪽 클릭: Tab 모드면 커서 위치, 아니면 화면 가운데 조준점으로 광선을 쏜다
        bool mouseDown = glfwGetMouseButton(window, GLFW_MOUSE_BUTTON_LEFT) == GLFW_PRESS
                      && !(uiMode && ImGui::GetIO().WantCaptureMouse);
        if (mouseDown) {
            glm::vec2 ndc(0.0f);
            if (uiMode) {
                double mx, my;
                int ww, wh;
                glfwGetCursorPos(window, &mx, &my);
                glfwGetWindowSize(window, &ww, &wh);
                ndc = glm::vec2(2.0 * mx / ww - 1.0, 1.0 - 2.0 * my / wh);
            }
            Ray ray = screenRay(ndc, projMat, viewMat);
            auto t0 = Clock::now();
            PickHit hit = pickCars(ray, cars, bvhs);
            if (!mouseWasDown) {
                pickMs = msSince(t0);
                auto t1 = Clock::now();
                pickCars(ray, cars, bvhs, true);
                bruteMs = msSince(t1);
                lastPick = hit;
                if (hit.valid()) customizePanel.select(hit.car);
            }

            if (paintMode && hit.valid()) {
                const Car& car = cars[hit.car];
                const ObjPart& part = car.parts()[hit.part];
                if (car.isPaint(part.material)) {
                    // 맞은 점과 붓 반지름을 차의 모델 공간으로 (붓 크기는 미터)
                    const glm::vec3* p = &part.mesh->positions[3 * hit.tri];
                    glm::vec3 pos = p[0] * (1.0f - hit.u - hit.v) + p[1] * hit.u + p[2] * hit.v;
                    float r = brushSize / car.modelScale();
                    // 드래그 중엔 이전 점과 사이를 채워 선이 되게. 멀리 건너뛰면 끊는다
                    int steps = 1;
                    if (stroke.active && stroke.car == hit.car) {
                        float gap = glm::length(pos - stroke.pos);
                        if (gap < 8.0f * r) steps = std::max(1, (int)std::ceil(gap / (0.3f * r)));
                    }
                    for (int k = 1; k <= steps; k++) {
                        glm::vec3 center = steps > 1 ? glm::mix(stroke.pos, pos, (float)k / steps) : pos;
                        paints[hit.car].stamp(center, r, decalColor, eraser);
                    }
                    stroke.active = true;
                    stroke.car = hit.car;
                    stroke.pos = pos;
                }
            }
        }
        else
            stroke.active = false;
        mouseWasDown = mouseDown;
        for (VertexPaint& paint : paints) paint.flush();

        ImGui_ImplOpenGL3_NewFrame();
        ImGui_ImplGlfw_NewFrame();
        ImGui::NewFrame();
        ImGui::Begin("Camera");
        ImGui::Text("pos   %.2f %.2f %.2f", camera.position.x, camera.position.y, camera.position.z);
        ImGui::Text("yaw   %.1f", camera.yaw);
        ImGui::Text("pitch %.1f", camera.pitch);
        ImGui::Separator();
        ImGui::DragFloat3("Center light", glm::value_ptr(lights[0].position), 0.05f);
        ImGui::ColorEdit3("Light color", glm::value_ptr(lights[0].color), ImGuiColorEditFlags_Float | ImGuiColorEditFlags_HDR);
        ImGui::End();
        customizePanel.draw(cars);

        ImGui::SetNextWindowPos(ImVec2(ImGui::GetIO().DisplaySize.x - 430.0f, 10.0f), ImGuiCond_FirstUseEver);
        ImGui::Begin("Pick & Paint", nullptr, ImGuiWindowFlags_AlwaysAutoResize);
        if (lastPick.valid()) {
            const Car& car = cars[lastPick.car];
            const ObjPart& part = car.parts()[lastPick.part];
            ImGui::Text("car   %s", car.name.c_str());
            ImGui::Text("part  %s", part.material.c_str());
            ImGui::Text("tri   %d   t %.3f", lastPick.tri, lastPick.t);
        }
        else
            ImGui::Text("click a car");
        ImGui::Text("click: BVH %.3f ms / brute force %.2f ms", pickMs, bruteMs);
        if (ImGui::Button("BVH test: 1000 random rays (selected car, ~10 s)"))
            bvhTest = bvhs[customizePanel.selected()].selfTest(1000);
        if (bvhTest.rays > 0)
            ImGui::Text("hits %d, mismatches %d | BVH %.2f ms, brute %.1f ms",
                        bvhTest.hits, bvhTest.mismatches, bvhTest.bvhMs, bvhTest.bruteMs);
        ImGui::Separator();
        ImGui::Checkbox("Paint mode", &paintMode);
        ImGui::SameLine();
        ImGui::Checkbox("Eraser", &eraser);
        ImGui::ColorEdit3("Decal color", glm::value_ptr(decalColor));
        ImGui::SliderFloat("Brush (m)", &brushSize, 0.02f, 0.5f);
        if (ImGui::Button("Clear decal (selected car)"))
            paints[customizePanel.selected()].clear();
        ImGui::End();

        if (!uiMode) {
            ImVec2 c(ImGui::GetIO().DisplaySize.x * 0.5f, ImGui::GetIO().DisplaySize.y * 0.5f);
            ImGui::GetForegroundDrawList()->AddCircleFilled(c, 3.0f, IM_COL32(255, 255, 255, 200));
        }
        ImGui::Render();

        glClearColor(0.1f, 0.1f, 0.12f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        glUseProgram(program);
        uploadLights(program, lights, shadows.lightSpace);
        setCamera(viewMat, projMat, camera.position);
        drawScene(program);

        ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
        glfwSwapBuffers(window);
    }

    ImGui_ImplOpenGL3_Shutdown();
    ImGui_ImplGlfw_Shutdown();
    ImGui::DestroyContext();
    glfwTerminate();
    return 0;
}

// held keys are polled every frame (a key callback only fires on press/repeat, so movement would stutter)
void processInput(GLFWwindow* window, float dt)
{
    if (glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS)
        glfwSetWindowShouldClose(window, true);

    float forward = 0.0f, right = 0.0f;
    if (glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS) forward += 1.0f;
    if (glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS) forward -= 1.0f;
    if (glfwGetKey(window, GLFW_KEY_D) == GLFW_PRESS) right += 1.0f;
    if (glfwGetKey(window, GLFW_KEY_A) == GLFW_PRESS) right -= 1.0f;
    bool sprint = glfwGetKey(window, GLFW_KEY_LEFT_SHIFT) == GLFW_PRESS;
    camera.move(forward, right, sprint ? dt * 2.0f : dt);
}

void key_callback(GLFWwindow* window, int key, int scancode, int action, int mods)
{
    if (key == GLFW_KEY_TAB && action == GLFW_PRESS) {
        uiMode = !uiMode;
        glfwSetInputMode(window, GLFW_CURSOR, uiMode ? GLFW_CURSOR_NORMAL : GLFW_CURSOR_DISABLED);
        firstMouse = true;  // the cursor jumps when the mode changes; don't turn that jump into a rotation
    }
    if (key == GLFW_KEY_E && action == GLFW_PRESS) seatKeyPressed = true;
}

void mouse_callback(GLFWwindow* window, double xpos, double ypos)
{
    if (uiMode) return;
    if (firstMouse) {
        lastX = (float)xpos;
        lastY = (float)ypos;
        firstMouse = false;
    }
    float dx = (float)xpos - lastX;
    float dy = lastY - (float)ypos;  // screen y grows downward, so flip it
    lastX = (float)xpos;
    lastY = (float)ypos;
    camera.rotate(dx, dy);
}

void framebuffer_size_callback(GLFWwindow* window, int width, int height)
{
    glViewport(0, 0, width, height);
    // minimizing gives 0x0; keep the old size so the aspect ratio never divides by zero
    if (width > 0 && height > 0) {
        fbWidth = width;
        fbHeight = height;
    }
}
