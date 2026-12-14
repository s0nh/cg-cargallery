#pragma once

#include "Camera.h"
#include "Car.h"
#include <vector>

// Puts the player in the driver's seat of a nearby car and back out again
class DriverSeat
{
public:
    bool occupied() const { return car >= 0; }

    // get into the nearest car within reach, or get out if already seated
    void toggle(Camera& camera, std::vector<Car>& cars);
    // call every frame after movement: a seated player can look around but not walk
    void hold(Camera& camera, const std::vector<Car>& cars) const;

private:
    int car = -1;
    glm::vec3 standingAt = glm::vec3(0.0f);  // where to put the player back
};
