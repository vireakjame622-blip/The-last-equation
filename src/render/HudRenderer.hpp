#pragma once

#include "core/LevelManager.hpp"
#include "raylib.h"

namespace tle {

/// Renders the horror HUD: Stage & Question banner, Door A/B/C labels, Stamina, Flashlight, and Jumpscare overlay.
class HudRenderer {
public:
    void DrawPlayingHud(const LevelManager& level, const Camera3D& cam, float timeSec) const;

private:
    void DrawDoorLabels(const LevelManager& level, const Camera3D& cam) const;
};

} // namespace tle
