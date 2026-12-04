#include "render/AssetManager.hpp"

#include <string>

namespace eyes {

namespace {

Texture2D FinalizeProceduralTexture(Image img) {
    Texture2D tex = LoadTextureFromImage(img);
    UnloadImage(img);
    SetTextureFilter(tex, TEXTURE_FILTER_BILINEAR);
    SetTextureWrap(tex, TEXTURE_WRAP_REPEAT);
    return tex;
}

Texture2D TryLoadFileOrNull(const char* path) {
    if (FileExists(path)) {
        Texture2D tex = LoadTexture(path);
        if (IsTextureValid(tex)) {
            SetTextureFilter(tex, TEXTURE_FILTER_BILINEAR);
            return tex;
        }
    }
    return Texture2D{};
}

} // namespace

AssetManager::~AssetManager() {
    UnloadAll();
}

bool AssetManager::LoadAll(const char* shaderVertPath, const char* shaderFragPath) {
    UnloadAll();

    horrorShader_ = LoadShader(shaderVertPath, shaderFragPath);
    if (!IsShaderValid(horrorShader_)) {
        return false;
    }

    horrorShader_.locs[SHADER_LOC_MATRIX_MODEL] = GetShaderLocation(horrorShader_, "matModel");
    locViewPos_ = GetShaderLocation(horrorShader_, "uViewPos");
    locFlashPos_ = GetShaderLocation(horrorShader_, "uFlashPos");
    locFlashDir_ = GetShaderLocation(horrorShader_, "uFlashDir");
    locFlashActive_ = GetShaderLocation(horrorShader_, "uFlashActive");
    locMonsterPos_ = GetShaderLocation(horrorShader_, "uMonsterPos");
    locMonsterGlow_ = GetShaderLocation(horrorShader_, "uMonsterGlow");
    locFogColor_ = GetShaderLocation(horrorShader_, "uFogColor");
    locFogDensity_ = GetShaderLocation(horrorShader_, "uFogDensity");
    locEyeVision_ = GetShaderLocation(horrorShader_, "uEyeVision");
    locAmbientLevel_ = GetShaderLocation(horrorShader_, "uAmbientLevel");

    wallTex_ = LoadOrGenerateWallTexture();
    floorTex_ = LoadOrGenerateFloorTexture();
    ceilingTex_ = LoadOrGenerateCeilingTexture();
    doorTex_ = LoadOrGenerateDoorTexture();
    exitTex_ = LoadOrGenerateExitTexture();
    bagTex_ = LoadOrGenerateBagTexture();
    eyeTex_ = LoadOrGenerateEyeTexture();
    krasueFaceTex_ = LoadOrGenerateKrasueFaceTexture();
    tendrilTex_ = GenerateSolidTexture(Color{45, 10, 14, 255});

    cubeModel_ = LoadModelFromMesh(GenMeshCube(1.0f, 1.0f, 1.0f));
    floorModel_ = LoadModelFromMesh(GenMeshPlane(1.0f, 1.0f, 1, 1));
    sphereModel_ = LoadModelFromMesh(GenMeshSphere(0.5f, 16, 16));

    cubeModel_.materials[0].shader = horrorShader_;
    floorModel_.materials[0].shader = horrorShader_;
    sphereModel_.materials[0].shader = horrorShader_;

    loaded_ = true;
    return true;
}

void AssetManager::UnloadAll() {
    if (!loaded_) {
        return;
    }
    if (IsModelValid(cubeModel_)) UnloadModel(cubeModel_);
    if (IsModelValid(floorModel_)) UnloadModel(floorModel_);
    if (IsModelValid(sphereModel_)) UnloadModel(sphereModel_);

    if (IsTextureValid(wallTex_)) UnloadTexture(wallTex_);
    if (IsTextureValid(floorTex_)) UnloadTexture(floorTex_);
    if (IsTextureValid(ceilingTex_)) UnloadTexture(ceilingTex_);
    if (IsTextureValid(doorTex_)) UnloadTexture(doorTex_);
    if (IsTextureValid(exitTex_)) UnloadTexture(exitTex_);
    if (IsTextureValid(bagTex_)) UnloadTexture(bagTex_);
    if (IsTextureValid(eyeTex_)) UnloadTexture(eyeTex_);
    if (IsTextureValid(krasueFaceTex_)) UnloadTexture(krasueFaceTex_);
    if (IsTextureValid(tendrilTex_)) UnloadTexture(tendrilTex_);

    if (IsShaderValid(horrorShader_)) UnloadShader(horrorShader_);

    cubeModel_ = {};
    floorModel_ = {};
    sphereModel_ = {};
    horrorShader_ = {};
    loaded_ = false;
}

Texture2D AssetManager::LoadOrGenerateWallTexture() {
    if (Texture2D fileTex = TryLoadFileOrNull("assets/textures/wall.png"); IsTextureValid(fileTex)) {
        return fileTex;
    }
    Image img = GenImagePerlinNoise(128, 128, 12, 34, 4.0f);
    ImageColorBrightness(&img, -15);
    ImageColorTint(&img, Color{190, 170, 156, 255});
    // GenMeshCube maps image top (y=0) to the bottom of wall faces in world space.
    ImageDrawRectangle(&img, 0, 0, 128, 36, Color{98, 70, 56, 255});
    for (int x = 0; x < 128; x += 32) {
        ImageDrawRectangleLines(&img, Rectangle{static_cast<float>(x + 3), 6, 26, 24}, 2, Color{58, 40, 32, 255});
    }
    ImageDrawRectangle(&img, 0, 36, 128, 4, Color{54, 40, 34, 255});
    for (int x = 0; x < 128; x += 16) {
        ImageDrawRectangle(&img, x, 40, 2, 88, Color{122, 96, 86, 255});
    }
    return FinalizeProceduralTexture(img);
}

Texture2D AssetManager::LoadOrGenerateFloorTexture() {
    if (Texture2D fileTex = TryLoadFileOrNull("assets/textures/floor.png"); IsTextureValid(fileTex)) {
        return fileTex;
    }
    Image img = GenImagePerlinNoise(128, 128, 7, 19, 6.0f);
    ImageColorBrightness(&img, -25);
    ImageColorTint(&img, Color{162, 124, 88, 255});
    for (int y = 0; y < 128; y += 16) {
        ImageDrawRectangle(&img, 0, y, 128, 2, Color{54, 36, 24, 255});
        const int jointX = ((y / 16) % 2 == 0) ? 44 : 96;
        ImageDrawRectangle(&img, jointX, y, 2, 16, Color{54, 36, 24, 255});
    }
    return FinalizeProceduralTexture(img);
}

Texture2D AssetManager::LoadOrGenerateCeilingTexture() {
    if (Texture2D fileTex = TryLoadFileOrNull("assets/textures/ceiling.png"); IsTextureValid(fileTex)) {
        return fileTex;
    }
    Image img = GenImagePerlinNoise(128, 128, 5, 5, 3.0f);
    ImageColorBrightness(&img, -35);
    ImageColorTint(&img, Color{132, 124, 134, 255});
    ImageDrawRectangle(&img, 0, 0, 128, 8, Color{62, 48, 40, 255});
    ImageDrawRectangle(&img, 0, 64, 128, 8, Color{62, 48, 40, 255});
    return FinalizeProceduralTexture(img);
}

Texture2D AssetManager::LoadOrGenerateDoorTexture() {
    if (Texture2D fileTex = TryLoadFileOrNull("assets/textures/door.png"); IsTextureValid(fileTex)) {
        return fileTex;
    }
    Image img = GenImageColor(128, 128, Color{162, 104, 68, 255});
    ImageDrawRectangleLines(&img, Rectangle{10, 10, 108, 48}, 4, Color{96, 56, 34, 255});
    ImageDrawRectangleLines(&img, Rectangle{10, 68, 108, 50}, 4, Color{96, 56, 34, 255});
    ImageDrawCircle(&img, 108, 66, 5, Color{245, 212, 105, 255});
    return FinalizeProceduralTexture(img);
}

Texture2D AssetManager::LoadOrGenerateExitTexture() {
    if (Texture2D fileTex = TryLoadFileOrNull("assets/textures/exit.png"); IsTextureValid(fileTex)) {
        return fileTex;
    }
    Image img = GenImageColor(128, 128, Color{122, 62, 56, 255});
    ImageDrawRectangleLines(&img, Rectangle{6, 6, 116, 116}, 5, Color{205, 168, 102, 255});
    ImageDrawRectangle(&img, 62, 6, 4, 116, Color{48, 28, 26, 255});
    ImageDrawText(&img, "EXIT", 38, 18, 20, Color{245, 215, 145, 255});
    return FinalizeProceduralTexture(img);
}

Texture2D AssetManager::LoadOrGenerateBagTexture() {
    if (Texture2D fileTex = TryLoadFileOrNull("assets/textures/bag.png"); IsTextureValid(fileTex)) {
        return fileTex;
    }
    Image img = GenImageColor(64, 64, Color{204, 168, 96, 255});
    ImageDrawRectangle(&img, 0, 14, 64, 6, Color{118, 82, 38, 255});
    ImageDrawText(&img, "$", 23, 24, 26, Color{255, 224, 98, 255});
    return FinalizeProceduralTexture(img);
}

Texture2D AssetManager::LoadOrGenerateEyeTexture() {
    if (Texture2D fileTex = TryLoadFileOrNull("assets/textures/eye.png"); IsTextureValid(fileTex)) {
        return fileTex;
    }
    Image img = GenImageColor(64, 64, Color{34, 20, 44, 255});
    ImageDrawCircle(&img, 32, 32, 24, Color{230, 222, 235, 255});
    ImageDrawCircle(&img, 32, 32, 13, Color{155, 28, 95, 255});
    ImageDrawCircle(&img, 32, 32, 6, Color{18, 6, 22, 255});
    ImageDrawCircle(&img, 27, 27, 3, Color{255, 240, 255, 255});
    return FinalizeProceduralTexture(img);
}

Texture2D AssetManager::LoadOrGenerateKrasueFaceTexture() {
    if (Texture2D fileTex = TryLoadFileOrNull("assets/textures/krasue.png"); IsTextureValid(fileTex)) {
        return fileTex;
    }
    // Wrap dark hair around the back of the sphere and focus pale face features on the front quadrant.
    Image img = GenImageColor(128, 128, Color{18, 14, 20, 255});
    ImageDrawRectangle(&img, 42, 24, 44, 84, Color{226, 218, 214, 255});
    // Hollow dark eye sockets & glowing crimson eyes.
    ImageDrawCircle(&img, 55, 56, 6, Color{18, 8, 14, 255});
    ImageDrawCircle(&img, 73, 56, 6, Color{18, 8, 14, 255});
    ImageDrawCircle(&img, 55, 56, 2, Color{255, 30, 42, 255});
    ImageDrawCircle(&img, 73, 56, 2, Color{255, 30, 42, 255});
    // Dark screaming mouth & shadowed forehead hair.
    ImageDrawRectangle(&img, 56, 78, 16, 14, Color{24, 4, 8, 255});
    ImageDrawRectangle(&img, 42, 24, 44, 14, Color{18, 14, 20, 255});
    return FinalizeProceduralTexture(img);
}

Texture2D AssetManager::GenerateSolidTexture(Color color) {
    Image img = GenImageColor(16, 16, color);
    return FinalizeProceduralTexture(img);
}

} // namespace eyes

