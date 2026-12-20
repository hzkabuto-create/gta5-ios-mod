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
// CẤU HÌNH ĐIỀU KHIỂN CHUẨN CẢM ỨNG IPHONE (GTA V Control IDs)
// ============================================================================
#define INPUT_CONTEXT 51    // E / D-Pad Phải (Tương tác cửa nhà & Garage)
#define INPUT_UP      172   // D-Pad Lên
#define INPUT_DOWN    173   // D-Pad Xuống
#define INPUT_SELECT  176   // A / Xác nhận chọn
#define INPUT_CANCEL  177   // B / Quay lại / Đóng menu

// Bật = 1 để dùng icon nhà gốc (40) đổi màu cho chắc chắn không bị lỗi ô vuông X
// trên các bản port iPhone thiếu sprite 350 (SafehouseForSale).
#define USE_SAFE_BLIP_ICON 1

// Tọa độ nội thất 10-Car Garage gốc của GTA V/Online (KHÔNG dùng apa_v_mp_h_01_a)
static const float kGarageCenterX = 228.5f;
static const float kGarageCenterY = -990.0f;
static const float kGarageCenterZ = -99.0f;

static const float kGarageExitWalkX = 228.5f;
static const float kGarageExitWalkY = -978.0f;
static const float kGarageExitWalkZ = -99.0f;
static const float kGarageExitWalkH = 180.0f;

static const int kMaxProperties = 6;
static const int kMaxCarsPerGarage = 10;

// ============================================================================
// CẤU TRÚC DỮ LIỆU
// ============================================================================
struct Vec3f {
    float x, y, z;
};

struct SlotCoord {
    float x, y, z, heading;
};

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
    Vec3f housePos;      // Cửa trước nhà / menu quản lý
    Vec3f garagePos;     // Điểm chạy xe vào Garage
    Vec3f exitDrivePos;  // Điểm xe xuất hiện khi lái ra đường
    float exitDriveHeading;
    int   ownerChar;     // -1 = chưa mua, 0 = Michael, 1 = Franklin, 2 = Trevor
    bool  isRenting;     // true = Đang cho thuê, false = Đang ở
    Blip  blip;
    SavedCar cars[kMaxCarsPerGarage];
};

// 10 vị trí đỗ xe chuẩn trong nội thất Garage 10 xe
static const SlotCoord g_GarageSlotCoords[kMaxCarsPerGarage] = {
    { 223.4f, -1001.0f, -99.0f, 270.0f },
    { 223.4f,  -996.0f, -99.0f, 270.0f },
    { 223.4f,  -991.0f, -99.0f, 270.0f },
    { 223.4f,  -986.0f, -99.0f, 270.0f },
    { 223.4f,  -981.0f, -99.0f, 270.0f },
    { 233.3f, -1001.0f, -99.0f,  90.0f },
    { 233.3f,  -996.0f, -99.0f,  90.0f },
    { 233.3f,  -991.0f, -99.0f,  90.0f },
    { 233.3f,  -986.0f, -99.0f,  90.0f },
    { 233.3f,  -981.0f, -99.0f,  90.0f },
};

static Property g_Properties[kMaxProperties] = {
    { "Eclipse Towers Penthouse", 500000, 4500, { -773.4f,   312.0f,  85.70f }, { -796.6f,   303.2f,  85.70f }, { -793.2f,   298.5f,  85.70f }, 180.0f, -1, false, 0, {} },
    { "3 Alta Street Apt 57",     220000, 2200, { -262.8f,  -965.4f,  31.22f }, { -284.5f,  -989.5f,  24.13f }, { -289.0f,  -994.0f,  24.13f }, 160.0f, -1, false, 0, {} },
    { "Del Perro Heights Apt 4",  200000, 2000, {-1447.0f,  -538.0f,  34.74f }, {-1452.5f,  -514.2f,  31.50f }, {-1456.0f,  -509.0f,  31.50f },  35.0f, -1, false, 0, {} },
    { "3655 Wild Oats Drive",     800000, 6500, { -174.3f,   497.8f, 137.65f }, { -172.8f,   483.2f, 137.65f }, { -168.0f,   478.0f, 137.65f }, 190.0f, -1, false, 0, {} },
    { "Unit 2 Popular St Garage", 150000, 1500, {  851.5f, -1023.4f,  27.60f }, {  851.5f, -1023.4f,  27.60f }, {  845.0f, -1020.0f,  27.60f },  90.0f, -1, false, 0, {} },
    { "4401 Procopio Dr House",   165000, 1600, {  -14.8f,  6654.2f,  31.50f }, {  -23.5f,  6645.0f,  31.20f }, {  -28.0f,  6640.0f,  31.20f }, 135.0f, -1, false, 0, {} },
};

// Trạng thái runtime
static int     g_SelectedPropIdx  = -1;
static int     g_CurrentGarageIdx = -1;
static int     g_LastRentDay      = -1;
static int     g_PinnedInteriorId = 0;
static bool    g_InGarage         = false;
static bool    g_BuyMenuOpen      = false;
static int     g_MenuCursor       = 0;
static Vehicle g_SpawnedCars[kMaxCarsPerGarage] = {};

// Header lưu file nhị phân có magic & version để tránh đọc dữ liệu rác
struct SaveHeader {
    char magic[4];   // "SPA2"
    int  version;    // 2
    int  propCount;  // 6
};

struct SavedPropertyData {
    int      ownerChar;
    bool     isRenting;
    SavedCar cars[kMaxCarsPerGarage];
};

// ============================================================================
// HÀM TIỆN ÍCH
// ============================================================================
static float DistSq(float x1, float y1, float z1, float x2, float y2, float z2) {
    float dx = x1 - x2;
    float dy = y1 - y2;
    float dz = z1 - z2;
    return dx * dx + dy * dy + dz * dz;
}

static float DistXYSq(float x1, float y1, float x2, float y2) {
    float dx = x1 - x2;
    float dy = y1 - y2;
    return dx * dx + dy * dy;
}

static bool IsNear2D(float x1, float y1, float z1, float x2, float y2, float z2, float rXY, float maxDZ) {
    return (DistXYSq(x1, y1, x2, y2) <= rXY * rXY) && (std::fabs(z1 - z2) <= maxDZ);
}

static bool ControlJustPressed(int control) {
    return (CONTROLS::IS_CONTROL_JUST_PRESSED(0, control) != FALSE) ||
           (CONTROLS::IS_DISABLED_CONTROL_JUST_PRESSED(0, control) != FALSE);
}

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

static void DrawSafeMarker(float x, float y, float z, int r, int g, int b, int a) {
    GRAPHICS::DRAW_MARKER(
        1, x, y, z - 0.65f,
        0.0f, 0.0f, 0.0f,
        0.0f, 0.0f, 0.0f,
        1.60f, 1.60f, 1.00f,
        r, g, b, a,
        FALSE, FALSE, 2, FALSE, NULL, NULL, FALSE
    );
}

static int GetCurrentCharIndex() {
    Hash model = ENTITY::GET_ENTITY_MODEL(PLAYER::PLAYER_PED_ID());
    if (model == GAMEPLAY::GET_HASH_KEY((char*)"player_zero")) return 0; // Michael
    if (model == GAMEPLAY::GET_HASH_KEY((char*)"player_one"))  return 1; // Franklin
    if (model == GAMEPLAY::GET_HASH_KEY((char*)"player_two"))  return 2; // Trevor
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
    int cash = GetCharCash(charIdx);
    cash += amount;
    if (cash < 0) cash = 0;
    STATS::STAT_SET_INT(GetCashStatHash(charIdx), cash, TRUE);
}

// Kiểm tra an toàn trước khi cho phép mở menu / tương tác
static bool CanInteract() {
    if (UI::IS_PAUSE_MENU_ACTIVE()) return false;
    if (CAM::IS_SCREEN_FADED_OUT()) return false;
    if (CUTSCENE::IS_CUTSCENE_PLAYING()) return false;
    return true;
}

// ============================================================================
// LƯU / TẢI DỮ LIỆU AN TOÀN TRÊN SANDBOX IOS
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
    if (f) return f;
    return std::fopen("SPA2_Garage_iOS.dat", mode);
}

static void SaveGarageData() {
    FILE* f = OpenSaveFile("wb");
    if (!f) return;

    SaveHeader hdr;
    hdr.magic[0] = 'S'; hdr.magic[1] = 'P'; hdr.magic[2] = 'A'; hdr.magic[3] = '2';
    hdr.version = 2;
    hdr.propCount = kMaxProperties;
    std::fwrite(&hdr, sizeof(hdr), 1, f);

    for (int i = 0; i < kMaxProperties; ++i) {
        SavedPropertyData d;
        d.ownerChar = g_Properties[i].ownerChar;
        d.isRenting = g_Properties[i].isRenting;
        std::memcpy(d.cars, g_Properties[i].cars, sizeof(d.cars));
        std::fwrite(&d, sizeof(d), 1, f);
    }
    std::fclose(f);
}

static void LoadGarageData() {
    FILE* f = OpenSaveFile("rb");
    if (!f) return;

    SaveHeader hdr = {};
    if (std::fread(&hdr, sizeof(hdr), 1, f) != 1 ||
        std::memcmp(hdr.magic, "SPA2", 4) != 0 ||
        hdr.version != 2 ||
        hdr.propCount != kMaxProperties) {
        std::fclose(f);
        return;
    }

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

// ============================================================================
// BLIP BẢN ĐỒ (HỖ TRỢ CHỐNG LỖI Ô VUÔNG CAM/X TRÊN IPHONE)
// ============================================================================
static void RefreshBlips() {
    int myChar = GetCurrentCharIndex();
    for (int i = 0; i < kMaxProperties; ++i) {
        Property& p = g_Properties[i];
        if (p.blip && UI::DOES_BLIP_EXIST(p.blip)) {
            UI::REMOVE_BLIP(&p.blip);
        }
        p.blip = UI::ADD_BLIP_FOR_COORD(p.housePos.x, p.housePos.y, p.housePos.z);

        bool ownedByMe = (p.ownerChar == myChar);
        bool ownedByOther = (p.ownerChar != -1 && p.ownerChar != myChar);

#if USE_SAFE_BLIP_ICON
        UI::SET_BLIP_SPRITE(p.blip, 40); // Safehouse (luôn tồn tại trên mọi bản port)
#else
        UI::SET_BLIP_SPRITE(p.blip, ownedByMe ? 40 : 350);
#endif
        UI::SET_BLIP_SCALE(p.blip, 0.80f);
        UI::SET_BLIP_AS_SHORT_RANGE(p.blip, TRUE);

        if (ownedByMe) {
            UI::SET_BLIP_COLOUR(p.blip, p.isRenting ? 5 : 2); // Vàng: đang cho thuê, Xanh lá: đang ở
        } else if (ownedByOther) {
            UI::SET_BLIP_COLOUR(p.blip, 1); // Đỏ: của nhân vật khác
        } else {
            UI::SET_BLIP_COLOUR(p.blip, 3); // Xanh dương: đang bán
        }

        UI::BEGIN_TEXT_COMMAND_SET_BLIP_NAME((char*)"STRING");
        UI::_ADD_TEXT_COMPONENT_STRING((char*)p.name);
        UI::END_TEXT_COMMAND_SET_BLIP_NAME(p.blip);
    }
}

// ============================================================================
// QUẢN LÝ XE & NỘI THẤT GARAGE 10 XE
// ============================================================================
static void ClearGarageCars() {
    for (int i = 0; i < kMaxCarsPerGarage; ++i) {
        if (g_SpawnedCars[i] && ENTITY::DOES_ENTITY_EXIST(g_SpawnedCars[i])) {
            VEHICLE::DELETE_VEHICLE(&g_SpawnedCars[i]);
        }
        g_SpawnedCars[i] = 0;
    }
}

static Vehicle SpawnSavedCar(const SavedCar& sc, float x, float y, float z, float heading) {
    if (!sc.used || sc.model == 0) return 0;
    if (!STREAMING::IS_MODEL_IN_CDIMAGE(sc.model) || !STREAMING::IS_MODEL_A_VEHICLE(sc.model)) {
        return 0;
    }

    STREAMING::REQUEST_MODEL(sc.model);
    int tries = 0;
    while (!STREAMING::HAS_MODEL_LOADED(sc.model) && tries < 40) {
        scriptWait(25);
        ++tries;
    }
    if (!STREAMING::HAS_MODEL_LOADED(sc.model)) return 0;

    Vehicle veh = VEHICLE::CREATE_VEHICLE(sc.model, x, y, z, heading, FALSE, TRUE);
    if (veh && ENTITY::DOES_ENTITY_EXIST(veh)) {
        VEHICLE::SET_VEHICLE_ON_GROUND_PROPERLY(veh);
        VEHICLE::SET_VEHICLE_COLOURS(veh, sc.primaryColor, sc.secondaryColor);
        if (sc.plate[0] != '\0') {
            VEHICLE::SET_VEHICLE_NUMBER_PLATE_TEXT(veh, (char*)sc.plate);
        }
        VEHICLE::SET_VEHICLE_DIRT_LEVEL(veh, 0.0f);
        ENTITY::SET_ENTITY_AS_MISSION_ENTITY(veh, TRUE, TRUE);
    }
    STREAMING::SET_MODEL_AS_NO_LONGER_NEEDED(sc.model);
    return veh;
}

static void EnsureGarageInteriorLoaded() {
    STREAMING::REQUEST_COLLISION_AT_COORD(kGarageCenterX, kGarageCenterY, kGarageCenterZ);
    int interiorId = INTERIOR::GET_INTERIOR_AT_COORDS(kGarageCenterX, kGarageCenterY, kGarageCenterZ);
    if (interiorId != 0) {
        g_PinnedInteriorId = interiorId;
        INTERIOR::_0x2CA429C029CCF247(interiorId);
        INTERIOR::REFRESH_INTERIOR(interiorId);

        int tries = 0;
        while (!INTERIOR::IS_INTERIOR_READY(interiorId) && tries < 40) {
            scriptWait(25);
            ++tries;
        }
    }
}

static void ReleaseGarageInterior() {
    if (g_PinnedInteriorId != 0) {
        INTERIOR::UNPIN_INTERIOR(g_PinnedInteriorId);
        g_PinnedInteriorId = 0;
    }
}

static void EnterGarage(int propIdx, int parkVehicleSlot) {
    if (propIdx < 0 || propIdx >= kMaxProperties) return;
    Property& p = g_Properties[propIdx];
    Ped ped = PLAYER::PLAYER_PED_ID();

    CAM::DO_SCREEN_FADE_OUT(250);
    scriptWait(300);

    EnsureGarageInteriorLoaded();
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

    g_InGarage = true;
    g_CurrentGarageIdx = propIdx;

    scriptWait(200);
    CAM::DO_SCREEN_FADE_IN(300);
    ShowNotification("~b~Da vao Garage 10 xe!");
}

static void ExitGarage(int driveOutSlot) {
    if (g_CurrentGarageIdx < 0 || g_CurrentGarageIdx >= kMaxProperties) {
        g_InGarage = false;
        return;
    }
    Property& p = g_Properties[g_CurrentGarageIdx];
    Ped ped = PLAYER::PLAYER_PED_ID();

    SavedCar driveCar = {};
    bool drivingOut = (driveOutSlot >= 0 && driveOutSlot < kMaxCarsPerGarage && p.cars[driveOutSlot].used);
    if (drivingOut) {
        driveCar = p.cars[driveOutSlot];
        p.cars[driveOutSlot].used = false;
        SaveGarageData();
    }

    CAM::DO_SCREEN_FADE_OUT(250);
    scriptWait(300);

    ClearGarageCars();
    ReleaseGarageInterior();

    if (drivingOut) {
        Vehicle outVeh = SpawnSavedCar(driveCar, p.exitDrivePos.x, p.exitDrivePos.y, p.exitDrivePos.z, p.exitDriveHeading);
        if (outVeh && ENTITY::DOES_ENTITY_EXIST(outVeh)) {
            PED::SET_PED_INTO_VEHICLE(ped, outVeh, -1);
            ENTITY::SET_ENTITY_AS_NO_LONGER_NEEDED(&outVeh);
        } else {
            ENTITY::SET_ENTITY_COORDS_NO_OFFSET(ped, p.housePos.x, p.housePos.y, p.housePos.z + 0.2f, FALSE, FALSE, FALSE);
        }
    } else {
        ENTITY::SET_ENTITY_COORDS_NO_OFFSET(ped, p.housePos.x, p.housePos.y, p.housePos.z + 0.2f, FALSE, FALSE, FALSE);
    }

    g_InGarage = false;
    g_CurrentGarageIdx = -1;

    scriptWait(200);
    CAM::DO_SCREEN_FADE_IN(300);
}

static void ParkCurrentVehicleIntoGarage(int propIdx) {
    Ped ped = PLAYER::PLAYER_PED_ID();
    if (!PED::IS_PED_IN_ANY_VEHICLE(ped, FALSE)) return;

    Property& p = g_Properties[propIdx];
    int freeSlot = -1;
    for (int i = 0; i < kMaxCarsPerGarage; ++i) {
        if (!p.cars[i].used) {
            freeSlot = i;
            break;
        }
    }
    if (freeSlot == -1) {
        ShowNotification("~r~Garage da day 10 xe!");
        return;
    }

    Vehicle veh = PED::GET_VEHICLE_PED_IS_IN(ped, FALSE);
    SavedCar& sc = p.cars[freeSlot];
    sc.used = true;
    sc.model = ENTITY::GET_ENTITY_MODEL(veh);
    VEHICLE::GET_VEHICLE_COLOURS(veh, &sc.primaryColor, &sc.secondaryColor);
    const char* plate = VEHICLE::GET_VEHICLE_NUMBER_PLATE_TEXT(veh);
    if (plate) {
        std::strncpy(sc.plate, plate, sizeof(sc.plate) - 1);
        sc.plate[sizeof(sc.plate) - 1] = '\0';
    } else {
        sc.plate[0] = '\0';
    }

    AI::TASK_LEAVE_VEHICLE(ped, veh, 16);
    VEHICLE::DELETE_VEHICLE(&veh);
    SaveGarageData();

    char buf[96];
    std::snprintf(buf, sizeof(buf), "~g~Da cat xe vao o so %d trong Garage.", freeSlot + 1);
    ShowNotification(buf);
    EnterGarage(propIdx, freeSlot);
}

// ============================================================================
// MENU QUẢN LÝ NHÀ & GARAGE (ĐẶT Ở VÙNG AN TOÀN TRÁNH ĐÈ JOYSTICK IPHONE)
// ============================================================================
static void RenderBuyManageMenu() {
    if (!g_BuyMenuOpen || g_SelectedPropIdx < 0 || g_SelectedPropIdx >= kMaxProperties) return;
    Property& p = g_Properties[g_SelectedPropIdx];
    int myChar = GetCurrentCharIndex();
    bool owned = (p.ownerChar == myChar);

    const float bx = 0.50f;
    const float by = 0.22f;
    const float bw = 0.36f;
    const float bh = owned ? 0.23f : 0.18f;

    GRAPHICS::DRAW_RECT(bx, by + bh * 0.5f, bw, bh, 15, 18, 24, 215);
    GRAPHICS::DRAW_RECT(bx, by + 0.022f, bw, 0.044f, 28, 120, 72, 235);
    DrawText2D(p.name, bx, by + 0.008f, 0.40f, 255, 255, 255, 255, true);

    char line[128];
    if (!owned) {
        std::snprintf(line, sizeof(line), "Mua Bat Dong San Nay ($%d)", p.price);
        DrawText2D(line, bx, by + 0.065f, 0.35f,
                   g_MenuCursor == 0 ? 120 : 230, g_MenuCursor == 0 ? 255 : 230, g_MenuCursor == 0 ? 140 : 230, 255, true);
        DrawText2D("Dong Menu", bx, by + 0.115f, 0.35f,
                   g_MenuCursor == 1 ? 255 : 220, g_MenuCursor == 1 ? 140 : 220, g_MenuCursor == 1 ? 140 : 220, 255, true);
    } else {
        std::snprintf(line, sizeof(line), "Che do: %s (+$%d/ngay)",
                      p.isRenting ? "DANG CHO THUE" : "DANG O", p.dailyRent);
        DrawText2D(line, bx, by + 0.052f, 0.31f, 255, 225, 110, 255, true);

        DrawText2D("1. Vao Garage 10 Xe", bx, by + 0.095f, 0.34f,
                   g_MenuCursor == 0 ? 120 : 230, g_MenuCursor == 0 ? 255 : 230, g_MenuCursor == 0 ? 140 : 230, 255, true);
        DrawText2D("2. Chuyen Doi: De O / Cho Thue", bx, by + 0.135f, 0.34f,
                   g_MenuCursor == 1 ? 120 : 230, g_MenuCursor == 1 ? 255 : 230, g_MenuCursor == 1 ? 140 : 230, 255, true);
        DrawText2D("3. Dong Menu", bx, by + 0.175f, 0.34f,
                   g_MenuCursor == 2 ? 255 : 220, g_MenuCursor == 2 ? 140 : 220, g_MenuCursor == 2 ? 140 : 220, 255, true);
    }

    int maxItems = owned ? 3 : 2;
    if (ControlJustPressed(INPUT_UP)) {
        g_MenuCursor = (g_MenuCursor - 1 + maxItems) % maxItems;
    } else if (ControlJustPressed(INPUT_DOWN)) {
        g_MenuCursor = (g_MenuCursor + 1) % maxItems;
    } else if (ControlJustPressed(INPUT_CANCEL)) {
        g_BuyMenuOpen = false;
    } else if (ControlJustPressed(INPUT_SELECT)) {
        if (!owned) {
            if (g_MenuCursor == 0) {
                if (GetCharCash(myChar) >= p.price) {
                    AddCharCash(myChar, -p.price);
                    p.ownerChar = myChar;
                    p.isRenting = false;
                    SaveGarageData();
                    RefreshBlips();
                    ShowNotification("~g~Da mua thanh cong nha & Garage 10 xe!");
                } else {
                    ShowNotification("~r~Ban khong du tien mua nha nay!");
                }
            }
            g_BuyMenuOpen = false;
        } else {
            if (g_MenuCursor == 0) {
                g_BuyMenuOpen = false;
                EnterGarage(g_SelectedPropIdx, -1);
            } else if (g_MenuCursor == 1) {
                p.isRenting = !p.isRenting;
                SaveGarageData();
                RefreshBlips();
                ShowNotification(p.isRenting ? "~y~Da chuyen sang CHO THUE." : "~b~Da chuyen sang DE O.");
            } else {
                g_BuyMenuOpen = false;
            }
        }
    }
}

// ============================================================================
// VÒNG LẶP CHÍNH (THROTTLED ĐỂ GIẢM NÓNG MÁY TRÊN IPHONE)
// ============================================================================
void ScriptMain() {
    LoadGarageData();
    RefreshBlips();
    g_LastRentDay = TIME::GET_CLOCK_DAY_OF_MONTH();
    ShowNotification("~g~Mod 1: Nha & Garage 10 Xe (SPA II) da san sang!");

    int lastChar = GetCurrentCharIndex();
    DWORD lastSlowTick = 0;

    while (true) {
        scriptWait(0);

        if (!CanInteract()) {
            continue;
        }

        // Các tác vụ nền chỉ kiểm tra mỗi 1000ms để đỡ nóng máy (Serious thermal)
        DWORD now = GAMEPLAY::GET_GAME_TIMER();
        if (now - lastSlowTick >= 1000) {
            lastSlowTick = now;

            int curChar = GetCurrentCharIndex();
            if (curChar != lastChar) {
                lastChar = curChar;
                RefreshBlips();
            }

            int day = TIME::GET_CLOCK_DAY_OF_MONTH();
            if (g_LastRentDay != -1 && day != g_LastRentDay) {
                g_LastRentDay = day;
                int totalRent = 0;
                for (int i = 0; i < kMaxProperties; ++i) {
                    if (g_Properties[i].ownerChar == curChar && g_Properties[i].isRenting) {
                        totalRent += g_Properties[i].dailyRent;
                    }
                }
                if (totalRent > 0) {
                    AddCharCash(curChar, totalRent);
                    char buf[96];
                    std::snprintf(buf, sizeof(buf), "~g~Tien cho thue nha hom nay: +$%d", totalRent);
                    ShowNotification(buf);
                }
            }
        }

        if (g_BuyMenuOpen) {
            RenderBuyManageMenu();
            continue;
        }

        Ped ped = PLAYER::PLAYER_PED_ID();
        Vector3 pos = ENTITY::GET_ENTITY_COORDS(ped, TRUE);
        int myChar = GetCurrentCharIndex();

        // Khi đang ở bên trong Garage 10 xe
        if (g_InGarage && g_CurrentGarageIdx >= 0) {
            DrawSafeMarker(kGarageExitWalkX, kGarageExitWalkY, kGarageExitWalkZ, 70, 180, 255, 185);
            if (IsNear2D(pos.x, pos.y, pos.z, kGarageExitWalkX, kGarageExitWalkY, kGarageExitWalkZ, 2.8f, 3.5f)) {
                DrawText2D("Bam [Dung / D-Pad Phai] de di bo ra ngoai", 0.50f, 0.08f, 0.36f, 255, 255, 255, 255, true);
                ShowHelp("Bam ~INPUT_CONTEXT~ de di bo ra ngoai");
                if (ControlJustPressed(INPUT_CONTEXT)) {
                    ExitGarage(-1);
                    continue;
                }
            }

            if (PED::IS_PED_IN_ANY_VEHICLE(ped, FALSE)) {
                Vehicle curVeh = PED::GET_VEHICLE_PED_IS_IN(ped, FALSE);
                DrawText2D("Bam [Dung / D-Pad Phai] de lai xe ra duong", 0.50f, 0.08f, 0.36f, 255, 230, 120, 255, true);
                ShowHelp("Bam ~INPUT_CONTEXT~ de lai xe ra duong");
                if (ControlJustPressed(INPUT_CONTEXT)) {
                    int slot = -1;
                    for (int i = 0; i < kMaxCarsPerGarage; ++i) {
                        if (g_SpawnedCars[i] == curVeh) {
                            slot = i;
                            break;
                        }
                    }
                    ExitGarage(slot);
                    continue;
                }
            }
            continue;
        }

        // Ở ngoài thế giới: vẽ marker rõ ràng từ 35m và nới rộng vùng bấm (XY 4.0m, Z 4.5m)
        bool inVeh = (PED::IS_PED_IN_ANY_VEHICLE(ped, FALSE) != FALSE);
        for (int i = 0; i < kMaxProperties; ++i) {
            Property& p = g_Properties[i];

            float dHouseXYSq = DistXYSq(pos.x, pos.y, p.housePos.x, p.housePos.y);
            if (dHouseXYSq < 1225.0f) { // < 35m
                if (p.ownerChar == myChar) {
                    DrawSafeMarker(p.housePos.x, p.housePos.y, p.housePos.z, 60, 220, 120, 185);
                } else {
                    DrawSafeMarker(p.housePos.x, p.housePos.y, p.housePos.z, 80, 165, 255, 185);
                }

                if (dHouseXYSq < 144.0f && !inVeh) { // < 12m: hiện khoảng cách để dễ đứng đúng chỗ
                    float distM = std::sqrt(dHouseXYSq);
                    bool inRange = IsNear2D(pos.x, pos.y, pos.z, p.housePos.x, p.housePos.y, p.housePos.z, 4.0f, 4.5f);
                    char tip[128];
                    if (inRange) {
                        std::snprintf(tip, sizeof(tip), "%s - Bam [Dung / D-Pad Phai] de mua / quan ly", p.name);
                        DrawText2D(tip, 0.50f, 0.08f, 0.36f, 120, 255, 160, 255, true);
                        ShowHelp("Bam ~INPUT_CONTEXT~ de mua / quan ly Nha & Garage");
                        if (ControlJustPressed(INPUT_CONTEXT)) {
                            if (p.ownerChar != -1 && p.ownerChar != myChar) {
                                ShowNotification("Nha nay da thuoc ve nhan vat khac.");
                            } else {
                                g_SelectedPropIdx = i;
                                g_MenuCursor = 0;
                                g_BuyMenuOpen = true;
                            }
                            break;
                        }
                    } else {
                        std::snprintf(tip, sizeof(tip), "%s (cach %.1fm)", p.name, distM);
                        DrawText2D(tip, 0.50f, 0.08f, 0.33f, 220, 235, 255, 235, true);
                    }
                }
            }

            // Cổng chạy xe vào Garage 10 chỗ
            if (p.ownerChar == myChar && inVeh) {
                float dGarXYSq = DistXYSq(pos.x, pos.y, p.garagePos.x, p.garagePos.y);
                if (dGarXYSq < 1225.0f) { // < 35m
                    DrawSafeMarker(p.garagePos.x, p.garagePos.y, p.garagePos.z, 255, 200, 50, 185);
                    if (IsNear2D(pos.x, pos.y, pos.z, p.garagePos.x, p.garagePos.y, p.garagePos.z, 4.5f, 4.5f)) {
                        DrawText2D("Bam [Dung / D-Pad Phai] de cat xe vao Garage 10 cho", 0.50f, 0.08f, 0.36f, 255, 225, 110, 255, true);
                        ShowHelp("Bam ~INPUT_CONTEXT~ de cat xe vao Garage 10 cho");
                        if (ControlJustPressed(INPUT_CONTEXT)) {
                            ParkCurrentVehicleIntoGarage(i);
                            break;
                        }
                    }
                }
            }
        }
    }
}

static bool    g_ScriptRegistered = false;
static HMODULE g_ModuleHandle     = 0;

static void RegisterModScript(HMODULE hMod) {
    if (g_ScriptRegistered) return;
    g_ModuleHandle = (hMod != 0) ? hMod : (HMODULE)&g_ScriptRegistered;
    scriptRegister(g_ModuleHandle, ScriptMain);
    g_ScriptRegistered = true;
}

static void UnregisterModScript() {
    if (!g_ScriptRegistered) return;
    ClearGarageCars();
    ReleaseGarageInterior();
    scriptUnregister(g_ModuleHandle);
    g_ScriptRegistered = false;
}

// Chạy tự động khi iOS / posthook nạp file .dylib bằng dlopen()
__attribute__((constructor))
static void OnDylibLoad() {
    RegisterModScript(0);
}

__attribute__((destructor))
static void OnDylibUnload() {
    UnregisterModScript();
}

// Xuất đúng tên C (không bị name-mangling) để tương thích nếu loader gọi DllMain
extern "C" __attribute__((visibility("default")))
void DllMain(HMODULE hInstance, unsigned int reason, void* reserved) {
    switch (reason) {
        case DLL_PROCESS_ATTACH:
            RegisterModScript(hInstance);
            break;
        case DLL_PROCESS_DETACH:
            UnregisterModScript();
            break;
    }
}
