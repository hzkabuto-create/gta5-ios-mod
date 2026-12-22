#pragma once

#include "core_state.h"

#include "inc/main.h"
#include "inc/natives.h"
#include "inc/types.h"

#include <cmath>

namespace Chuong2 {

class UiInput {
public:
    // Kiem tra nguoi choi co dung trong tam tuong tac marker khong
    static bool IsPlayerNear(float x, float y, float z, float radius) {
        const Ped player = PLAYER::PLAYER_PED_ID();
        if (!ENTITY::DOES_ENTITY_EXIST(player)) {
            return false;
        }
        const Vector3 pos = ENTITY::GET_ENTITY_COORDS(player, true);
        const float dx = pos.x - x;
        const float dy = pos.y - y;
        const float dz = pos.z - z;
        return (dx * dx + dy * dy + dz * dz) <= (radius * radius);
    }

    // Cho phep mo menu mod khi khong bi khoa input hay chong len menu khac
    static bool CanOpenMenu(const GameState& state) {
        return !state.menuOpen && !state.inputLocked;
    }

    static void SetMenuOpen(GameState& state, bool open) {
        state.menuOpen = open;
        state.inputLocked = open;
    }

    // Ve nen hop UI (goi moi frame trong ham Render)
    static void DrawPanel(float cx, float cy, float w, float h, int r, int g, int b, int a) {
        GRAPHICS::DRAW_RECT(cx, cy, w, h, r, g, b, a);
    }

    // Diem gan marker don gian (khong chiem slot entity)
    static void DrawMarkerDot(float x, float y, float z, int r, int g, int b, int a) {
        GRAPHICS::DRAW_MARKER(
            1, x, y, z - 1.0f,
            0.0f, 0.0f, 0.0f,
            0.0f, 0.0f, 0.0f,
            1.1f, 1.1f, 0.35f,
            r, g, b, a,
            false, false, 2, false, nullptr, nullptr, false
        );
    }
};

} // namespace Chuong2
