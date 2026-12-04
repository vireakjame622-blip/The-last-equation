#pragma once

#include "core/GameSimulation.hpp"
#include "render/AssetManager.hpp"
#include "raylib.h"

namespace eyes {

/// Renders the 3D mansion, flashlight/fog shader lighting, Krasue entity, and Eye-Vision POV pass.
class Renderer3D {
public:
    ~Renderer3D();

    bool Initialize(AssetManager& assets, int screenWidth, int screenHeight);
    void Shutdown();
    void ResizeRenderTarget(int screenWidth, int screenHeight);

    /// Draws the main 3D view (or Eye-Vision POV into an offscreen target and composites it).
    void RenderWorld(const GameSimulation& sim, AssetManager& assets, float timeSec, bool isJumpscare);

    Camera3D BuildPlayerCamera(const GameSimulation& sim, float timeSec, bool isJumpscare) const;

private:
    RenderTexture2D eyeTarget_{};
    int targetWidth_ = 0;
    int targetHeight_ = 0;

    Camera3D BuildMonsterCamera(const GameSimulation& sim, float timeSec) const;

    void UpdateShaderUniforms(const GameSimulation& sim, AssetManager& assets,
                              const Camera3D& activeCam, float timeSec, bool eyeVision) const;
    void DrawSceneGeometry(const GameSimulation& sim, AssetManager& assets,
                           const Camera3D& activeCam, float timeSec, bool drawMonster) const;
    void DrawKrasue(const GameSimulation& sim, AssetManager& assets, float timeSec) const;
};

} // namespace eyes

