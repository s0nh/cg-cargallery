#include "DriverSeat.h"
#include <cmath>

static const float REACH = 5.0f;  // meters from the seat; the pedestal keeps a walker about 3 m away

void DriverSeat::toggle(Camera& camera, std::vector<Car>& cars)
{
    if (occupied()) {
        cars[car].viewerInside = false;
        camera.position = standingAt;
        car = -1;
        return;
    }

    float nearest = REACH;
    for (int i = 0; i < (int)cars.size(); i++) {
        float d = glm::distance(camera.position, cars[i].driverEye());
        if (cars[i].loaded() && d < nearest) {
            nearest = d;
            car = i;
        }
    }
    if (!occupied()) return;

    cars[car].viewerInside = true;
    standingAt = camera.position;
    // look out through the windshield
    glm::vec3 front = cars[car].front();
    camera.yaw = glm::degrees(atan2(front.z, front.x));
    camera.pitch = 0.0f;
    camera.rotate(0.0f, 0.0f);
}

void DriverSeat::hold(Camera& camera, const std::vector<Car>& cars) const
{
    if (occupied()) camera.position = cars[car].driverEye();
}
