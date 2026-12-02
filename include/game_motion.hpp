#pragma once

#include "object.hpp"

#include <optional>

struct PlayerJump {
    void start(double now);
    double height(double now) const;

private:
    std::optional<double> startedAt;
};

namespace motion {

double cactusX(double initialX, double elapsedSeconds);
double cactusAngle(double elapsedSeconds);
PointLight sunlightAt(double elapsedSeconds, double sunRadius);

}
