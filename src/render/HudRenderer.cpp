#include "render/HudRenderer.hpp"

#include <cmath>

namespace eyes {

void HudRenderer::DrawPlayingHud(const GameSimulation& sim, const Camera3D& playerCam,
                                  bool showMinimap, float timeSec) const {
    const int sw = GetScreenWidth();
    const int sh = GetScreenHeight();

    // Draw 3D-projected answer badges on the 3 active Stage Doors before HUD panels.
    if (!sim.IsEyeVisionActive() && sim.HasMathStages() && !sim.IsExitUnlocked()) {
        DrawStageDoorMarkers(sim, playerCam);
    }

    // Wrong-answer horror red flash.
    if (sim.WrongAnswerFlash() > 0.01f) {
        const unsigned char a = static_cast<unsigned char>(Clamp(sim.WrongAnswerFlash() * 140.0f, 0.0f, 160.0f));
        DrawRectangle(0, 0, sw, sh, Color{190, 10, 18, a});
        const char* warn = "WRONG DOOR! SHE HEARD YOU!";
        const int ww = MeasureText(warn, 28);
        DrawText(warn, sw / 2 - ww / 2, sh / 3, 28, Color{255, 220, 220, 255});
    } else if (sim.StageClearedFlash() > 0.01f) {
        const char* ok = sim.IsExitUnlocked() ? "STAGE 10 CLEARED! EXIT UNLOCKED!" : "CORRECT! NEXT STAGE UNLOCKED";
        const int ow = MeasureText(ok, 26);
        DrawText(ok, sw / 2 - ow / 2, sh / 3, 26, Color{130, 255, 165, 255});
    }

    // Threat red vignette pulse when Krasue is close.
    const float threat = sim.Monster().ThreatLevel();
    if (threat > 0.25f) {
        const float pulse = 0.55f + 0.45f * std::sin(timeSec * (5.0f + threat * 10.0f));
        const unsigned char alpha = static_cast<unsigned char>(Clamp(threat * 105.0f * pulse, 0.0f, 140.0f));
        DrawRectangleLinesEx(Rectangle{0.0f, 0.0f, static_cast<float>(sw), static_cast<float>(sh)},
                             14.0f, Color{190, 12, 22, alpha});
    }

    // Eye-Vision ghostly scanlines & banner.
    if (sim.IsEyeVisionActive()) {
        for (int y = 0; y < sh; y += 6) {
            DrawRectangle(0, y, sw, 2, Color{35, 0, 40, 55});
        }
        DrawRectangleLinesEx(Rectangle{4.0f, 4.0f, static_cast<float>(sw - 8), static_cast<float>(sh - 8)},
                             6.0f, Color{195, 50, 140, 210});
        const char* eyeText = TextFormat("THROUGH HER EYES (%.1fs)  |  [Q / RMB] Return", sim.EyeVisionRemaining());
        const int tw = MeasureText(eyeText, 24);
        DrawRectangle(sw / 2 - tw / 2 - 16, 22, tw + 32, 38, Color{20, 4, 24, 195});
        DrawText(eyeText, sw / 2 - tw / 2, 29, 24, Color{245, 175, 225, 255});
    }

    // Top-left objective & inventory panel.
    DrawRectangle(18, 18, 300, 118, Color{10, 10, 14, 175});
    DrawRectangleLines(18, 18, 300, 118, Color{85, 75, 95, 200});

    if (sim.HasMathStages()) {
        const Color stageColor = sim.IsExitUnlocked() ? Color{120, 245, 145, 255} : Color{255, 215, 110, 255};
        DrawText(TextFormat("STAGE: %d / %d", sim.CurrentStage(), sim.TotalStages()), 32, 26, 22, stageColor);
        DrawText(TextFormat("COMPLETED: %d / %d", sim.StagesCompleted(), sim.TotalStages()), 32, 50, 17, Color{180, 235, 195, 255});
        DrawText(TextFormat("BAGS: %d / %d   |   EYES: %d [Q]", sim.BagsCollected(), sim.TotalBags(), sim.EyeCharges()),
                 32, 74, 16, Color{230, 190, 245, 255});
    } else {
        const Color bagColor = sim.IsExitUnlocked() ? Color{120, 245, 145, 255} : Color{240, 205, 95, 255};
        DrawText(TextFormat("BAGS: %d / %d", sim.BagsCollected(), sim.TotalBags()), 32, 30, 24, bagColor);
        DrawText(TextFormat("EYES: %d   [Q] Peek", sim.EyeCharges()), 32, 62, 20, Color{215, 155, 245, 255});
    }
    if (sim.IsExitUnlocked()) {
        DrawText("ESCAPE TO THE EXIT!", 32, 108, 16, Color{130, 255, 160, 255});
    } else {
        DrawText("[M] Minimap  [ESC] Pause", 32, 108, 15, Color{160, 160, 175, 255});
    }

    // Top-center Mathematics Question banner when math stages are active.
    if (!sim.IsEyeVisionActive() && sim.HasMathStages() && !sim.IsExitUnlocked()) {
        const auto& q = sim.CurrentQuestion();
        const char* qText = TextFormat("STAGE %d / %d:  %s", q.stage, sim.TotalStages(), q.prompt.c_str());
        const int qw = MeasureText(qText, 28);
        const int boxW = std::max(qw + 44, 380);
        const int boxX = sw / 2 - boxW / 2;
        DrawRectangle(boxX, 18, boxW, 66, Color{14, 10, 18, 205});
        DrawRectangleLines(boxX, 18, boxW, 66, Color{210, 165, 90, 220});
        DrawText(qText, sw / 2 - qw / 2, 26, 28, RAYWHITE);
        const char* sub = "Approach Door A, B, or C and press [E] to choose";
        const int subW = MeasureText(sub, 14);
        DrawText(sub, sw / 2 - subW / 2, 60, 14, Color{215, 195, 165, 230});
    }

    // Bottom-left stamina & flashlight status.
    const int barX = 20;
    const int barY = sh - 62;
    const int barW = 220;
    const int barH = 16;
    DrawRectangle(barX - 4, barY - 24, barW + 8, 52, Color{10, 10, 14, 170});
    DrawText(sim.Player().IsFlashlightOn() ? "FLASHLIGHT [F]: ON" : "FLASHLIGHT [F]: OFF",
             barX, barY - 20, 15, sim.Player().IsFlashlightOn() ? Color{245, 235, 175, 255} : GRAY);
    DrawRectangle(barX, barY, barW, barH, Color{35, 35, 42, 220});
    const float staminaRatio = sim.Player().Stamina() / PlayerLogic::kMaxStamina;
    const Color stamColor = sim.Player().IsExhausted() ? Color{215, 70, 70, 255} : Color{185, 225, 245, 255};
    DrawRectangle(barX, barY, static_cast<int>(barW * staminaRatio), barH, stamColor);
    DrawRectangleLines(barX, barY, barW, barH, Color{120, 120, 135, 200});

    // Center crosshair & context interaction prompt.
    if (!sim.IsEyeVisionActive()) {
        const int cx = sw / 2;
        const int cy = sh / 2;
        DrawCircle(cx, cy, 3.0f, Color{245, 245, 245, 190});

        const InteractTarget target = sim.CurrentInteractTarget();
        if (target.kind != InteractKind::None && !target.prompt.empty()) {
            const int pw = MeasureText(target.prompt.c_str(), 22);
            DrawRectangle(cx - pw / 2 - 14, cy + 28, pw + 28, 34, Color{10, 10, 14, 185});
            DrawText(target.prompt.c_str(), cx - pw / 2, cy + 34, 22, RAYWHITE);
        }
    }

    // Signature flashing "RUN!" warning when Krasue is actively hunting or near.
    if (sim.Monster().IsRunWarningActive()) {
        const bool flashOn = std::sin(timeSec * 14.0f) > -0.25f;
        if (flashOn) {
            const int jitterX = static_cast<int>(std::sin(timeSec * 53.0f) * 6.0f);
            const int jitterY = static_cast<int>(std::cos(timeSec * 47.0f) * 4.0f);
            const char* runStr = "RUN!";
            const int rw = MeasureText(runStr, 64);
            DrawText(runStr, sw / 2 - rw / 2 + jitterX, sh / 6 + jitterY, 64, Color{235, 20, 30, 240});
        }
    }

    if (showMinimap) {
        DrawMinimap(sim, sw);
    }
}

void HudRenderer::DrawMinimap(const GameSimulation& sim, int screenW) const {
    const WorldMap& map = sim.Map();
    const int cellPx = 8;
    const int mapW = map.Width() * cellPx;
    const int mapH = map.Height() * cellPx;
    const int ox = screenW - mapW - 18;
    const int oy = 18;

    DrawRectangle(ox - 4, oy - 4, mapW + 8, mapH + 8, Color{8, 8, 12, 200});
    DrawRectangleLines(ox - 4, oy - 4, mapW + 8, mapH + 8, Color{100, 90, 115, 220});

    for (int z = 0; z < map.Height(); ++z) {
        for (int x = 0; x < map.Width(); ++x) {
            const TileType t = map.GetTile(x, z);
            Color c = Color{28, 28, 36, 255};
            if (t == TileType::Wall) c = Color{86, 86, 102, 255};
            else if (t == TileType::Door) c = Color{155, 105, 55, 255};
            else if (t == TileType::Exit) c = sim.IsExitUnlocked() ? GREEN : MAROON;
            DrawRectangle(ox + x * cellPx, oy + z * cellPx, cellPx - 1, cellPx - 1, c);
        }
    }

    for (const auto& item : sim.Collectibles()) {
        if (item.collected) continue;
        const Color c = (item.kind == CollectibleSpawn::Kind::MoneyBag) ? GOLD : VIOLET;
        DrawRectangle(ox + item.cell.x * cellPx + 2, oy + item.cell.z * cellPx + 2, 4, 4, c);
    }

    // Highlight the 3 active Stage Doors on the minimap.
    for (const auto& opt : sim.StageDoors()) {
        if (!opt.active) continue;
        DrawRectangleLines(ox + opt.cell.x * cellPx, oy + opt.cell.z * cellPx, cellPx, cellPx, YELLOW);
    }

    const Vec2i pCell = map.WorldToCell(sim.Player().Position2D());
    const Vec2i mCell = map.WorldToCell(sim.Monster().Position2D());
    DrawCircle(ox + pCell.x * cellPx + cellPx / 2, oy + pCell.z * cellPx + cellPx / 2, 3.2f, SKYBLUE);
    DrawCircle(ox + mCell.x * cellPx + cellPx / 2, oy + mCell.z * cellPx + cellPx / 2, 3.6f, RED);
}

void HudRenderer::DrawStageDoorMarkers(const GameSimulation& sim, const Camera3D& playerCam) const {
    const WorldMap& map = sim.Map();
    const Vec2f pPos = sim.Player().Position2D();
    const Vec3f camDir = sim.Player().LookDirection();
    const int sw = GetScreenWidth();
    const int sh = GetScreenHeight();

    for (const auto& opt : sim.StageDoors()) {
        if (!opt.active) continue;
        const Vec2f dCenter = map.CellToWorldCenter(opt.cell);
        const float dx = dCenter.x - playerCam.position.x;
        const float dy = 1.85f - playerCam.position.y;
        const float dz = dCenter.z - playerCam.position.z;
        const float dot = dx * camDir.x + dy * camDir.y + dz * camDir.z;
        if (dot <= 0.2f) {
            continue; // Behind camera
        }

        const float dist = Distance2D(pPos, dCenter);
        if (dist > 18.0f) {
            continue;
        }

        const Vector2 screenPos = GetWorldToScreen(Vector3{dCenter.x, 1.85f, dCenter.z}, playerCam);
        if (screenPos.x < 20.0f || screenPos.x > static_cast<float>(sw - 20) ||
            screenPos.y < 20.0f || screenPos.y > static_cast<float>(sh - 20)) {
            continue;
        }

        const char* label = TextFormat("DOOR %c : %s", opt.label, opt.answer.c_str());
        const int lw = MeasureText(label, 22);
        const int bx = static_cast<int>(screenPos.x) - lw / 2 - 12;
        const int by = static_cast<int>(screenPos.y) - 18;
        DrawRectangle(bx, by, lw + 24, 34, Color{18, 12, 22, 215});
        DrawRectangleLines(bx, by, lw + 24, 34, Color{240, 195, 95, 240});
        DrawText(label, bx + 12, by + 6, 22, Color{255, 225, 130, 255});
    }
}

void HudRenderer::DrawJumpscareOverlay(float progress) const {
    const int sw = GetScreenWidth();
    const int sh = GetScreenHeight();
    const float flash = std::sin(progress * 45.0f) > 0.0f ? 0.35f : 0.12f;
    DrawRectangle(0, 0, sw, sh, Color{180, 0, 10, static_cast<unsigned char>(flash * 255.0f)});
}

} // namespace eyes

