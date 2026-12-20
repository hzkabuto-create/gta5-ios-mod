#include "inc/main.h"
#include "inc/natives.h"
#include "inc/types.h"
#include "inc/enums.h"

#include <cstdio>
#include <cstring>
#include <cmath>
#include <vector>

// Đảm bảo tương thích tuyệt đối với trình nạp posthook arm64 trên iOS
extern "C" {
    void scriptRegister(HMODULE module, void(*LP_SCRIPT_MAIN)());
    void scriptUnregister(HMODULE module);
    void scriptWait(DWORD time);
}

// ============================================================================
// CẤU HÌNH ĐIỀU KHIỂN CHUẨN GỐC & CHỐNG XUNG ĐỘT CẢM ỨNG IPHONE
// ============================================================================
// Nút D-Pad Phải (Control 74 - Bật đèn pha / Tương tác phụ): Không làm nhảy (X) hay đánh
#define INPUT_OPEN_PHONE 74   
#define INPUT_CONTEXT    51   // E / Nút tương tác ngữ cảnh
#define INPUT_UP         172  // D-Pad Lên
#define INPUT_DOWN       173  // D-Pad Xuống
#define INPUT_SELECT     176  // Xác nhận
#define INPUT_BACK       177  // Quay lại

// ============================================================================
// CẤU TRÚC DỮ LIỆU CỐT LÕI
// ============================================================================
struct SavedCar {
    bool active;
    Hash model;
    int primaryColor;
    int secondaryColor;
    int pearlColor;
    int wheelColor;
    int wheelType;
    int windowTint;
    bool hasTurbo;
    char plate[12];
};

struct PropertyData {
    const char* name;
    int price;
    int dailyRent;
    float doorX, doorY, doorZ;
    float garageInX, garageInY, garageInZ;
    float carOutX, carOutY, carOutZ, carOutHeading;
    int ownerChar; // -1: Chưa bán | 0: Michael | 1: Franklin | 2: Trevor
    bool isRented;
    SavedCar slots[10];
    Blip mapBlip;
};

struct InteriorLocation {
    const char* name;
    int blipSprite;
    int blipColor;
    const char* iplName;
    float outX, outY, outZ;
    float inX, inY, inZ, inHeading;
    int type; // 0: Cửa hàng/Quán ăn | 1: Bệnh viện
    Blip mapBlip;
};

struct GasStation {
    float x, y, z;
    Blip mapBlip;
};

// ============================================================================
// TRẠNG THÁI TOÀN CỤC
// ============================================================================
static float g_Hunger = 100.0f;
static float g_Thirst = 100.0f;
static float g_Sleep  = 100.0f;

enum ItemID {
    ITEM_BURGER = 0,
    ITEM_PIZZA,
    ITEM_WATER,
    ITEM_SODA,
    ITEM_COFFEE,
    ITEM_MEDKIT,
    ITEM_BANDAGE,
    ITEM_ARMOR,
    ITEM_COUNT
};

static const char* g_ItemNames[ITEM_COUNT] = {
    "Burger Bo (+30 Doi, -5 Khat)",
    "Pizza Hai San (+40 Doi)",
    "Nuoc Suoi (+35 Khat)",
    "Nuoc Ngot eCola (+30 Khat, +5 Doi)",
    "Ca Phe Nong (+25 Khat, +20 Tinh Tao)",
    "Tui Y Te Medkit (+50 Mau)",
    "Bang Gac (+25 Mau)",
    "Ao Giap Chong Dan (+50 Giap)"
};

static const int g_ItemPrices[ITEM_COUNT] = { 15, 25, 8, 10, 12, 120, 50, 250 };
static int g_Inventory[ITEM_COUNT] = { 2, 0, 2, 1, 0, 1, 1, 0 };

// Xăng xe & Thời gian thuê nhà
static Vehicle g_LastVehicle = 0;
static float g_CurrentFuel = 100.0f;
static int g_LastRentDay = -1;

// Trạng thái nội thất & Gara
static bool g_InGarage = false;
static int g_CurrentGaragePropIdx = -1;
static Vehicle g_GarageSpawnedCars[10] = { 0 };

static bool g_InBuilding = false;
static int g_CurrentBuildingIdx = -1;

// Giao diện Điện thoại
static bool g_PhoneOpen = false;
static int g_MenuTab = 0;
static int g_MenuCursor = 0;

// Danh sách 6 Bất động sản & Gara 10 xe chuẩn SPA II
static PropertyData g_Properties[6] = {
    { "Eclipse Towers Penthouse", 500000, 4500, -773.40f, 312.00f, 85.70f, -796.60f, 303.20f, 85.70f, -793.20f, 298.50f, 85.70f, 180.0f, -1, false, {}, 0 },
    { "3 Alta Street Apt 57",     220000, 2200, -262.80f, -965.40f, 31.22f, -284.50f, -989.50f, 24.13f, -289.00f, -994.00f, 24.13f, 160.0f, -1, false, {}, 0 },
    { "Del Perro Heights Apt 4",  200000, 2000, -1447.00f, -538.00f, 34.74f, -1452.50f, -514.20f, 31.50f, -1456.00f, -509.00f, 31.50f, 35.0f, -1, false, {}, 0 },
    { "3655 Wild Oats Drive",     800000, 6500, -174.30f, 497.80f, 137.65f, -172.80f, 483.20f, 137.65f, -168.00f, 478.00f, 137.65f, 190.0f, -1, false, {}, 0 },
    { "Unit 2 Popular St Garage", 150000, 1500, 851.50f, -1023.40f, 27.60f, 851.50f, -1023.40f, 27.60f, 845.00f, -1020.00f, 27.60f, 90.0f, -1, false, {}, 0 },
    { "4401 Procopio Dr House",   165000, 1600, -14.80f, 6654.20f, 31.50f, -23.50f, 6645.00f, 31.20f, -28.00f, 6640.00f, 31.20f, 135.0f, -1, false, {}, 0 }
};

// Tọa độ 10 ô đỗ xe trong hầm Gara High-End
static const float g_GarageSlotCoords[10][4] = {
    { 223.4f, -1001.0f, -99.0f, 270.0f },
    { 223.4f, -996.0f,  -99.0f, 270.0f },
    { 223.4f, -991.0f,  -99.0f, 270.0f },
    { 223.4f, -986.0f,  -99.0f, 270.0f },
    { 223.4f, -981.0f,  -99.0f, 270.0f },
    { 233.3f, -1001.0f, -99.0f, 90.0f  },
    { 233.3f, -996.0f,  -99.0f, 90.0f  },
    { 233.3f, -991.0f,  -99.0f, 90.0f  },
    { 233.3f, -986.0f,  -99.0f, 90.0f  },
    { 233.3f, -981.0f,  -99.0f, 90.0f  }
};

// Địa điểm mở cửa vào trực tiếp (Không hiệu ứng camera xoay chống kẹt máy)
static InteriorLocation g_Buildings[4] = {
    { "Cua Hang 24/7 Strawberry", 52, 2, "", 25.70f, -1347.30f, 29.49f, 28.50f, -1344.20f, 29.49f, 270.0f, 0, 0 },
    { "Cua Hang 24/7 Vinewood",   52, 2, "", 373.80f, 325.80f, 103.56f, 376.50f, 328.50f, 103.56f, 255.0f, 0, 0 },
    { "Benh Vien Pillbox Hill",    61, 1, "RC12B_HospitalInterior", 307.70f, -1433.40f, 29.80f, 315.20f, -1425.80f, 29.80f, 320.0f, 1, 0 },
    { "Quan An & Bar Tequi-la-la",93, 5, "v_rockclub", -565.10f, 276.60f, 83.13f, -560.50f, 281.20f, 82.17f, 265.0f, 0, 0 }
};

// 8 Trạm xăng chính phủ
static GasStation g_GasStations[8] = {
    { -70.21f, -1761.79f, 29.53f, 0 },
    { 265.64f, -1261.30f, 29.29f, 0 },
    { 819.65f, -1028.84f, 26.40f, 0 },
    { 1208.95f, -1402.56f, 35.22f, 0 },
    { -2096.24f, -320.28f, 13.16f, 0 },
    { 1785.36f, 3330.37f, 41.38f, 0 },
    { 2005.05f, 3773.88f, 32.40f, 0 },
    { 1701.31f, 6416.02f, 32.76f, 0 }
};

// ============================================================================
// HÀM TIỆN ÍCH CƠ BẢN & TIỀN TỆ GỐC
// ============================================================================
static void Notify(const char* text) {
    UI::_SET_NOTIFICATION_TEXT_ENTRY("STRING");
    UI::_ADD_TEXT_COMPONENT_STRING((char*)text);
    UI::_DRAW_NOTIFICATION(false, false);
}

static void ShowHelp(const char* text) {
    UI::_SET_TEXT_COMPONENT_FORMAT("STRING");
    UI::_ADD_TEXT_COMPONENT_STRING((char*)text);
    UI::_DISPLAY_HELP_TEXT_FROM_STRING_LABEL(0, 0, 1, -1);
}

static void DrawText2D(const char* text, float x, float y, float scale, int r, int g, int b, int a, bool center = false) {
    UI::SET_TEXT_FONT(0);
    UI::SET_TEXT_PROPORTIONAL(1);
    UI::SET_TEXT_SCALE(scale, scale);
    UI::SET_TEXT_COLOUR(r, g, b, a);
    UI::SET_TEXT_DROP_SHADOW();
    UI::SET_TEXT_EDGE(1, 0, 0, 0, 255);
    UI::SET_TEXT_CENTRE(center);
    UI::_SET_TEXT_ENTRY("STRING");
    UI::_ADD_TEXT_COMPONENT_STRING((char*)text);
    UI::_DRAW_TEXT(x, y);
}

static int GetCurrentCharIndex() {
    Hash model = ENTITY::GET_ENTITY_MODEL(PLAYER::PLAYER_PED_ID());
    if (model == GAMEPLAY::GET_HASH_KEY("player_zero")) return 0; // Michael
    if (model == GAMEPLAY::GET_HASH_KEY("player_one"))  return 1; // Franklin
    if (model == GAMEPLAY::GET_HASH_KEY("player_two"))  return 2; // Trevor
    return 0;
}

static Hash GetStatHashForChar(int charIdx) {
    if (charIdx == 0) return GAMEPLAY::GET_HASH_KEY("SP0_TOTAL_CASH");
    if (charIdx == 1) return GAMEPLAY::GET_HASH_KEY("SP1_TOTAL_CASH");
    return GAMEPLAY::GET_HASH_KEY("SP2_TOTAL_CASH");
}

static int GetCharCash(int charIdx) {
    int cash = 0;
    STATS::STAT_GET_INT(GetStatHashForChar(charIdx), &cash, -1);
    return cash;
}

static void AddCharCash(int charIdx, int amount) {
    int next = GetCharCash(charIdx) + amount;
    if (next < 0) next = 0;
    STATS::STAT_SET_INT(GetStatHashForChar(charIdx), next, true);
}

static float Dist3D(float x1, float y1, float z1, float x2, float y2, float z2) {
    float dx = x1 - x2, dy = y1 - y2, dz = z1 - z2;
    return std::sqrt(dx * dx + dy * dy + dz * dz);
}

// ============================================================================
// HỆ THỐNG LƯU & TẢI DỮ LIỆU (SANDBOX SAFE)
// ============================================================================
static FILE* OpenSaveFile(const char* mode) {
    FILE* f = std::fopen("GTA5_iOS_SME_v3.dat", mode);
    if (!f) f = std::fopen("scripts/GTA5_iOS_SME_v3.dat", mode);
    return f;
}

static void SaveRPData() {
    FILE* f = OpenSaveFile("wb");
    if (!f) return;

    int magic = 0x534D4533; // "SME3"
    std::fwrite(&magic, sizeof(int), 1, f);
    std::fwrite(&g_Hunger, sizeof(float), 1, f);
    std::fwrite(&g_Thirst, sizeof(float), 1, f);
    std::fwrite(&g_Sleep, sizeof(float), 1, f);
    std::fwrite(&g_CurrentFuel, sizeof(float), 1, f);
    std::fwrite(&g_LastRentDay, sizeof(int), 1, f);
    std::fwrite(g_Inventory, sizeof(int), ITEM_COUNT, f);

    for (int i = 0; i < 6; i++) {
        std::fwrite(&g_Properties[i].ownerChar, sizeof(int), 1, f);
        std::fwrite(&g_Properties[i].isRented, sizeof(bool), 1, f);
        std::fwrite(g_Properties[i].slots, sizeof(SavedCar), 10, f);
    }
    std::fclose(f);
}

static void LoadRPData() {
    FILE* f = OpenSaveFile("rb");
    if (!f) return;

    int magic = 0;
    if (std::fread(&magic, sizeof(int), 1, f) != 1 || magic != 0x534D4533) {
        std::fclose(f);
        return;
    }
    std::fread(&g_Hunger, sizeof(float), 1, f);
    std::fread(&g_Thirst, sizeof(float), 1, f);
    std::fread(&g_Sleep, sizeof(float), 1, f);
    std::fread(&g_CurrentFuel, sizeof(float), 1, f);
    std::fread(&g_LastRentDay, sizeof(int), 1, f);
    std::fread(g_Inventory, sizeof(int), ITEM_COUNT, f);

    for (int i = 0; i < 6; i++) {
        std::fread(&g_Properties[i].ownerChar, sizeof(int), 1, f);
        std::fread(&g_Properties[i].isRented, sizeof(bool), 1, f);
        std::fread(g_Properties[i].slots, sizeof(SavedCar), 10, f);
    }
    std::fclose(f);
}

// ============================================================================
// HỆ THỐNG GARA 10 XE THỰC TẾ (CHUẨN SPA II)
// ============================================================================
static void ClearSpawnedGarageCars() {
    for (int i = 0; i < 10; i++) {
        if (g_GarageSpawnedCars[i] != 0 && ENTITY::DOES_ENTITY_EXIST(g_GarageSpawnedCars[i])) {
            VEHICLE::DELETE_VEHICLE(&g_GarageSpawnedCars[i]);
        }
        g_GarageSpawnedCars[i] = 0;
    }
}

static Vehicle SpawnCarFromData(const SavedCar& data, float x, float y, float z, float heading) {
    if (!data.active || !STREAMING::IS_MODEL_VALID(data.model)) return 0;
    STREAMING::REQUEST_MODEL(data.model);
    int timeout = 0;
    while (!STREAMING::HAS_MODEL_LOADED(data.model) && timeout < 100) {
        scriptWait(10);
        timeout++;
    }
    if (!STREAMING::HAS_MODEL_LOADED(data.model)) return 0;

    Vehicle veh = VEHICLE::CREATE_VEHICLE(data.model, x, y, z, heading, true, false);
    VEHICLE::SET_VEHICLE_ON_GROUND_PROPERLY(veh);
    VEHICLE::SET_VEHICLE_COLOURS(veh, data.primaryColor, data.secondaryColor);
    VEHICLE::SET_VEHICLE_EXTRA_COLOURS(veh, data.pearlColor, data.wheelColor);
    VEHICLE::SET_VEHICLE_WHEEL_TYPE(veh, data.wheelType);
    VEHICLE::SET_VEHICLE_WINDOW_TINT(veh, data.windowTint);
    VEHICLE::SET_VEHICLE_MOD_KIT(veh, 0);
    VEHICLE::TOGGLE_VEHICLE_MOD(veh, 18, data.hasTurbo);
    VEHICLE::SET_VEHICLE_NUMBER_PLATE_TEXT(veh, data.plate);
    STREAMING::SET_MODEL_AS_NO_LONGER_NEEDED(data.model);
    return veh;
}

static void EnterGarageInterior(int propIdx, Vehicle enteringVeh) {
    PropertyData& prop = g_Properties[propIdx];
    Ped ped = PLAYER::PLAYER_PED_ID();

    int storedSlot = -1;
    if (enteringVeh != 0 && ENTITY::DOES_ENTITY_EXIST(enteringVeh)) {
        for (int s = 0; s < 10; s++) {
            if (!prop.slots[s].active) {
                SavedCar& c = prop.slots[s];
                c.active = true;
                c.model = ENTITY::GET_ENTITY_MODEL(enteringVeh);
                VEHICLE::GET_VEHICLE_COLOURS(enteringVeh, &c.primaryColor, &c.secondaryColor);
                VEHICLE::GET_VEHICLE_EXTRA_COLOURS(enteringVeh, &c.pearlColor, &c.wheelColor);
                c.wheelType = VEHICLE::GET_VEHICLE_WHEEL_TYPE(enteringVeh);
                c.windowTint = VEHICLE::GET_VEHICLE_WINDOW_TINT(enteringVeh);
                c.hasTurbo = VEHICLE::IS_TOGGLE_MOD_ON(enteringVeh, 18);
                std::strncpy(c.plate, VEHICLE::GET_VEHICLE_NUMBER_PLATE_TEXT(enteringVeh), 11);
                c.plate[11] = '\0';
                storedSlot = s;
                break;
            }
        }
        if (storedSlot == -1) {
            Notify("~r~Garage da day 10 xe! Khong the cat them.");
            return;
        }
        VEHICLE::DELETE_VEHICLE(&enteringVeh);
        SaveRPData();
    }

    STREAMING::REQUEST_IPL("apa_v_mp_h_01_a");
    scriptWait(150);

    ClearSpawnedGarageCars();
    for (int s = 0; s < 10; s++) {
        if (prop.slots[s].active) {
            g_GarageSpawnedCars[s] = SpawnCarFromData(
                prop.slots[s],
                g_GarageSlotCoords[s][0],
                g_GarageSlotCoords[s][1],
                g_GarageSlotCoords[s][2],
                g_GarageSlotCoords[s][3]
            );
        }
    }

    TASK::CLEAR_PED_TASKS_IMMEDIATELY(ped);
    ENTITY::SET_ENTITY_COORDS(ped, 228.15f, -993.37f, -99.00f, false, false, false, true);
    ENTITY::SET_ENTITY_HEADING(ped, 0.0f);

    g_InGarage = true;
    g_CurrentGaragePropIdx = propIdx;
    if (storedSlot != -1) {
        char msg[64];
        std::snprintf(msg, sizeof(msg), "~g~Da cat xe vao o so %d trong Garage.", storedSlot + 1);
        Notify(msg);
    } else {
        Notify("~b~Chao mung vao Garage 10 xe!");
    }
}

static void ExitGarageInterior(int driveOutSlot) {
    if (g_CurrentGaragePropIdx < 0) return;
    PropertyData& prop = g_Properties[g_CurrentGaragePropIdx];
    Ped ped = PLAYER::PLAYER_PED_ID();

    if (driveOutSlot >= 0 && driveOutSlot < 10 && prop.slots[driveOutSlot].active) {
        SavedCar carCopy = prop.slots[driveOutSlot];
        prop.slots[driveOutSlot].active = false;
        SaveRPData();

        ClearSpawnedGarageCars();
        ENTITY::SET_ENTITY_COORDS(ped, prop.carOutX, prop.carOutY, prop.carOutZ, false, false, false, true);
        Vehicle outVeh = SpawnCarFromData(carCopy, prop.carOutX, prop.carOutY, prop.carOutZ, prop.carOutHeading);
        if (outVeh != 0) {
            PED::SET_PED_INTO_VEHICLE(ped, outVeh, -1);
            g_CurrentFuel = 100.0f;
        }
    } else {
        ClearSpawnedGarageCars();
        ENTITY::SET_ENTITY_COORDS(ped, prop.doorX, prop.doorY, prop.doorZ, false, false, false, true);
    }

    g_InGarage = false;
    g_CurrentGaragePropIdx = -1;
}

// ============================================================================
// BIỂU TƯỢNG BẢN ĐỒ & THU NHẬP CHO THUÊ THEO NGÀY IN-GAME
// ============================================================================
static void RefreshBlips() {
    for (int i = 0; i < 6; i++) {
        if (g_Properties[i].mapBlip != 0 && UI::DOES_BLIP_EXIST(g_Properties[i].mapBlip)) {
            UI::REMOVE_BLIP(&g_Properties[i].mapBlip);
        }
        Blip b = UI::ADD_BLIP_FOR_COORD(g_Properties[i].doorX, g_Properties[i].doorY, g_Properties[i].doorZ);
        UI::SET_BLIP_SPRITE(b, g_Properties[i].ownerChar == -1 ? 350 : 40);
        int color = 0;
        if (g_Properties[i].ownerChar == 0) color = 3;      // Michael (Xanh dương)
        else if (g_Properties[i].ownerChar == 1) color = 2; // Franklin (Xanh lá)
        else if (g_Properties[i].ownerChar == 2) color = 17;// Trevor (Cam)
        UI::SET_BLIP_COLOUR(b, color);
        UI::SET_BLIP_SCALE(b, 0.8f);
        UI::SET_BLIP_AS_SHORT_RANGE(b, true);
        g_Properties[i].mapBlip = b;
    }
}

static void InitWorldBlips() {
    RefreshBlips();
    for (int i = 0; i < 4; i++) {
        Blip b = UI::ADD_BLIP_FOR_COORD(g_Buildings[i].outX, g_Buildings[i].outY, g_Buildings[i].outZ);
        UI::SET_BLIP_SPRITE(b, g_Buildings[i].blipSprite);
        UI::SET_BLIP_COLOUR(b, g_Buildings[i].blipColor);
        UI::SET_BLIP_SCALE(b, 0.75f);
        UI::SET_BLIP_AS_SHORT_RANGE(b, true);
        g_Buildings[i].mapBlip = b;
    }
    for (int i = 0; i < 8; i++) {
        Blip b = UI::ADD_BLIP_FOR_COORD(g_GasStations[i].x, g_GasStations[i].y, g_GasStations[i].z);
        UI::SET_BLIP_SPRITE(b, 361);
        UI::SET_BLIP_COLOUR(b, 1);
        UI::SET_BLIP_SCALE(b, 0.7f);
        UI::SET_BLIP_AS_SHORT_RANGE(b, true);
        g_GasStations[i].mapBlip = b;
    }
}

static void UpdateDailyRentIncome() {
    int today = TIME::GET_CLOCK_DAY_OF_MONTH();
    if (g_LastRentDay == -1) {
        g_LastRentDay = today;
        return;
    }
    if (today != g_LastRentDay) {
        g_LastRentDay = today;
        int totalEarnedCurrent = 0;
        int curChar = GetCurrentCharIndex();

        for (int i = 0; i < 6; i++) {
            if (g_Properties[i].ownerChar >= 0 && g_Properties[i].isRented) {
                AddCharCash(g_Properties[i].ownerChar, g_Properties[i].dailyRent);
                if (g_Properties[i].ownerChar == curChar) {
                    totalEarnedCurrent += g_Properties[i].dailyRent;
                }
            }
        }
        SaveRPData();
        if (totalEarnedCurrent > 0) {
            char msg[64];
            std::snprintf(msg, sizeof(msg), "~g~Thu nhap cho thue bat dong san hom nay: +$%d", totalEarnedCurrent);
            Notify(msg);
        }
    }
}

// ============================================================================
// SINH TỒN (ĐÓI / KHÁT / NGỦ) & XĂNG XE
// ============================================================================
static void UpdateSurvivalAndFuel(int deltaMs) {
    Ped ped = PLAYER::PLAYER_PED_ID();
    if (ENTITY::IS_ENTITY_DEAD(ped)) {
        g_Hunger = 100.0f;
        g_Thirst = 100.0f;
        g_Sleep  = 100.0f;
        return;
    }

    float dt = deltaMs / 1000.0f;
    if (dt > 0.5f) dt = 0.5f;

    float mult = 1.0f;
    if (AI::IS_PED_SPRINTING(ped)) mult = 2.2f;
    else if (AI::IS_PED_RUNNING(ped) || PED::IS_PED_SWIMMING(ped)) mult = 1.5f;

    g_Hunger -= 0.032f * mult * dt;
    g_Thirst -= 0.050f * mult * dt;
    g_Sleep  -= 0.022f * dt;

    if (g_Hunger < 0.0f) g_Hunger = 0.0f;
    if (g_Thirst < 0.0f) g_Thirst = 0.0f;
    if (g_Sleep  < 0.0f) g_Sleep  = 0.0f;

    if (g_Hunger < 15.0f || g_Thirst < 15.0f || g_Sleep < 15.0f) {
        CONTROLS::DISABLE_CONTROL_ACTION(0, 21, true);
        if (g_Sleep < 10.0f) {
            GRAPHICS::SET_TIMECYCLE_MODIFIER("drug_driving_blend01");
        }
    } else {
        GRAPHICS::CLEAR_TIMECYCLE_MODIFIER();
    }

    static float damageTimer = 0.0f;
    if (g_Hunger <= 0.0f || g_Thirst <= 0.0f) {
        damageTimer += dt;
        if (damageTimer >= 3.0f) {
            damageTimer = 0.0f;
            ENTITY::SET_ENTITY_HEALTH(ped, ENTITY::GET_ENTITY_HEALTH(ped) - 5);
        }
    }

    if (PED::IS_PED_IN_ANY_VEHICLE(ped, false)) {
        Vehicle veh = PED::GET_VEHICLE_PED_IS_IN(ped, false);
        if (VEHICLE::GET_PED_IN_VEHICLE_SEAT(veh, -1) == ped && !VEHICLE::IS_THIS_MODEL_A_BICYCLE(ENTITY::GET_ENTITY_MODEL(veh))) {
            if (veh != g_LastVehicle) {
                g_LastVehicle = veh;
                if (g_CurrentFuel <= 1.0f) g_CurrentFuel = 65.0f;
            }
            float speed = ENTITY::GET_ENTITY_SPEED(veh);
            if (speed > 1.0f && g_CurrentFuel > 0.0f) {
                g_CurrentFuel -= (0.04f + speed * 0.004f) * dt;
                if (g_CurrentFuel < 0.0f) g_CurrentFuel = 0.0f;
            }
            if (g_CurrentFuel <= 0.0f) {
                VEHICLE::SET_VEHICLE_ENGINE_ON(veh, false, true, true);
            }
        }
    }
}

static void DrawSurvivalHUD() {
    int rH = 255, gH = g_Hunger < 20.0f ? 60 : 180, bH = 40;
    int rT = g_Thirst < 20.0f ? 255 : 60,  gT = g_Thirst < 20.0f ? 60 : 190, bT = 255;
    int rS = g_Sleep  < 20.0f ? 255 : 180, gS = g_Sleep  < 20.0f ? 60 : 140, bS = 255;

    char buf[32];
    std::snprintf(buf, sizeof(buf), "Doi: %d%%", (int)g_Hunger);
    DrawText2D(buf, 0.165f, 0.905f, 0.30f, rH, gH, bH, 235);

    std::snprintf(buf, sizeof(buf), "Khat: %d%%", (int)g_Thirst);
    DrawText2D(buf, 0.165f, 0.930f, 0.30f, rT, gT, bT, 235);

    std::snprintf(buf, sizeof(buf), "Ngu: %d%%", (int)g_Sleep);
    DrawText2D(buf, 0.165f, 0.955f, 0.30f, rS, gS, bS, 235);

    if (PED::IS_PED_IN_ANY_VEHICLE(PLAYER::PLAYER_PED_ID(), false)) {
        std::snprintf(buf, sizeof(buf), "Xang: %d%%", (int)g_CurrentFuel);
        DrawText2D(buf, 0.235f, 0.955f, 0.30f, g_CurrentFuel < 15.0f ? 255 : 100, 235, 100, 240);
    }
}

// ============================================================================
// ĐIỆN THOẠI RP (MỞ BẰNG NÚT PHẢI D-PAD / PHÍM H - CHỐNG TRÙNG CẢM ỨNG)
// ============================================================================
static void UseInventoryItem(int itemIdx) {
    if (g_Inventory[itemIdx] <= 0) return;
    Ped ped = PLAYER::PLAYER_PED_ID();
    g_Inventory[itemIdx]--;

    switch (itemIdx) {
        case ITEM_BURGER:  g_Hunger += 30.0f; g_Thirst -= 5.0f; break;
        case ITEM_PIZZA:   g_Hunger += 40.0f; break;
        case ITEM_WATER:   g_Thirst += 35.0f; break;
        case ITEM_SODA:    g_Thirst += 30.0f; g_Hunger += 5.0f; break;
        case ITEM_COFFEE:  g_Thirst += 25.0f; g_Sleep += 20.0f; break;
        case ITEM_MEDKIT:  ENTITY::SET_ENTITY_HEALTH(ped, ENTITY::GET_ENTITY_HEALTH(ped) + 50); break;
        case ITEM_BANDAGE: ENTITY::SET_ENTITY_HEALTH(ped, ENTITY::GET_ENTITY_HEALTH(ped) + 25); break;
        case ITEM_ARMOR:   PED::ADD_ARMOUR_TO_PED(ped, 50); break;
    }
    if (g_Hunger > 100.0f) g_Hunger = 100.0f;
    if (g_Thirst > 100.0f) g_Thirst = 100.0f;
    if (g_Sleep  > 100.0f) g_Sleep  = 100.0f;
    if (g_Thirst < 0.0f)   g_Thirst = 0.0f;

    SaveRPData();
    Notify("~g~Da su dung vat pham!");
}

static void HandleAndDrawPhoneMenu() {
    if (CONTROLS::IS_CONTROL_JUST_PRESSED(0, INPUT_OPEN_PHONE)) {
        g_PhoneOpen = !g_PhoneOpen;
        g_MenuTab = 0;
        g_MenuCursor = 0;
    }
    if (!g_PhoneOpen) return;

    CONTROLS::DISABLE_CONTROL_ACTION(0, 22, true);
    CONTROLS::DISABLE_CONTROL_ACTION(0, 24, true);

    GRAPHICS::DRAW_RECT(0.82f, 0.48f, 0.28f, 0.56f, 15, 20, 30, 225);
    GRAPHICS::DRAW_RECT(0.82f, 0.22f, 0.28f, 0.05f, 30, 110, 210, 245);

    int maxItems = 0;
    int curChar = GetCurrentCharIndex();

    if (g_MenuTab == 0) {
        DrawText2D("STORY MODE ENHANCED v3.0", 0.82f, 0.205f, 0.34f, 255, 255, 255, 255, true);
        const char* tabs[4] = {
            "1. Tui Do Ca Nhan (Inventory)",
            "2. Dynasty 8 (Nha & Garage)",
            "3. Hao Customs (Sua & Nang Cap)",
            "4. Dat Ship Do An / Y Te Nhanh"
        };
        maxItems = 4;
        for (int i = 0; i < maxItems; i++) {
            bool sel = (g_MenuCursor == i);
            DrawText2D(tabs[i], 0.695f, 0.27f + i * 0.055f, 0.33f, sel ? 255 : 210, sel ? 220 : 210, sel ? 50 : 210, 255);
        }
    }
    else if (g_MenuTab == 1) {
        DrawText2D("TUI DO CA NHAN", 0.82f, 0.205f, 0.36f, 255, 255, 255, 255, true);
        std::vector<int> ownedIdx;
        for (int i = 0; i < ITEM_COUNT; i++) {
            if (g_Inventory[i] > 0) ownedIdx.push_back(i);
        }
        maxItems = (int)ownedIdx.size();
        if (maxItems == 0) {
            DrawText2D("Tui do dang trong!", 0.82f, 0.32f, 0.33f, 180, 180, 180, 255, true);
        } else {
            if (g_MenuCursor >= maxItems) g_MenuCursor = maxItems - 1;
            for (int i = 0; i < maxItems; i++) {
                int id = ownedIdx[i];
                char line[80];
                std::snprintf(line, sizeof(line), "[x%d] %s", g_Inventory[id], g_ItemNames[id]);
                bool sel = (g_MenuCursor == i);
                DrawText2D(line, 0.695f, 0.27f + i * 0.048f, 0.30f, sel ? 100 : 220, sel ? 255 : 220, sel ? 100 : 220, 255);
            }
            if (CONTROLS::IS_DISABLED_CONTROL_JUST_PRESSED(0, INPUT_SELECT) || CONTROLS::IS_CONTROL_JUST_PRESSED(0, INPUT_SELECT)) {
                UseInventoryItem(ownedIdx[g_MenuCursor]);
            }
        }
    }
    else if (g_MenuTab == 2) {
        DrawText2D("DYNASTY 8 - BAT DONG SAN", 0.82f, 0.205f, 0.36f, 255, 255, 255, 255, true);
        maxItems = 6;
        for (int i = 0; i < 6; i++) {
            char line[80];
            if (g_Properties[i].ownerChar == -1)
                std::snprintf(line, sizeof(line), "%s ($%d)", g_Properties[i].name, g_Properties[i].price);
            else if (g_Properties[i].ownerChar == curChar)
                std::snprintf(line, sizeof(line), "%s [%s +$%d/ngay]", g_Properties[i].name, g_Properties[i].isRented ? "Cho Thue" : "Dang O", g_Properties[i].dailyRent);
            else
                std::snprintf(line, sizeof(line), "%s [Chu khac]", g_Properties[i].name);

            bool sel = (g_MenuCursor == i);
            DrawText2D(line, 0.695f, 0.27f + i * 0.052f, 0.28f, sel ? 255 : 210, sel ? 215 : 210, sel ? 60 : 210, 255);
        }
        if (CONTROLS::IS_DISABLED_CONTROL_JUST_PRESSED(0, INPUT_SELECT) || CONTROLS::IS_CONTROL_JUST_PRESSED(0, INPUT_SELECT)) {
            PropertyData& p = g_Properties[g_MenuCursor];
            if (p.ownerChar == -1) {
                if (GetCharCash(curChar) >= p.price) {
                    AddCharCash(curChar, -p.price);
                    p.ownerChar = curChar;
                    RefreshBlips();
                    SaveRPData();
                    Notify("~g~Da mua thanh cong bat dong san!");
                } else {
                    Notify("~r~Khong du tien mua nha!");
                }
            } else if (p.ownerChar == curChar) {
                p.isRented = !p.isRented;
                SaveRPData();
                Notify(p.isRented ? "~y~Da bat che do cho thue sinh loi hang ngay." : "~b~Da tat cho thue, chuyen sang de o.");
            }
        }
    }
    else if (g_MenuTab == 3) {
        DrawText2D("HAO CUSTOMS MOBILE", 0.82f, 0.205f, 0.36f, 255, 255, 255, 255, true);
        const char* opts[3] = {
            "Sua Xe & Do Day Binh Xang ($200)",
            "Nang Cap Dong Co & Turbo ($1500)",
            "Ngu Nghi Nhanh Tai Cho (+100% Ngu - $100)"
        };
        maxItems = 3;
        for (int i = 0; i < 3; i++) {
            bool sel = (g_MenuCursor == i);
            DrawText2D(opts[i], 0.695f, 0.27f + i * 0.055f, 0.31f, sel ? 100 : 210, sel ? 220 : 210, sel ? 255 : 210, 255);
        }
        if (CONTROLS::IS_DISABLED_CONTROL_JUST_PRESSED(0, INPUT_SELECT) || CONTROLS::IS_CONTROL_JUST_PRESSED(0, INPUT_SELECT)) {
            Ped ped = PLAYER::PLAYER_PED_ID();
            if (g_MenuCursor == 0 && PED::IS_PED_IN_ANY_VEHICLE(ped, false) && GetCharCash(curChar) >= 200) {
                AddCharCash(curChar, -200);
                VEHICLE::SET_VEHICLE_FIXED(PED::GET_VEHICLE_PED_IS_IN(ped, false));
                g_CurrentFuel = 100.0f;
                Notify("~g~Da sua xe va do day xang!");
            } else if (g_MenuCursor == 1 && PED::IS_PED_IN_ANY_VEHICLE(ped, false) && GetCharCash(curChar) >= 1500) {
                AddCharCash(curChar, -1500);
                Vehicle v = PED::GET_VEHICLE_PED_IS_IN(ped, false);
                VEHICLE::SET_VEHICLE_MOD_KIT(v, 0);
                VEHICLE::TOGGLE_VEHICLE_MOD(v, 18, true);
                VEHICLE::SET_VEHICLE_MOD(v, 11, VEHICLE::GET_NUM_VEHICLE_MODS(v, 11) - 1, false);
                Notify("~g~Da nang cap Max Dong Co & Turbo!");
            } else if (g_MenuCursor == 2 && GetCharCash(curChar) >= 100) {
                AddCharCash(curChar, -100);
                g_Sleep = 100.0f;
                SaveRPData();
                Notify("~g~Da nghi ngoi hoi phuc 100% the luc!");
            }
        }
    }
    else if (g_MenuTab == 4) {
        DrawText2D("SHIP DO AN & Y TE", 0.82f, 0.205f, 0.36f, 255, 255, 255, 255, true);
        maxItems = ITEM_COUNT;
        for (int i = 0; i < ITEM_COUNT; i++) {
            char line[80];
            std::snprintf(line, sizeof(line), "$%d - %s", g_ItemPrices[i], g_ItemNames[i]);
            bool sel = (g_MenuCursor == i);
            DrawText2D(line, 0.695f, 0.265f + i * 0.045f, 0.28f, sel ? 255 : 210, sel ? 220 : 210, sel ? 80 : 210, 255);
        }
        if (CONTROLS::IS_DISABLED_CONTROL_JUST_PRESSED(0, INPUT_SELECT) || CONTROLS::IS_CONTROL_JUST_PRESSED(0, INPUT_SELECT)) {
            int price = g_ItemPrices[g_MenuCursor];
            if (GetCharCash(curChar) >= price) {
                AddCharCash(curChar, -price);
                g_Inventory[g_MenuCursor]++;
                SaveRPData();
                Notify("~g~Da mua va cat vao Tui Do!");
            } else {
                Notify("~r~Ban khong du tien!");
            }
        }
    }

    if (CONTROLS::IS_CONTROL_JUST_PRESSED(0, INPUT_UP) && maxItems > 0) {
        g_MenuCursor = (g_MenuCursor - 1 + maxItems) % maxItems;
    }
    if (CONTROLS::IS_CONTROL_JUST_PRESSED(0, INPUT_DOWN) && maxItems > 0) {
        g_MenuCursor = (g_MenuCursor + 1) % maxItems;
    }
    if (g_MenuTab == 0 && (CONTROLS::IS_DISABLED_CONTROL_JUST_PRESSED(0, INPUT_SELECT) || CONTROLS::IS_CONTROL_JUST_PRESSED(0, INPUT_SELECT))) {
        g_MenuTab = g_MenuCursor + 1;
        g_MenuCursor = 0;
    }
    if (CONTROLS::IS_CONTROL_JUST_PRESSED(0, INPUT_BACK)) {
        if (g_MenuTab > 0) {
            g_MenuTab = 0;
            g_MenuCursor = 0;
        } else {
            g_PhoneOpen = false;
        }
    }
}

// ============================================================================
// TƯƠNG TÁC THẾ GIỚI MỞ
// ============================================================================
static void HandleWorldInteractions() {
    Ped ped = PLAYER::PLAYER_PED_ID();
    Vector3 pos = ENTITY::GET_ENTITY_COORDS(ped, true);
    int curChar = GetCurrentCharIndex();

    if (g_InGarage) {
        GRAPHICS::DRAW_MARKER(1, 238.75f, -1004.85f, -100.0f, 0,0,0, 0,0,0, 1.5f, 1.5f, 1.0f, 50, 180, 255, 160, false, true, 2, false, 0, 0, false);
        if (Dist3D(pos.x, pos.y, pos.z, 238.75f, -1004.85f, -99.0f) < 2.2f) {
            ShowHelp("Bam ~INPUT_CONTEXT~ de di bo ra ngoai");
            if (CONTROLS::IS_CONTROL_JUST_PRESSED(0, INPUT_CONTEXT)) {
                ExitGarageInterior(-1);
                return;
            }
        }
        if (PED::IS_PED_IN_ANY_VEHICLE(ped, false)) {
            Vehicle curVeh = PED::GET_VEHICLE_PED_IS_IN(ped, false);
            for (int s = 0; s < 10; s++) {
                if (g_GarageSpawnedCars[s] == curVeh) {
                    ShowHelp("Bam ~INPUT_CONTEXT~ de lai xe ra khoi Garage");
                    if (CONTROLS::IS_CONTROL_JUST_PRESSED(0, INPUT_CONTEXT)) {
                        ExitGarageInterior(s);
                        return;
                    }
                }
            }
        }
        return;
    }

    if (g_InBuilding && g_CurrentBuildingIdx >= 0) {
        InteriorLocation& b = g_Buildings[g_CurrentBuildingIdx];
        GRAPHICS::DRAW_MARKER(1, b.inX, b.inY, b.inZ - 1.0f, 0,0,0, 0,0,0, 1.4f, 1.4f, 1.0f, 255, 200, 50, 160, false, true, 2, false, 0, 0, false);
        if (Dist3D(pos.x, pos.y, pos.z, b.inX, b.inY, b.inZ) < 2.5f) {
            if (b.type == 1) ShowHelp("Bam ~INPUT_CONTEXT~ de dieu tri ($100) hoac ra ngoai");
            else ShowHelp("Bam D-Pad Phai [H] mo Dien Thoai | Bam ~INPUT_CONTEXT~ de ra ngoai");

            if (CONTROLS::IS_CONTROL_JUST_PRESSED(0, INPUT_CONTEXT)) {
                if (b.type == 1 && ENTITY::GET_ENTITY_HEALTH(ped) < ENTITY::GET_ENTITY_MAX_HEALTH(ped) && GetCharCash(curChar) >= 100) {
                    AddCharCash(curChar, -100);
                    ENTITY::SET_ENTITY_HEALTH(ped, ENTITY::GET_ENTITY_MAX_HEALTH(ped));
                    g_Hunger = 100.0f; g_Thirst = 100.0f; g_Sleep = 100.0f;
                    Notify("~g~Bac si da dieu tri hoi phuc hoan toan!");
                } else {
                    ENTITY::SET_ENTITY_COORDS(ped, b.outX, b.outY, b.outZ, false, false, false, true);
                    g_InBuilding = false;
                    g_CurrentBuildingIdx = -1;
                }
                return;
            }
        }
        return;
    }

    for (int i = 0; i < 6; i++) {
        PropertyData& p = g_Properties[i];
        if (Dist3D(pos.x, pos.y, pos.z, p.doorX, p.doorY, p.doorZ) < 18.0f) {
            GRAPHICS::DRAW_MARKER(1, p.doorX, p.doorY, p.doorZ - 1.0f, 0,0,0, 0,0,0, 1.3f, 1.3f, 0.9f, 50, 220, 100, 150, false, true, 2, false, 0, 0, false);
            if (Dist3D(pos.x, pos.y, pos.z, p.doorX, p.doorY, p.doorZ) < 2.0f) {
                if (p.ownerChar == curChar) {
                    ShowHelp("Bam ~INPUT_CONTEXT~ de vao Garage 10 xe & Nghi ngoi");
                    if (CONTROLS::IS_CONTROL_JUST_PRESSED(0, INPUT_CONTEXT)) {
                        g_Sleep = 100.0f;
                        SaveRPData();
                        EnterGarageInterior(i, 0);
                        return;
                    }
                } else if (p.ownerChar == -1) {
                    ShowHelp("Nha dang ban! Bam D-Pad Phai [H] -> Dynasty 8 de mua");
                }
            }
        }

        if (p.ownerChar == curChar && PED::IS_PED_IN_ANY_VEHICLE(ped, false)) {
            if (Dist3D(pos.x, pos.y, pos.z, p.garageInX, p.garageInY, p.garageInZ) < 22.0f) {
                GRAPHICS::DRAW_MARKER(1, p.garageInX, p.garageInY, p.garageInZ - 1.0f, 0,0,0, 0,0,0, 2.8f, 2.8f, 1.2f, 40, 160, 255, 160, false, true, 2, false, 0, 0, false);
                if (Dist3D(pos.x, pos.y, pos.z, p.garageInX, p.garageInY, p.garageInZ) < 3.5f) {
                    ShowHelp("Bam ~INPUT_CONTEXT~ de cat xe vao Garage 10 cho");
                    if (CONTROLS::IS_CONTROL_JUST_PRESSED(0, INPUT_CONTEXT)) {
                        EnterGarageInterior(i, PED::GET_VEHICLE_PED_IS_IN(ped, false));
                        return;
                    }
                }
            }
        }
    }

    for (int i = 0; i < 4; i++) {
        InteriorLocation& b = g_Buildings[i];
        if (Dist3D(pos.x, pos.y, pos.z, b.outX, b.outY, b.outZ) < 15.0f && !PED::IS_PED_IN_ANY_VEHICLE(ped, false)) {
            GRAPHICS::DRAW_MARKER(1, b.outX, b.outY, b.outZ - 1.0f, 0,0,0, 0,0,0, 1.2f, 1.2f, 0.9f, 255, 190, 40, 150, false, true, 2, false, 0, 0, false);
            if (Dist3D(pos.x, pos.y, pos.z, b.outX, b.outY, b.outZ) < 2.0f) {
                ShowHelp("Bam ~INPUT_CONTEXT~ de buoc vao ben trong");
                if (CONTROLS::IS_CONTROL_JUST_PRESSED(0, INPUT_CONTEXT)) {
                    if (b.iplName[0] != '\0') STREAMING::REQUEST_IPL((char*)b.iplName);
                    ENTITY::SET_ENTITY_COORDS(ped, b.inX, b.inY, b.inZ, false, false, false, true);
                    ENTITY::SET_ENTITY_HEADING(ped, b.inHeading);
                    g_InBuilding = true;
                    g_CurrentBuildingIdx = i;
                    return;
                }
            }
        }
    }

    if (PED::IS_PED_IN_ANY_VEHICLE(ped, false)) {
        for (int i = 0; i < 8; i++) {
            if (Dist3D(pos.x, pos.y, pos.z, g_GasStations[i].x, g_GasStations[i].y, g_GasStations[i].z) < 6.0f) {
                if (g_CurrentFuel < 98.0f) {
                    ShowHelp("Bam ~INPUT_CONTEXT~ de do day binh xang ($40)");
                    if (CONTROLS::IS_CONTROL_JUST_PRESSED(0, INPUT_CONTEXT)) {
                        if (GetCharCash(curChar) >= 40) {
                            AddCharCash(curChar, -40);
                            g_CurrentFuel = 100.0f;
                            SaveRPData();
                            Notify("~g~Da do day binh xang!");
                        } else {
                            Notify("~r~Khong du $40 de do xang!");
                        }
                    }
                }
                break;
            }
        }
    }
}

// ============================================================================
// VÒNG LẶP CHÍNH
// ============================================================================
void ScriptMain() {
    LoadRPData();
    InitWorldBlips();
    Notify("~g~Story Mode Enhanced v3.0 san sang! Bam D-Pad Phai [H] mo Dien Thoai.");

    int lastTick = GAMEPLAY::GET_GAME_TIMER();
    int lastChar = GetCurrentCharIndex();

    while (true) {
        int now = GAMEPLAY::GET_GAME_TIMER();
        int deltaMs = now - lastTick;
        if (deltaMs < 0) deltaMs = 16;
        lastTick = now;

        int curChar = GetCurrentCharIndex();
        if (curChar != lastChar) {
            lastChar = curChar;
            RefreshBlips();
        }

        bool onMission = PLAYER::GET_MISSION_FLAG() || CUTSCENE::IS_CUTSCENE_ACTIVE();
        if (!onMission) {
            UpdateDailyRentIncome();
            UpdateSurvivalAndFuel(deltaMs);
            DrawSurvivalHUD();
            HandleWorldInteractions();
            HandleAndDrawPhoneMenu();
        }

        scriptWait(0);
    }
}

extern "C" BOOL APIENTRY DllMain(HMODULE hInstance, DWORD reason, LPVOID lpReserved) {
    switch (reason) {
        case DLL_PROCESS_ATTACH:
            scriptRegister(hInstance, ScriptMain);
            break;
        case DLL_PROCESS_DETACH:
            SaveRPData();
            ClearSpawnedGarageCars();
            scriptUnregister(hInstance);
            break;
    }
    return TRUE;
}
