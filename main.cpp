#include "inc/main.h"
#include "inc/natives.h"
#include "inc/types.h"
#include "inc/enums.h"

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <cmath>

#ifndef TRUE
#define TRUE 1
#endif
#ifndef FALSE
#define FALSE 0
#endif
#ifndef DLL_PROCESS_ATTACH
#define DLL_PROCESS_ATTACH 1
#endif
#ifndef DLL_PROCESS_DETACH
#define DLL_PROCESS_DETACH 0
#endif

// ============================================================================
// CẤU HÌNH ĐIỀU KHIỂN CẢM ỨNG IPHONE (KHÔNG CẦN BẬT ĐIỆN THOẠI KHI MỞ MENU)
// ============================================================================
#define INPUT_CONTEXT      51   // E / D-Pad Phải (1 lần: tương tác | 2 lần nhanh: mở SPA II Hub)
#define INPUT_PHONE_UP     172  // D-Pad Lên (khi mở ĐT / tay cầm)
#define INPUT_PHONE_DOWN   173  // D-Pad Xuống
#define INPUT_PHONE_SELECT 176  // A (khi mở ĐT / tay cầm)
#define INPUT_PHONE_CANCEL 177  // B (khi mở ĐT / tay cầm)

// Nút luôn hiện trên màn hình cảm ứng iPhone khi đi bộ (không cần bật ĐT)
#define INPUT_TOUCH_UP     23   // Y / Lên xe -> Lên
#define INPUT_TOUCH_DOWN   22   // X / Nhảy   -> Xuống
#define INPUT_TOUCH_SELECT 21   // A / Chạy   -> Chọn
#define INPUT_TOUCH_BACK   140  // B / Đấm    -> Quay lại / Đóng

#define USE_SAFE_BLIP_ICON 1

// Nội thất gốc 10-Car Garage (luôn có sẵn trên iOS, không cần DLC)
static const float kGarageCenterX   = 228.5f;
static const float kGarageCenterY   = -990.0f;
static const float kGarageCenterZ   = -99.0f;
static const float kGarageExitWalkX = 228.5f;
static const float kGarageExitWalkY = -978.0f;
static const float kGarageExitWalkZ = -99.0f;
static const float kGarageExitWalkH = 180.0f;
static const float kGarageMgmtX     = 228.5f;
static const float kGarageMgmtY     = -984.5f;
static const float kGarageMgmtZ     = -99.0f;
static const float kGarageToAptX    = 228.5f;
static const float kGarageToAptY    = -973.5f;
static const float kGarageToAptZ    = -99.0f;

// Nội thất gốc Căn Hộ (Low-End Apt 2013: 261.46, -998.82, -99.01 — luôn có sẵn trên iOS)
static const float kAptCenterX      = 261.46f;
static const float kAptCenterY      = -998.82f;
static const float kAptCenterZ      = -99.01f;
static const float kAptExitX        = 266.00f;
static const float kAptExitY        = -1007.40f;
static const float kAptExitZ        = -101.00f;
static const float kAptToGarageX    = 262.40f;
static const float kAptToGarageY    = -1004.20f;
static const float kAptToGarageZ    = -101.00f;

static const int   kMaxProperties    = 6;
static const int   kMaxCarsPerGarage = 10;
static const int   kMaxMechanicList  = 60;
static const int   kVisibleListRows  = 6;
static const DWORD kDoubleTapMs      = 450;
static const DWORD kMechanicCdMs     = 10000;

static const char* kPresetPlates[] = {
    "SPA2 IOS", "VIP 001", "LOS SAN", "GTAV RP", "CLEAN", "FAST 99", "NIGHT"
};
static const int kNumPresetPlates = (int)(sizeof(kPresetPlates) / sizeof(kPresetPlates[0]));

// ============================================================================
// CẤU TRÚC DỮ LIỆU
// ============================================================================
struct Vec3f { float x, y, z; };
struct SlotCoord { float x, y, z, heading; };

struct SavedCar {
    bool  used;
    Hash  model;
    int   primaryColor;
    int   secondaryColor;
    char  plate[16];
};

struct Property {
    const char* name;
    int   price;
    int   dailyRent;
    bool  hasApartment;  // true = có cả Nhà Ở lẫn Garage 10 xe; false = chỉ Garage
    Vec3f housePos;      // Cửa trước nhà / nơi bấm mua & đi bộ ra ngoài
    Vec3f garagePos;     // Điểm lái xe vào Garage
    Vec3f exitDrivePos;  // Điểm xe xuất hiện ngoài đường khi lái ra
    float exitDriveHeading;
    int   ownerChar;     // -1 = chưa mua, 0 = Michael, 1 = Franklin, 2 = Trevor
    bool  isRenting;
    Blip  blip;
    SavedCar cars[kMaxCarsPerGarage];
};

struct SaveHeader { char magic[4]; int version; int propCount; };
struct SavedPropertyData { int ownerChar; bool isRenting; SavedCar cars[kMaxCarsPerGarage]; };
struct MechanicEntry { int propIdx; int slotIdx; };

enum MenuMode {
    MENU_NONE = 0,
    MENU_DOOR,
    MENU_HUB_MAIN,
    MENU_HUB_PROPERTIES,
    MENU_HUB_PROP_ACTIONS,
    MENU_HUB_MECHANIC,
    MENU_GARAGE_MANAGE,
    MENU_GARAGE_SLOT_ACTION,
    MENU_GARAGE_SWAP_TARGET
};

static const SlotCoord g_GarageSlotCoords[kMaxCarsPerGarage] = {
    { 223.4f, -1001.0f, -99.0f, 270.0f }, { 223.4f,  -996.0f, -99.0f, 270.0f },
    { 223.4f,  -991.0f, -99.0f, 270.0f }, { 223.4f,  -986.0f, -99.0f, 270.0f },
    { 223.4f,  -981.0f, -99.0f, 270.0f }, { 233.3f, -1001.0f, -99.0f,  90.0f },
    { 233.3f,  -996.0f, -99.0f,  90.0f }, { 233.3f,  -991.0f, -99.0f,  90.0f },
    { 233.3f,  -986.0f, -99.0f,  90.0f }, { 233.3f,  -981.0f, -99.0f,  90.0f },
};

static Property g_Properties[kMaxProperties] = {
    { "Eclipse Towers Penthouse", 500000, 4500, true,  { -773.4f,   312.0f,  85.70f }, { -796.6f,   303.2f,  85.70f }, { -793.2f,   298.5f,  85.70f }, 180.0f, -1, false, 0, {} },
    { "3 Alta Street Apt 57",     220000, 2200, true,  { -262.8f,  -965.4f,  31.22f }, { -284.5f,  -989.5f,  24.13f }, { -289.0f,  -994.0f,  24.13f }, 160.0f, -1, false, 0, {} },
    { "Del Perro Heights Apt 4",  200000, 2000, true,  {-1447.0f,  -538.0f,  34.74f }, {-1452.5f,  -514.2f,  31.50f }, {-1456.0f,  -509.0f,  31.50f },  35.0f, -1, false, 0, {} },
    { "3655 Wild Oats Drive",     800000, 6500, true,  { -174.3f,   497.8f, 137.65f }, { -172.8f,   483.2f, 137.65f }, { -168.0f,   478.0f, 137.65f }, 190.0f, -1, false, 0, {} },
    { "Unit 2 Popular St Garage", 150000, 1500, false, {  851.5f, -1023.4f,  27.60f }, {  851.5f, -1023.4f,  27.60f }, {  845.0f, -1020.0f,  27.60f },  90.0f, -1, false, 0, {} },
    { "4401 Procopio Dr House",   165000, 1600, true,  {  -14.8f,  6654.2f,  31.50f }, {  -23.5f,  6645.0f,  31.20f }, {  -28.0f,  6640.0f,  31.20f }, 135.0f, -1, false, 0, {} },
};

static MenuMode g_MenuMode          = MENU_NONE;
static int      g_MenuCursor        = 0;
static int      g_SelectedPropIdx   = -1;
static int      g_SelectedSlotIdx   = 0;
static int      g_CurrentPropIdx    = -1;
static int      g_LastRentDay       = -1;
static int      g_PinnedInteriorId  = 0;
static int      g_PinnedAptId       = 0;
static bool     g_InGarage          = false;
static bool     g_InApartment       = false;
static Vehicle  g_SpawnedCars[kMaxCarsPerGarage] = {};
static Vehicle  g_LastDeliveredVeh  = 0;
static DWORD    g_LastContextTapMs  = 0;
static DWORD    g_MechanicReadyMs   = 0;
static MechanicEntry g_MechanicList[kMaxMechanicList] = {};
static int      g_MechanicCount     = 0;

// ============================================================================
// HÀM TIỆN ÍCH
// ============================================================================
static float DistXYSq(float x1, float y1, float x2, float y2) {
    float dx = x1 - x2, dy = y1 - y2;
    return dx * dx + dy * dy;
}

static bool IsNear2D(float x1, float y1, float z1, float x2, float y2, float z2, float rXY, float maxDZ) {
    return (DistXYSq(x1, y1, x2, y2) <= rXY * rXY) && (std::fabs(z1 - z2) <= maxDZ);
}

static bool ControlJustPressed(int control) {
    return (CONTROLS::IS_CONTROL_JUST_PRESSED(0, control) != FALSE) ||
           (CONTROLS::IS_DISABLED_CONTROL_JUST_PRESSED(0, control) != FALSE);
}

// Khóa tạm các nút cảm ứng khi mở menu để không bị nhảy/đấm/lên xe nhầm
static void LockMenuControls() {
    CONTROLS::DISABLE_CONTROL_ACTION(0, INPUT_TOUCH_UP, TRUE);
    CONTROLS::DISABLE_CONTROL_ACTION(0, INPUT_TOUCH_DOWN, TRUE);
    CONTROLS::DISABLE_CONTROL_ACTION(0, INPUT_TOUCH_SELECT, TRUE);
    CONTROLS::DISABLE_CONTROL_ACTION(0, INPUT_TOUCH_BACK, TRUE);
    CONTROLS::DISABLE_CONTROL_ACTION(0, 24, TRUE); // Attack
    CONTROLS::DISABLE_CONTROL_ACTION(0, 25, TRUE); // Aim
}

static bool MenuUpPressed()     { return ControlJustPressed(INPUT_TOUCH_UP)     || ControlJustPressed(INPUT_PHONE_UP); }
static bool MenuDownPressed()   { return ControlJustPressed(INPUT_TOUCH_DOWN)   || ControlJustPressed(INPUT_PHONE_DOWN); }
static bool MenuSelectPressed() { return ControlJustPressed(INPUT_TOUCH_SELECT) || ControlJustPressed(INPUT_PHONE_SELECT); }
static bool MenuBackPressed()   { return ControlJustPressed(INPUT_TOUCH_BACK)   || ControlJustPressed(INPUT_PHONE_CANCEL); }

static void ShowNotification(const char* msg) {
    UI::_SET_NOTIFICATION_TEXT_ENTRY((char*)"STRING");
    UI::_ADD_TEXT_COMPONENT_STRING((char*)msg);
    UI::_DRAW_NOTIFICATION(FALSE, TRUE);
}

static void ShowHelp(const char* msg) {
    UI::_SET_TEXT_COMPONENT_FORMAT((char*)"STRING");
    UI::_ADD_TEXT_COMPONENT_STRING((char*)msg);
    UI::_DISPLAY_HELP_TEXT_FROM_STRING_LABEL(0, FALSE, TRUE, -1);
}

static void DrawText2D(const char* text, float x, float y, float scale,
                       int r, int g, int b, int a, bool center) {
    UI::SET_TEXT_FONT(0);
    UI::SET_TEXT_PROPORTIONAL(TRUE);
    UI::SET_TEXT_SCALE(0.0f, scale);
    UI::SET_TEXT_COLOUR(r, g, b, a);
    UI::SET_TEXT_DROP_SHADOW();
    UI::SET_TEXT_OUTLINE();
    UI::SET_TEXT_CENTRE(center ? TRUE : FALSE);
    UI::_SET_TEXT_ENTRY((char*)"STRING");
    UI::_ADD_TEXT_COMPONENT_STRING((char*)text);
    UI::_DRAW_TEXT(x, y);
}

static void DrawSafeMarker(float x, float y, float z, int r, int g, int b, int a, float scaleXY = 1.60f, float scaleZ = 1.00f) {
    GRAPHICS::DRAW_MARKER(1, x, y, z - 0.65f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f,
                          scaleXY, scaleXY, scaleZ, r, g, b, a, FALSE, FALSE, 2, FALSE, NULL, NULL, FALSE);
}

static const char* GetVehicleDisplayNameSafe(Hash model) {
    if (model == 0) return "Xe";
    char* gxt = VEHICLE::GET_DISPLAY_NAME_FROM_VEHICLE_MODEL(model);
    if (!gxt || gxt[0] == '\0') return "Xe";
    char* label = UI::_GET_LABEL_TEXT(gxt);
    if (label && label[0] != '\0' && std::strcmp(label, "NULL") != 0) return label;
    return gxt;
}

static int CountOwnedCars(const Property& p) {
    int n = 0;
    for (int i = 0; i < kMaxCarsPerGarage; ++i) if (p.cars[i].used) ++n;
    return n;
}

static int GetCurrentCharIndex() {
    Hash model = ENTITY::GET_ENTITY_MODEL(PLAYER::PLAYER_PED_ID());
    if (model == GAMEPLAY::GET_HASH_KEY((char*)"player_zero")) return 0;
    if (model == GAMEPLAY::GET_HASH_KEY((char*)"player_one"))  return 1;
    if (model == GAMEPLAY::GET_HASH_KEY((char*)"player_two"))  return 2;
    return 1;
}

static Hash GetCashStatHash(int charIdx) {
    if (charIdx == 0) return GAMEPLAY::GET_HASH_KEY((char*)"SP0_TOTAL_CASH");
    if (charIdx == 2) return GAMEPLAY::GET_HASH_KEY((char*)"SP2_TOTAL_CASH");
    return GAMEPLAY::GET_HASH_KEY((char*)"SP1_TOTAL_CASH");
}

static int GetCharCash(int charIdx) {
    int cash = 0;
    STATS::STAT_GET_INT(GetCashStatHash(charIdx), &cash, -1);
    return cash;
}

static void AddCharCash(int charIdx, int amount) {
    int cash = GetCharCash(charIdx) + amount;
    if (cash < 0) cash = 0;
    STATS::STAT_SET_INT(GetCashStatHash(charIdx), cash, TRUE);
}

static bool CanInteract() {
    return !UI::IS_PAUSE_MENU_ACTIVE() && !CAM::IS_SCREEN_FADED_OUT() && !CUTSCENE::IS_CUTSCENE_PLAYING();
}

// ============================================================================
// LƯU / TẢI DỮ LIỆU
// ============================================================================
static FILE* OpenSaveFile(const char* mode) {
    const char* home = std::getenv("HOME");
    if (home && home[0] != '\0') {
        char docPath[512];
        std::snprintf(docPath, sizeof(docPath), "%s/Documents/GTAV/mods/scripthook/scripts/SPA2_Garage_iOS.dat", home);
        FILE* f = std::fopen(docPath, mode);
        if (f) return f;
        std::snprintf(docPath, sizeof(docPath), "%s/Documents/SPA2_Garage_iOS.dat", home);
        f = std::fopen(docPath, mode);
        if (f) return f;
    }
    FILE* f = std::fopen("scripts/SPA2_Garage_iOS.dat", mode);
    return f ? f : std::fopen("SPA2_Garage_iOS.dat", mode);
}

static void SaveGarageData() {
    FILE* f = OpenSaveFile("wb");
    if (!f) return;
    SaveHeader hdr = { {'S','P','A','2'}, 2, kMaxProperties };
    std::fwrite(&hdr, sizeof(hdr), 1, f);
    for (int i = 0; i < kMaxProperties; ++i) {
        SavedPropertyData d = { g_Properties[i].ownerChar, g_Properties[i].isRenting, {} };
        std::memcpy(d.cars, g_Properties[i].cars, sizeof(d.cars));
        std::fwrite(&d, sizeof(d), 1, f);
    }
    std::fclose(f);
}

static void LoadGarageData() {
    FILE* f = OpenSaveFile("rb");
    if (!f) return;
    SaveHeader hdr = {};
    if (std::fread(&hdr, sizeof(hdr), 1, f) != 1 || std::memcmp(hdr.magic, "SPA2", 4) != 0 ||
        hdr.version != 2 || hdr.propCount != kMaxProperties) { std::fclose(f); return; }
    for (int i = 0; i < kMaxProperties; ++i) {
        SavedPropertyData d = {};
        if (std::fread(&d, sizeof(d), 1, f) == 1) {
            g_Properties[i].ownerChar = d.ownerChar;
            g_Properties[i].isRenting = d.isRenting;
            std::memcpy(g_Properties[i].cars, d.cars, sizeof(d.cars));
        }
    }
    std::fclose(f);
}

static void RefreshBlips() {
    for (int i = 0; i < kMaxProperties; ++i) {
        Property& p = g_Properties[i];
        if (p.blip && UI::DOES_BLIP_EXIST(p.blip)) UI::REMOVE_BLIP(&p.blip);
        p.blip = UI::ADD_BLIP_FOR_COORD(p.housePos.x, p.housePos.y, p.housePos.z);
        UI::SET_BLIP_SPRITE(p.blip, 40);
        UI::SET_BLIP_SCALE(p.blip, 0.80f);
        UI::SET_BLIP_AS_SHORT_RANGE(p.blip, TRUE);
        if (p.ownerChar == 0)      UI::SET_BLIP_COLOUR(p.blip, 3);  // Michael: xanh dương
        else if (p.ownerChar == 1) UI::SET_BLIP_COLOUR(p.blip, 2);  // Franklin: xanh lá
        else if (p.ownerChar == 2) UI::SET_BLIP_COLOUR(p.blip, 17); // Trevor: cam
        else                       UI::SET_BLIP_COLOUR(p.blip, 0);  // Chưa mua: trắng (gốc)
        UI::BEGIN_TEXT_COMMAND_SET_BLIP_NAME((char*)"STRING");
        UI::_ADD_TEXT_COMPONENT_STRING((char*)p.name);
        UI::END_TEXT_COMMAND_SET_BLIP_NAME(p.blip);
    }
}

// ============================================================================
// NỘI THẤT CĂN HỘ, GARAGE 10 XE & THỢ MÁY
// ============================================================================
static void ClearGarageCars() {
    for (int i = 0; i < kMaxCarsPerGarage; ++i) {
        if (g_SpawnedCars[i] && ENTITY::DOES_ENTITY_EXIST(g_SpawnedCars[i])) {
            ENTITY::SET_ENTITY_AS_MISSION_ENTITY(g_SpawnedCars[i], TRUE, TRUE);
            VEHICLE::DELETE_VEHICLE(&g_SpawnedCars[i]);
        }
        g_SpawnedCars[i] = 0;
    }
}

static Vehicle SpawnSavedCar(const SavedCar& sc, float x, float y, float z, float heading) {
    if (!sc.used || sc.model == 0) return 0;
    if (!STREAMING::IS_MODEL_IN_CDIMAGE(sc.model) || !STREAMING::IS_MODEL_A_VEHICLE(sc.model)) return 0;
    STREAMING::REQUEST_MODEL(sc.model);
    int tries = 0;
    while (!STREAMING::HAS_MODEL_LOADED(sc.model) && tries < 40) { scriptWait(25); ++tries; }
    if (!STREAMING::HAS_MODEL_LOADED(sc.model)) return 0;
    Vehicle veh = VEHICLE::CREATE_VEHICLE(sc.model, x, y, z, heading, FALSE, TRUE);
    if (veh && ENTITY::DOES_ENTITY_EXIST(veh)) {
        VEHICLE::SET_VEHICLE_ON_GROUND_PROPERLY(veh);
        VEHICLE::SET_VEHICLE_COLOURS(veh, sc.primaryColor, sc.secondaryColor);
        if (sc.plate[0] != '\0') VEHICLE::SET_VEHICLE_NUMBER_PLATE_TEXT(veh, (char*)sc.plate);
        VEHICLE::SET_VEHICLE_DIRT_LEVEL(veh, 0.0f);
        ENTITY::SET_ENTITY_AS_MISSION_ENTITY(veh, TRUE, TRUE);
    }
    STREAMING::SET_MODEL_AS_NO_LONGER_NEEDED(sc.model);
    return veh;
}

static void RespawnGarageSlot(int propIdx, int slotIdx) {
    if (propIdx < 0 || propIdx >= kMaxProperties || slotIdx < 0 || slotIdx >= kMaxCarsPerGarage) return;
    if (g_SpawnedCars[slotIdx] && ENTITY::DOES_ENTITY_EXIST(g_SpawnedCars[slotIdx])) {
        ENTITY::SET_ENTITY_AS_MISSION_ENTITY(g_SpawnedCars[slotIdx], TRUE, TRUE);
        VEHICLE::DELETE_VEHICLE(&g_SpawnedCars[slotIdx]);
    }
    g_SpawnedCars[slotIdx] = 0;
    if (g_Properties[propIdx].cars[slotIdx].used) {
        const SlotCoord& sc = g_GarageSlotCoords[slotIdx];
        g_SpawnedCars[slotIdx] = SpawnSavedCar(g_Properties[propIdx].cars[slotIdx], sc.x, sc.y, sc.z, sc.heading);
    }
}

static void EnsureInteriorAt(float x, float y, float z, int* outPinned) {
    STREAMING::REQUEST_COLLISION_AT_COORD(x, y, z);
    int id = INTERIOR::GET_INTERIOR_AT_COORDS(x, y, z);
    if (id != 0) {
        *outPinned = id;
        INTERIOR::_0x2CA429C029CCF247(id);
        INTERIOR::REFRESH_INTERIOR(id);
        int tries = 0;
        while (!INTERIOR::IS_INTERIOR_READY(id) && tries < 40) { scriptWait(25); ++tries; }
    }
}

static void ReleaseInteriors() {
    if (g_PinnedInteriorId != 0) { INTERIOR::UNPIN_INTERIOR(g_PinnedInteriorId); g_PinnedInteriorId = 0; }
    if (g_PinnedAptId != 0)      { INTERIOR::UNPIN_INTERIOR(g_PinnedAptId);      g_PinnedAptId = 0; }
}

static void EnterApartment(int propIdx) {
    if (propIdx < 0 || propIdx >= kMaxProperties) return;
    Ped ped = PLAYER::PLAYER_PED_ID();
    CAM::DO_SCREEN_FADE_OUT(250);
    scriptWait(300);
    ClearGarageCars();
    ReleaseInteriors();
    EnsureInteriorAt(kAptCenterX, kAptCenterY, kAptCenterZ, &g_PinnedAptId);
    ENTITY::SET_ENTITY_COORDS_NO_OFFSET(ped, kAptExitX, kAptExitY, kAptExitZ + 0.5f, FALSE, FALSE, FALSE);
    ENTITY::SET_ENTITY_HEADING(ped, 0.0f);
    g_InGarage = false;
    g_InApartment = true;
    g_CurrentPropIdx = propIdx;
    scriptWait(200);
    CAM::DO_SCREEN_FADE_IN(300);
    ShowNotification("~g~Da vao Can Ho! Cot xanh la de xuong Garage.");
}

static void EnterGarage(int propIdx, int parkVehicleSlot) {
    if (propIdx < 0 || propIdx >= kMaxProperties) return;
    Property& p = g_Properties[propIdx];
    Ped ped = PLAYER::PLAYER_PED_ID();
    CAM::DO_SCREEN_FADE_OUT(250);
    scriptWait(300);
    ReleaseInteriors();
    EnsureInteriorAt(kGarageCenterX, kGarageCenterY, kGarageCenterZ, &g_PinnedInteriorId);
    ClearGarageCars();
    for (int i = 0; i < kMaxCarsPerGarage; ++i) {
        if (p.cars[i].used) {
            const SlotCoord& sc = g_GarageSlotCoords[i];
            g_SpawnedCars[i] = SpawnSavedCar(p.cars[i], sc.x, sc.y, sc.z, sc.heading);
        }
    }
    if (parkVehicleSlot >= 0 && parkVehicleSlot < kMaxCarsPerGarage && g_SpawnedCars[parkVehicleSlot]) {
        const SlotCoord& sc = g_GarageSlotCoords[parkVehicleSlot];
        ENTITY::SET_ENTITY_COORDS_NO_OFFSET(ped, sc.x + 1.8f, sc.y, sc.z + 0.2f, FALSE, FALSE, FALSE);
        ENTITY::SET_ENTITY_HEADING(ped, sc.heading);
    } else {
        ENTITY::SET_ENTITY_COORDS_NO_OFFSET(ped, kGarageExitWalkX, kGarageExitWalkY, kGarageExitWalkZ + 0.2f, FALSE, FALSE, FALSE);
        ENTITY::SET_ENTITY_HEADING(ped, kGarageExitWalkH);
    }
    g_InApartment = false;
    g_InGarage = true;
    g_CurrentPropIdx = propIdx;
    scriptWait(200);
    CAM::DO_SCREEN_FADE_IN(300);
    ShowNotification("~b~Da vao Garage 10 xe! Vao cot xanh de quan ly.");
}

static void ExitToStreet(int driveOutSlot) {
    if (g_CurrentPropIdx < 0 || g_CurrentPropIdx >= kMaxProperties) {
        g_InGarage = false; g_InApartment = false; return;
    }
    Property& p = g_Properties[g_CurrentPropIdx];
    Ped ped = PLAYER::PLAYER_PED_ID();
    SavedCar driveCar = {};
    bool drivingOut = (g_InGarage && driveOutSlot >= 0 && driveOutSlot < kMaxCarsPerGarage && p.cars[driveOutSlot].used);
    if (drivingOut) {
        driveCar = p.cars[driveOutSlot];
        p.cars[driveOutSlot].used = false;
        SaveGarageData();
    }

    CAM::DO_SCREEN_FADE_OUT(250);
    scriptWait(300);
    ClearGarageCars();
    ReleaseInteriors();

    if (drivingOut) {
        Vehicle outVeh = SpawnSavedCar(driveCar, p.exitDrivePos.x, p.exitDrivePos.y, p.exitDrivePos.z, p.exitDriveHeading);
        if (outVeh && ENTITY::DOES_ENTITY_EXIST(outVeh)) {
            PED::SET_PED_INTO_VEHICLE(ped, outVeh, -1);
            g_LastDeliveredVeh = outVeh;
            ENTITY::SET_ENTITY_AS_NO_LONGER_NEEDED(&outVeh);
        } else {
            ENTITY::SET_ENTITY_COORDS_NO_OFFSET(ped, p.housePos.x, p.housePos.y, p.housePos.z + 0.4f, FALSE, FALSE, FALSE);
        }
    } else {
        // Đi bộ ra ngoài: trả về trước cửa chính housePos (tránh đẩy vào ngõ cụt cửa cuốn garage)
        Vec3f outPos = p.hasApartment ? p.housePos : p.exitDrivePos;
        ENTITY::SET_ENTITY_COORDS_NO_OFFSET(ped, outPos.x, outPos.y, outPos.z + 0.4f, FALSE, FALSE, FALSE);
    }

    g_InGarage = false;
    g_InApartment = false;
    g_CurrentPropIdx = -1;
    scriptWait(200);
    CAM::DO_SCREEN_FADE_IN(300);
}

static void TeleportToPropertyDoor(int propIdx) {
    if (propIdx < 0 || propIdx >= kMaxProperties) return;
    if (g_InGarage || g_InApartment) {
        ClearGarageCars(); ReleaseInteriors();
        g_InGarage = false; g_InApartment = false; g_CurrentPropIdx = -1;
    }
    Property& p = g_Properties[propIdx];
    Ped ped = PLAYER::PLAYER_PED_ID();
    CAM::DO_SCREEN_FADE_OUT(200); scriptWait(250);
    ENTITY::SET_ENTITY_COORDS_NO_OFFSET(ped, p.housePos.x, p.housePos.y, p.housePos.z + 0.4f, FALSE, FALSE, FALSE);
    scriptWait(150); CAM::DO_SCREEN_FADE_IN(250);
    ShowNotification(p.name);
}

static void ParkCurrentVehicleIntoGarage(int propIdx) {
    Ped ped = PLAYER::PLAYER_PED_ID();
    if (!PED::IS_PED_IN_ANY_VEHICLE(ped, FALSE)) return;
    Property& p = g_Properties[propIdx];
    int freeSlot = -1;
    for (int i = 0; i < kMaxCarsPerGarage; ++i) if (!p.cars[i].used) { freeSlot = i; break; }
    if (freeSlot == -1) { ShowNotification("~r~Garage da day 10 xe!"); return; }

    Vehicle veh = PED::GET_VEHICLE_PED_IS_IN(ped, FALSE);
    SavedCar& sc = p.cars[freeSlot];
    sc.used = true;
    sc.model = ENTITY::GET_ENTITY_MODEL(veh);
    VEHICLE::GET_VEHICLE_COLOURS(veh, &sc.primaryColor, &sc.secondaryColor);
    const char* plate = VEHICLE::GET_VEHICLE_NUMBER_PLATE_TEXT(veh);
    if (plate) { std::strncpy(sc.plate, plate, sizeof(sc.plate) - 1); sc.plate[sizeof(sc.plate) - 1] = '\0'; }
    else sc.plate[0] = '\0';

    // SỬA TRIỆT ĐỂ LỖI NHÂN ĐÔI XE: đánh dấu Mission Entity trước khi xóa xe ngoài đường!
    if (veh == g_LastDeliveredVeh) g_LastDeliveredVeh = 0;
    ENTITY::SET_ENTITY_AS_MISSION_ENTITY(veh, TRUE, TRUE);
    AI::TASK_LEAVE_VEHICLE(ped, veh, 16);
    ENTITY::SET_ENTITY_VISIBLE(veh, FALSE, FALSE);
    scriptWait(50);
    if (ENTITY::DOES_ENTITY_EXIST(veh)) VEHICLE::DELETE_VEHICLE(&veh);

    SaveGarageData();
    char buf[96];
    std::snprintf(buf, sizeof(buf), "~g~Da cat xe vao o so %d trong Garage.", freeSlot + 1);
    ShowNotification(buf);
    EnterGarage(propIdx, freeSlot);
}
static void RebuildMechanicList(int myChar) {
    g_MechanicCount = 0;
    for (int i = 0; i < kMaxProperties; ++i) {
        if (g_Properties[i].ownerChar != myChar) continue;
        for (int s = 0; s < kMaxCarsPerGarage; ++s) {
            if (g_Properties[i].cars[s].used && g_MechanicCount < kMaxMechanicList) {
                g_MechanicList[g_MechanicCount].propIdx = i;
                g_MechanicList[g_MechanicCount].slotIdx = s;
                ++g_MechanicCount;
            }
        }
    }
}

static void DeliverCarByMechanic(int propIdx, int slotIdx) {
    DWORD now = GAMEPLAY::GET_GAME_TIMER();
    if (now < g_MechanicReadyMs) {
        DWORD waitSec = (g_MechanicReadyMs - now + 999) / 1000;
        char buf[96];
        std::snprintf(buf, sizeof(buf), "~y~Tho may dang ban, doi them %u giay.", (unsigned int)waitSec);
        ShowNotification(buf); return;
    }
    Property& p = g_Properties[propIdx];
    if (!p.cars[slotIdx].used) return;
    if (g_InGarage || g_InApartment) { ShowNotification("~y~Hay ra duong truoc khi goi tho may."); return; }

    Ped ped = PLAYER::PLAYER_PED_ID();
    Vector3 pos = ENTITY::GET_ENTITY_COORDS(ped, TRUE);
    Vector3 spawnPos = ENTITY::GET_OFFSET_FROM_ENTITY_IN_WORLD_COORDS(ped, 0.0f, 6.0f, 0.5f);
    float spawnHeading = ENTITY::GET_ENTITY_HEADING(ped);
    Vector3 roadPos = {}; float roadH = spawnHeading;
    if (PATHFIND::GET_CLOSEST_VEHICLE_NODE_WITH_HEADING(pos.x, pos.y, pos.z, &roadPos, &roadH, 1, 3.0f, 0)) {
        spawnPos = roadPos; spawnHeading = roadH;
    }

    SavedCar sc = p.cars[slotIdx];
    Vehicle veh = SpawnSavedCar(sc, spawnPos.x, spawnPos.y, spawnPos.z + 0.3f, spawnHeading);
    if (!veh || !ENTITY::DOES_ENTITY_EXIST(veh)) { ShowNotification("~r~Khong the giao xe nay."); return; }
    p.cars[slotIdx].used = false;
    SaveGarageData();
    g_LastDeliveredVeh = veh;
    g_MechanicReadyMs = now + kMechanicCdMs;
    ENTITY::SET_ENTITY_AS_NO_LONGER_NEEDED(&veh);

    char msg[128];
    std::snprintf(msg, sizeof(msg), "~g~Tho may da giao %s ra duong gan ban!", GetVehicleDisplayNameSafe(sc.model));
    ShowNotification(msg);
}

// ============================================================================
// MENU (HỖ TRỢ CẢ NÚT CẢM ỨNG KHÔNG CẦN BẬT ĐT LẪN D-PAD ĐT)
// ============================================================================
static void DrawMenuPanel(const char* title, int rowCount, int rHead, int gHead, int bHead) {
    const float bx = 0.50f, by = 0.16f, bw = 0.44f;
    const float bh = 0.056f + rowCount * 0.036f + 0.044f;
    GRAPHICS::DRAW_RECT(bx, by + bh * 0.5f, bw, bh, 14, 18, 24, 226);
    GRAPHICS::DRAW_RECT(bx, by + 0.022f, bw, 0.044f, rHead, gHead, bHead, 240);
    DrawText2D(title, bx, by + 0.008f, 0.37f, 255, 255, 255, 255, true);
    DrawText2D("Y:Len  |  X:Xuong  |  A:Chon  |  B:Dong", bx, by + bh - 0.028f, 0.27f, 200, 220, 240, 245, true);
}

static void DrawMenuRow(int visRow, const char* text, bool selected, int rSel = 120, int gSel = 255, int bSel = 150) {
    const float bx = 0.50f, ry = 0.222f + visRow * 0.036f;
    if (selected) GRAPHICS::DRAW_RECT(bx, ry + 0.012f, 0.42f, 0.032f, 45, 65, 85, 195);
    DrawText2D(text, bx, ry, 0.32f, selected ? rSel : 230, selected ? gSel : 230, selected ? bSel : 230, 255, true);
}

static void HandleMenuListNav(int itemCount) {
    if (itemCount <= 0) return;
    if (MenuUpPressed())   g_MenuCursor = (g_MenuCursor - 1 + itemCount) % itemCount;
    if (MenuDownPressed()) g_MenuCursor = (g_MenuCursor + 1) % itemCount;
}

static void CloseAllMenus() { g_MenuMode = MENU_NONE; g_MenuCursor = 0; }

static void RenderActiveMenu() {
    LockMenuControls();
    int myChar = GetCurrentCharIndex();

    if (g_MenuMode == MENU_DOOR) {
        if (g_SelectedPropIdx < 0 || g_SelectedPropIdx >= kMaxProperties) { CloseAllMenus(); return; }
        Property& p = g_Properties[g_SelectedPropIdx];
        bool owned = (p.ownerChar == myChar);
        if (!owned) {
            DrawMenuPanel(p.name, 2, 28, 120, 72);
            char line[128];
            std::snprintf(line, sizeof(line), "Mua %s ($%d)", p.hasApartment ? "Can Ho & Garage" : "Garage", p.price);
            DrawMenuRow(0, line, g_MenuCursor == 0);
            DrawMenuRow(1, "Dong Menu", g_MenuCursor == 1, 255, 145, 145);
            HandleMenuListNav(2);
            if (MenuBackPressed()) { CloseAllMenus(); return; }
            if (MenuSelectPressed()) {
                if (g_MenuCursor == 0) {
                    if (GetCharCash(myChar) >= p.price) {
                        AddCharCash(myChar, -p.price); p.ownerChar = myChar; p.isRenting = false;
                        SaveGarageData(); RefreshBlips();
                        ShowNotification(p.hasApartment ? "~g~Da mua Can Ho & Garage 10 xe!" : "~g~Da mua Garage 10 xe!");
                    } else ShowNotification("~r~Ban khong du tien!");
                }
                CloseAllMenus();
            }
            return;
        }

        int maxItems = p.hasApartment ? 4 : 3;
        DrawMenuPanel(p.name, maxItems + 1, 28, 120, 72);
        char info[128];
        std::snprintf(info, sizeof(info), "%s (+$%d/ngay) | %d/10 xe", p.isRenting ? "CHO THUE" : "DANG O", p.dailyRent, CountOwnedCars(p));
        DrawText2D(info, 0.50f, 0.214f, 0.28f, 255, 225, 110, 255, true);
        int row = 1;
        if (p.hasApartment) DrawMenuRow(row++, "Vao Can Ho (Nha O)", g_MenuCursor == 0, 120, 255, 180);
        DrawMenuRow(row++, "Vao Garage 10 Xe", g_MenuCursor == (p.hasApartment ? 1 : 0));
        DrawMenuRow(row++, "Chuyen: De O / Cho Thue", g_MenuCursor == (p.hasApartment ? 2 : 1));
        DrawMenuRow(row++, "Dong Menu", g_MenuCursor == (p.hasApartment ? 3 : 2), 255, 145, 145);

        HandleMenuListNav(maxItems);
        if (MenuBackPressed()) { CloseAllMenus(); return; }
        if (MenuSelectPressed()) {
            int sel = g_MenuCursor;
            if (p.hasApartment) {
                if (sel == 0) { CloseAllMenus(); EnterApartment(g_SelectedPropIdx); }
                else if (sel == 1) { CloseAllMenus(); EnterGarage(g_SelectedPropIdx, -1); }
                else if (sel == 2) { p.isRenting = !p.isRenting; SaveGarageData(); RefreshBlips(); ShowNotification(p.isRenting ? "~y~Da chuyen sang CHO THUE." : "~b~Da chuyen sang DE O."); }
                else CloseAllMenus();
            } else {
                if (sel == 0) { CloseAllMenus(); EnterGarage(g_SelectedPropIdx, -1); }
                else if (sel == 1) { p.isRenting = !p.isRenting; SaveGarageData(); RefreshBlips(); ShowNotification(p.isRenting ? "~y~Da chuyen sang CHO THUE." : "~b~Da chuyen sang DE O."); }
                else CloseAllMenus();
            }
        }
        return;
    }

    if (g_MenuMode == MENU_HUB_MAIN) {
        DrawMenuPanel("SPA II - Quan Ly Nha & Xe", 3, 28, 96, 155);
        DrawMenuRow(0, "1. Danh Sach Nha & Garage (6)", g_MenuCursor == 0);
        DrawMenuRow(1, "2. Tho May (Mechanic) - Goi Xe", g_MenuCursor == 1);
        DrawMenuRow(2, "3. Dong Menu", g_MenuCursor == 2, 255, 145, 145);
        HandleMenuListNav(3);
        if (MenuBackPressed()) { CloseAllMenus(); return; }
        if (MenuSelectPressed()) {
            if (g_MenuCursor == 0) { g_MenuMode = MENU_HUB_PROPERTIES; g_MenuCursor = 0; }
            else if (g_MenuCursor == 1) {
                RebuildMechanicList(myChar);
                if (g_MechanicCount == 0) ShowNotification("~y~Ban chua co xe nao trong Garage.");
                else { g_MenuMode = MENU_HUB_MECHANIC; g_MenuCursor = 0; }
            } else CloseAllMenus();
        }
        return;
    }

    if (g_MenuMode == MENU_HUB_PROPERTIES) {
        int totalItems = kMaxProperties + 1;
        DrawMenuPanel("Dynasty 8 - Bat Dong San", totalItems, 28, 120, 72);
        char line[128];
        for (int i = 0; i < kMaxProperties; ++i) {
            const Property& p = g_Properties[i];
            const char* tag = "CHUA MUA";
            if (p.ownerChar == myChar) tag = p.isRenting ? "CHO THUE" : "SO HUU";
            else if (p.ownerChar != -1) tag = "NV KHAC";
            std::snprintf(line, sizeof(line), "%s [%s]", p.name, tag);
            DrawMenuRow(i, line, g_MenuCursor == i);
        }
        DrawMenuRow(kMaxProperties, "< Quay Lai", g_MenuCursor == kMaxProperties, 255, 190, 120);
        HandleMenuListNav(totalItems);
        if (MenuBackPressed()) { g_MenuMode = MENU_HUB_MAIN; g_MenuCursor = 0; return; }
        if (MenuSelectPressed()) {
            if (g_MenuCursor == kMaxProperties) { g_MenuMode = MENU_HUB_MAIN; g_MenuCursor = 0; }
            else { g_SelectedPropIdx = g_MenuCursor; g_MenuMode = MENU_HUB_PROP_ACTIONS; g_MenuCursor = 0; }
        }
        return;
    }

    if (g_MenuMode == MENU_HUB_PROP_ACTIONS) {
        Property& p = g_Properties[g_SelectedPropIdx];
        bool owned = (p.ownerChar == myChar);
        bool other = (p.ownerChar != -1 && p.ownerChar != myChar);
        int maxItems = owned ? (p.hasApartment ? 6 : 5) : (other ? 2 : 3);
        DrawMenuPanel(p.name, maxItems, 28, 120, 72);
        char line[128];
        if (!owned && !other) {
            std::snprintf(line, sizeof(line), "Mua Ngay ($%d)", p.price);
            DrawMenuRow(0, line, g_MenuCursor == 0);
            DrawMenuRow(1, "Dich Chuyen Toi Cua", g_MenuCursor == 1);
            DrawMenuRow(2, "< Quay Lai", g_MenuCursor == 2, 255, 190, 120);
        } else if (other) {
            DrawMenuRow(0, "Dich Chuyen Toi Cua", g_MenuCursor == 0);
            DrawMenuRow(1, "< Quay Lai", g_MenuCursor == 1, 255, 190, 120);
        } else {
            int r = 0;
            if (p.hasApartment) DrawMenuRow(r++, "Vao Can Ho (Nha O)", g_MenuCursor == 0, 120, 255, 180);
            DrawMenuRow(r++, "Vao Garage 10 Xe", g_MenuCursor == (p.hasApartment ? 1 : 0));
            std::snprintf(line, sizeof(line), "Chuyen Che Do (%s)", p.isRenting ? "CHO THUE" : "DANG O");
            DrawMenuRow(r++, line, g_MenuCursor == (p.hasApartment ? 2 : 1));
            DrawMenuRow(r++, "Dich Chuyen Toi Cua", g_MenuCursor == (p.hasApartment ? 3 : 2));
            std::snprintf(line, sizeof(line), "Ban Nha (+$%d)", p.price / 2);
            DrawMenuRow(r++, line, g_MenuCursor == (p.hasApartment ? 4 : 3), 255, 160, 110);
            DrawMenuRow(r++, "< Quay Lai", g_MenuCursor == (p.hasApartment ? 5 : 4), 255, 190, 120);
        }
        HandleMenuListNav(maxItems);
        if (MenuBackPressed()) { g_MenuMode = MENU_HUB_PROPERTIES; g_MenuCursor = g_SelectedPropIdx; return; }
        if (MenuSelectPressed()) {
            if (!owned && !other) {
                if (g_MenuCursor == 0) {
                    if (GetCharCash(myChar) >= p.price) {
                        AddCharCash(myChar, -p.price); p.ownerChar = myChar; p.isRenting = false;
                        SaveGarageData(); RefreshBlips(); ShowNotification("~g~Da mua thanh cong!");
                    } else ShowNotification("~r~Ban khong du tien!");
                } else if (g_MenuCursor == 1) { CloseAllMenus(); TeleportToPropertyDoor(g_SelectedPropIdx); }
                else { g_MenuMode = MENU_HUB_PROPERTIES; g_MenuCursor = g_SelectedPropIdx; }
            } else if (other) {
                if (g_MenuCursor == 0) { CloseAllMenus(); TeleportToPropertyDoor(g_SelectedPropIdx); }
                else { g_MenuMode = MENU_HUB_PROPERTIES; g_MenuCursor = g_SelectedPropIdx; }
            } else {
                int sel = g_MenuCursor;
                int off = p.hasApartment ? 1 : 0;
                if (p.hasApartment && sel == 0) { CloseAllMenus(); EnterApartment(g_SelectedPropIdx); }
                else if (sel == off)     { CloseAllMenus(); EnterGarage(g_SelectedPropIdx, -1); }
                else if (sel == off + 1) { p.isRenting = !p.isRenting; SaveGarageData(); RefreshBlips(); ShowNotification(p.isRenting ? "~y~Da chuyen sang CHO THUE." : "~b~Da chuyen sang DE O."); }
                else if (sel == off + 2) { CloseAllMenus(); TeleportToPropertyDoor(g_SelectedPropIdx); }
                else if (sel == off + 3) {
                    AddCharCash(myChar, p.price / 2); p.ownerChar = -1; p.isRenting = false;
                    for (int s = 0; s < kMaxCarsPerGarage; ++s) p.cars[s].used = false;
                    SaveGarageData(); RefreshBlips();
                    ShowNotification("~y~Da ban nha va nhan lai 50% tien.");
                    g_MenuMode = MENU_HUB_PROPERTIES; g_MenuCursor = g_SelectedPropIdx;
                } else { g_MenuMode = MENU_HUB_PROPERTIES; g_MenuCursor = g_SelectedPropIdx; }
            }
        }
        return;
    }

    if (g_MenuMode == MENU_HUB_MECHANIC) {
        int totalItems = g_MechanicCount + 1;
        int start = (g_MenuCursor >= kVisibleListRows) ? (g_MenuCursor - kVisibleListRows + 1) : 0;
        int showCount = (totalItems - start < kVisibleListRows) ? (totalItems - start) : kVisibleListRows;
        DrawMenuPanel("Tho May (Mechanic) - Goi Xe", showCount, 175, 115, 22);
        char line[128];
        for (int r = 0; r < showCount; ++r) {
            int idx = start + r;
            if (idx == g_MechanicCount) DrawMenuRow(r, "< Quay Lai", g_MenuCursor == idx, 255, 190, 120);
            else {
                const MechanicEntry& e = g_MechanicList[idx];
                const SavedCar& sc = g_Properties[e.propIdx].cars[e.slotIdx];
                std::snprintf(line, sizeof(line), "%s [%s] (O %d)", GetVehicleDisplayNameSafe(sc.model), sc.plate, e.slotIdx + 1);
                DrawMenuRow(r, line, g_MenuCursor == idx, 255, 230, 110);
            }
        }
        HandleMenuListNav(totalItems);
        if (MenuBackPressed()) { g_MenuMode = MENU_HUB_MAIN; g_MenuCursor = 1; return; }
        if (MenuSelectPressed()) {
            if (g_MenuCursor == g_MechanicCount) { g_MenuMode = MENU_HUB_MAIN; g_MenuCursor = 1; }
            else { MechanicEntry e = g_MechanicList[g_MenuCursor]; CloseAllMenus(); DeliverCarByMechanic(e.propIdx, e.slotIdx); }
        }
        return;
    }

    if (g_MenuMode == MENU_GARAGE_MANAGE) {
        if (!g_InGarage || g_CurrentPropIdx < 0) { CloseAllMenus(); return; }
        Property& p = g_Properties[g_CurrentPropIdx];
        int totalItems = kMaxCarsPerGarage + 1;
        int start = (g_MenuCursor >= kVisibleListRows) ? (g_MenuCursor - kVisibleListRows + 1) : 0;
        int showCount = (totalItems - start < kVisibleListRows) ? (totalItems - start) : kVisibleListRows;
        DrawMenuPanel("Quan Ly Garage 10 Xe", showCount, 30, 95, 175);
        char line[128];
        for (int r = 0; r < showCount; ++r) {
            int idx = start + r;
            if (idx == kMaxCarsPerGarage) DrawMenuRow(r, "Dong Menu", g_MenuCursor == idx, 255, 145, 145);
            else if (p.cars[idx].used) {
                std::snprintf(line, sizeof(line), "O %d: %s [%s]", idx + 1, GetVehicleDisplayNameSafe(p.cars[idx].model), p.cars[idx].plate);
                DrawMenuRow(r, line, g_MenuCursor == idx, 120, 220, 255);
            } else {
                std::snprintf(line, sizeof(line), "O %d: (Trong)", idx + 1);
                DrawMenuRow(r, line, g_MenuCursor == idx, 180, 180, 180);
            }
        }
        HandleMenuListNav(totalItems);
        if (MenuBackPressed()) { CloseAllMenus(); return; }
        if (MenuSelectPressed()) {
            if (g_MenuCursor == kMaxCarsPerGarage) CloseAllMenus();
            else if (!p.cars[g_MenuCursor].used) ShowNotification("~y~O nay dang trong.");
            else { g_SelectedSlotIdx = g_MenuCursor; g_MenuMode = MENU_GARAGE_SLOT_ACTION; g_MenuCursor = 0; }
        }
        return;
    }

    if (g_MenuMode == MENU_GARAGE_SLOT_ACTION) {
        if (!g_InGarage || g_CurrentPropIdx < 0) { CloseAllMenus(); return; }
        Property& p = g_Properties[g_CurrentPropIdx];
        SavedCar& sc = p.cars[g_SelectedSlotIdx];
        char title[96], plateLine[96];
        std::snprintf(title, sizeof(title), "O %d: %s", g_SelectedSlotIdx + 1, GetVehicleDisplayNameSafe(sc.model));
        std::snprintf(plateLine, sizeof(plateLine), "2. Doi Bien So [%s]", sc.plate);
        DrawMenuPanel(title, 4, 30, 95, 175);
        DrawMenuRow(0, "1. Doi Vi Tri (Swap o khac)", g_MenuCursor == 0, 120, 220, 255);
        DrawMenuRow(1, plateLine, g_MenuCursor == 1, 255, 230, 120);
        DrawMenuRow(2, "3. Xoa Xe Khoi Garage", g_MenuCursor == 2, 255, 120, 120);
        DrawMenuRow(3, "< Quay Lai", g_MenuCursor == 3, 255, 190, 120);
        HandleMenuListNav(4);
        if (MenuBackPressed()) { g_MenuMode = MENU_GARAGE_MANAGE; g_MenuCursor = g_SelectedSlotIdx; return; }
        if (MenuSelectPressed()) {
            if (g_MenuCursor == 0) { g_MenuMode = MENU_GARAGE_SWAP_TARGET; g_MenuCursor = (g_SelectedSlotIdx + 1) % kMaxCarsPerGarage; }
            else if (g_MenuCursor == 1) {
                int nextIdx = 0;
                for (int i = 0; i < kNumPresetPlates; ++i)
                    if (std::strcmp(sc.plate, kPresetPlates[i]) == 0) { nextIdx = (i + 1) % kNumPresetPlates; break; }
                std::strncpy(sc.plate, kPresetPlates[nextIdx], sizeof(sc.plate) - 1);
                sc.plate[sizeof(sc.plate) - 1] = '\0';
                if (g_SpawnedCars[g_SelectedSlotIdx] && ENTITY::DOES_ENTITY_EXIST(g_SpawnedCars[g_SelectedSlotIdx]))
                    VEHICLE::SET_VEHICLE_NUMBER_PLATE_TEXT(g_SpawnedCars[g_SelectedSlotIdx], sc.plate);
                SaveGarageData(); ShowNotification("~g~Da doi bien so xe!");
            } else if (g_MenuCursor == 2) {
                sc.used = false; RespawnGarageSlot(g_CurrentPropIdx, g_SelectedSlotIdx);
                SaveGarageData(); ShowNotification("~y~Da xoa xe khoi Garage.");
                g_MenuMode = MENU_GARAGE_MANAGE; g_MenuCursor = g_SelectedSlotIdx;
            } else { g_MenuMode = MENU_GARAGE_MANAGE; g_MenuCursor = g_SelectedSlotIdx; }
        }
        return;
    }

    if (g_MenuMode == MENU_GARAGE_SWAP_TARGET) {
        if (!g_InGarage || g_CurrentPropIdx < 0) { CloseAllMenus(); return; }
        Property& p = g_Properties[g_CurrentPropIdx];
        int totalItems = kMaxCarsPerGarage + 1;
        int start = (g_MenuCursor >= kVisibleListRows) ? (g_MenuCursor - kVisibleListRows + 1) : 0;
        int showCount = (totalItems - start < kVisibleListRows) ? (totalItems - start) : kVisibleListRows;
        DrawMenuPanel("Chon O Muon Doi Cho", showCount, 30, 95, 175);
        char line[128];
        for (int r = 0; r < showCount; ++r) {
            int idx = start + r;
            if (idx == kMaxCarsPerGarage) DrawMenuRow(r, "< Huy", g_MenuCursor == idx, 255, 190, 120);
            else if (p.cars[idx].used) {
                std::snprintf(line, sizeof(line), "O %d: %s", idx + 1, GetVehicleDisplayNameSafe(p.cars[idx].model));
                DrawMenuRow(r, line, g_MenuCursor == idx, 120, 220, 255);
            } else {
                std::snprintf(line, sizeof(line), "O %d: (Trong)", idx + 1);
                DrawMenuRow(r, line, g_MenuCursor == idx, 180, 180, 180);
            }
        }
        HandleMenuListNav(totalItems);
        if (MenuBackPressed()) { g_MenuMode = MENU_GARAGE_SLOT_ACTION; g_MenuCursor = 0; return; }
        if (MenuSelectPressed()) {
            if (g_MenuCursor == kMaxCarsPerGarage) { g_MenuMode = MENU_GARAGE_SLOT_ACTION; g_MenuCursor = 0; }
            else {
                int dst = g_MenuCursor;
                if (dst != g_SelectedSlotIdx) {
                    SavedCar tmp = p.cars[g_SelectedSlotIdx];
                    p.cars[g_SelectedSlotIdx] = p.cars[dst];
                    p.cars[dst] = tmp;
                    RespawnGarageSlot(g_CurrentPropIdx, g_SelectedSlotIdx);
                    RespawnGarageSlot(g_CurrentPropIdx, dst);
                    SaveGarageData(); ShowNotification("~g~Da doi vi tri xe!");
                }
                g_MenuMode = MENU_GARAGE_MANAGE; g_MenuCursor = dst;
            }
        }
    }
}

// ============================================================================
// VÒNG LẶP CHÍNH
// ============================================================================
void ScriptMain() {
    LoadGarageData();
    RefreshBlips();
    g_LastRentDay = TIME::GET_CLOCK_DAY_OF_MONTH();
    ShowNotification("~g~SPA II Core v3 san sang! Bam dup [Dung] mo Hub.");

    int lastChar = GetCurrentCharIndex();
    DWORD lastSlowTick = 0;

    while (true) {
        scriptWait(0);
        if (!CanInteract()) continue;

        DWORD now = GAMEPLAY::GET_GAME_TIMER();
        if (now - lastSlowTick >= 1000) {
            lastSlowTick = now;
            int curChar = GetCurrentCharIndex();
            if (curChar != lastChar) { lastChar = curChar; RefreshBlips(); }
            int day = TIME::GET_CLOCK_DAY_OF_MONTH();
            if (g_LastRentDay != -1 && day != g_LastRentDay) {
                g_LastRentDay = day;
                int totalRent = 0;
                for (int i = 0; i < kMaxProperties; ++i)
                    if (g_Properties[i].ownerChar == curChar && g_Properties[i].isRenting) totalRent += g_Properties[i].dailyRent;
                if (totalRent > 0) {
                    AddCharCash(curChar, totalRent);
                    char buf[96]; std::snprintf(buf, sizeof(buf), "~g~Tien cho thue nha: +$%d", totalRent);
                    ShowNotification(buf);
                }
            }
        }

        if (g_MenuMode != MENU_NONE) { RenderActiveMenu(); continue; }

        bool contextPressed = ControlJustPressed(INPUT_CONTEXT);
        if (contextPressed) {
            if (g_LastContextTapMs != 0 && (now - g_LastContextTapMs) <= kDoubleTapMs) {
                g_LastContextTapMs = 0; g_MenuMode = MENU_HUB_MAIN; g_MenuCursor = 0; continue;
            }
            g_LastContextTapMs = now;
        }

        Ped ped = PLAYER::PLAYER_PED_ID();
        Vector3 pos = ENTITY::GET_ENTITY_COORDS(ped, TRUE);
        int myChar = GetCurrentCharIndex();

        // Bên trong Căn hộ (nhà ở)
        if (g_InApartment && g_CurrentPropIdx >= 0) {
            DrawSafeMarker(kAptExitX, kAptExitY, kAptExitZ, 100, 220, 255, 185, 1.35f, 1.0f);
            if (IsNear2D(pos.x, pos.y, pos.z, kAptExitX, kAptExitY, kAptExitZ, 2.2f, 3.0f)) {
                DrawText2D("Bam [Dung] de ra ngoai duong", 0.50f, 0.08f, 0.38f, 255, 255, 255, 255, true);
                if (contextPressed) { ExitToStreet(-1); continue; }
            }
            DrawSafeMarker(kAptToGarageX, kAptToGarageY, kAptToGarageZ, 60, 230, 120, 185, 1.35f, 1.0f);
            if (IsNear2D(pos.x, pos.y, pos.z, kAptToGarageX, kAptToGarageY, kAptToGarageZ, 2.2f, 3.0f)) {
                DrawText2D("Bam [Dung] de xuong Garage 10 xe", 0.50f, 0.08f, 0.38f, 120, 255, 160, 255, true);
                if (contextPressed) { EnterGarage(g_CurrentPropIdx, -1); continue; }
            }
            continue;
        }

        // Bên trong Garage 10 xe
        if (g_InGarage && g_CurrentPropIdx >= 0) {
            DrawSafeMarker(kGarageExitWalkX, kGarageExitWalkY, kGarageExitWalkZ, 100, 220, 255, 185);
            if (IsNear2D(pos.x, pos.y, pos.z, kGarageExitWalkX, kGarageExitWalkY, kGarageExitWalkZ, 2.6f, 3.5f)) {
                DrawText2D("Bam [Dung] de di bo ra ngoai", 0.50f, 0.08f, 0.38f, 255, 255, 255, 255, true);
                if (contextPressed) { ExitToStreet(-1); continue; }
            }
            if (g_Properties[g_CurrentPropIdx].hasApartment) {
                DrawSafeMarker(kGarageToAptX, kGarageToAptY, kGarageToAptZ, 60, 230, 120, 185, 1.35f, 1.0f);
                if (IsNear2D(pos.x, pos.y, pos.z, kGarageToAptX, kGarageToAptY, kGarageToAptZ, 2.2f, 3.5f)) {
                    DrawText2D("Bam [Dung] de len Can Ho", 0.50f, 0.08f, 0.38f, 120, 255, 160, 255, true);
                    if (contextPressed) { EnterApartment(g_CurrentPropIdx); continue; }
                }
            }
            DrawSafeMarker(kGarageMgmtX, kGarageMgmtY, kGarageMgmtZ, 30, 115, 255, 210, 1.35f, 1.0f);
            if (IsNear2D(pos.x, pos.y, pos.z, kGarageMgmtX, kGarageMgmtY, kGarageMgmtZ, 2.4f, 3.5f)) {
                DrawText2D("Bam [Dung] de Quan Ly Xe", 0.50f, 0.08f, 0.38f, 120, 215, 255, 255, true);
                if (contextPressed) { g_MenuMode = MENU_GARAGE_MANAGE; g_MenuCursor = 0; continue; }
            }
            if (PED::IS_PED_IN_ANY_VEHICLE(ped, FALSE)) {
                Vehicle curVeh = PED::GET_VEHICLE_PED_IS_IN(ped, FALSE);
                DrawText2D("Bam [Dung] de lai xe ra duong", 0.50f, 0.08f, 0.38f, 255, 230, 120, 255, true);
                if (contextPressed) {
                    int slot = -1;
                    for (int i = 0; i < kMaxCarsPerGarage; ++i) if (g_SpawnedCars[i] == curVeh) { slot = i; break; }
                    ExitToStreet(slot); continue;
                }
            }
            continue;
        }

        // Ngoài thế giới
        bool inVeh = (PED::IS_PED_IN_ANY_VEHICLE(ped, FALSE) != FALSE);
        for (int i = 0; i < kMaxProperties; ++i) {
            Property& p = g_Properties[i];
            float dHouseXYSq = DistXYSq(pos.x, pos.y, p.housePos.x, p.housePos.y);
            if (dHouseXYSq < 1225.0f) {
                DrawSafeMarker(p.housePos.x, p.housePos.y, p.housePos.z,
                               p.ownerChar == myChar ? 60 : 80, p.ownerChar == myChar ? 220 : 165, p.ownerChar == myChar ? 120 : 255, 185);
                if (dHouseXYSq < 225.0f && !inVeh) {
                    bool inRange = IsNear2D(pos.x, pos.y, pos.z, p.housePos.x, p.housePos.y, p.housePos.z, 7.5f, 6.0f);
                    char tip[128];
                    if (inRange) {
                        std::snprintf(tip, sizeof(tip), "%s - Bam [Dung] de mua / quan ly", p.name);
                        DrawText2D(tip, 0.50f, 0.08f, 0.40f, 120, 255, 160, 255, true);
                        if (contextPressed) {
                            if (p.ownerChar != -1 && p.ownerChar != myChar) ShowNotification("Nha nay da thuoc ve nhan vat khac.");
                            else { g_SelectedPropIdx = i; g_MenuCursor = 0; g_MenuMode = MENU_DOOR; }
                            break;
                        }
                    } else {
                        std::snprintf(tip, sizeof(tip), "%s (cach %.1fm)", p.name, std::sqrt(dHouseXYSq));
                        DrawText2D(tip, 0.50f, 0.08f, 0.36f, 255, 235, 150, 255, true);
                    }
                }
            }
            if (p.ownerChar == myChar && inVeh) {
                float dGarXYSq = DistXYSq(pos.x, pos.y, p.garagePos.x, p.garagePos.y);
                if (dGarXYSq < 1225.0f) {
                    DrawSafeMarker(p.garagePos.x, p.garagePos.y, p.garagePos.z, 255, 200, 50, 185);
                    if (IsNear2D(pos.x, pos.y, pos.z, p.garagePos.x, p.garagePos.y, p.garagePos.z, 8.0f, 6.0f)) {
                        DrawText2D("Bam [Dung] de cat xe vao Garage 10 cho", 0.50f, 0.08f, 0.38f, 255, 225, 110, 255, true);
                        if (contextPressed) { ParkCurrentVehicleIntoGarage(i); break; }
                    }
                }
            }
        }
    }
}

static bool g_ScriptRegistered = false;
static HMODULE g_ModuleHandle = 0;

static void RegisterModScript(HMODULE hMod) {
    if (g_ScriptRegistered) return;
    g_ModuleHandle = (hMod != 0) ? hMod : (HMODULE)&g_ScriptRegistered;
    scriptRegister(g_ModuleHandle, ScriptMain);
    g_ScriptRegistered = true;
}

static void UnregisterModScript() {
    if (!g_ScriptRegistered) return;
    ClearGarageCars(); ReleaseInteriors();
    scriptUnregister(g_ModuleHandle);
    g_ScriptRegistered = false;
}

__attribute__((constructor)) static void OnDylibLoad() { RegisterModScript(0); }
__attribute__((destructor))  static void OnDylibUnload() { UnregisterModScript(); }

extern "C" __attribute__((visibility("default")))
void DllMain(HMODULE hInstance, unsigned int reason, void* reserved) {
    switch (reason) {
        case DLL_PROCESS_ATTACH: RegisterModScript(hInstance); break;
        case DLL_PROCESS_DETACH: UnregisterModScript(); break;
    }
}
