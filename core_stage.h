#pragma once

#include <cstdint>
#include <string>
#include <vector>

namespace Chuong2 {

// --- Cau hinh du an & nguong an toan tren iOS ---
constexpr int kSaveVersion = 1;
constexpr const char* kSaveFileName = "GTAV_Chuong2_Save.ini";
constexpr const char* kSaveFilePath = "Documents/GTAV/mods/scripthook/GTAV_Chuong2_Save.ini";

// Ngan sach thiet ke (thiet bi iPhone16,2 co tran OS 6656 MB, giu <= 4096 MB de an toan da may)
constexpr int kSafeRamBudgetMb = 4096;
constexpr int kMaxDynamicEntities = 700;
constexpr int kMaxSpoonerPropsPerFile = 200;

// Khoang cach hysteresis cho Dynamic Streaming
constexpr float kDefaultLoadDistance = 30.0f;
constexpr float kDefaultUnloadDistance = 55.0f;
constexpr int kLogicTickIntervalMs = 300; // Tach khoi render 45 FPS (~22.2 ms/frame)

enum class CharacterId : int {
    Unknown = -1,
    Michael = 0,
    Franklin = 1,
    Trevor = 2
};

struct NeedsState {
    float hunger = 100.0f;   // 0..100
    float thirst = 100.0f;   // 0..100
    float stress = 0.0f;     // 0..100
    float fuel   = 100.0f;   // 0..100 (xe hien tai)
};

struct GameState {
    int saveVersion = kSaveVersion;
    CharacterId currentCharacter = CharacterId::Unknown;

    // Tai chinh & tien trinh (Phase 1..5 se mo rong dan, giu nguyen field cu)
    int64_t bonusCash = 0;
    int ownedApartmentsMask = 0;   // Bitmask can ho so huu
    int ownedGaragesMask = 0;      // Bitmask garage so huu
    bool weedLabUnlocked = false;
    bool chapter2Unlocked = false;

    NeedsState needs{};

    // Trang thai runtime (khong ghi vao file save)
    std::string activeZoneId = "";
    bool menuOpen = false;
    bool inputLocked = false;
    bool debugOverlay = false;
    int managedHandleCount = 0;
    int managedIplCount = 0;
};

inline GameState& State() {
    static GameState instance;
    return instance;
}

} // namespace Chuong2
