#pragma once

#include "core/GameSimulation.hpp"
#include "raylib.h"

namespace eyes {

/// Draws gameplay HUD: loot counters, stamina, interaction prompts, Eye-Vision frame, RUN! warning, and minimap.
class HudRenderer {
public:
    void DrawPlayingHud(const GameSimulation& sim, const Camera3D& playerCam, bool showMinimap, float timeSec) const;
    void DrawJumpscareOverlay(float progress) const;

private:
    void DrawMinimap(const GameSimulation& sim, int screenW) const;
    void DrawStageDoorMarkers(const GameSimulation& sim, const Camera3D& playerCam) const;
};

} // namespace eyes

