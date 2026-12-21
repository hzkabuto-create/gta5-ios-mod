#include "inc/main.h"
#include "inc/natives.h"
#include "inc/types.h"
#include "inc/enums.h"

#include <cmath>
#include <cstdio>
#include <cstring>
#include <cstdlib>
#include <string>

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

#ifdef __APPLE__
#include <sys/stat.h>
#endif

// ============================================================================
// CAU HINH PHIM (GIU NGUYEN BO DIEU KHIEN v1/v2 CHO iOS + BAN PHIM F5)
// ============================================================================
#define VK_F5_KEY          0x74
#define VK_ENTER_KEY       0x0D
#define VK_ESC_KEY         0x1B
#define VK_BACK_KEY        0x08
#define VK_UP_KEY          0x26
#define VK_DOWN_KEY        0x28

#define INPUT_CONTEXT      51   // Nut [Dung] tren iOS / E / D-Pad Phai
#define INPUT_SPRINT_A     21   // Nut [Chay] (A) -> Chon
#define INPUT_JUMP_X       22   // Nut [Nhay] (X) -> Xuong
#define INPUT_ENTER_VEH_Y  23   // Nut [Len xe] (Y) -> Len
#define INPUT_MELEE_B      140  // Nut [Dam] (B) -> Dong / Quay lai
#define INPUT_CELL_UP      172  // D-Pad Len
#define INPUT_CELL_DOWN    173  // D-Pad Xuong
#define INPUT_CELL_SELECT  176  // Chon tren DT
#define INPUT_CELL_CANCEL  177  // Quay lai tren DT

// Noi that du phong (can ho co ban 2013 - luon co san, chong roi xuyen san)
static const float kFallbackSpawnX = 261.46f, kFallbackSpawnY = -998.82f, kFallbackSpawnZ = -99.01f, kFallbackSpawnH = 180.0f;
static const float kFallbackExitX  = 266.00f, kFallbackExitY  = -1007.40f, kFallbackExitZ  = -101.00f;
static const float kFallbackBedX   = 262.90f, kFallbackBedY   = -1003.40f, kFallbackBedZ   = -99.90f;
static const float kFallbackWardX  = 260.00f, kFallbackWardY  = -1003.90f, kFallbackWardZ  = -99.90f;
static const float kFallbackKitchX = 265.90f, kFallbackKitchY = -995.40f,  kFallbackKitchZ = -99.90f;

static const int kMaxGarageSlots = 2;
static const DWORD kRentRealMs   = 48u * 60u * 1000u; // 48 phut choi thuc te = 1 ngay game

// ============================================================================
// DU LIEU XE TRONG GARA & THONG TIN NHA
// ============================================================================
struct SavedCar {
    bool used;
    Hash model;
    int primaryColor;
    int secondaryColor;
    char plate[16];
    char name[32];
};

struct InteriorSpec {
    const char* iplName;          // NULL neu la noi that co san tren map
    float spawnX, spawnY, spawnZ, spawnH;
    float exitX,  exitY,  exitZ;
    float bedX,   bedY,   bedZ;
    float wardX,  wardY,  wardZ;
    float kitchX, kitchY, kitchZ;
};

struct HouseInfo {
    const char* name;
    const char* area;
    const char* prevOwner;        // Chu cu (gui thu khi MUA)
    const char* nextBuyer;        // Nguoi mua moi (gui thu khi BAN)
    float x, y, z, heading;       // Cua ra vao
    float garageX, garageY, garageZ, garageH; // Diem gara ngoai troi (khong tao ham ngam)
    int price;
    int ownerChar;                // -1: Chua mua | 0: Michael | 1: Franklin | 2: Trevor
    bool isRented;                // Dang bat cho thue hay khong
    Blip blip;
    InteriorSpec interior;
    SavedCar cars[kMaxGarageSlots];
};

static const int kNumHouses = 4;
static HouseInfo g_Houses[kNumHouses] = {
    {
        "Vinewood Hills Villa", "Vinewood", "Richard Sterling", "David Chen",
        -174.30f, 497.80f, 137.65f, 190.0f,
        -168.50f, 493.50f, 137.00f, 190.0f,
        450000, -1, false, 0,
        { nullptr, 7.11f, 536.61f, 176.03f, 160.0f, 8.20f, 539.70f, 175.03f, 0.50f, 527.80f, 173.63f, 2.80f, 526.00f, 173.63f, -10.50f, 518.50f, 173.63f },
        { { false, 0, 0, 0, "", "" }, { false, 0, 0, 0, "", "" } }
    },
    {
        "Eclipse View Apt", "Vinewood", "Marcus Vance", "Sophia Morales",
        -773.40f, 312.00f, 85.70f, 180.0f,
        -795.50f, 308.50f, 85.70f, 180.0f,
        500000, -1, false, 0,
        { "apa_v_mp_h_01_a", -786.87f, 315.76f, 217.64f, 270.0f, -786.87f, 315.76f, 216.64f, -762.50f, 329.50f, 198.49f, -758.50f, 327.00f, 198.49f, -776.50f, 333.50f, 210.40f },
        { { false, 0, 0, 0, "", "" }, { false, 0, 0, 0, "", "" } }
    },
    {
        "Vespucci Beach House", "Vespucci Beach", "Elena Torres", "Lucas Bennett",
        -1447.00f, -538.00f, 34.74f, 35.0f,
        -1440.20f, -541.50f, 34.50f, 35.0f,
        280000, -1, false, 0,
        { nullptr, 346.49f, -1012.42f, -99.20f, 0.0f, 346.49f, -1013.20f, -100.20f, 349.80f, -995.80f, -100.20f, 351.00f, -993.80f, -100.20f, 343.50f, -1003.20f, -100.20f },
        { { false, 0, 0, 0, "", "" }, { false, 0, 0, 0, "", "" } }
    },
    {
        "Sandy Shores Bungalow", "Sandy Shores", "Cletus Miller", "Wade Harper",
        1972.60f, 3816.20f, 33.43f, 300.0f,
        1978.00f, 3811.50f, 32.45f, 300.0f,
        85000, -1, false, 0,
        { nullptr, 1973.13f, 3816.65f, 33.43f, 120.0f, 1972.60f, 3816.20f, 32.43f, 1976.50f, 3818.80f, 32.43f, 1978.00f, 3817.20f, 32.43f, 1970.50f, 3820.20f, 32.43f },
        { { false, 0, 0, 0, "", "" }, { false, 0, 0, 0, "", "" } }
    }
};

// Trang thai menu & mod
enum MenuMode {
    MENU_NONE = 0,
    MENU_HOUSE = 1,
    MENU_GARAGE = 2,
    MENU_BED = 3,
    MENU_WARDROBE = 4
};

static MenuMode g_MenuMode       = MENU_NONE;
static int      g_MenuCursor     = 0;
static int      g_ActiveHouseIdx = -1;
static bool     g_InInterior     = false;
static int      g_InsideHouseIdx = -1;
static bool     g_UsingFallback  = false;
static int      g_PinnedInterior = 0;
static const char* g_LoadedIpl   = nullptr;
static DWORD    g_DrinkCooldown  = 0;

// Bo dem ngay cho tien thue nha
static int   g_LastRentDay       = -1;
static DWORD g_LastRentCheckMs   = 0;

// Co phim ban phim ngoai (F5 / mui ten / Enter / Esc)
static bool g_KeyF5    = false;
static bool g_KeyUp    = false;
static bool g_KeyDown  = false;
static bool g_KeyEnter = false;
static bool g_KeyBack  = false;

static void OnKeyboardMessage(DWORD key, WORD repeats, BYTE scanCode,
                              BOOL isExtended, BOOL isWithAlt,
                              BOOL wasDownBefore, BOOL isUpNow) {
    if (!isUpNow) return;
    if (key == VK_F5_KEY)                             g_KeyF5    = true;
    else if (key == VK_UP_KEY)                        g_KeyUp    = true;
    else if (key == VK_DOWN_KEY)                      g_KeyDown  = true;
    else if (key == VK_ENTER_KEY)                     g_KeyEnter = true;
    else if (key == VK_ESC_KEY || key == VK_BACK_KEY) g_KeyBack  = true;
}

static bool ConsumeKey(bool& flag) {
    if (flag) { flag = false; return true; }
    return false;
}

static void CloseMenu() {
    g_MenuMode   = MENU_NONE;
    g_MenuCursor = 0;
}

// ============================================================================
// LUU / DOC DU LIEU RA FILE TEXT (NHA + CHO THUE + GARA 2 XE)
// ============================================================================
static const char* GetSaveFilePath() {
#ifdef __APPLE__
    const char* home = std::getenv("HOME");
    static char pathBuf[512];
    if (home && home[0] != '\0') {
        std::snprintf(pathBuf, sizeof(pathBuf),
                      "%s/Documents/GTAV/mods/scripthook/scripts/HouseMod_iOS.txt", home);
        return pathBuf;
    }
#endif
    return "HouseMod_iOS.txt";
}

static void SaveHousesToFile() {
    FILE* f = std::fopen(GetSaveFilePath(), "w");
    if (!f) f = std::fopen("HouseMod_iOS.txt", "w");
    if (!f) return;
    std::fprintf(f, "# HouseMod v3: H,idx,owner,rented | C,idx,slot,hash,c1,c2,plate,name\n");
    for (int i = 0; i < kNumHouses; ++i) {
        std::fprintf(f, "H,%d,%d,%d\n", i, g_Houses[i].ownerChar, g_Houses[i].isRented ? 1 : 0);
        for (int s = 0; s < kMaxGarageSlots; ++s) {
            const SavedCar& c = g_Houses[i].cars[s];
            if (!c.used) continue;
            std::fprintf(f, "C,%d,%d,%u,%d,%d,%s,%s\n",
                         i, s, (unsigned int)c.model,
                         c.primaryColor, c.secondaryColor,
                         c.plate, c.name);
        }
    }
    std::fclose(f);
}

static void LoadHousesFromFile() {
    FILE* f = std::fopen(GetSaveFilePath(), "r");
    if (!f) f = std::fopen("HouseMod_iOS.txt", "r");
    if (!f) return;
    char line[256];
    while (std::fgets(line, sizeof(line), f)) {
        if (line[0] == '#' || line[0] == '\n' || line[0] == '\r') continue;
        if (line[0] == 'H' && line[1] == ',') {
            int idx = -1, owner = -1, rented = 0;
            if (std::sscanf(line, "H,%d,%d,%d", &idx, &owner, &rented) == 3) {
                if (idx >= 0 && idx < kNumHouses && owner >= -1 && owner <= 2) {
                    g_Houses[idx].ownerChar = owner;
                    g_Houses[idx].isRented  = (owner >= 0 && rented != 0);
                }
            }
        } else if (line[0] == 'C' && line[1] == ',') {
            int idx = -1, slot = -1, c1 = 0, c2 = 0;
            unsigned int hashVal = 0;
            char plate[16] = "", name[32] = "";
            if (std::sscanf(line, "C,%d,%d,%u,%d,%d,%15[^,],%31[^\r\n]",
                            &idx, &slot, &hashVal, &c1, &c2, plate, name) >= 6) {
                if (idx >= 0 && idx < kNumHouses && slot >= 0 && slot < kMaxGarageSlots && hashVal != 0) {
                    SavedCar& sc = g_Houses[idx].cars[slot];
                    sc.used           = true;
                    sc.model          = (Hash)hashVal;
                    sc.primaryColor   = c1;
                    sc.secondaryColor = c2;
                    std::strncpy(sc.plate, plate, sizeof(sc.plate) - 1);
                    sc.plate[sizeof(sc.plate) - 1] = '\0';
                    std::strncpy(sc.name, name[0] ? name : "Xe ca nhan", sizeof(sc.name) - 1);
                    sc.name[sizeof(sc.name) - 1] = '\0';
                }
            }
        } else {
            // Tuong thich nguoc voi file save v1: idx,owner
            int idx = -1, owner = -1;
            if (std::sscanf(line, "%d,%d", &idx, &owner) == 2) {
                if (idx >= 0 && idx < kNumHouses && owner >= -1 && owner <= 2) {
                    g_Houses[idx].ownerChar = owner;
                }
            }
        }
    }
    std::fclose(f);
}

// ============================================================================
// TIEN ICH NHAN VAT, TIEN, THONG BAO & AN TOAN
// ============================================================================
static int GetCurrentCharIndex() {
    Hash model = ENTITY::GET_ENTITY_MODEL(PLAYER::PLAYER_PED_ID());
    static Hash hMichael = 0, hFranklin = 0, hTrevor = 0;
    if (!hMichael) {
        hMichael  = GAMEPLAY::GET_HASH_KEY((char*)"player_zero");
        hFranklin = GAMEPLAY::GET_HASH_KEY((char*)"player_one");
        hTrevor   = GAMEPLAY::GET_HASH_KEY((char*)"player_two");
    }
    if (model == hMichael)  return 0;
    if (model == hFranklin) return 1;
    if (model == hTrevor)   return 2;
    return -1;
}

static const char* GetCharName(int charIdx) {
    if (charIdx == 0) return "Michael";
    if (charIdx == 1) return "Franklin";
    if (charIdx == 2) return "Trevor";
    return "Khach";
}

static Hash GetCashStatHash(int charIdx) {
    if (charIdx == 0) return GAMEPLAY::GET_HASH_KEY((char*)"SP0_TOTAL_CASH");
    if (charIdx == 1) return GAMEPLAY::GET_HASH_KEY((char*)"SP1_TOTAL_CASH");
    if (charIdx == 2) return GAMEPLAY::GET_HASH_KEY((char*)"SP2_TOTAL_CASH");
    return 0;
}

static int GetCharCash(int charIdx) {
    Hash stat = GetCashStatHash(charIdx);
    if (!stat) return 0;
    int cash = 0;
    STATS::STAT_GET_INT(stat, &cash, -1);
    return cash;
}

static void AddCharCash(int charIdx, int delta) {
    Hash stat = GetCashStatHash(charIdx);
    if (!stat) return;
    int next = GetCharCash(charIdx) + delta;
    if (next < 0) next = 0;
    STATS::STAT_SET_INT(stat, next, TRUE);
}

static void ShowNotification(const char* msg) {
    UI::_SET_NOTIFICATION_TEXT_ENTRY((char*)"STRING");
    UI::_ADD_TEXT_COMPONENT_STRING((char*)msg);
    UI::_DRAW_NOTIFICATION(FALSE, FALSE);
}

static void ShowEmailNotification(const char* sender, const char* subject, const char* body) {
    UI::_SET_NOTIFICATION_TEXT_ENTRY((char*)"STRING");
    UI::_ADD_TEXT_COMPONENT_STRING((char*)body);
    UI::_SET_NOTIFICATION_MESSAGE((char*)"CHAR_BANK_MAZE", (char*)"CHAR_BANK_MAZE",
                                  FALSE, 4, (char*)sender, (char*)subject);
    UI::_DRAW_NOTIFICATION(FALSE, TRUE);
}

static void ShowHelpPrompt(const char* msg) {
    UI::_SET_TEXT_COMPONENT_FORMAT((char*)"STRING");
    UI::_ADD_TEXT_COMPONENT_STRING((char*)msg);
    UI::_DISPLAY_HELP_TEXT_FROM_STRING_LABEL(0, FALSE, FALSE, -1);
}

static float Distance3D(float x1, float y1, float z1, float x2, float y2, float z2) {
    float dx = x1 - x2, dy = y1 - y2, dz = z1 - z2;
    return std::sqrt(dx * dx + dy * dy + dz * dz);
}

static int GetSellRefund(int price) {
    return (price * 70) / 100;
}

static int GetDailyRent(int price) {
    return (price * 25) / 1000; // 2.5% gia tri nha / ngay
}

static bool IsSafeToUseMod() {
    if (GAMEPLAY::GET_MISSION_FLAG())             return false;
    if (CUTSCENE::IS_CUTSCENE_ACTIVE())           return false;
    if (CUTSCENE::IS_CUTSCENE_PLAYING())          return false;
    if (STREAMING::IS_PLAYER_SWITCH_IN_PROGRESS()) return false;
    Ped ped = PLAYER::PLAYER_PED_ID();
    if (!ENTITY::DOES_ENTITY_EXIST(ped))          return false;
    if (ENTITY::IS_ENTITY_DEAD(ped))              return false;
    return true;
}

// ============================================================================
// BLIP BAN DO (MAU THEO YEU CAU: TRANG / MICHAEL XANH LA / FRANKLIN XANH DUONG / TREVOR CAM)
// ============================================================================
static int GetOwnerBlipColor(int ownerChar) {
    if (ownerChar == 0) return 2;   // Michael: xanh la
    if (ownerChar == 1) return 3;   // Franklin: xanh duong nhat
    if (ownerChar == 2) return 17;  // Trevor: cam
    return 0;                       // Chua mua: trang
}

static void RefreshHouseBlip(int idx) {
    HouseInfo& h = g_Houses[idx];
    if (UI::DOES_BLIP_EXIST(h.blip)) UI::REMOVE_BLIP(&h.blip);
    h.blip = UI::ADD_BLIP_FOR_COORD(h.x, h.y, h.z);
    UI::SET_BLIP_SPRITE(h.blip, 40);
    UI::SET_BLIP_COLOUR(h.blip, GetOwnerBlipColor(h.ownerChar));
    UI::SET_BLIP_AS_SHORT_RANGE(h.blip, TRUE);
    UI::BEGIN_TEXT_COMMAND_SET_BLIP_NAME((char*)"STRING");
    UI::_ADD_TEXT_COMPONENT_STRING((char*)h.name);
    UI::END_TEXT_COMMAND_SET_BLIP_NAME(h.blip);
}

static void InitAllBlips() {
    for (int i = 0; i < kNumHouses; ++i) RefreshHouseBlip(i);
}

// ============================================================================
// NOI THAT RIENG + CO CHE CHONG ROI XUYEN SAN (FALLBACK)
// ============================================================================
static void ReleaseInterior() {
    if (g_PinnedInterior != 0) {
        INTERIOR::UNPIN_INTERIOR(g_PinnedInterior);
        g_PinnedInterior = 0;
    }
    if (g_LoadedIpl != nullptr) {
        STREAMING::REMOVE_IPL((char*)g_LoadedIpl);
        g_LoadedIpl = nullptr;
    }
    g_UsingFallback = false;
}

static void GetActiveInteriorCoords(const HouseInfo& h,
                                    float& exitX, float& exitY, float& exitZ,
                                    float& bedX,  float& bedY,  float& bedZ,
                                    float& wardX, float& wardY, float& wardZ,
                                    float& kX,    float& kY,    float& kZ) {
    if (g_UsingFallback) {
        exitX = kFallbackExitX;  exitY = kFallbackExitY;  exitZ = kFallbackExitZ;
        bedX  = kFallbackBedX;   bedY  = kFallbackBedY;   bedZ  = kFallbackBedZ;
        wardX = kFallbackWardX;  wardY = kFallbackWardY;  wardZ = kFallbackWardZ;
        kX    = kFallbackKitchX; kY    = kFallbackKitchY; kZ    = kFallbackKitchZ;
    } else {
        exitX = h.interior.exitX;  exitY = h.interior.exitY;  exitZ = h.interior.exitZ;
        bedX  = h.interior.bedX;   bedY  = h.interior.bedY;   bedZ  = h.interior.bedZ;
        wardX = h.interior.wardX;  wardY = h.interior.wardY;  wardZ = h.interior.wardZ;
        kX    = h.interior.kitchX; kY    = h.interior.kitchY; kZ    = h.interior.kitchZ;
    }
}

static void EnterHouse(int idx) {
    if (idx < 0 || idx >= kNumHouses) return;
    Ped ped = PLAYER::PLAYER_PED_ID();
    const HouseInfo& h = g_Houses[idx];

    ReleaseInterior();
    CAM::DO_SCREEN_FADE_OUT(250);
    scriptWait(260);

    float tx = h.interior.spawnX, ty = h.interior.spawnY, tz = h.interior.spawnZ, th = h.interior.spawnH;
    if (h.interior.iplName != nullptr) {
        STREAMING::REQUEST_IPL((char*)h.interior.iplName);
        g_LoadedIpl = h.interior.iplName;
        scriptWait(150);
    }

    int intId = INTERIOR::GET_INTERIOR_AT_COORDS(tx, ty, tz);
    if (intId == 0) {
        // Fallback an toan neu ban port iOS khong co shell MP nay
        if (g_LoadedIpl != nullptr) {
            STREAMING::REMOVE_IPL((char*)g_LoadedIpl);
            g_LoadedIpl = nullptr;
        }
        g_UsingFallback = true;
        tx = kFallbackSpawnX; ty = kFallbackSpawnY; tz = kFallbackSpawnZ; th = kFallbackSpawnH;
        intId = INTERIOR::GET_INTERIOR_AT_COORDS(tx, ty, tz);
        ShowNotification("~y~Noi that cao cap khong co san, da dung phong co ban.");
    } else {
        g_UsingFallback = false;
    }

    if (intId != 0) {
        g_PinnedInterior = intId;
        INTERIOR::_0x2CA429C029CCF247(intId);
        STREAMING::SET_INTERIOR_ACTIVE(intId, TRUE);
    }

    ENTITY::SET_ENTITY_COORDS(ped, tx, ty, tz, FALSE, FALSE, FALSE, TRUE);
    ENTITY::SET_ENTITY_HEADING(ped, th);
    scriptWait(120);
    CAM::DO_SCREEN_FADE_IN(300);

    g_InInterior     = true;
    g_InsideHouseIdx = idx;
    CloseMenu();
    ShowNotification("~g~Da vao nha. Di ra cua de ve truoc nha.");
}

static void ExitHouse() {
    if (!g_InInterior || g_InsideHouseIdx < 0 || g_InsideHouseIdx >= kNumHouses) return;
    Ped ped = PLAYER::PLAYER_PED_ID();
    const HouseInfo& h = g_Houses[g_InsideHouseIdx];

    CAM::DO_SCREEN_FADE_OUT(250);
    scriptWait(260);

    ENTITY::SET_ENTITY_COORDS(ped, h.x, h.y, h.z, FALSE, FALSE, FALSE, TRUE);
    ENTITY::SET_ENTITY_HEADING(ped, h.heading);
    ReleaseInterior();
    scriptWait(100);
    CAM::DO_SCREEN_FADE_IN(300);

    g_InInterior     = false;
    g_InsideHouseIdx = -1;
    CloseMenu();
}
// ============================================================================
// GARA NGOAI TROI NHE (TOI DA 2 XE/NHA, TAI MODEL CO TIMEOUT)
// ============================================================================
static void SanitizeField(char* s) {
    for (; *s; ++s) {
        if (*s == ',' || *s == '\n' || *s == '\r') *s = ' ';
    }
}

static void ParkVehicleInGarage(int idx) {
    HouseInfo& h = g_Houses[idx];
    Ped ped = PLAYER::PLAYER_PED_ID();
    if (!PED::IS_PED_IN_ANY_VEHICLE(ped, FALSE)) {
        ShowNotification("~r~Ban can ngoi trong xe de cat vao gara.");
        return;
    }

    int freeSlot = -1;
    for (int s = 0; s < kMaxGarageSlots; ++s) {
        if (!h.cars[s].used) { freeSlot = s; break; }
    }
    if (freeSlot == -1) {
        ShowNotification("~r~Gara da day (toi da 2 xe). Hay lay bot 1 xe ra truoc.");
        return;
    }

    Vehicle veh = PED::GET_VEHICLE_PED_IS_IN(ped, FALSE);
    SavedCar& sc = h.cars[freeSlot];
    sc.used  = true;
    sc.model = ENTITY::GET_ENTITY_MODEL(veh);
    VEHICLE::GET_VEHICLE_COLOURS(veh, &sc.primaryColor, &sc.secondaryColor);

    const char* plate = VEHICLE::GET_VEHICLE_NUMBER_PLATE_TEXT(veh);
    std::strncpy(sc.plate, (plate && plate[0]) ? plate : "GTAV", sizeof(sc.plate) - 1);
    sc.plate[sizeof(sc.plate) - 1] = '\0';
    SanitizeField(sc.plate);

    const char* disp = VEHICLE::GET_DISPLAY_NAME_FROM_VEHICLE_MODEL(sc.model);
    std::strncpy(sc.name, (disp && disp[0]) ? disp : "XE", sizeof(sc.name) - 1);
    sc.name[sizeof(sc.name) - 1] = '\0';
    SanitizeField(sc.name);

    AI::TASK_LEAVE_VEHICLE(ped, veh, 16);
    scriptWait(60);
    ENTITY::SET_ENTITY_AS_MISSION_ENTITY(veh, TRUE, TRUE);
    VEHICLE::DELETE_VEHICLE(&veh);

    SaveHousesToFile();
    char buf[96];
    std::snprintf(buf, sizeof(buf), "~g~Da cat %s [%s] vao o %d.", sc.name, sc.plate, freeSlot + 1);
    ShowNotification(buf);
    CloseMenu();
}

static void TakeVehicleOutOfGarage(int idx, int slot) {
    HouseInfo& h = g_Houses[idx];
    if (slot < 0 || slot >= kMaxGarageSlots || !h.cars[slot].used) {
        ShowNotification("~y~O gara nay dang trong.");
        return;
    }

    SavedCar sc = h.cars[slot];
    if (!STREAMING::IS_MODEL_IN_CDIMAGE(sc.model) || !STREAMING::IS_MODEL_A_VEHICLE(sc.model)) {
        ShowNotification("~r~Model xe khong ton tai tren ban game nay.");
        return;
    }

    STREAMING::REQUEST_MODEL(sc.model);
    DWORD start = GAMEPLAY::GET_GAME_TIMER();
    while (!STREAMING::HAS_MODEL_LOADED(sc.model)) {
        if (GAMEPLAY::GET_GAME_TIMER() - start > 2500u) {
            STREAMING::SET_MODEL_AS_NO_LONGER_NEEDED(sc.model);
            ShowNotification("~r~Tai model xe qua thoi gian, thu lai sau.");
            return;
        }
        scriptWait(10);
    }

    Ped ped = PLAYER::PLAYER_PED_ID();
    if (PED::IS_PED_IN_ANY_VEHICLE(ped, FALSE)) {
        Vehicle cur = PED::GET_VEHICLE_PED_IS_IN(ped, FALSE);
        AI::TASK_LEAVE_VEHICLE(ped, cur, 16);
        scriptWait(50);
    }

    Vehicle veh = VEHICLE::CREATE_VEHICLE(sc.model, h.garageX, h.garageY, h.garageZ + 0.35f, h.garageH, TRUE, FALSE);
    if (ENTITY::DOES_ENTITY_EXIST(veh)) {
        VEHICLE::SET_VEHICLE_ON_GROUND_PROPERLY(veh);
        VEHICLE::SET_VEHICLE_COLOURS(veh, sc.primaryColor, sc.secondaryColor);
        VEHICLE::SET_VEHICLE_NUMBER_PLATE_TEXT(veh, sc.plate);
        PED::SET_PED_INTO_VEHICLE(ped, veh, -1);
        STREAMING::SET_MODEL_AS_NO_LONGER_NEEDED(sc.model);

        h.cars[slot].used = false;
        h.cars[slot].model = 0;
        h.cars[slot].plate[0] = '\0';
        h.cars[slot].name[0]  = '\0';
        SaveHousesToFile();

        char buf[96];
        std::snprintf(buf, sizeof(buf), "~g~Da lay %s [%s] ra khoi gara.", sc.name, sc.plate);
        ShowNotification(buf);
    } else {
        STREAMING::SET_MODEL_AS_NO_LONGER_NEEDED(sc.model);
        ShowNotification("~r~Khong the tao xe luc nay.");
    }
    CloseMenu();
}

// ============================================================================
// TUONG TAC SONG TRONG NHA (GIUONG, TU DO, BEP) & CHO THUE THU DONG
// ============================================================================
static void DoSleepAction(bool skipToMorning) {
    Ped ped = PLAYER::PLAYER_PED_ID();
    CAM::DO_SCREEN_FADE_OUT(350);
    scriptWait(360);
    ENTITY::SET_ENTITY_HEALTH(ped, ENTITY::GET_ENTITY_MAX_HEALTH(ped));
    if (skipToMorning) {
        TIME::SET_CLOCK_TIME(8, 0, 0);
        ShowNotification("~g~Da ngu toi sang (08:00) va hoi day mau.");
    } else {
        ShowNotification("~g~Da nghi ngoi va hoi day mau.");
    }
    scriptWait(120);
    CAM::DO_SCREEN_FADE_IN(350);
    CloseMenu();
}

static void ApplyQuickOutfit(int outfitIdx) {
    Ped ped = PLAYER::PLAYER_PED_ID();
    if (outfitIdx == 0) {
        PED::SET_PED_DEFAULT_COMPONENT_VARIATION(ped);
        ShowNotification("~g~Da mac bo trang phuc mac dinh.");
    } else if (outfitIdx == 1) {
        PED::SET_PED_COMPONENT_VARIATION(ped, 11, 4, 0, 2);
        PED::SET_PED_COMPONENT_VARIATION(ped, 4,  1, 0, 2);
        PED::SET_PED_COMPONENT_VARIATION(ped, 6,  1, 0, 2);
        ShowNotification("~g~Da doi sang do lich su.");
    } else if (outfitIdx == 2) {
        PED::SET_PED_COMPONENT_VARIATION(ped, 11, 3, 0, 2);
        PED::SET_PED_COMPONENT_VARIATION(ped, 4,  2, 0, 2);
        PED::SET_PED_COMPONENT_VARIATION(ped, 6,  2, 0, 2);
        ShowNotification("~g~Da doi sang do the thao.");
    } else if (outfitIdx == 3) {
        PED::SET_PED_COMPONENT_VARIATION(ped, 11, 0, 1, 2);
        PED::SET_PED_COMPONENT_VARIATION(ped, 4,  0, 1, 2);
        PED::SET_PED_COMPONENT_VARIATION(ped, 6,  0, 1, 2);
        ShowNotification("~g~Da doi sang do thoai mai.");
    }
    CloseMenu();
}

static void ProcessPassiveRentIncome() {
    int curDay = TIME::GET_CLOCK_DAY_OF_MONTH();
    DWORD now  = GAMEPLAY::GET_GAME_TIMER();

    if (g_LastRentDay == -1) {
        g_LastRentDay     = curDay;
        g_LastRentCheckMs = now;
        return;
    }

    bool dayChanged  = (curDay != g_LastRentDay);
    bool realElapsed = (now - g_LastRentCheckMs >= kRentRealMs);
    if (!dayChanged && !realElapsed) return;

    g_LastRentDay     = curDay;
    g_LastRentCheckMs = now;

    for (int i = 0; i < kNumHouses; ++i) {
        HouseInfo& h = g_Houses[i];
        if (h.ownerChar < 0 || !h.isRented) continue;
        int rent = GetDailyRent(h.price);
        AddCharCash(h.ownerChar, rent);
        char buf[96];
        std::snprintf(buf, sizeof(buf), "~g~Nhan tien thue nha %s: +$%d", h.name, rent);
        ShowNotification(buf);
    }
}

// ============================================================================
// VE GIAO DIEN MENU THUAN SCRIPT HOOK NATIVE (KHONG DUNG NATIVEUI)
// ============================================================================
static void DrawRectCenter(float cx, float cy, float w, float h, int r, int g, int b, int a) {
    GRAPHICS::DRAW_RECT(cx, cy, w, h, r, g, b, a);
}

static void DrawTextLine(const char* text, float x, float y, float scale, int r, int g, int b, int a, bool centered) {
    UI::SET_TEXT_FONT(0);
    UI::SET_TEXT_SCALE(scale, scale);
    UI::SET_TEXT_COLOUR(r, g, b, a);
    UI::SET_TEXT_CENTRE(centered ? TRUE : FALSE);
    UI::SET_TEXT_DROPSHADOW(0, 0, 0, 0, 255);
    UI::_SET_TEXT_ENTRY((char*)"STRING");
    UI::_ADD_TEXT_COMPONENT_STRING((char*)text);
    UI::_DRAW_TEXT(x, y);
}

static void DrawMenuShell(const char* title, const char* subtitle, const char* items[], int count, int cursor) {
    float cx = 0.50f, w = 0.46f;
    float headerY = 0.22f;
    DrawRectCenter(cx, headerY, w, 0.055f, 22, 120, 68, 235);
    DrawTextLine(title, cx, headerY - 0.016f, 0.42f, 255, 255, 255, 255, true);

    float subY = headerY + 0.044f;
    DrawRectCenter(cx, subY, w, 0.036f, 18, 24, 30, 230);
    DrawTextLine(subtitle, cx, subY - 0.012f, 0.28f, 235, 200, 90, 255, true);

    float y = subY + 0.036f;
    for (int i = 0; i < count; ++i) {
        bool sel = (i == cursor);
        if (sel) DrawRectCenter(cx, y, w, 0.038f, 55, 85, 110, 240);
        else     DrawRectCenter(cx, y, w, 0.038f, 16, 20, 26, 220);
        DrawTextLine(items[i], cx, y - 0.012f, 0.31f, sel ? 130 : 225, sel ? 255 : 225, sel ? 140 : 225, 255, true);
        y += 0.038f;
    }

    DrawRectCenter(cx, y + 0.002f, w, 0.032f, 12, 16, 20, 225);
    DrawTextLine("Y: Len | X: Xuong | A: Chon | B / Esc: Dong", cx, y - 0.010f, 0.26f, 210, 210, 210, 255, true);
}

static int GetMenuItemCount() {
    if (g_MenuMode == MENU_HOUSE)    return 5;
    if (g_MenuMode == MENU_GARAGE)   return 4;
    if (g_MenuMode == MENU_BED)      return 3;
    if (g_MenuMode == MENU_WARDROBE) return 5;
    return 0;
}

static void DrawActiveMenu() {
    if (g_MenuMode == MENU_NONE) return;
    if (g_MenuMode == MENU_HOUSE && g_ActiveHouseIdx >= 0) {
        const HouseInfo& h = g_Houses[g_ActiveHouseIdx];
        int refund = GetSellRefund(h.price);
        int rent   = GetDailyRent(h.price);
        char sub[128], b1[64], b2[64], b3[64], b4[64];
        std::snprintf(sub, sizeof(sub), "Khu: %s | Chu cu: %s | Gia: $%d", h.area, h.prevOwner, h.price);
        std::snprintf(b1, sizeof(b1), "1. Mua Nha ($%d)", h.price);
        std::snprintf(b2, sizeof(b2), "2. Vao Nha (%s)", g_Houses[g_ActiveHouseIdx].ownerChar >= 0 ? "Noi That" : "Can Mua");
        std::snprintf(b3, sizeof(b3), "3. %s (+$%d/ngay)", h.isRented ? "Ngung Cho Thue" : "Cho Thue Nha", rent);
        std::snprintf(b4, sizeof(b4), "4. Ban Lai Nha (+$%d - 70%%)", refund);
        const char* items[5] = { b1, b2, b3, b4, "5. Dong Menu" };
        DrawMenuShell(h.name, sub, items, 5, g_MenuCursor);
    } else if (g_MenuMode == MENU_GARAGE && g_ActiveHouseIdx >= 0) {
        const HouseInfo& h = g_Houses[g_ActiveHouseIdx];
        char s1[64], s2[64];
        if (h.cars[0].used) std::snprintf(s1, sizeof(s1), "2. Lay Xe 1: %s [%s]", h.cars[0].name, h.cars[0].plate);
        else                std::snprintf(s1, sizeof(s1), "2. O 1: (Trong)");
        if (h.cars[1].used) std::snprintf(s2, sizeof(s2), "3. Lay Xe 2: %s [%s]", h.cars[1].name, h.cars[1].plate);
        else                std::snprintf(s2, sizeof(s2), "3. O 2: (Trong)");
        const char* items[4] = { "1. Cat Xe Hien Tai Vao Gara", s1, s2, "4. Dong Menu" };
        DrawMenuShell("Gara Ngoai Troi", h.name, items, 4, g_MenuCursor);
    } else if (g_MenuMode == MENU_BED) {
        const char* items[3] = { "1. Ngu Den Sang (08:00) + Hoi Mau", "2. Nghi Ngan + Hoi Day Mau", "3. Dong Menu" };
        DrawMenuShell("Giuong Ngu", "Chon che do nghi ngoi", items, 3, g_MenuCursor);
    } else if (g_MenuMode == MENU_WARDROBE) {
        const char* items[5] = { "1. Do Mac Dinh", "2. Do Lich Su", "3. Do The Thao", "4. Do Thoai Mai", "5. Dong Menu" };
        DrawMenuShell("Tu Do", "Doi nhanh trang phuc", items, 5, g_MenuCursor);
    }
}

static void HandleMenuAction() {
    int myChar = GetCurrentCharIndex();
    if (g_MenuMode == MENU_HOUSE && g_ActiveHouseIdx >= 0) {
        HouseInfo& h = g_Houses[g_ActiveHouseIdx];
        if (g_MenuCursor == 0) {
            // Mua nha
            if (h.ownerChar != -1) {
                ShowNotification("~y~Can nha nay da co chu so huu!");
            } else if (myChar < 0) {
                ShowNotification("~r~Hay dung Michael, Franklin hoac Trevor de mua.");
            } else if (GetCharCash(myChar) < h.price) {
                ShowNotification("~r~Khong du tien de mua can nha nay!");
            } else {
                AddCharCash(myChar, -h.price);
                h.ownerChar = myChar;
                h.isRented  = false;
                RefreshHouseBlip(g_ActiveHouseIdx);
                SaveHousesToFile();
                char subj[48], body[96];
                std::snprintf(subj, sizeof(subj), "HD Mua: %s", h.name);
                std::snprintf(body, sizeof(body), "Chuc mung %s! Da nhan $%d va sang ten nha.", GetCharName(myChar), h.price);
                ShowEmailNotification(h.prevOwner, subj, body);
                CloseMenu();
            }
        } else if (g_MenuCursor == 1) {
            // Vao nha (phai mua roi moi duoc vao)
            if (h.ownerChar == -1) {
                ShowNotification("~r~Can mua nha truoc khi vao trong!");
            } else {
                EnterHouse(g_ActiveHouseIdx);
            }
        } else if (g_MenuCursor == 2) {
            // Bat/tat cho thue
            if (h.ownerChar != myChar || myChar < 0) {
                ShowNotification("~r~Chi chu nha moi co the bat/tat cho thue!");
            } else {
                h.isRented = !h.isRented;
                SaveHousesToFile();
                char buf[96];
                if (h.isRented) std::snprintf(buf, sizeof(buf), "~g~Da bat cho thue %s (+$%d/ngay).", h.name, GetDailyRent(h.price));
                else            std::snprintf(buf, sizeof(buf), "~y~Da ngung cho thue %s.", h.name);
                ShowNotification(buf);
            }
        } else if (g_MenuCursor == 3) {
            // Ban lai nha (hoan 70% + thu tu nguoi mua moi)
            if (h.ownerChar != myChar || myChar < 0) {
                ShowNotification("~r~Ban khong phai chu so huu can nha nay!");
            } else {
                int refund = GetSellRefund(h.price);
                AddCharCash(myChar, refund);
                h.ownerChar = -1;
                h.isRented  = false;
                RefreshHouseBlip(g_ActiveHouseIdx);
                SaveHousesToFile();
                char subj[48], body[96];
                std::snprintf(subj, sizeof(subj), "HD Ban: %s", h.name);
                std::snprintf(body, sizeof(body), "Gui %s, da chuyen $%d (70%%) nhan lai nha.", GetCharName(myChar), refund);
                ShowEmailNotification(h.nextBuyer, subj, body);
                CloseMenu();
            }
        } else {
            CloseMenu();
        }
    } else if (g_MenuMode == MENU_GARAGE && g_ActiveHouseIdx >= 0) {
        if (g_MenuCursor == 0)      ParkVehicleInGarage(g_ActiveHouseIdx);
        else if (g_MenuCursor == 1) TakeVehicleOutOfGarage(g_ActiveHouseIdx, 0);
        else if (g_MenuCursor == 2) TakeVehicleOutOfGarage(g_ActiveHouseIdx, 1);
        else                        CloseMenu();
    } else if (g_MenuMode == MENU_BED) {
        if (g_MenuCursor == 0)      DoSleepAction(true);
        else if (g_MenuCursor == 1) DoSleepAction(false);
        else                        CloseMenu();
    } else if (g_MenuMode == MENU_WARDROBE) {
        if (g_MenuCursor >= 0 && g_MenuCursor <= 3) ApplyQuickOutfit(g_MenuCursor);
        else                                        CloseMenu();
    }
}

// ============================================================================
// VONG LAP CHINH (SCRIPTMAIN)
// ============================================================================
static void ScriptMain() {
    LoadHousesFromFile();
    InitAllBlips();
    ShowNotification("~g~HouseMod iOS v3 san sang! Gara & Cho Thue da bat.");

    while (true) {
        scriptWait(0);

        if (!IsSafeToUseMod()) {
            CloseMenu();
            g_KeyF5 = g_KeyUp = g_KeyDown = g_KeyEnter = g_KeyBack = false;
            continue;
        }

        ProcessPassiveRentIncome();

        Ped ped = PLAYER::PLAYER_PED_ID();
        Vector3 p = ENTITY::GET_ENTITY_COORDS(ped, TRUE);

        // Xu ly dieu huong khi menu dang mo
        if (g_MenuMode != MENU_NONE) {
            int maxItems = GetMenuItemCount();
            bool up   = ConsumeKey(g_KeyUp)   || CONTROLS::IS_CONTROL_JUST_PRESSED(0, INPUT_ENTER_VEH_Y) || CONTROLS::IS_CONTROL_JUST_PRESSED(0, INPUT_CELL_UP);
            bool down = ConsumeKey(g_KeyDown) || CONTROLS::IS_CONTROL_JUST_PRESSED(0, INPUT_JUMP_X)      || CONTROLS::IS_CONTROL_JUST_PRESSED(0, INPUT_CELL_DOWN);
            bool ok   = ConsumeKey(g_KeyEnter)|| CONTROLS::IS_CONTROL_JUST_PRESSED(0, INPUT_SPRINT_A)    || CONTROLS::IS_CONTROL_JUST_PRESSED(0, INPUT_CELL_SELECT);
            bool back = ConsumeKey(g_KeyBack) || CONTROLS::IS_CONTROL_JUST_PRESSED(0, INPUT_MELEE_B)     || CONTROLS::IS_CONTROL_JUST_PRESSED(0, INPUT_CELL_CANCEL);

            if (up)   { g_MenuCursor = (g_MenuCursor - 1 + maxItems) % maxItems; }
            if (down) { g_MenuCursor = (g_MenuCursor + 1) % maxItems; }
            if (ok)   { HandleMenuAction(); }
            if (back || ConsumeKey(g_KeyF5)) { CloseMenu(); }

            DrawActiveMenu();
            continue;
        }

        bool openPressed = ConsumeKey(g_KeyF5) || CONTROLS::IS_CONTROL_JUST_PRESSED(0, INPUT_CONTEXT);

        // Neu dang o TRONG NHA: ve marker Cua Ra / Giuong / Tu Do / Bep
        if (g_InInterior && g_InsideHouseIdx >= 0 && g_InsideHouseIdx < kNumHouses) {
            const HouseInfo& h = g_Houses[g_InsideHouseIdx];
            float ex, ey, ez, bx, by, bz, wx, wy, wz, kx, ky, kz;
            GetActiveInteriorCoords(h, ex, ey, ez, bx, by, bz, wx, wy, wz, kx, ky, kz);

            GRAPHICS::DRAW_MARKER(1, ex, ey, ez, 0,0,0, 0,0,0, 1.0f,1.0f,0.8f, 50,180,255,150, FALSE, FALSE, 2, FALSE, NULL, NULL, FALSE);
            GRAPHICS::DRAW_MARKER(1, bx, by, bz, 0,0,0, 0,0,0, 0.8f,0.8f,0.5f, 120,255,140,120, FALSE, FALSE, 2, FALSE, NULL, NULL, FALSE);
            GRAPHICS::DRAW_MARKER(1, wx, wy, wz, 0,0,0, 0,0,0, 0.8f,0.8f,0.5f, 255,215,80,120,  FALSE, FALSE, 2, FALSE, NULL, NULL, FALSE);
            GRAPHICS::DRAW_MARKER(1, kx, ky, kz, 0,0,0, 0,0,0, 0.8f,0.8f,0.5f, 255,120,120,120, FALSE, FALSE, 2, FALSE, NULL, NULL, FALSE);

            if (Distance3D(p.x, p.y, p.z, ex, ey, ez) < 1.8f) {
                ShowHelpPrompt("Bam ~INPUT_CONTEXT~ hoac [F5] de ra khoi nha.");
                if (openPressed) ExitHouse();
            } else if (Distance3D(p.x, p.y, p.z, bx, by, bz) < 1.8f) {
                ShowHelpPrompt("Giuong ngu - Bam ~INPUT_CONTEXT~ hoac [F5] de nghi ngoi.");
                if (openPressed) { g_MenuMode = MENU_BED; g_MenuCursor = 0; }
            } else if (Distance3D(p.x, p.y, p.z, wx, wy, wz) < 1.8f) {
                ShowHelpPrompt("Tu do - Bam ~INPUT_CONTEXT~ hoac [F5] de doi trang phuc.");
                if (openPressed) { g_MenuMode = MENU_WARDROBE; g_MenuCursor = 0; }
            } else if (Distance3D(p.x, p.y, p.z, kx, ky, kz) < 1.8f) {
                ShowHelpPrompt("Bep - Bam ~INPUT_CONTEXT~ hoac [F5] de uong nuoc (+HP).");
                if (openPressed) {
                    DWORD now = GAMEPLAY::GET_GAME_TIMER();
                    if (now - g_DrinkCooldown > 3000u) {
                        g_DrinkCooldown = now;
                        int hp = ENTITY::GET_ENTITY_HEALTH(ped);
                        int maxHp = ENTITY::GET_ENTITY_MAX_HEALTH(ped);
                        int nextHp = hp + 35;
                        if (nextHp > maxHp) nextHp = maxHp;
                        ENTITY::SET_ENTITY_HEALTH(ped, nextHp);
                        ShowNotification("~g~Da uong nuoc / an nhe (+35 HP).");
                    }
                }
            }
            continue;
        }

        // Neu dang o NGOAI TROI: ve marker Cua Nha + Gara (voi nha da mua)
        int myChar = GetCurrentCharIndex();
        for (int i = 0; i < kNumHouses; ++i) {
            const HouseInfo& h = g_Houses[i];
            int mr = 255, mg = 255, mb = 255;
            if (h.ownerChar == 0)      { mr = 80;  mg = 220; mb = 100; }
            else if (h.ownerChar == 1) { mr = 90;  mg = 190; mb = 255; }
            else if (h.ownerChar == 2) { mr = 255; mg = 140; mb = 40;  }

            float doorDist = Distance3D(p.x, p.y, p.z, h.x, h.y, h.z);
            if (doorDist < 40.0f) {
                GRAPHICS::DRAW_MARKER(1, h.x, h.y, h.z - 1.0f, 0,0,0, 0,0,0, 1.2f,1.2f,0.8f, mr,mg,mb,160, FALSE, FALSE, 2, FALSE, NULL, NULL, FALSE);
            }
            if (doorDist < 2.0f) {
                char prompt[128];
                std::snprintf(prompt, sizeof(prompt), "%s ($%d) - Bam ~INPUT_CONTEXT~ hoac [F5] de mo menu.", h.name, h.price);
                ShowHelpPrompt(prompt);
                if (openPressed) {
                    g_ActiveHouseIdx = i;
                    g_MenuCursor     = 0;
                    g_MenuMode       = MENU_HOUSE;
                }
                break;
            }

            // Diem gara ngoai troi (hien thi cho nha da mua boi nhan vat hien tai)
            if (h.ownerChar >= 0 && h.ownerChar == myChar) {
                float gDist = Distance3D(p.x, p.y, p.z, h.garageX, h.garageY, h.garageZ);
                if (gDist < 40.0f) {
                    GRAPHICS::DRAW_MARKER(1, h.garageX, h.garageY, h.garageZ - 0.9f, 0,0,0, 0,0,0, 2.2f,2.2f,0.7f, 255,215,0,140, FALSE, FALSE, 2, FALSE, NULL, NULL, FALSE);
                }
                if (gDist < 3.0f) {
                    if (PED::IS_PED_IN_ANY_VEHICLE(ped, FALSE)) {
                        ShowHelpPrompt("Gara - Bam ~INPUT_CONTEXT~ hoac [F5] de cat/quan ly xe.");
                    } else {
                        ShowHelpPrompt("Gara - Bam ~INPUT_CONTEXT~ hoac [F5] de lay xe ra.");
                    }
                    if (openPressed) {
                        g_ActiveHouseIdx = i;
                        g_MenuCursor     = 0;
                        g_MenuMode       = MENU_GARAGE;
                    }
                    break;
                }
            }
        }
    }
}

// ============================================================================
// DANG KY / HUY SCRIPT CHO iOS (.shv.dylib) & WINDOWS
// ============================================================================
static bool g_ScriptRegistered = false;
static HMODULE g_ModuleHandle = 0;

static void RegisterModScript(HMODULE hMod) {
    if (g_ScriptRegistered) return;
    g_ModuleHandle = (hMod != 0) ? hMod : (HMODULE)&g_ScriptRegistered;
    scriptRegister(g_ModuleHandle, ScriptMain);
    keyboardHandlerRegister(OnKeyboardMessage);
    g_ScriptRegistered = true;
}

static void UnregisterModScript() {
    if (!g_ScriptRegistered) return;
    ReleaseInterior();
    keyboardHandlerUnregister(OnKeyboardMessage);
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
