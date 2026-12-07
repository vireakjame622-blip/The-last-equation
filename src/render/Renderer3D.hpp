#pragma once

#include "core/LevelManager.hpp"
#include "render/AssetManager.hpp"
#include "raylib.h"

namespace tle {

/// Renders the linear 3D haunted house, doors, lanterns, escape gate, and haunted-room ghost.
class Renderer3D {
public:
    bool Initialize(AssetManager& assets, int screenWidth, int screenHeight);
    void ResizeRenderTarget(int screenWidth, int screenHeight);
    void Shutdown();

    Camera3D BuildPlayerCamera(const LevelManager& level, float timeSec) const;
    void RenderWorld(const LevelManager& level, AssetManager& assets, float timeSec);

private:
    RenderTexture2D sceneTarget_{};
    bool hasRenderTarget_ = false;

    void UpdateShaderUniforms(const LevelManager& level, AssetManager& assets,
                              const Camera3D& cam, float timeSec) const;
    void DrawRooms(const LevelManager& level, AssetManager& assets,
                   const Camera3D& cam, float timeSec) const;
    void DrawDoors(const LevelManager& level, AssetManager& assets) const;
    void DrawEscapeGate(const LevelManager& level, AssetManager& assets, float timeSec) const;
    void DrawGhost(const Ghost& ghost, AssetManager& assets, float timeSec) const;
};

} // namespace tle
