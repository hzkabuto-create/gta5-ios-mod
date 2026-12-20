#include "inc/main.h"
#include "inc/natives.h"
#include "inc/types.h"
#include "inc/enums.h"

#include <cstdio>
#include <cstring>
#include <cmath>

#ifndef TRUE
#define TRUE 1
#endif
#ifndef DLL_PROCESS_ATTACH
#define DLL_PROCESS_ATTACH 1
#endif
#ifndef DLL_PROCESS_DETACH
#define DLL_PROCESS_DETACH 0
#endif

// ============================================================================
// NÚT ĐIỀU KHIỂN CHUẨN CẢM ỨNG IPHONE (KHÔNG XUNG ĐỘT)
// ============================================================================
#define INPUT_CONTEXT 51   // Nút Gợi ý / Tương tác ngữ cảnh trên màn hình
#define INPUT_UP      172  // D-Pad Lên
#define INPUT_DOWN    173  // D-Pad Xuống
#define INPUT_SELECT  176  // Xác nhận chọn
#define INPUT_BACK    177  // Quay lại / Đóng

// ============================================================================
// CẤU TRÚC DỮ LIỆU NHÀ & GARA 10 XE (CHUẨN SPA II)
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

static PropertyData g_Properties[6] = {
    { "Eclipse Towers Penthouse", 500000, 4500, -773.40f, 312.00f, 85.70f, -796.60f, 303.20f, 85.70f, -793.20f, 298.50f, 85.70f, 180.0f, -1, false, {}, 0 },
    { "3 Alta Street Apt 57",     220000, 2200, -262.80f, -965.40f, 31.22f, -284.50f, -989.50f, 24.13f, -289.00f, -994.00f, 24.13f, 160.0f, -1, false, {}, 0 },
    { "Del Perro Heights Apt 4",  200000, 2000, -1447.00f, -538.00f, 34.74f, -1452.50f, -514.20f, 31.50f, -1456.00f, -509.00f, 31.50f, 35.0f, -1, false, {}, 0 },
    { "3655 Wild Oats Drive",     800000, 6500, -174.30f, 497.80f, 137.65f, -172.80f, 483.20f, 137.65f, -168.00f, 478.00f, 137.65f, 190.0f, -1, false, {}, 0 },
    { "Unit 2 Popular St Garage", 150000, 1500, 851.50f, -1023.40f, 27.60f, 851.50f, -1023.40f, 27.60f, 845.00f, -1020.00f, 27.60f, 90.0f, -1, false, {}, 0 },
    { "4401 Procopio Dr House",   165000, 1600, -14.80f, 6654.20f, 31.50f, -23.50f, 6645.00f, 31.20f, -28.00f, 6640.00f, 31.20f, 135.0f, -1, false, {}, 0 }
};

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

static bool g_InGarage = false;
static int g_CurrentGarageIdx = -1;
static Vehicle g_SpawnedCars[10] = { 0 };
static int g_LastRentDay = -1;

static bool g_BuyMenuOpen = false;
static int g_SelectedPropIdx = -1;
static int g_MenuCursor = 0;

// ============================================================================
// HÀM TIỆN ÍCH GỐC CỦA GAME
// ============================================================================
static void Notify(const char* text) {
    UI::_SET_NOTIFICATION_TEXT_ENTRY((char*)"STRING");
    UI::_ADD_TEXT_COMPONENT_STRING((char*)text);
    UI::_DRAW_NOTIFICATION(false, false);
}

static void ShowHelp(const char* text) {
    UI::_SET_TEXT_COMPONENT_FORMAT((char*)"STRING");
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
    UI::_SET_TEXT_ENTRY((char*)"STRING");
    UI::_ADD_TEXT_COMPONENT_STRING((char*)text);
    UI::_DRAW_TEXT(x, y);
}

static int GetCurrentCharIndex() {
    Hash model = ENTITY::GET_ENTITY_MODEL(PLAYER::PLAYER_PED_ID());
    if (model == GAMEPLAY::GET_HASH_KEY((char*)"player_zero")) return 0;
    if (model == GAMEPLAY::GET_HASH_KEY((char*)"player_one"))  return 1;
    if (model == GAMEPLAY::GET_HASH_KEY((char*)"player_two"))  return 2;
    return 0;
}

static Hash GetCashStat(int charIdx) {
    if (charIdx == 0) return GAMEPLAY::GET_HASH_KEY((char*)"SP0_TOTAL_CASH");
    if (charIdx == 1) return GAMEPLAY::GET_HASH_KEY((char*)"SP1_TOTAL_CASH");
    return GAMEPLAY::GET_HASH_KEY((char*)"SP2_TOTAL_CASH");
}

static int GetCharCash(int charIdx) {
    int cash = 0;
    STATS::STAT_GET_INT(GetCashStat(charIdx), &cash, -1);
    return cash;
}

static void AddCharCash(int charIdx, int amount) {
    int next = GetCharCash(charIdx) + amount;
    if (next < 0) next = 0;
    STATS::STAT_SET_INT(GetCashStat(charIdx), next, true);
}

static float Dist3D(float x1, float y1, float z1, float x2, float y2, float z2) {
    float dx = x1 - x2, dy = y1 - y2, dz = z1 - z2;
    return std::sqrt(dx * dx + dy * dy + dz * dz);
}

// ============================================================================
// LƯU & TẢI DỮ LIỆU GARA TỰ ĐỘNG
// ============================================================================
static FILE* OpenGarageFile(const char* mode) {
    FILE* f = std::fopen("SPA2_Garage_iOS.dat", mode);
    if (!f) f = std::fopen("scripts/SPA2_Garage_iOS.dat", mode);
    return f;
}

static void SaveGarageData() {
    FILE* f = OpenGarageFile("wb");
    if (!f) return;
    int magic = 0x53504132;
    std::fwrite(&magic, sizeof(int), 1, f);
    std::fwrite(&g_LastRentDay, sizeof(int), 1, f);
    for (int i = 0; i < 6; i++) {
        std::fwrite(&g_Properties[i].ownerChar, sizeof(int), 1, f);
        std::fwrite(&g_Properties[i].isRented, sizeof(bool), 1, f);
        std::fwrite(g_Properties[i].slots, sizeof(SavedCar), 10, f);
    }
    std::fclose(f);
}

static void LoadGarageData() {
    FILE* f = OpenGarageFile("rb");
    if (!f) return;
    int magic = 0;
    if (std::fread(&magic, sizeof(int), 1, f) != 1 || magic != 0x53504132) {
        std::fclose(f);
        return;
    }
    std::fread(&g_LastRentDay, sizeof(int), 1, f);
    for (int i = 0; i < 6; i++) {
        std::fread(&g_Properties[i].ownerChar, sizeof(int), 1, f);
        std::fread(&g_Properties[i].isRented, sizeof(bool), 1, f);
        std::fread(g_Properties[i].slots, sizeof(SavedCar), 10, f);
    }
    std::fclose(f);
}

// ============================================================================
// QUẢN LÝ HẦM GARA 10 XE
// ============================================================================
static void ClearGarageCars() {
    for (int i = 0; i < 10; i++) {
        if (g_SpawnedCars[i] != 0 && ENTITY::DOES_ENTITY_EXIST(g_SpawnedCars[i])) {
            VEHICLE::DELETE_VEHICLE(&g_SpawnedCars[i]);
        }
        g_SpawnedCars[i] = 0;
    }
}

static Vehicle SpawnSavedCar(SavedCar& data, float x, float y, float z, float heading) {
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
    VEHICLE::SET_VEHICLE_NUMBER_PLATE_TEXT(veh, (char*)data.plate);
    STREAMING::SET_MODEL_AS_NO_LONGER_NEEDED(data.model);
    return veh;
}

static void EnterGarage(int propIdx, Vehicle enteringVeh) {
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
            Notify("~r~Garage da day 10 xe!");
            return;
        }
        VEHICLE::DELETE_VEHICLE(&enteringVeh);
        SaveGarageData();
    }

    STREAMING::REQUEST_IPL((char*)"apa_v_mp_h_01_a");
    scriptWait(150);

    ClearGarageCars();
    for (int s = 0; s < 10; s++) {
        if (prop.slots[s].active) {
            g_SpawnedCars[s] = SpawnSavedCar(
                prop.slots[s],
                g_GarageSlotCoords[s][0],
                g_GarageSlotCoords[s][1],
                g_GarageSlotCoords[s][2],
                g_GarageSlotCoords[s][3]
            );
        }
    }

    AI::CLEAR_PED_TASKS_IMMEDIATELY(ped);
    ENTITY::SET_ENTITY_COORDS(ped, 228.15f, -993.37f, -99.00f, false, false, false, true);
    ENTITY::SET_ENTITY_HEADING(ped, 0.0f);

    g_InGarage = true;
    g_CurrentGarageIdx = propIdx;
    if (storedSlot != -1) {
        char msg[64];
        std::snprintf(msg, sizeof(msg), "~g~Da cat xe vao o so %d trong Garage.", storedSlot + 1);
        Notify(msg);
    } else {
        Notify("~b~Da vao Garage 10 xe!");
    }
}

static void ExitGarage(int driveOutSlot) {
    if (g_CurrentGarageIdx < 0) return;
    PropertyData& prop = g_Properties[g_CurrentGarageIdx];
    Ped ped = PLAYER::PLAYER_PED_ID();

    if (driveOutSlot >= 0 && driveOutSlot < 10 && prop.slots[driveOutSlot].active) {
        SavedCar carCopy = prop.slots[driveOutSlot];
        prop.slots[driveOutSlot].active = false;
        SaveGarageData();

        ClearGarageCars();
        ENTITY::SET_ENTITY_COORDS(ped, prop.carOutX, prop.carOutY, prop.carOutZ, false, false, false, true);
        Vehicle outVeh = SpawnSavedCar(carCopy, prop.carOutX, prop.carOutY, prop.carOutZ, prop.carOutHeading);
        if (outVeh != 0) {
            PED::SET_PED_INTO_VEHICLE(ped, outVeh, -1);
        }
    } else {
        ClearGarageCars();
        ENTITY::SET_ENTITY_COORDS(ped, prop.doorX, prop.doorY, prop.doorZ, false, false, false, true);
    }

    g_InGarage = false;
    g_CurrentGarageIdx = -1;
}

static void RefreshBlips() {
    for (int i = 0; i < 6; i++) {
        if (g_Properties[i].mapBlip != 0 && UI::DOES_BLIP_EXIST(g_Properties[i].mapBlip)) {
            UI::REMOVE_BLIP(&g_Properties[i].mapBlip);
        }
        Blip b = UI::ADD_BLIP_FOR_COORD(g_Properties[i].doorX, g_Properties[i].doorY, g_Properties[i].doorZ);
        UI::SET_BLIP_SPRITE(b, g_Properties[i].ownerChar == -1 ? 350 : 40);
        int color = 0;
        if (g_Properties[i].ownerChar == 0) color = 3;
        else if (g_Properties[i].ownerChar == 1) color = 2;
        else if (g_Properties[i].ownerChar == 2) color = 17;
        UI::SET_BLIP_COLOUR(b, color);
        UI::SET_BLIP_SCALE(b, 0.8f);
        UI::SET_BLIP_AS_SHORT_RANGE(b, true);
        g_Properties[i].mapBlip = b;
    }
}

static void UpdateDailyRent() {
    int today = TIME::GET_CLOCK_DAY_OF_MONTH();
    if (g_LastRentDay == -1) {
        g_LastRentDay = today;
        return;
    }
    if (today != g_LastRentDay) {
        g_LastRentDay = today;
        int earnedNow = 0;
        int curChar = GetCurrentCharIndex();
        for (int i = 0; i < 6; i++) {
            if (g_Properties[i].ownerChar >= 0 && g_Properties[i].isRented) {
                AddCharCash(g_Properties[i].ownerChar, g_Properties[i].dailyRent);
                if (g_Properties[i].ownerChar == curChar) earnedNow += g_Properties[i].dailyRent;
            }
        }
        SaveGarageData();
        if (earnedNow > 0) {
            char msg[64];
            std::snprintf(msg, sizeof(msg), "~g~Tien cho thue nha hom nay: +$%d", earnedNow);
            Notify(msg);
        }
    }
}

// ============================================================================
// MENU TƯƠNG TÁC TẠI CỬA NHÀ (DÙNG ĐÚNG NÚT GỢI Ý & D-PAD CẢM ỨNG IPHONE)
// ============================================================================
static void DrawPropertyDoorMenu() {
    if (!g_BuyMenuOpen || g_SelectedPropIdx < 0) return;

    CONTROLS::DISABLE_CONTROL_ACTION(0, 22, true);
    PropertyData& p = g_Properties[g_SelectedPropIdx];
    int curChar = GetCurrentCharIndex();

    GRAPHICS::DRAW_RECT(0.50f, 0.45f, 0.36f, 0.32f, 15, 20, 30, 230);
    GRAPHICS::DRAW_RECT(0.50f, 0.31f, 0.36f, 0.05f, 35, 130, 70, 245);
    DrawText2D(p.name, 0.50f, 0.295f, 0.35f, 255, 255, 255, 255, true);

    if (p.ownerChar == -1) {
        char opt[64];
        std::snprintf(opt, sizeof(opt), "Mua Bat Dong San Nay ($%d)", p.price);
        DrawText2D(opt, 0.34f, 0.37f, 0.33f, g_MenuCursor == 0 ? 255 : 210, g_MenuCursor == 0 ? 220 : 210, 60, 255);
        DrawText2D("Dong Menu", 0.34f, 0.43f, 0.33f, g_MenuCursor == 1 ? 255 : 210, g_MenuCursor == 1 ? 220 : 210, 60, 255);

        if (CONTROLS::IS_CONTROL_JUST_PRESSED(0, INPUT_UP) || CONTROLS::IS_CONTROL_JUST_PRESSED(0, INPUT_DOWN)) {
            g_MenuCursor = 1 - g_MenuCursor;
        }
        if (CONTROLS::IS_DISABLED_CONTROL_JUST_PRESSED(0, INPUT_SELECT) || CONTROLS::IS_CONTROL_JUST_PRESSED(0, INPUT_SELECT)) {
            if (g_MenuCursor == 0) {
                if (GetCharCash(curChar) >= p.price) {
                    AddCharCash(curChar, -p.price);
                    p.ownerChar = curChar;
                    RefreshBlips();
                    SaveGarageData();
                    Notify("~g~Da mua thanh cong nha & Garage 10 xe!");
                } else {
                    Notify("~r~Ban khong du tien mua nha nay!");
                }
            }
            g_BuyMenuOpen = false;
        }
    } else if (p.ownerChar == curChar) {
        char optRent[64];
        std::snprintf(optRent, sizeof(optRent), "Che do: %s (+$%d/ngay)", p.isRented ? "DANG CHO THUE" : "DANG O", p.dailyRent);
        DrawText2D("1. Vao Garage 10 Xe", 0.34f, 0.36f, 0.33f, g_MenuCursor == 0 ? 100 : 210, g_MenuCursor == 0 ? 255 : 210, 100, 255);
        DrawText2D(optRent, 0.34f, 0.415f, 0.32f, g_MenuCursor == 1 ? 255 : 210, g_MenuCursor == 1 ? 220 : 210, 60, 255);
        DrawText2D("3. Dong Menu", 0.34f, 0.47f, 0.33f, g_MenuCursor == 2 ? 255 : 210, g_MenuCursor == 2 ? 220 : 210, 60, 255);

        if (CONTROLS::IS_CONTROL_JUST_PRESSED(0, INPUT_UP)) g_MenuCursor = (g_MenuCursor + 2) % 3;
        if (CONTROLS::IS_CONTROL_JUST_PRESSED(0, INPUT_DOWN)) g_MenuCursor = (g_MenuCursor + 1) % 3;

        if (CONTROLS::IS_DISABLED_CONTROL_JUST_PRESSED(0, INPUT_SELECT) || CONTROLS::IS_CONTROL_JUST_PRESSED(0, INPUT_SELECT)) {
            if (g_MenuCursor == 0) {
                g_BuyMenuOpen = false;
                EnterGarage(g_SelectedPropIdx, 0);
            } else if (g_MenuCursor == 1) {
                p.isRented = !p.isRented;
                SaveGarageData();
                Notify(p.isRented ? "~y~Da chuyen sang CHO THUE." : "~b~Da chuyen sang DE O.");
            } else {
                g_BuyMenuOpen = false;
            }
        }
    }

    if (CONTROLS::IS_CONTROL_JUST_PRESSED(0, INPUT_BACK)) {
        g_BuyMenuOpen = false;
    }
}

// ============================================================================
// VÒNG LẶP CHÍNH
// ============================================================================
void ScriptMain() {
    LoadGarageData();
    RefreshBlips();
    Notify("~g~Mod 1: Nha & Garage 10 Xe (SPA II) da san sang!");

    int lastChar = GetCurrentCharIndex();

    while (true) {
        int curChar = GetCurrentCharIndex();
        if (curChar != lastChar) {
            lastChar = curChar;
            RefreshBlips();
        }

        bool onMission = GAMEPLAY::GET_MISSION_FLAG() || CUTSCENE::IS_CUTSCENE_ACTIVE();
        if (!onMission) {
            UpdateDailyRent();

            Ped ped = PLAYER::PLAYER_PED_ID();
            Vector3 pos = ENTITY::GET_ENTITY_COORDS(ped, true);

            if (g_InGarage) {
                GRAPHICS::DRAW_MARKER(1, 238.75f, -1004.85f, -100.0f, 0,0,0, 0,0,0, 1.5f, 1.5f, 1.0f, 50, 180, 255, 160, false, true, 2, false, 0, 0, false);
                if (Dist3D(pos.x, pos.y, pos.z, 238.75f, -1004.85f, -99.0f) < 2.2f) {
                    ShowHelp("Bam ~INPUT_CONTEXT~ (Goi y) de di bo ra ngoai");
                    if (CONTROLS::IS_CONTROL_JUST_PRESSED(0, INPUT_CONTEXT)) {
                        ExitGarage(-1);
                    }
                }
                if (PED::IS_PED_IN_ANY_VEHICLE(ped, false)) {
                    Vehicle curVeh = PED::GET_VEHICLE_PED_IS_IN(ped, false);
                    for (int s = 0; s < 10; s++) {
                        if (g_SpawnedCars[s] == curVeh) {
                            ShowHelp("Bam ~INPUT_CONTEXT~ (Goi y) de lai xe ra duong");
                            if (CONTROLS::IS_CONTROL_JUST_PRESSED(0, INPUT_CONTEXT)) {
                                ExitGarage(s);
                                break;
                            }
                        }
                    }
                }
            } else {
                for (int i = 0; i < 6; i++) {
                    PropertyData& p = g_Properties[i];

                    // Cửa đi bộ trước nhà
                    if (Dist3D(pos.x, pos.y, pos.z, p.doorX, p.doorY, p.doorZ) < 18.0f) {
                        GRAPHICS::DRAW_MARKER(1, p.doorX, p.doorY, p.doorZ - 1.0f, 0,0,0, 0,0,0, 1.3f, 1.3f, 0.9f, 50, 220, 100, 150, false, true, 2, false, 0, 0, false);
                        if (Dist3D(pos.x, pos.y, pos.z, p.doorX, p.doorY, p.doorZ) < 2.2f && !g_BuyMenuOpen) {
                            if (p.ownerChar == -1 || p.ownerChar == curChar) {
                                ShowHelp("Bam ~INPUT_CONTEXT~ (Goi y) de quan ly Nha & Garage");
                                if (CONTROLS::IS_CONTROL_JUST_PRESSED(0, INPUT_CONTEXT)) {
                                    g_SelectedPropIdx = i;
                                    g_MenuCursor = 0;
                                    g_BuyMenuOpen = true;
                                }
                            } else {
                                ShowHelp("Nha nay da thuoc ve nhan vat khac.");
                            }
                        }
                    }

                    // Cổng lái xe vào Gara 10 chỗ
                    if (p.ownerChar == curChar && PED::IS_PED_IN_ANY_VEHICLE(ped, false)) {
                        if (Dist3D(pos.x, pos.y, pos.z, p.garageInX, p.garageInY, p.garageInZ) < 22.0f) {
                            GRAPHICS::DRAW_MARKER(1, p.garageInX, p.garageInY, p.garageInZ - 1.0f, 0,0,0, 0,0,0, 2.8f, 2.8f, 1.2f, 40, 160, 255, 160, false, true, 2, false, 0, 0, false);
                            if (Dist3D(pos.x, pos.y, pos.z, p.garageInX, p.garageInY, p.garageInZ) < 3.5f) {
                                ShowHelp("Bam ~INPUT_CONTEXT~ (Goi y) de cat xe vao Garage 10 cho");
                                if (CONTROLS::IS_CONTROL_JUST_PRESSED(0, INPUT_CONTEXT)) {
                                    EnterGarage(i, PED::GET_VEHICLE_PED_IS_IN(ped, false));
                                }
                            }
                        }
                    }
                }
                DrawPropertyDoorMenu();
            }
        }

        scriptWait(0);
    }
}

BOOL DllMain(HMODULE hInstance, DWORD reason, void* lpReserved) {
    switch (reason) {
        case DLL_PROCESS_ATTACH:
            scriptRegister(hInstance, ScriptMain);
            break;
        case DLL_PROCESS_DETACH:
            SaveGarageData();
            ClearGarageCars();
            scriptUnregister(hInstance);
            break;
    }
    return TRUE;
}
