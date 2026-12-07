#include "render/Renderer3D.hpp"

#include "raymath.h"
#include "rlgl.h"

#include <algorithm>
#include <cmath>

namespace tle {

namespace {

Vector3 ToRaylib(Vec3f v) {
    return Vector3{v.x, v.y, v.z};
}

void DrawTexturedBox(Model& cube, const Texture2D& tex, Vector3 center, Vector3 size, Color tint) {
    cube.materials[0].maps[MATERIAL_MAP_DIFFUSE].texture = tex;
    const Matrix matScale = MatrixScale(size.x, size.y, size.z);
    const Matrix matTrans = MatrixTranslate(center.x, center.y, center.z);
    cube.transform = MatrixMultiply(matScale, matTrans);
    DrawModel(cube, Vector3{0.0f, 0.0f, 0.0f}, 1.0f, tint);
    cube.transform = MatrixIdentity();
}

} // namespace

bool Renderer3D::Initialize(AssetManager& assets, int screenWidth, int screenHeight) {
    (void)assets;
    ResizeRenderTarget(screenWidth, screenHeight);
    return true;
}

void Renderer3D::ResizeRenderTarget(int screenWidth, int screenHeight) {
    const int w = std::max(320, screenWidth);
    const int h = std::max(200, screenHeight);
    if (hasRenderTarget_) {
        UnloadRenderTexture(sceneTarget_);
        hasRenderTarget_ = false;
    }
    sceneTarget_ = LoadRenderTexture(w, h);
    hasRenderTarget_ = IsRenderTextureValid(sceneTarget_);
}

void Renderer3D::Shutdown() {
    if (hasRenderTarget_) {
        UnloadRenderTexture(sceneTarget_);
        hasRenderTarget_ = false;
    }
}

Camera3D Renderer3D::BuildPlayerCamera(const LevelManager& level, float timeSec) const {
    const Vec3f eye = level.GetPlayer().EyePosition();
    const Vec3f dir = level.GetPlayer().LookDirection();
    const Ghost& ghost = level.GetGhost();

    Vec3f camPos = eye;
    Vec3f target{eye.x + dir.x, eye.y + dir.y, eye.z + dir.z};

    if (ghost.IsAttacking()) {
        // Dramatic camera shake and pull toward the attacking ghost.
        const float shakeX = std::sin(timeSec * 58.0f) * 0.06f;
        const float shakeY = std::cos(timeSec * 47.0f) * 0.06f;
        camPos.x += shakeX;
        camPos.y += shakeY;
        const Vec3f gPos = ghost.Position();
        target = Vec3f{gPos.x + shakeX * 0.5f, 1.58f + shakeY * 0.5f, gPos.z};
    } else if (level.Outcome() == GameOutcome::TrappedInHauntedRoom && ghost.IsVisible()) {
        // Subtle dread pull toward the ghost as it approaches.
        const Vec3f gPos = ghost.Position();
        target = Vec3f{
            Lerp(target.x, gPos.x, 0.25f),
            Lerp(target.y, 1.55f, 0.25f),
            Lerp(target.z, gPos.z, 0.25f)
        };
    }

    Camera3D cam{};
    cam.position = ToRaylib(camPos);
    cam.target = ToRaylib(target);
    cam.up = Vector3{0.0f, 1.0f, 0.0f};
    cam.fovy = ghost.IsAttacking() ? 78.0f : 68.0f;
    cam.projection = CAMERA_PERSPECTIVE;
    return cam;
}

void Renderer3D::UpdateShaderUniforms(const LevelManager& level, AssetManager& assets,
                                      const Camera3D& cam, float timeSec) const {
    const Shader& sh = assets.HorrorShader();
    const Vector3 viewPos = cam.position;
    SetShaderValue(sh, assets.LocViewPos(), &viewPos, SHADER_UNIFORM_VEC3);

    const Vector3 flashPos = ToRaylib(level.GetPlayer().EyePosition());
    const Vector3 flashDir = ToRaylib(level.GetPlayer().LookDirection());
    SetShaderValue(sh, assets.LocFlashPos(), &flashPos, SHADER_UNIFORM_VEC3);
    SetShaderValue(sh, assets.LocFlashDir(), &flashDir, SHADER_UNIFORM_VEC3);

    float flashActive = level.GetPlayer().IsFlashlightOn() ? 1.0f : 0.0f;
    if (flashActive > 0.0f && level.Outcome() == GameOutcome::TrappedInHauntedRoom) {
        const float flicker = std::sin(timeSec * 33.0f) * std::sin(timeSec * 21.0f);
        if (flicker > 0.35f) {
            flashActive = 0.15f;
        }
    }
    SetShaderValue(sh, assets.LocFlashActive(), &flashActive, SHADER_UNIFORM_FLOAT);

    const Ghost& ghost = level.GetGhost();
    const Vector3 monsterPos{ghost.Position().x, 1.55f, ghost.Position().z};
    const float monsterGlow = ghost.IsVisible() ? (0.85f * ghost.VisibilityAlpha()) : 0.0f;
    SetShaderValue(sh, assets.LocMonsterPos(), &monsterPos, SHADER_UNIFORM_VEC3);
    SetShaderValue(sh, assets.LocMonsterGlow(), &monsterGlow, SHADER_UNIFORM_FLOAT);

    const Vector4 fogColor = (level.Outcome() == GameOutcome::TrappedInHauntedRoom)
        ? Vector4{0.05f, 0.01f, 0.015f, 1.0f}
        : Vector4{0.03f, 0.035f, 0.048f, 1.0f};
    SetShaderValue(sh, assets.LocFogColor(), &fogColor, SHADER_UNIFORM_VEC4);

    const float fogDensity = (level.Outcome() == GameOutcome::TrappedInHauntedRoom) ? 0.12f : 0.075f;
    SetShaderValue(sh, assets.LocFogDensity(), &fogDensity, SHADER_UNIFORM_FLOAT);

    const float eyeVision = 0.0f;
    SetShaderValue(sh, assets.LocEyeVision(), &eyeVision, SHADER_UNIFORM_FLOAT);

    const float ambient = (level.Outcome() == GameOutcome::TrappedInHauntedRoom) ? 0.16f : 0.30f;
    SetShaderValue(sh, assets.LocAmbientLevel(), &ambient, SHADER_UNIFORM_FLOAT);
}

void Renderer3D::DrawRooms(const LevelManager& level, AssetManager& assets,
                           const Camera3D& cam, float timeSec) const {
    constexpr float kWallH = 3.4f;
    constexpr float kCullDist = 36.0f;
    Model& cube = assets.CubeModel();
    Model& plane = assets.FloorModel();

    for (const Room& room : level.Rooms()) {
        const AABB2D& fb = room.FloorBounds();
        const float centerZ = (fb.minZ + fb.maxZ) * 0.5f;
        if (std::abs(centerZ - cam.position.z) > kCullDist) {
            continue;
        }

        const float centerX = (fb.minX + fb.maxX) * 0.5f;
        const float sizeX = fb.maxX - fb.minX;
        const float sizeZ = fb.maxZ - fb.minZ;
        const Color roomTint = room.IsDarkRoom() ? Color{95, 90, 100, 255} : Color{215, 205, 195, 255};

        // Floor
        plane.materials[0].maps[MATERIAL_MAP_DIFFUSE].texture = assets.FloorTexture();
        plane.transform = MatrixMultiply(MatrixScale(sizeX, 1.0f, sizeZ),
                                         MatrixTranslate(centerX, 0.0f, centerZ));
        DrawModel(plane, Vector3{0.0f, 0.0f, 0.0f}, 1.0f, roomTint);
        plane.transform = MatrixIdentity();

        // Ceiling
        plane.materials[0].maps[MATERIAL_MAP_DIFFUSE].texture = assets.CeilingTexture();
        plane.transform = MatrixMultiply(
            MatrixMultiply(MatrixRotateX(PI), MatrixScale(sizeX, 1.0f, sizeZ)),
            MatrixTranslate(centerX, kWallH, centerZ));
        DrawModel(plane, Vector3{0.0f, 0.0f, 0.0f}, 1.0f, roomTint);
        plane.transform = MatrixIdentity();

        // Walls
        for (const AABB2D& w : room.Walls()) {
            const float wx = (w.minX + w.maxX) * 0.5f;
            const float wz = (w.minZ + w.maxZ) * 0.5f;
            const float sx = w.maxX - w.minX;
            const float sz = w.maxZ - w.minZ;
            DrawTexturedBox(cube, assets.WallTexture(),
                            Vector3{wx, kWallH * 0.5f, wz},
                            Vector3{sx, kWallH, sz}, roomTint);
        }

        // Flickering warm wall lanterns
        for (std::size_t i = 0; i < room.Lanterns().size(); ++i) {
            const Vec3f& lp = room.Lanterns()[i];
            const float pulse = 0.82f + 0.18f * std::sin(timeSec * 9.5f + static_cast<float>(i) * 1.7f);
            const unsigned char r = static_cast<unsigned char>(255 * pulse);
            const unsigned char g = static_cast<unsigned char>(175 * pulse);
            const unsigned char b = static_cast<unsigned char>(85 * pulse);
            DrawCube(Vector3{lp.x, lp.y, lp.z}, 0.18f, 0.24f, 0.18f, Color{r, g, b, 255});
        }
    }
}

void Renderer3D::DrawDoors(const LevelManager& level, AssetManager& assets) const {
    const float camZ = level.GetPlayer().Position().z;
    const int targeted = level.FindTargetedDoor();
    Model& cube = assets.CubeModel();

    for (std::size_t i = 0; i < level.Doors().size(); ++i) {
        const Door& d = level.Doors()[i];
        const Vec3f c = d.Center();
        if (std::abs(c.z - camZ) > 36.0f) {
            continue;
        }

        // Upper door lintel above 2.6m doorway up to 3.4m ceiling.
        DrawTexturedBox(cube, assets.WallTexture(),
                        Vector3{c.x, 3.0f, c.z},
                        Vector3{Door::kDoorWidth + 0.2f, 0.8f, 0.4f}, Color{190, 180, 170, 255});

        // Swinging wooden door leaf hinged on left jamb (X - kDoorWidth*0.5f)
        const float angle = -d.OpenRatio() * (PI * 0.48f);
        const float hingeX = c.x - Door::kDoorWidth * 0.5f;
        const float hingeZ = c.z;
        const bool isTarget = (static_cast<int>(i) == targeted);
        const Color doorTint = isTarget ? Color{255, 232, 165, 255} : Color{225, 210, 195, 255};

        rlPushMatrix();
        rlTranslatef(hingeX, 0.0f, hingeZ);
        rlRotatef(angle * RAD2DEG, 0.0f, 1.0f, 0.0f);
        DrawTexturedBox(cube, assets.DoorTexture(),
                        Vector3{Door::kDoorWidth * 0.5f, Door::kDoorHeight * 0.5f, 0.0f},
                        Vector3{Door::kDoorWidth, Door::kDoorHeight, 0.12f}, doorTint);
        rlPopMatrix();
    }
}

void Renderer3D::DrawEscapeGate(const LevelManager& level, AssetManager& assets, float timeSec) const {
    const Vec3f gate = level.EscapeGatePosition();
    if (std::abs(gate.z - level.GetPlayer().Position().z) > 38.0f) {
        return;
    }
    Model& cube = assets.CubeModel();
    const float glow = 0.78f + 0.22f * std::sin(timeSec * 3.5f);
    const Color exitTint{
        static_cast<unsigned char>(130 * glow),
        static_cast<unsigned char>(245 * glow),
        static_cast<unsigned char>(165 * glow),
        255
    };
    DrawTexturedBox(cube, assets.ExitDoorTexture(),
                    Vector3{gate.x, 1.45f, gate.z},
                    Vector3{2.4f, 2.9f, 0.28f}, exitTint);
}

void Renderer3D::DrawGhost(const Ghost& ghost, AssetManager& assets, float timeSec) const {
    if (!ghost.IsVisible()) {
        return;
    }

    const Vec3f pos = ghost.Position();
    const float phase = ghost.AnimPhase();
    const float hover = std::sin(phase) * 0.09f;
    const float alpha = static_cast<unsigned char>(255.0f * ghost.VisibilityAlpha());
    const unsigned char a = static_cast<unsigned char>(std::clamp(static_cast<int>(alpha), 0, 255));

    Model& sphere = assets.SphereModel();
    Model& cube = assets.CubeModel();

    rlPushMatrix();
    rlTranslatef(pos.x, 0.0f, pos.z);
    rlRotatef(-ghost.Yaw() * RAD2DEG, 0.0f, 1.0f, 0.0f);

    // Spectral head
    sphere.materials[0].maps[MATERIAL_MAP_DIFFUSE].texture = assets.GhostFaceTexture();
    sphere.transform = MatrixMultiply(MatrixScale(0.56f, 0.66f, 0.56f),
                                      MatrixTranslate(0.0f, 1.68f + hover, 0.0f));
    DrawModel(sphere, Vector3{0.0f, 0.0f, 0.0f}, 1.0f, Color{240, 230, 235, a});
    sphere.transform = MatrixIdentity();

    // Tattered dark robe body
    DrawTexturedBox(cube, assets.GhostRobeTexture(),
                    Vector3{0.0f, 0.85f + hover * 0.5f, 0.0f},
                    Vector3{0.58f, 1.35f, 0.34f}, Color{45, 32, 42, a});

    // Reaching arms (lunge forward during Attacking)
    const float reachZ = ghost.IsAttacking() ? -0.45f : -0.25f;
    const float armWave = std::sin(timeSec * 14.0f) * 0.08f;
    DrawTexturedBox(cube, assets.GhostRobeTexture(),
                    Vector3{-0.36f, 1.28f + hover + armWave, reachZ},
                    Vector3{0.14f, 0.14f, 0.65f}, Color{190, 175, 175, a});
    DrawTexturedBox(cube, assets.GhostRobeTexture(),
                    Vector3{0.36f, 1.28f + hover - armWave, reachZ},
                    Vector3{0.14f, 0.14f, 0.65f}, Color{190, 175, 175, a});

    rlPopMatrix();
}

void Renderer3D::RenderWorld(const LevelManager& level, AssetManager& assets, float timeSec) {
    const Camera3D cam = BuildPlayerCamera(level, timeSec);
    UpdateShaderUniforms(level, assets, cam, timeSec);

    if (hasRenderTarget_) {
        BeginTextureMode(sceneTarget_);
        ClearBackground(Color{5, 5, 8, 255});
        BeginMode3D(cam);
        DrawRooms(level, assets, cam, timeSec);
        DrawDoors(level, assets);
        DrawEscapeGate(level, assets, timeSec);
        DrawGhost(level.GetGhost(), assets, timeSec);
        EndMode3D();
        EndTextureMode();

        const Rectangle src{0.0f, 0.0f,
                            static_cast<float>(sceneTarget_.texture.width),
                            -static_cast<float>(sceneTarget_.texture.height)};
        const Rectangle dst{0.0f, 0.0f,
                            static_cast<float>(GetScreenWidth()),
                            static_cast<float>(GetScreenHeight())};
        DrawTexturePro(sceneTarget_.texture, src, dst, Vector2{0.0f, 0.0f}, 0.0f, WHITE);
    } else {
        ClearBackground(Color{5, 5, 8, 255});
        BeginMode3D(cam);
        DrawRooms(level, assets, cam, timeSec);
        DrawDoors(level, assets);
        DrawEscapeGate(level, assets, timeSec);
        DrawGhost(level.GetGhost(), assets, timeSec);
        EndMode3D();
    }
}

} // namespace tle
