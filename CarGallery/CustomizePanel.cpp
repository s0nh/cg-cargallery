#include "CustomizePanel.h"
#include "imgui.h"
#include <glm/gtc/type_ptr.hpp>

void CustomizePanel::draw(std::vector<Car>& cars)
{
    ImGui::Begin("Customize", nullptr, ImGuiWindowFlags_AlwaysAutoResize);  // grows to fit the car list
    if (cars.empty()) {
        ImGui::End();
        return;
    }

    for (int i = 0; i < (int)cars.size(); i++)
        ImGui::RadioButton(cars[i].name.c_str(), &current, i);

    Car& car = cars[current];
    if (!car.loaded()) ImGui::Text("Car model not found");
    // edits config directly; Car::draw reads it every frame, so the change shows immediately
    ImGui::ColorEdit3("Paint", glm::value_ptr(car.config.bodyColor));

    // paint finish; presets only fill the two sliders. The other parts look after themselves
    PbrMaterial& finish = car.config.finish;
    auto preset = [&finish](const char* label, PbrMaterial p) {
        if (ImGui::Button(label)) finish = p;
        ImGui::SameLine();
    };
    preset("Gloss", PbrMaterial::gloss());
    preset("Matte", PbrMaterial::matte());
    preset("Metal", PbrMaterial::metal());
    preset("Chrome", PbrMaterial::chrome());
    ImGui::NewLine();
    ImGui::SliderFloat("Metallic", &finish.metallic, 0.0f, 1.0f);
    ImGui::SliderFloat("Roughness", &finish.roughness, 0.05f, 1.0f);

    ImGui::Separator();
    ImGui::Checkbox("Privacy glass (see out, not in)", &car.config.privacyGlass);
    ImGui::Text("E near a car: get in / out");
    ImGui::End();
}
