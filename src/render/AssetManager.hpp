#pragma once

#include "raylib.h"

namespace eyes {

/// Owns GPU textures, procedural 3D models, and the GLSL horror shader with clean RAII unloading.
class AssetManager {
public:
    ~AssetManager();

    bool LoadAll(const char* shaderVertPath, const char* shaderFragPath);
    void UnloadAll();

    const Shader& HorrorShader() const noexcept { return horrorShader_; }

    Model& CubeModel() noexcept { return cubeModel_; }
    Model& FloorModel() noexcept { return floorModel_; }
    Model& SphereModel() noexcept { return sphereModel_; }

    const Texture2D& WallTexture() const noexcept { return wallTex_; }
    const Texture2D& FloorTexture() const noexcept { return floorTex_; }
    const Texture2D& CeilingTexture() const noexcept { return ceilingTex_; }
    const Texture2D& DoorTexture() const noexcept { return doorTex_; }
    const Texture2D& ExitDoorTexture() const noexcept { return exitTex_; }
    const Texture2D& BagTexture() const noexcept { return bagTex_; }
    const Texture2D& EyeTexture() const noexcept { return eyeTex_; }
    const Texture2D& KrasueFaceTexture() const noexcept { return krasueFaceTex_; }
    const Texture2D& DarkTendrilTexture() const noexcept { return tendrilTex_; }

    int LocViewPos() const noexcept { return locViewPos_; }
    int LocFlashPos() const noexcept { return locFlashPos_; }
    int LocFlashDir() const noexcept { return locFlashDir_; }
    int LocFlashActive() const noexcept { return locFlashActive_; }
    int LocMonsterPos() const noexcept { return locMonsterPos_; }
    int LocMonsterGlow() const noexcept { return locMonsterGlow_; }
    int LocFogColor() const noexcept { return locFogColor_; }
    int LocFogDensity() const noexcept { return locFogDensity_; }
    int LocEyeVision() const noexcept { return locEyeVision_; }
    int LocAmbientLevel() const noexcept { return locAmbientLevel_; }

private:
    bool loaded_ = false;
    Shader horrorShader_{};

    Model cubeModel_{};
    Model floorModel_{};
    Model sphereModel_{};

    Texture2D wallTex_{};
    Texture2D floorTex_{};
    Texture2D ceilingTex_{};
    Texture2D doorTex_{};
    Texture2D exitTex_{};
    Texture2D bagTex_{};
    Texture2D eyeTex_{};
    Texture2D krasueFaceTex_{};
    Texture2D tendrilTex_{};

    int locViewPos_ = -1;
    int locFlashPos_ = -1;
    int locFlashDir_ = -1;
    int locFlashActive_ = -1;
    int locMonsterPos_ = -1;
    int locMonsterGlow_ = -1;
    int locFogColor_ = -1;
    int locFogDensity_ = -1;
    int locEyeVision_ = -1;
    int locAmbientLevel_ = -1;

    Texture2D LoadOrGenerateWallTexture();
    Texture2D LoadOrGenerateFloorTexture();
    Texture2D LoadOrGenerateCeilingTexture();
    Texture2D LoadOrGenerateDoorTexture();
    Texture2D LoadOrGenerateExitTexture();
    Texture2D LoadOrGenerateBagTexture();
    Texture2D LoadOrGenerateEyeTexture();
    Texture2D LoadOrGenerateKrasueFaceTexture();
    Texture2D GenerateSolidTexture(Color color);
};

} // namespace eyes

