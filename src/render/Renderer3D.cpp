#include "render/Renderer3D.hpp"

#include <cmath>

namespace eyes {

namespace {

Vector3 ToRaylib(Vec3f v) noexcept {
    return Vector3{v.x, v.y, v.z};
}

Vector3 AddVec3(Vector3 a, Vector3 b) noexcept {
    return Vector3{a.x + b.x, a.y + b.y, a.z + b.z};
}

void DrawScaledTexturedModel(Model& model, const Texture2D& tex, Vector3 pos,
                             Vector3 scale, float rotYDeg, Color tint) {
    model.materials[0].maps[MATERIAL_MAP_DIFFUSE].texture = tex;
    DrawModelEx(model, pos, Vector3{0.0f, 1.0f, 0.0f}, rotYDeg, scale, tint);
}

} // namespace

Renderer3D::~Renderer3D() {
    Shutdown();
}

bool Renderer3D::Initialize(AssetManager& /*assets*/, int screenWidth, int screenHeight) {
    ResizeRenderTarget(screenWidth, screenHeight);
    return IsRenderTextureValid(eyeTarget_);
}

void Renderer3D::Shutdown() {
    if (IsRenderTextureValid(eyeTarget_)) {
        UnloadRenderTexture(eyeTarget_);
        eyeTarget_ = {};
    }
}

void Renderer3D::ResizeRenderTarget(int screenWidth, int screenHeight) {
    if (screenWidth <= 0 || screenHeight <= 0) {
        return;
    }
    if (targetWidth_ == screenWidth && targetHeight_ == screenHeight && IsRenderTextureValid(eyeTarget_)) {
        return;
    }
    if (IsRenderTextureValid(eyeTarget_)) {
        UnloadRenderTexture(eyeTarget_);
    }
    eyeTarget_ = LoadRenderTexture(screenWidth, screenHeight);
    targetWidth_ = screenWidth;
    targetHeight_ = screenHeight;
}

Camera3D Renderer3D::BuildPlayerCamera(const GameSimulation& sim, float timeSec, bool isJumpscare) const {
    const Vec3f eye = sim.Player().EyePosition();
    const Vec3f dir = sim.Player().LookDirection();
    const float threat = sim.Monster().ThreatLevel();

    Vector3 camPos = ToRaylib(eye);
    Vector3 lookTarget = AddVec3(camPos, ToRaylib(dir));

    if (isJumpscare) {
        const Vec3f mEye = sim.Monster().EyePosition();
        const float shakeX = std::sin(timeSec * 65.0f) * 0.08f;
        const float shakeY = std::cos(timeSec * 52.0f) * 0.08f;
        lookTarget = Vector3{mEye.x + shakeX, mEye.y + shakeY, mEye.z};
    } else if (threat > 0.35f) {
        const float amp = (threat - 0.35f) * 0.04f;
        camPos.x += std::sin(timeSec * 37.0f) * amp;
        camPos.y += std::cos(timeSec * 43.0f) * amp;
    }

    Camera3D cam{};
    cam.position = camPos;
    cam.target = lookTarget;
    cam.up = Vector3{0.0f, 1.0f, 0.0f};
    cam.fovy = isJumpscare ? 72.0f : (sim.Player().IsSprinting() ? 66.0f : 62.0f);
    cam.projection = CAMERA_PERSPECTIVE;
    return cam;
}

Camera3D Renderer3D::BuildMonsterCamera(const GameSimulation& sim, float timeSec) const {
    const Vec3f mEye = sim.Monster().EyePosition();
    const Vec3f mDir = sim.Monster().LookDirection();
    const Vec3f ahead{mEye.x + mDir.x * 1.0f, mEye.y + mDir.y, mEye.z + mDir.z * 1.0f};

    Camera3D cam{};
    cam.position = ToRaylib(mEye);
    cam.target = Vector3{
        ahead.x + std::sin(timeSec * 8.0f) * 0.03f,
        ahead.y + std::cos(timeSec * 6.0f) * 0.02f,
        ahead.z
    };
    cam.up = Vector3{0.0f, 1.0f, 0.0f};
    cam.fovy = 72.0f;
    cam.projection = CAMERA_PERSPECTIVE;
    return cam;
}

void Renderer3D::UpdateShaderUniforms(const GameSimulation& sim, AssetManager& assets,
                                      const Camera3D& activeCam, float timeSec, bool eyeVision) const {
    const Shader& sh = assets.HorrorShader();

    const Vector3 viewPos = activeCam.position;
    SetShaderValue(sh, assets.LocViewPos(), &viewPos, SHADER_UNIFORM_VEC3);

    const Vec3f playerEye = sim.Player().EyePosition();
    const Vec3f playerDir = sim.Player().LookDirection();
    const Vector3 flashPos = ToRaylib(playerEye);
    const Vector3 flashDir = ToRaylib(playerDir);
    SetShaderValue(sh, assets.LocFlashPos(), &flashPos, SHADER_UNIFORM_VEC3);
    SetShaderValue(sh, assets.LocFlashDir(), &flashDir, SHADER_UNIFORM_VEC3);

    // Subtle flashlight flicker when Krasue is very close.
    float flashStrength = (!eyeVision && sim.Player().IsFlashlightOn()) ? 1.0f : 0.0f;
    const float threat = sim.Monster().ThreatLevel();
    if (flashStrength > 0.0f && threat > 0.55f) {
        const float wave = std::sin(timeSec * 31.0f) * std::sin(timeSec * 19.0f);
        if (wave > 0.55f) {
            flashStrength = 0.22f;
        }
    }
    SetShaderValue(sh, assets.LocFlashActive(), &flashStrength, SHADER_UNIFORM_FLOAT);

    const Vector3 monsterPos = ToRaylib(sim.Monster().EyePosition());
    SetShaderValue(sh, assets.LocMonsterPos(), &monsterPos, SHADER_UNIFORM_VEC3);
    const float monsterGlow = eyeVision ? 0.25f : 1.0f;
    SetShaderValue(sh, assets.LocMonsterGlow(), &monsterGlow, SHADER_UNIFORM_FLOAT);

    const Vector4 fogColor = eyeVision
        ? Vector4{0.12f, 0.025f, 0.10f, 1.0f}
        : Vector4{0.035f, 0.040f, 0.055f, 1.0f};
    SetShaderValue(sh, assets.LocFogColor(), &fogColor, SHADER_UNIFORM_VEC4);

    const float fogDensity = eyeVision ? 0.080f : 0.092f;
    SetShaderValue(sh, assets.LocFogDensity(), &fogDensity, SHADER_UNIFORM_FLOAT);

    const float eyeFlag = eyeVision ? 1.0f : 0.0f;
    SetShaderValue(sh, assets.LocEyeVision(), &eyeFlag, SHADER_UNIFORM_FLOAT);

    const float ambient = eyeVision ? 0.52f : 0.32f;
    SetShaderValue(sh, assets.LocAmbientLevel(), &ambient, SHADER_UNIFORM_FLOAT);
}

void Renderer3D::DrawSceneGeometry(const GameSimulation& sim, AssetManager& assets,
                                   const Camera3D& activeCam, float timeSec, bool drawMonster) const {
    const WorldMap& map = sim.Map();
    const float ts = WorldMap::kTileSize;
    const float wh = WorldMap::kWallHeight;
    constexpr float kCullDistSq = 28.0f * 28.0f;

    Model& cube = assets.CubeModel();
    Model& plane = assets.FloorModel();

    for (int z = 0; z < map.Height(); ++z) {
        for (int x = 0; x < map.Width(); ++x) {
            const Vec2f center = map.CellToWorldCenter(Vec2i{x, z});
            const float dx = center.x - activeCam.position.x;
            const float dz = center.z - activeCam.position.z;
            if (dx * dx + dz * dz > kCullDistSq) {
                continue;
            }

            const TileType tile = map.GetTile(x, z);
            if (tile == TileType::Wall) {
                DrawScaledTexturedModel(
                    cube, assets.WallTexture(),
                    Vector3{center.x, wh * 0.5f, center.z},
                    Vector3{ts, wh, ts}, 0.0f, WHITE
                );
                continue;
            }

            // Floor tile.
            DrawScaledTexturedModel(
                plane, assets.FloorTexture(),
                Vector3{center.x, 0.0f, center.z},
                Vector3{ts, 1.0f, ts}, 0.0f, WHITE
            );
            // Ceiling tile (flipped 180 deg around Z? Plane faces +Y, so draw thin ceiling slab).
            DrawScaledTexturedModel(
                cube, assets.CeilingTexture(),
                Vector3{center.x, wh + 0.05f, center.z},
                Vector3{ts, 0.1f, ts}, 0.0f, WHITE
            );

            if (tile == TileType::Door) {
                // Upper doorway lintel.
                DrawScaledTexturedModel(
                    cube, assets.WallTexture(),
                    Vector3{center.x, wh - 0.32f, center.z},
                    Vector3{ts, 0.64f, ts}, 0.0f, WHITE
                );
            }
        }
    }

    // Hinged doors with smooth opening animation.
    for (const DoorState& door : map.Doors()) {
        const Vec2f center = map.CellToWorldCenter(door.cell);
        const float dx = center.x - activeCam.position.x;
        const float dz = center.z - activeCam.position.z;
        if (dx * dx + dz * dz > kCullDistSq) {
            continue;
        }

        const float doorHeight = wh - 0.65f;
        const float doorWidth = ts * 0.96f;
        const float doorThick = 0.20f;
        const float halfLen = doorWidth * 0.5f;
        const float angleRad = door.openRatio * 1.48f; // ~85 deg swing
        const float angleDeg = angleRad * RAD2DEG;

        Vector3 doorPos{};
        Vector3 doorScale{};
        if (door.horizontalAxis) {
            const float hingeX = center.x - halfLen;
            doorPos = Vector3{
                hingeX + halfLen * std::cos(angleRad),
                doorHeight * 0.5f,
                center.z - halfLen * std::sin(angleRad)
            };
            doorScale = Vector3{doorWidth, doorHeight, doorThick};
        } else {
            const float hingeZ = center.z - halfLen;
            doorPos = Vector3{
                center.x + halfLen * std::sin(angleRad),
                doorHeight * 0.5f,
                hingeZ + halfLen * std::cos(angleRad)
            };
            doorScale = Vector3{doorThick, doorHeight, doorWidth};
        }

        DrawScaledTexturedModel(cube, assets.DoorTexture(), doorPos, doorScale, angleDeg, WHITE);
    }

    // Exit door mounted on the south boundary of the foyer.
    {
        const Vec2f exitCenter = map.CellToWorldCenter(map.ExitCell());
        const Color exitTint = sim.IsExitUnlocked() ? Color{140, 255, 165, 255} : Color{255, 130, 130, 255};
        DrawScaledTexturedModel(
            cube, assets.ExitDoorTexture(),
            Vector3{exitCenter.x, 1.35f, exitCenter.z + ts * 0.45f},
            Vector3{ts * 0.85f, 2.7f, 0.22f}, 0.0f, exitTint
        );
    }

    // Collectibles: rotating Money Bags & hovering Eye Runes.
    for (std::size_t i = 0; i < sim.Collectibles().size(); ++i) {
        const auto& item = sim.Collectibles()[i];
        if (item.collected) {
            continue;
        }
        const float dx = item.position.x - activeCam.position.x;
        const float dz = item.position.z - activeCam.position.z;
        if (dx * dx + dz * dz > kCullDistSq) {
            continue;
        }

        const float bob = std::sin(timeSec * 2.6f + static_cast<float>(i)) * 0.08f;
        const float spin = timeSec * 55.0f + static_cast<float>(i) * 28.0f;
        if (item.kind == CollectibleSpawn::Kind::MoneyBag) {
            DrawScaledTexturedModel(
                cube, assets.BagTexture(),
                Vector3{item.position.x, item.position.y + bob, item.position.z},
                Vector3{0.48f, 0.54f, 0.36f}, spin, WHITE
            );
            // Tied pouch top knot.
            DrawScaledTexturedModel(
                cube, assets.BagTexture(),
                Vector3{item.position.x, item.position.y + 0.31f + bob, item.position.z},
                Vector3{0.22f, 0.14f, 0.22f}, spin, Color{220, 195, 120, 255}
            );
        } else {
            DrawScaledTexturedModel(
                cube, assets.EyeTexture(),
                Vector3{item.position.x, item.position.y + bob, item.position.z},
                Vector3{0.46f, 0.46f, 0.12f}, spin, WHITE
            );
        }
    }

    if (drawMonster) {
        DrawKrasue(sim, assets, timeSec);
    }
}

void Renderer3D::DrawKrasue(const GameSimulation& sim, AssetManager& assets, float timeSec) const {
    const Vec3f eye = sim.Monster().EyePosition();
    // Face texture is centered along u=0.5 (-Z of unit sphere); align front to Krasue's yaw.
    const float yawDeg = -sim.Monster().Yaw() * RAD2DEG - 90.0f;

    Model& sphere = assets.SphereModel();
    Model& cube = assets.CubeModel();

    // Pale ghostly floating head.
    DrawScaledTexturedModel(
        sphere, assets.KrasueFaceTexture(),
        Vector3{eye.x, eye.y, eye.z},
        Vector3{0.62f, 0.76f, 0.62f}, yawDeg, WHITE
    );

    // Trailing dark crimson tendrils hovering below the head (classic Krasue silhouette).
    for (int t = 0; t < 4; ++t) {
        const float angle = timeSec * 3.5f + static_cast<float>(t) * 1.57f;
        const float ox = std::cos(angle) * 0.14f;
        const float oz = std::sin(angle) * 0.14f;
        const float len = 0.72f + 0.14f * std::sin(timeSec * 5.0f + static_cast<float>(t));
        DrawScaledTexturedModel(
            cube, assets.DarkTendrilTexture(),
            Vector3{eye.x + ox, eye.y - 0.56f, eye.z + oz},
            Vector3{0.10f, len, 0.10f}, yawDeg + static_cast<float>(t) * 20.0f, WHITE
        );
    }
}

void Renderer3D::RenderWorld(const GameSimulation& sim, AssetManager& assets, float timeSec, bool isJumpscare) {
    if (sim.IsEyeVisionActive() && !isJumpscare) {
        const Camera3D monsterCam = BuildMonsterCamera(sim, timeSec);
        UpdateShaderUniforms(sim, assets, monsterCam, timeSec, true);

        BeginTextureMode(eyeTarget_);
        ClearBackground(Color{26, 5, 20, 255});
        BeginMode3D(monsterCam);
        DrawSceneGeometry(sim, assets, monsterCam, timeSec, false);
        EndMode3D();
        EndTextureMode();

        // Draw flipped RenderTexture (OpenGL origin is bottom-left).
        const Rectangle src{0.0f, 0.0f, static_cast<float>(eyeTarget_.texture.width), -static_cast<float>(eyeTarget_.texture.height)};
        const Rectangle dst{0.0f, 0.0f, static_cast<float>(GetScreenWidth()), static_cast<float>(GetScreenHeight())};
        DrawTexturePro(eyeTarget_.texture, src, dst, Vector2{0.0f, 0.0f}, 0.0f, WHITE);
        return;
    }

    const Camera3D playerCam = BuildPlayerCamera(sim, timeSec, isJumpscare);
    UpdateShaderUniforms(sim, assets, playerCam, timeSec, false);

    ClearBackground(Color{4, 4, 6, 255});
    BeginMode3D(playerCam);
    DrawSceneGeometry(sim, assets, playerCam, timeSec, true);
    EndMode3D();
}

} // namespace eyes

