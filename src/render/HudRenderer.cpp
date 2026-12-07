#include "render/HudRenderer.hpp"

#include <algorithm>
#include <cmath>

namespace tle {

void HudRenderer::DrawPlayingHud(const LevelManager& level, const Camera3D& cam, float timeSec) const {
    const int sw = GetScreenWidth();
    const int sh = GetScreenHeight();

    // 1. In-world 3D-projected labels on Door A, B, C for the active stage.
    if (level.Outcome() == GameOutcome::Playing && !level.IsExitUnlocked()) {
        DrawDoorLabels(level, cam);
    }

    // 2. Haunted room / ghost attack red horror vignette & flash.
    const Ghost& ghost = level.GetGhost();
    if (ghost.IsAttacking()) {
        const float pulse = std::sin(timeSec * 46.0f) > 0.0f ? 0.42f : 0.16f;
        DrawRectangle(0, 0, sw, sh, Color{190, 0, 12, static_cast<unsigned char>(pulse * 255.0f)});
    } else if (level.Outcome() == GameOutcome::TrappedInHauntedRoom) {
        DrawRectangleLinesEx(Rectangle{0.0f, 0.0f, static_cast<float>(sw), static_cast<float>(sh)},
                             14.0f, Color{165, 10, 18, 145});
    }

    // 3. Top-left Stage & Progress panel.
    DrawRectangle(18, 18, 250, 74, Color{10, 10, 14, 180});
    DrawRectangleLines(18, 18, 250, 74, Color{95, 75, 85, 210});
    const Color stageCol = level.IsExitUnlocked() ? Color{120, 245, 145, 255} : Color{255, 215, 110, 255};
    DrawText(TextFormat("STAGE: %d / %d", level.CurrentStage(), LevelManager::kTotalStages), 30, 26, 22, stageCol);
    DrawText(TextFormat("COMPLETED: %d / %d", level.StagesCompleted(), LevelManager::kTotalStages),
             30, 54, 17, Color{185, 235, 195, 255});

    // 4. Top-center Mathematics Question banner.
    if (level.Outcome() == GameOutcome::Playing) {
        if (level.IsExitUnlocked()) {
            const char* esc = "ALL 5 STAGES CLEARED! WALK TO THE EXIT GATE!";
            const int ew = MeasureText(esc, 24);
            DrawRectangle(sw / 2 - ew / 2 - 20, 18, ew + 40, 48, Color{10, 22, 14, 210});
            DrawRectangleLines(sw / 2 - ew / 2 - 20, 18, ew + 40, 48, Color{110, 235, 145, 235});
            DrawText(esc, sw / 2 - ew / 2, 30, 24, Color{135, 255, 165, 255});
        } else {
            const Question& q = level.CurrentQuestion();
            const char* qText = TextFormat("Question:  %s", q.prompt.c_str());
            const int qw = MeasureText(qText, 28);
            const int boxW = std::max(qw + 44, 380);
            const int boxX = sw / 2 - boxW / 2;
            DrawRectangle(boxX, 18, boxW, 66, Color{14, 10, 18, 205});
            DrawRectangleLines(boxX, 18, boxW, 66, Color{210, 165, 90, 220});
            DrawText(qText, sw / 2 - qw / 2, 26, 28, RAYWHITE);
            const char* sub = "Choose Door A, B, or C  ([E] Open Door)  and walk inside";
            const int subW = MeasureText(sub, 14);
            DrawText(sub, sw / 2 - subW / 2, 60, 14, Color{215, 195, 165, 230});
        }
    }

    // 5. Bottom-left Flashlight & Stamina bar.
    const int barX = 20;
    const int barY = sh - 58;
    const int barW = 220;
    const int barH = 16;
    DrawRectangle(barX - 4, barY - 24, barW + 8, 50, Color{10, 10, 14, 175});
    DrawText(level.GetPlayer().IsFlashlightOn() ? "FLASHLIGHT [F]: ON" : "FLASHLIGHT [F]: OFF",
             barX, barY - 20, 15, level.GetPlayer().IsFlashlightOn() ? Color{245, 235, 175, 255} : GRAY);
    DrawRectangle(barX, barY, barW, barH, Color{35, 35, 42, 220});
    const float stamRatio = level.GetPlayer().Stamina() / Player::kMaxStamina;
    const Color stamColor = level.GetPlayer().IsExhausted() ? Color{215, 70, 70, 255} : Color{185, 225, 245, 255};
    DrawRectangle(barX, barY, static_cast<int>(barW * stamRatio), barH, stamColor);
    DrawRectangleLines(barX, barY, barW, barH, Color{120, 120, 135, 200});

    // 6. Center Crosshair & [E] Open Door prompt.
    if (level.Outcome() == GameOutcome::Playing) {
        const int cx = sw / 2;
        const int cy = sh / 2;
        DrawCircle(cx, cy, 3.0f, Color{245, 245, 245, 190});
        const std::string prompt = level.CurrentInteractPrompt();
        if (!prompt.empty()) {
            const int pw = MeasureText(prompt.c_str(), 22);
            DrawRectangle(cx - pw / 2 - 14, cy + 28, pw + 28, 34, Color{10, 10, 14, 190});
            DrawText(prompt.c_str(), cx - pw / 2, cy + 34, 22, RAYWHITE);
        }
    }
}

void HudRenderer::DrawDoorLabels(const LevelManager& level, const Camera3D& cam) const {
    const int activeStageIdx = level.CurrentStage() - 1;
    const Vec3f camDir = level.GetPlayer().LookDirection();
    const int sw = GetScreenWidth();
    const int sh = GetScreenHeight();

    for (const Door& d : level.Doors()) {
        if (d.StageIndex() != activeStageIdx) {
            continue;
        }
        const Vec3f c = d.Center();
        const float dx = c.x - cam.position.x;
        const float dy = 1.9f - cam.position.y;
        const float dz = c.z - cam.position.z;
        const float dot = dx * camDir.x + dy * camDir.y + dz * camDir.z;
        if (dot <= 0.2f) {
            continue;
        }
        const float dist = std::sqrt(dx * dx + dz * dz);
        if (dist > 15.0f) {
            continue;
        }

        const Vector2 sp = GetWorldToScreen(Vector3{c.x, 1.95f, c.z + 0.08f}, cam);
        if (sp.x < 24.0f || sp.x > static_cast<float>(sw - 24) ||
            sp.y < 24.0f || sp.y > static_cast<float>(sh - 24)) {
            continue;
        }

        const char* line1 = TextFormat("DOOR %c", d.Label());
        const char* line2 = d.AnswerText().c_str();
        const int w1 = MeasureText(line1, 18);
        const int w2 = MeasureText(line2, 26);
        const int boxW = std::max(w1, w2) + 24;
        const int bx = static_cast<int>(sp.x) - boxW / 2;
        const int by = static_cast<int>(sp.y) - 28;

        DrawRectangle(bx, by, boxW, 56, Color{16, 12, 20, 215});
        DrawRectangleLines(bx, by, boxW, 56, Color{235, 190, 95, 240});
        DrawText(line1, static_cast<int>(sp.x) - w1 / 2, by + 5, 18, Color{225, 195, 130, 255});
        DrawText(line2, static_cast<int>(sp.x) - w2 / 2, by + 25, 26, RAYWHITE);
    }
}

} // namespace tle
