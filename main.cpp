#include "inc/main.h"
#include "inc/natives.h"
#include "inc/types.h"
#include "inc/enums.h"

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <cmath>
#include <string>

#include "core_state.h"
#include "save_system.h"
#include "streamer.h"
#include "ui_input.h"
#include "apartments.h"
#include "lifestyle.h"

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
// CAU HINH DIEU KHIEN CHUAN CAM UNG IPHONE (GTA V Control IDs)
// ============================================================================
#define INPUT_CONTEXT 51    // E / D-Pad Phai
#define INPUT_UP      172   // D-Pad Len
#define INPUT_DOWN    173   // D-Pad Xuong
#define INPUT_LEFT    174   // D-Pad Trai
#define INPUT_RIGHT   175   // D-Pad Phai
#define INPUT_SELECT  176   // A / Xac nhan
#define INPUT_CANCEL  177   // B / Quay lai / Dong menu

#define USE_SAFE_BLIP_ICON 1

static const int kMaxProperties      = Chuong2::kNumApartments; // 5 can moi
static const int kMaxCarsPerGarage   = 10;
static const int kNumPenthouseStyles = Chuong2::kNumPenthouseIplStyles; // 8 style IPL
static const int kNumVehicleModSlots = 49; // 0..48 (bao gom engine/brake/spoiler/wheels...)

// Banner goc cua game (Dynasty 8)
static char kDynastyBannerDict[] = "shopui_title_dynasty8";
static char kDynastyBannerTex[]  = "shopui_title_dynasty8";

static const char* const kPenthouseIpls[kNumPenthouseStyles] = {
    "apa_v_mp_h_01_c", "apa_v_mp_h_02_c", "apa_v_mp_h_03_c", "apa_v_mp_h_04_c",
    "apa_v_mp_h_05_c", "apa_v_mp_h_06_c", "apa_v_mp_h_07_c", "apa_v_mp_h_08_c",
};
static const char* const kPenthouseStyleNames[kNumPenthouseStyles] = {
    "Modern", "Moody", "Vibrant", "Sharp",
    "Monochrome", "Seductive", "Regal", "Aqua"
};

// ============================================================================
// TOA DO GARAGE GOC TRICH TU SPA II (10 XE & 6 XE)
// ============================================================================
struct Vec3f { float x, y, z; };
struct SlotCoord { float x, y, z, h; };

static const Vec3f     kTenCarCenter  = { 222.592f, -968.100f, -99.000f };
static const SlotCoord kTenCarSpawn   = { 228.148f, -1005.017f, -99.999f, 359.5f };
static const Vec3f     kTenCarExit    = { 238.710f, -1004.849f, -99.999f };
static const Vec3f     kTenCarMgmt    = { 225.014f,  -975.507f, -99.999f };

static const SlotCoord kTenCarSlots[10] = {
    { 223.4f, -1001.0f, -99.999f, 241.3f },
    { 223.4f,  -996.0f, -99.999f, 241.3f },
    { 223.4f,  -991.0f, -99.999f, 241.3f },
    { 223.4f,  -986.0f, -99.999f, 241.3f },
    { 223.4f,  -981.0f, -99.999f, 241.3f },
    { 232.7f, -1001.0f, -99.999f, 116.3f },
    { 232.7f,  -996.0f, -99.999f, 116.3f },
    { 232.7f,  -991.0f, -99.999f, 116.3f },
    { 232.7f,  -986.0f, -99.999f, 116.3f },
    { 232.7f,  -981.0f, -99.999f, 116.3f },
};

static const Vec3f     kSixCarCenter  = { 193.949f, -1004.425f, -99.999f };
static const SlotCoord kSixCarSpawn   = { 198.332f, -1007.227f, -99.999f,  21.4f };
static const Vec3f     kSixCarExit    = { 198.332f, -1007.227f, -99.999f };
static const Vec3f     kSixCarMgmt    = { 204.177f,  -995.318f, -99.999f };

static const SlotCoord kSixCarSlots[6] = {
    { 197.5f, -1004.425f, -99.999f,  -4.0f },
    { 197.5f,  -999.425f, -99.999f,  -4.0f },
    { 197.5f,  -994.425f, -99.999f,  -4.0f },
    { 206.5f, -1004.425f, -99.999f, 180.0f },
    { 206.5f,  -999.425f, -99.999f, 180.0f },
    { 206.5f,  -994.425f, -99.999f, 180.0f },
};

// ============================================================================
// CAU TRUC XE (LUU DAY DU MAU + DO + TURBO + XENON + KINH + MAM)
// ============================================================================
struct SavedCar {
    bool used;
    Hash model;
    int  primaryColor;
    int  secondaryColor;
    int  pearlColor;
    int  wheelColor;
    int  windowTint;
    int  wheelType;
    int  plateIndex;
    bool turbo;
    bool xenon;
    int  mods[kNumVehicleModSlots]; // -1 = mac dinh
    char plate[16];
};

struct Property {
    int         id;
    const char* name;
    int         price;
    int         garageCapacity; // 0 = khong garage, 6 / 10 xe
    bool        useElevator;    // true = dich chuyen thang may
    bool        hasGateLock;    // true = khoa cong truoc khi mua
    bool        hasBed;
    bool        supportsIpl;

    Vec3f buildInPos;  float buildInH;
    Vec3f gatePos;
    Vec3f buildOutPos; float buildOutH;
    Vec3f garInPos;
    Vec3f garOutPos;   float garOutH;
    Vec3f aptInPos;
    Vec3f aptDoorPos;
    Vec3f wardrobePos; float wardrobeH;
    Vec3f bedPos;
    float lockZoneRadius;

    int      ownerChar; // -1 = chua mua, 0 = Michael, 1 = Franklin, 2 = Trevor
    int      styleIdx;  // 0..7
    Blip     blip;
    SavedCar cars[kMaxCarsPerGarage];
};

static Property g_Props[kMaxProperties] = {};

static void InitPropertiesFromApartments() {
    for (int i = 0; i < kMaxProperties; ++i) {
        const Chuong2::ApartmentDef& a = Chuong2::kApartments[i];
        Property& p = g_Props[i];
        p.id             = a.spaId;
        p.name           = a.name;
        p.price          = a.price;
        p.garageCapacity = a.garageCapacity;
        p.useElevator    = a.useElevator;
        p.hasGateLock    = a.hasGateLock;
        p.hasBed         = a.hasBed;
        p.supportsIpl    = a.supportsIpl;
        p.buildInPos     = { a.doorOut.x, a.doorOut.y, a.doorOut.z };
        p.buildInH       = a.doorOutHeading;
        p.gatePos        = { a.gatePos.x, a.gatePos.y, a.gatePos.z };
        p.buildOutPos    = { a.doorOut.x, a.doorOut.y, a.doorOut.z };
        p.buildOutH      = a.doorOutHeading;
        p.garInPos       = { a.garInPos.x, a.garInPos.y, a.garInPos.z };
        p.garOutPos      = { a.garOutPos.x, a.garOutPos.y, a.garOutPos.z };
        p.garOutH        = a.garOutHeading;
        p.aptInPos       = { a.interiorPos.x, a.interiorPos.y, a.interiorPos.z };
        p.aptDoorPos     = { a.interiorPos.x, a.interiorPos.y, a.interiorPos.z };
        p.wardrobePos    = { a.wardrobePos.x, a.wardrobePos.y, a.wardrobePos.z };
        p.wardrobeH      = 0.0f;
        p.bedPos         = { a.bedPos.x, a.bedPos.y, a.bedPos.z };
        p.lockZoneRadius = a.lockZoneRadius;
        p.ownerChar      = -1;
        p.styleIdx       = a.defaultIplStyle;
        p.blip           = 0;
        for (int s = 0; s < kMaxCarsPerGarage; ++s) {
            p.cars[s].used = false;
            for (int m = 0; m < kNumVehicleModSlots; ++m) p.cars[s].mods[m] = -1;
        }
    }
}

// ============================================================================
// TRANG THAI RUNTIME
// ============================================================================
enum MenuMode {
    MENU_NONE = 0,
    MENU_PROPERTY = 1,
    MENU_STYLE = 2,
    MENU_GARAGE_MGMT = 3,
    MENU_WARDROBE = 4,
};

struct WardrobeSlot {
    const char* label;
    bool isProp;   // true = prop (mu/kinh), false = component (ao/quan/giay...)
    int  slotId;
};

static const WardrobeSlot kWardrobeSlots[8] = {
    { "Ao ngoai",  false, 11 },
    { "Ao trong",  false,  8 },
    { "Quan",      false,  4 },
    { "Giay",      false,  6 },
    { "Phu kien",  false,  7 },
    { "Balo/Tui",  false,  5 },
    { "Mu",        true,   0 },
    { "Kinh",      true,   1 },
};

static MenuMode g_MenuMode          = MENU_NONE;
static int      g_SelectedIdx       = -1;
static int      g_MenuCursor        = 0;
static bool     g_InApartment       = false;
static bool     g_InGarage          = false;
static int      g_CurrentPropIdx    = -1;
static int      g_PinnedInteriorId  = 0;
static int      g_ActiveIplIdx      = -1;
static bool     g_BannerRequested   = false;
static Vehicle  g_SpawnedCars[kMaxCarsPerGarage] = {};

static std::string ResolveChuong2SavePath() {
    const char* home = std::getenv("HOME");
    if (home && home[0] != '\0') {
        char p[512];
        std::snprintf(p, sizeof(p), "%s/Documents/%s", home, Chuong2::kSaveFileName);
        return std::string(p);
    }
    return std::string(Chuong2::kSaveFileName);
}

static Chuong2::SaveSystem       g_Chuong2Save;
static Chuong2::ZoneStreamer     g_Chuong2Streamer;
static Chuong2::ApartmentManager g_Chuong2Apts;
static Chuong2::LifestyleSystem  g_Chuong2Lifestyle;

// ============================================================================
// HAM TIEN ICH
// ============================================================================
static float DistSq(float x1, float y1, float z1, float x2, float y2, float z2) {
    float dx = x1 - x2, dy = y1 - y2, dz = z1 - z2;
    return dx * dx + dy * dy + dz * dz;
}

static void SanitizePlate(char* s) {
    for (; *s; ++s) {
        if (*s == ',' || *s == '\n' || *s == '\r' || *s == ';' || *s == '|') *s = ' ';
    }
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
                       int r, int g, int b, int a, int justify = 0) {
    UI::SET_TEXT_FONT(0);
    UI::SET_TEXT_PROPORTIONAL(TRUE);
    UI::SET_TEXT_SCALE(0.0f, scale);
    UI::SET_TEXT_COLOUR(r, g, b, a);
    UI::SET_TEXT_DROP_SHADOW();
    UI::SET_TEXT_OUTLINE();
    UI::SET_TEXT_CENTRE(justify == 0 ? TRUE : FALSE);
    UI::_SET_TEXT_ENTRY((char*)"STRING");
    UI::_ADD_TEXT_COMPONENT_STRING((char*)text);
    UI::_DRAW_TEXT(x, y);
}

static void DrawSafeMarker(float x, float y, float z, int r, int g, int b, int a, float rad = 1.15f) {
    GRAPHICS::DRAW_MARKER(
        1, x, y, z - 0.96f,
        0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f,
        rad, rad, 0.45f,
        r, g, b, a,
        FALSE, FALSE, 2, FALSE, NULL, NULL, FALSE
    );
}

static void PlaySoundUI(const char* name, const char* set) {
    AUDIO::PLAY_SOUND_FRONTEND(-1, (char*)name, (char*)set, FALSE);
}

static void PlayDoorBuzz(const Vec3f& pos) {
    AUDIO::PLAY_SOUND_FROM_COORD(-1, (char*)"DOOR_BUZZ", pos.x, pos.y, pos.z,
                                 (char*)"MP_PLAYER_APARTMENT", FALSE, 0, FALSE);
}

static int GetCurrentCharIndex() {
    Hash m = ENTITY::GET_ENTITY_MODEL(PLAYER::PLAYER_PED_ID());
    if (m == GAMEPLAY::GET_HASH_KEY((char*)"player_zero")) return 0; // Michael
    if (m == GAMEPLAY::GET_HASH_KEY((char*)"player_one"))  return 1; // Franklin
    if (m == GAMEPLAY::GET_HASH_KEY((char*)"player_two"))  return 2; // Trevor
    return 1;
}

static const char* GetCharName(int charIdx) {
    if (charIdx == 0) return "Michael";
    if (charIdx == 2) return "Trevor";
    return "Franklin";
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

static void AddCharCash(int charIdx, int delta) {
    int cash = GetCharCash(charIdx) + delta;
    if (cash < 0) cash = 0;
    STATS::STAT_SET_INT(GetCashStatHash(charIdx), cash, TRUE);
}

static bool CanInteract() {
    if (UI::IS_PAUSE_MENU_ACTIVE()) return false;
    if (CAM::IS_SCREEN_FADED_OUT()) return false;
    if (GAMEPLAY::GET_MISSION_FLAG()) return false;
    if (CUTSCENE::IS_CUTSCENE_ACTIVE() || CUTSCENE::IS_CUTSCENE_PLAYING()) return false;
    return true;
}

static void CloseMenu() {
    g_MenuMode = MENU_NONE;
    g_MenuCursor = 0;
    if (g_BannerRequested) {
        GRAPHICS::SET_STREAMED_TEXTURE_DICT_AS_NO_LONGER_NEEDED(kDynastyBannerDict);
        g_BannerRequested = false;
    }
}

static void SyncOwnershipToChuong2() {
    int myChar = GetCurrentCharIndex();
    int mask = 0;
    for (int i = 0; i < kMaxProperties; ++i) {
        if (g_Props[i].ownerChar == myChar) mask |= (1 << i);
    }
    Chuong2::State().ownedApartmentsMask = mask;
    g_Chuong2Save.Save(Chuong2::State());
}

// ============================================================================
// LUU / TAI FILE SAVE V2 (LUU DAY DU MAU + DO XE, TUONG THICH NGUOC V1)
// ============================================================================
static FILE* OpenSaveFile(const char* mode) {
    const char* home = std::getenv("HOME");
    if (home && home[0] != '\0') {
        char p[512];
        std::snprintf(p, sizeof(p), "%s/Documents/SPAII_iOS_Save.txt", home);
        FILE* f = std::fopen(p, mode);
        if (f) return f;
    }
    FILE* f = std::fopen("scripts/SPAII_iOS_Save.txt", mode);
    if (f) return f;
    return std::fopen("SPAII_iOS_Save.txt", mode);
}

static void SaveData() {
    FILE* f = OpenSaveFile("w");
    if (!f) return;
    std::fprintf(f, "SPAII_IOS_V2 %d\n", kMaxProperties);
    for (int i = 0; i < kMaxProperties; ++i) {
        Property& p = g_Props[i];
        std::fprintf(f, "P,%d,%d,%d\n", i, p.ownerChar, p.styleIdx);
        for (int s = 0; s < kMaxCarsPerGarage; ++s) {
            if (!p.cars[s].used) continue;
            const SavedCar& sc = p.cars[s];
            char plate[16];
            std::strncpy(plate, sc.plate, 15);
            plate[15] = '\0';
            SanitizePlate(plate);
            std::fprintf(f, "V2,%d,%d,%u,%d,%d,%d,%d,%d,%d,%d,%d,%d,%s",
                         i, s, (unsigned int)sc.model,
                         sc.primaryColor, sc.secondaryColor,
                         sc.pearlColor, sc.wheelColor,
                         sc.windowTint, sc.wheelType, sc.plateIndex,
                         sc.turbo ? 1 : 0, sc.xenon ? 1 : 0,
                         plate[0] ? plate : "NONE");
            for (int m = 0; m < kNumVehicleModSlots; ++m) {
                std::fprintf(f, ",%d", sc.mods[m]);
            }
            std::fprintf(f, "\n");
        }
    }
    std::fclose(f);
    SyncOwnershipToChuong2();
}

static void LoadData() {
    FILE* f = OpenSaveFile("r");
    if (!f) return;
    char line[1024];
    while (std::fgets(line, sizeof(line), f)) {
        if (line[0] == 'P' && line[1] == ',') {
            int i = -1, owner = -1, style = 0;
            if (std::sscanf(line, "P,%d,%d,%d", &i, &owner, &style) == 3 &&
                i >= 0 && i < kMaxProperties) {
                g_Props[i].ownerChar = owner;
                if (style >= 0 && style < kNumPenthouseStyles) g_Props[i].styleIdx = style;
            }
        } else if (std::strncmp(line, "V2,", 3) == 0) {
            int ti = 0, ts = 0;
            unsigned int model = 0;
            if (std::sscanf(line, "V2,%d,%d,%u", &ti, &ts, &model) != 3) continue;
            char* tok = std::strtok(line + 3, ",\r\n");
            int vals[12] = {};
            int idx = 0;
            while (tok && idx < 12) {
                vals[idx++] = std::atoi(tok);
                tok = std::strtok(nullptr, ",\r\n");
            }
            if (idx < 12) continue;
            int i = ti, s = ts;
            if (i < 0 || i >= kMaxProperties || s < 0 || s >= kMaxCarsPerGarage || model == 0) continue;
            SavedCar& sc = g_Props[i].cars[s];
            sc.used           = true;
            sc.model          = (Hash)model;
            sc.primaryColor   = vals[3];
            sc.secondaryColor = vals[4];
            sc.pearlColor     = vals[5];
            sc.wheelColor     = vals[6];
            sc.windowTint     = vals[7];
            sc.wheelType      = vals[8];
            sc.plateIndex     = vals[9];
            sc.turbo          = (vals[10] != 0);
            sc.xenon          = (vals[11] != 0);
            if (tok) {
                if (std::strcmp(tok, "NONE") == 0) sc.plate[0] = '\0';
                else { std::strncpy(sc.plate, tok, 15); sc.plate[15] = '\0'; }
                tok = std::strtok(nullptr, ",\r\n");
            }
            for (int m = 0; m < kNumVehicleModSlots; ++m) {
                if (tok) { sc.mods[m] = std::atoi(tok); tok = std::strtok(nullptr, ",\r\n"); }
                else sc.mods[m] = -1;
            }
        } else if (line[0] == 'V' && line[1] == ',') {
            // Tuong thich nguoc save V1
            int i = -1, s = -1, c1 = 0, c2 = 0;
            unsigned int model = 0;
            char plate[16] = {};
            if (std::sscanf(line, "V,%d,%d,%u,%d,%d,%15[^\n\r]", &i, &s, &model, &c1, &c2, plate) >= 5 &&
                i >= 0 && i < kMaxProperties && s >= 0 && s < kMaxCarsPerGarage && model != 0) {
                SavedCar& sc = g_Props[i].cars[s];
                sc.used = true;
                sc.model = (Hash)model;
                sc.primaryColor = c1;
                sc.secondaryColor = c2;
                sc.pearlColor = c1;
                sc.wheelColor = 0;
                sc.windowTint = -1;
                sc.wheelType = -1;
                sc.plateIndex = 0;
                sc.turbo = false;
                sc.xenon = false;
                for (int m = 0; m < kNumVehicleModSlots; ++m) sc.mods[m] = -1;
                if (std::strcmp(plate, "NONE") == 0) sc.plate[0] = '\0';
                else { std::strncpy(sc.plate, plate, 15); sc.plate[15] = '\0'; }
            }
        }
    }
    std::fclose(f);
}

// ============================================================================
// BLIP BAN DO
// ============================================================================
static void RefreshBlips() {
    int myChar = GetCurrentCharIndex();
    for (int i = 0; i < kMaxProperties; ++i) {
        Property& p = g_Props[i];
        if (p.blip && UI::DOES_BLIP_EXIST(p.blip)) UI::REMOVE_BLIP(&p.blip);
        p.blip = UI::ADD_BLIP_FOR_COORD(p.buildInPos.x, p.buildInPos.y, p.buildInPos.z);
#if USE_SAFE_BLIP_ICON
        UI::SET_BLIP_SPRITE(p.blip, 40);
#else
        UI::SET_BLIP_SPRITE(p.blip, p.ownerChar == myChar ? 40 : 350);
#endif
        UI::SET_BLIP_SCALE(p.blip, 0.80f);
        UI::SET_BLIP_AS_SHORT_RANGE(p.blip, TRUE);
        if (p.ownerChar == myChar)  UI::SET_BLIP_COLOUR(p.blip, 2); // Xanh la: da so huu
        else if (p.ownerChar != -1) UI::SET_BLIP_COLOUR(p.blip, 1); // Do: nhan vat khac
        else                        UI::SET_BLIP_COLOUR(p.blip, 3); // Xanh duong: dang ban

        UI::BEGIN_TEXT_COMMAND_SET_BLIP_NAME((char*)"STRING");
        UI::_ADD_TEXT_COMPONENT_STRING((char*)p.name);
        UI::END_TEXT_COMMAND_SET_BLIP_NAME(p.blip);
    }
}

// ============================================================================
// QUAN LY RAM / INTERIOR / IPL
// ============================================================================
static void UnloadAllPenthouseIpls() {
    for (int i = 0; i < kNumPenthouseStyles; ++i) {
        if (STREAMING::IS_IPL_ACTIVE((char*)kPenthouseIpls[i])) {
            STREAMING::REMOVE_IPL((char*)kPenthouseIpls[i]);
        }
    }
    g_ActiveIplIdx = -1;
}

static void ReleaseActiveInterior() {
    if (g_PinnedInteriorId != 0) {
        INTERIOR::UNPIN_INTERIOR(g_PinnedInteriorId);
        g_PinnedInteriorId = 0;
    }
    UnloadAllPenthouseIpls();
}

static void ClearGarageCars() {
    for (int i = 0; i < kMaxCarsPerGarage; ++i) {
        if (g_SpawnedCars[i] && ENTITY::DOES_ENTITY_EXIST(g_SpawnedCars[i])) {
            ENTITY::SET_ENTITY_AS_NO_LONGER_NEEDED(&g_SpawnedCars[i]);
            VEHICLE::DELETE_VEHICLE(&g_SpawnedCars[i]);
        }
        g_SpawnedCars[i] = 0;
    }
}

static void LoadInteriorAt(const Vec3f& pos, int iplIdxToLoad) {
    ReleaseActiveInterior();
    if (iplIdxToLoad >= 0 && iplIdxToLoad < kNumPenthouseStyles) {
        STREAMING::REQUEST_IPL((char*)kPenthouseIpls[iplIdxToLoad]);
        g_ActiveIplIdx = iplIdxToLoad;
        scriptWait(120);
    }
    STREAMING::REQUEST_COLLISION_AT_COORD(pos.x, pos.y, pos.z);
    int id = INTERIOR::GET_INTERIOR_AT_COORDS(pos.x, pos.y, pos.z);
    if (id != 0) {
        g_PinnedInteriorId = id;
        INTERIOR::_0x2CA429C029CCF247(id); // PIN_INTERIOR_IN_MEMORY
        INTERIOR::REFRESH_INTERIOR(id);
        int tries = 0;
        while (!INTERIOR::IS_INTERIOR_READY(id) && tries < 40) {
            scriptWait(25);
            ++tries;
        }
    }
}

// ============================================================================
// VAO / RA CAN HO & DOI PHONG CACH IPL (8 STYLE)
// ============================================================================
static void EnterApartment(int idx) {
    if (idx < 0 || idx >= kMaxProperties) return;
    Property& p = g_Props[idx];
    Ped ped = PLAYER::PLAYER_PED_ID();

    CloseMenu();
    PlayDoorBuzz(p.buildInPos);
    CAM::DO_SCREEN_FADE_OUT(250);
    scriptWait(280);

    ENTITY::FREEZE_ENTITY_POSITION(ped, TRUE);
    LoadInteriorAt(p.aptInPos, p.supportsIpl ? p.styleIdx : -1);

    ENTITY::SET_ENTITY_COORDS_NO_OFFSET(ped, p.aptInPos.x, p.aptInPos.y, p.aptInPos.z + 0.35f, FALSE, FALSE, FALSE);
    ENTITY::SET_ENTITY_HEADING(ped, 0.0f);

    int tries = 0;
    while (!ENTITY::HAS_COLLISION_LOADED_AROUND_ENTITY(ped) && tries < 24) {
        STREAMING::REQUEST_COLLISION_AT_COORD(p.aptInPos.x, p.aptInPos.y, p.aptInPos.z);
        scriptWait(25);
        ++tries;
    }

    ENTITY::FREEZE_ENTITY_POSITION(ped, FALSE);
    g_InApartment = true;
    g_CurrentPropIdx = idx;

    scriptWait(100);
    CAM::DO_SCREEN_FADE_IN(300);
    ShowNotification("~g~Da vao can ho.");
}

static void ExitApartment() {
    if (!g_InApartment || g_CurrentPropIdx < 0) return;
    Property& p = g_Props[g_CurrentPropIdx];
    Ped ped = PLAYER::PLAYER_PED_ID();

    CloseMenu();
    g_Chuong2Lifestyle.Shutdown(Chuong2::State());
    CAM::DO_SCREEN_FADE_OUT(250);
    scriptWait(280);

    ENTITY::FREEZE_ENTITY_POSITION(ped, TRUE);
    STREAMING::REQUEST_COLLISION_AT_COORD(p.buildOutPos.x, p.buildOutPos.y, p.buildOutPos.z);
    ENTITY::SET_ENTITY_COORDS_NO_OFFSET(ped, p.buildOutPos.x, p.buildOutPos.y, p.buildOutPos.z + 0.3f, FALSE, FALSE, FALSE);
    ENTITY::SET_ENTITY_HEADING(ped, p.buildOutH);

    ReleaseActiveInterior();
    scriptWait(120);

    ENTITY::FREEZE_ENTITY_POSITION(ped, FALSE);
    g_InApartment = false;
    g_CurrentPropIdx = -1;
    CAM::DO_SCREEN_FADE_IN(300);
}

static void ApplyPenthouseStyle(int propIdx, int newStyleIdx) {
    if (propIdx < 0 || propIdx >= kMaxProperties) return;
    Property& p = g_Props[propIdx];
    if (!p.supportsIpl || newStyleIdx < 0 || newStyleIdx >= kNumPenthouseStyles) return;

    p.styleIdx = newStyleIdx;
    SaveData();
    PlaySoundUI("SELECT", "HUD_FRONTEND_DEFAULT_SOUNDSET");

    if (g_InApartment && g_CurrentPropIdx == propIdx) {
        Ped ped = PLAYER::PLAYER_PED_ID();
        CAM::DO_SCREEN_FADE_OUT(200);
        scriptWait(220);
        ENTITY::FREEZE_ENTITY_POSITION(ped, TRUE);
        LoadInteriorAt(p.aptInPos, newStyleIdx);
        ENTITY::FREEZE_ENTITY_POSITION(ped, FALSE);
        CAM::DO_SCREEN_FADE_IN(250);
    }

    char msg[96];
    std::snprintf(msg, sizeof(msg), "~b~Da doi phong cach IPL: %s", kPenthouseStyleNames[newStyleIdx]);
    ShowNotification(msg);
}

// ============================================================================
// GARAGE 10 / 6 XE (KHOI PHUC 100% MAU + DO + TURBO + XENON + KINH + MAM)
// ============================================================================
static Vehicle SpawnSavedCar(const SavedCar& sc, float x, float y, float z, float h) {
    if (!sc.used || sc.model == 0) return 0;
    if (!STREAMING::IS_MODEL_IN_CDIMAGE(sc.model) || !STREAMING::IS_MODEL_A_VEHICLE(sc.model)) return 0;

    STREAMING::REQUEST_MODEL(sc.model);
    int tries = 0;
    while (!STREAMING::HAS_MODEL_LOADED(sc.model) && tries < 50) {
        scriptWait(20);
        ++tries;
    }
    if (!STREAMING::HAS_MODEL_LOADED(sc.model)) return 0;

    Vehicle v = VEHICLE::CREATE_VEHICLE(sc.model, x, y, z + 0.3f, h, FALSE, TRUE);
    if (v && ENTITY::DOES_ENTITY_EXIST(v)) {
        VEHICLE::SET_VEHICLE_MOD_KIT(v, 0);
        VEHICLE::SET_VEHICLE_ON_GROUND_PROPERLY(v);
        VEHICLE::SET_VEHICLE_COLOURS(v, sc.primaryColor, sc.secondaryColor);
        VEHICLE::SET_VEHICLE_EXTRA_COLOURS(v, sc.pearlColor, sc.wheelColor);
        if (sc.windowTint >= 0) VEHICLE::SET_VEHICLE_WINDOW_TINT(v, sc.windowTint);
        if (sc.wheelType >= 0)  VEHICLE::SET_VEHICLE_WHEEL_TYPE(v, sc.wheelType);
        VEHICLE::SET_VEHICLE_NUMBER_PLATE_TEXT_INDEX(v, sc.plateIndex);
        if (sc.plate[0] != '\0') VEHICLE::SET_VEHICLE_NUMBER_PLATE_TEXT(v, (char*)sc.plate);

        for (int m = 0; m < kNumVehicleModSlots; ++m) {
            if (m == 18)      VEHICLE::TOGGLE_VEHICLE_MOD(v, 18, sc.turbo ? TRUE : FALSE);
            else if (m == 22) VEHICLE::TOGGLE_VEHICLE_MOD(v, 22, sc.xenon ? TRUE : FALSE);
            else if (sc.mods[m] >= 0) VEHICLE::SET_VEHICLE_MOD(v, m, sc.mods[m], FALSE);
        }
        ENTITY::SET_ENTITY_AS_MISSION_ENTITY(v, TRUE, TRUE);
    }
    STREAMING::SET_MODEL_AS_NO_LONGER_NEEDED(sc.model);
    return v;
}

static void EnterGarage(int idx) {
    if (idx < 0 || idx >= kMaxProperties) return;
    Property& p = g_Props[idx];
    if (p.garageCapacity <= 0) {
        ShowNotification("~y~Can ho nay khong co Garage rieng.");
        return;
    }
    Ped ped = PLAYER::PLAYER_PED_ID();

    CloseMenu();
    PlaySoundUI("GARAGE_DOOR_OPEN", "MP_PROPERTIES_ELEVATOR_DOORS");
    CAM::DO_SCREEN_FADE_OUT(250);
    scriptWait(280);

    bool isSix = (p.garageCapacity == 6);
    const Vec3f& center = isSix ? kSixCarCenter : kTenCarCenter;
    const SlotCoord& sp = isSix ? kSixCarSpawn  : kTenCarSpawn;
    const SlotCoord* slots = isSix ? kSixCarSlots : kTenCarSlots;

    ENTITY::FREEZE_ENTITY_POSITION(ped, TRUE);
    LoadInteriorAt(center, -1);
    ClearGarageCars();

    for (int s = 0; s < p.garageCapacity; ++s) {
        if (p.cars[s].used) {
            g_SpawnedCars[s] = SpawnSavedCar(p.cars[s], slots[s].x, slots[s].y, slots[s].z, slots[s].h);
        }
    }

    ENTITY::SET_ENTITY_COORDS_NO_OFFSET(ped, sp.x, sp.y, sp.z + 0.3f, FALSE, FALSE, FALSE);
    ENTITY::SET_ENTITY_HEADING(ped, sp.h);
    ENTITY::FREEZE_ENTITY_POSITION(ped, FALSE);

    g_InGarage = true;
    g_CurrentPropIdx = idx;
    scriptWait(150);
    CAM::DO_SCREEN_FADE_IN(300);
    ShowNotification(isSix ? "~b~Da vao Garage 6 xe." : "~b~Da vao Garage 10 xe.");
}

static void ExitGarage(int driveOutSlot) {
    if (!g_InGarage || g_CurrentPropIdx < 0) return;
    Property& p = g_Props[g_CurrentPropIdx];
    Ped ped = PLAYER::PLAYER_PED_ID();

    SavedCar outCar = {};
    bool driving = (driveOutSlot >= 0 && driveOutSlot < p.garageCapacity && p.cars[driveOutSlot].used);
    if (driving) {
        outCar = p.cars[driveOutSlot];
        p.cars[driveOutSlot].used = false;
        SaveData();
    }

    CloseMenu();
    PlaySoundUI("GARAGE_DOOR_CLOSE", "MP_PROPERTIES_ELEVATOR_DOORS");
    CAM::DO_SCREEN_FADE_OUT(250);
    scriptWait(280);

    ClearGarageCars();
    ReleaseActiveInterior();

    if (driving) {
        Vehicle v = SpawnSavedCar(outCar, p.garOutPos.x, p.garOutPos.y, p.garOutPos.z, p.garOutH);
        if (v && ENTITY::DOES_ENTITY_EXIST(v)) {
            PED::SET_PED_INTO_VEHICLE(ped, v, -1);
            ENTITY::SET_ENTITY_AS_NO_LONGER_NEEDED(&v);
        } else {
            ENTITY::SET_ENTITY_COORDS_NO_OFFSET(ped, p.garOutPos.x, p.garOutPos.y, p.garOutPos.z + 0.3f, FALSE, FALSE, FALSE);
        }
    } else {
        ENTITY::SET_ENTITY_COORDS_NO_OFFSET(ped, p.buildOutPos.x, p.buildOutPos.y, p.buildOutPos.z + 0.3f, FALSE, FALSE, FALSE);
        ENTITY::SET_ENTITY_HEADING(ped, p.buildOutH);
    }

    g_InGarage = false;
    g_CurrentPropIdx = -1;
    scriptWait(120);
    CAM::DO_SCREEN_FADE_IN(300);
}

static void StoreCurrentVehicle(int idx) {
    Property& p = g_Props[idx];
    if (p.garageCapacity <= 0) return;
    Ped ped = PLAYER::PLAYER_PED_ID();
    if (!PED::IS_PED_IN_ANY_VEHICLE(ped, FALSE)) return;

    int slot = -1;
    for (int s = 0; s < p.garageCapacity; ++s) {
        if (!p.cars[s].used) { slot = s; break; }
    }
    if (slot == -1) {
        ShowNotification("~r~Garage da day!");
        return;
    }

    Vehicle veh = PED::GET_VEHICLE_PED_IS_IN(ped, FALSE);
    SavedCar& sc = p.cars[slot];
    sc.used = true;
    sc.model = ENTITY::GET_ENTITY_MODEL(veh);
    VEHICLE::GET_VEHICLE_COLOURS(veh, &sc.primaryColor, &sc.secondaryColor);
    VEHICLE::GET_VEHICLE_EXTRA_COLOURS(veh, &sc.pearlColor, &sc.wheelColor);
    sc.windowTint = VEHICLE::GET_VEHICLE_WINDOW_TINT(veh);
    sc.wheelType  = VEHICLE::GET_VEHICLE_WHEEL_TYPE(veh);
    sc.plateIndex = VEHICLE::GET_VEHICLE_NUMBER_PLATE_TEXT_INDEX(veh);
    sc.turbo      = (VEHICLE::IS_TOGGLE_MOD_ON(veh, 18) != FALSE);
    sc.xenon      = (VEHICLE::IS_TOGGLE_MOD_ON(veh, 22) != FALSE);
    for (int m = 0; m < kNumVehicleModSlots; ++m) {
        sc.mods[m] = VEHICLE::GET_VEHICLE_MOD(veh, m);
    }

    const char* plate = VEHICLE::GET_VEHICLE_NUMBER_PLATE_TEXT(veh);
    if (plate) {
        std::strncpy(sc.plate, plate, 15);
        sc.plate[15] = '\0';
        SanitizePlate(sc.plate);
    } else {
        sc.plate[0] = '\0';
    }

    AI::TASK_LEAVE_VEHICLE(ped, veh, 16);
    ENTITY::SET_ENTITY_AS_NO_LONGER_NEEDED(&veh);
    VEHICLE::DELETE_VEHICLE(&veh);
    SaveData();
    EnterGarage(idx);
}

// ============================================================================
// GIUONG NGU (HOI MAU + TUA 6 GIO + GIAM STRESS)
// ============================================================================
static void SleepOnBed() {
    Ped ped = PLAYER::PLAYER_PED_ID();
    CAM::DO_SCREEN_FADE_OUT(600);
    scriptWait(700);
    int h = TIME::GET_CLOCK_HOURS();
    TIME::SET_CLOCK_TIME((h + 6) % 24, TIME::GET_CLOCK_MINUTES(), 0);
    ENTITY::SET_ENTITY_HEALTH(ped, ENTITY::GET_ENTITY_MAX_HEALTH(ped));
    Chuong2::State().needs.stress = 0.0f;
    g_Chuong2Save.Save(Chuong2::State());
    scriptWait(400);
    CAM::DO_SCREEN_FADE_IN(600);
    ShowNotification("~g~Da nghi ngoi +6 gio — Day mau & het stress!");
}

// ============================================================================
// TU DO GOC THEO NHAN VAT (MICHAEL / FRANKLIN / TREVOR)
// ============================================================================
static void CycleWardrobeSlot(Ped ped, int rowIdx, int dir) {
    if (rowIdx < 0 || rowIdx >= 8) return;
    const WardrobeSlot& ws = kWardrobeSlots[rowIdx];
    if (ws.isProp) {
        int maxProp = PED::GET_NUMBER_OF_PED_PROP_DRAWABLE_VARIATIONS(ped, ws.slotId);
        if (maxProp <= 0) return;
        int cur = PED::GET_PED_PROP_INDEX(ped, ws.slotId);
        int next = cur + dir;
        if (next < -1) next = maxProp - 1;
        if (next >= maxProp) next = -1;
        if (next == -1) PED::CLEAR_PED_PROP(ped, ws.slotId);
        else            PED::SET_PED_PROP_INDEX(ped, ws.slotId, next, 0, TRUE);
    } else {
        int maxDraw = PED::GET_NUMBER_OF_PED_DRAWABLE_VARIATIONS(ped, ws.slotId);
        if (maxDraw <= 0) return;
        int cur = PED::GET_PED_DRAWABLE_VARIATION(ped, ws.slotId);
        int next = (cur + dir + maxDraw) % maxDraw;
        PED::SET_PED_COMPONENT_VARIATION(ped, ws.slotId, next, 0, 0);
    }
}

// ============================================================================
// MENU DYNASTY 8 (ANH GOC) + MENU IPL + GARAGE + TU DO
// ============================================================================
static void DrawDynastyBanner(float bx, float by, float bw, const char* subtitle) {
    if (!g_BannerRequested) {
        GRAPHICS::REQUEST_STREAMED_TEXTURE_DICT(kDynastyBannerDict, FALSE);
        g_BannerRequested = true;
    }
    const float bannerH = 0.085f;
    if (GRAPHICS::HAS_STREAMED_TEXTURE_DICT_LOADED(kDynastyBannerDict)) {
        GRAPHICS::DRAW_SPRITE(kDynastyBannerDict, kDynastyBannerTex,
                              bx, by + bannerH * 0.5f, bw, bannerH, 0.0f, 255, 255, 255, 255);
    } else {
        GRAPHICS::DRAW_RECT(bx, by + bannerH * 0.5f, bw, bannerH, 16, 98, 56, 240);
        DrawText2D("DYNASTY 8", bx, by + 0.018f, 0.52f, 255, 255, 255, 255, 0);
    }
    GRAPHICS::DRAW_RECT(bx, by + bannerH + 0.016f, bw, 0.032f, 0, 0, 0, 235);
    DrawText2D(subtitle, bx - bw * 0.46f, by + bannerH + 0.002f, 0.30f, 255, 220, 120, 255, 1);
}

static void DrawMenuRow(float bx, float y, float bw, const char* label, bool selected) {
    if (selected) {
        GRAPHICS::DRAW_RECT(bx, y + 0.017f, bw, 0.034f, 240, 240, 240, 235);
        DrawText2D(label, bx - bw * 0.46f, y + 0.003f, 0.32f, 15, 15, 15, 255, 1);
    } else {
        GRAPHICS::DRAW_RECT(bx, y + 0.017f, bw, 0.034f, 12, 14, 18, 200);
        DrawText2D(label, bx - bw * 0.46f, y + 0.003f, 0.32f, 240, 240, 240, 255, 1);
    }
}

static void RenderMenu() {
    if (g_MenuMode == MENU_NONE) return;
    const float bx = 0.50f, by = 0.16f, bw = 0.40f;
    const float rowStart = by + 0.118f;
    const float rowStep  = 0.036f;

    if (g_MenuMode == MENU_WARDROBE) {
        Ped ped = PLAYER::PLAYER_PED_ID();
        char title[64];
        std::snprintf(title, sizeof(title), "Tu do (%s) - Trai/Phai de doi", GetCharName(GetCurrentCharIndex()));
        DrawDynastyBanner(bx, by, bw, title);

        const int totalRows = 10; // 8 khe + Mac dinh + Dong
        for (int i = 0; i < 8; ++i) {
            const WardrobeSlot& ws = kWardrobeSlots[i];
            int cur = ws.isProp ? PED::GET_PED_PROP_INDEX(ped, ws.slotId)
                                : PED::GET_PED_DRAWABLE_VARIATION(ped, ws.slotId);
            char buf[64];
            std::snprintf(buf, sizeof(buf), "<  %s (#%d)  >", ws.label, cur);
            DrawMenuRow(bx, rowStart + i * rowStep, bw, buf, g_MenuCursor == i);
        }
        DrawMenuRow(bx, rowStart + 8 * rowStep, bw, "Trang phuc mac dinh", g_MenuCursor == 8);
        DrawMenuRow(bx, rowStart + 9 * rowStep, bw, "Dong tu do", g_MenuCursor == 9);

        if (CONTROLS::IS_CONTROL_JUST_PRESSED(0, INPUT_UP))    { g_MenuCursor = (g_MenuCursor - 1 + totalRows) % totalRows; PlaySoundUI("NAV_UP_DOWN", "HUD_FRONTEND_DEFAULT_SOUNDSET"); }
        if (CONTROLS::IS_CONTROL_JUST_PRESSED(0, INPUT_DOWN))  { g_MenuCursor = (g_MenuCursor + 1) % totalRows; PlaySoundUI("NAV_UP_DOWN", "HUD_FRONTEND_DEFAULT_SOUNDSET"); }
        if (g_MenuCursor < 8 && CONTROLS::IS_CONTROL_JUST_PRESSED(0, INPUT_LEFT))  { CycleWardrobeSlot(ped, g_MenuCursor, -1); PlaySoundUI("NAV_LEFT_RIGHT", "HUD_FRONTEND_DEFAULT_SOUNDSET"); }
        if (g_MenuCursor < 8 && CONTROLS::IS_CONTROL_JUST_PRESSED(0, INPUT_RIGHT)) { CycleWardrobeSlot(ped, g_MenuCursor, +1); PlaySoundUI("NAV_LEFT_RIGHT", "HUD_FRONTEND_DEFAULT_SOUNDSET"); }
        if (CONTROLS::IS_CONTROL_JUST_PRESSED(0, INPUT_CANCEL)) CloseMenu();
        if (CONTROLS::IS_CONTROL_JUST_PRESSED(0, INPUT_SELECT)) {
            if (g_MenuCursor < 8) { CycleWardrobeSlot(ped, g_MenuCursor, +1); PlaySoundUI("SELECT", "HUD_FRONTEND_DEFAULT_SOUNDSET"); }
            else if (g_MenuCursor == 8) { PED::SET_PED_DEFAULT_COMPONENT_VARIATION(ped); ShowNotification("~b~Da ve trang phuc mac dinh."); }
            else CloseMenu();
        }
        return;
    }

    if (g_SelectedIdx < 0 || g_SelectedIdx >= kMaxProperties) return;
    Property& p = g_Props[g_SelectedIdx];
    int myChar = GetCurrentCharIndex();
    bool owned = (p.ownerChar == myChar);

    if (g_MenuMode == MENU_PROPERTY) {
        DrawDynastyBanner(bx, by, bw, p.name);
        if (!owned) {
            char buf[96];
            std::snprintf(buf, sizeof(buf), "Mua can ho ($%d)", p.price);
            DrawMenuRow(bx, rowStart + 0 * rowStep, bw, buf, g_MenuCursor == 0);
            DrawMenuRow(bx, rowStart + 1 * rowStep, bw, "Dong menu", g_MenuCursor == 1);

            if (CONTROLS::IS_CONTROL_JUST_PRESSED(0, INPUT_UP) || CONTROLS::IS_CONTROL_JUST_PRESSED(0, INPUT_DOWN)) {
                g_MenuCursor = (g_MenuCursor + 1) % 2;
                PlaySoundUI("NAV_UP_DOWN", "HUD_FRONTEND_DEFAULT_SOUNDSET");
            }
            if (CONTROLS::IS_CONTROL_JUST_PRESSED(0, INPUT_CANCEL)) CloseMenu();
            if (CONTROLS::IS_CONTROL_JUST_PRESSED(0, INPUT_SELECT)) {
                if (g_MenuCursor == 0) {
                    if (GetCharCash(myChar) >= p.price) {
                        AddCharCash(myChar, -p.price);
                        p.ownerChar = myChar;
                        SaveData();
                        RefreshBlips();
                        PlaySoundUI("PROPERTY_PURCHASE", "HUD_AWARDS");
                        ShowNotification(p.hasGateLock ? "~g~Da mua! Cong & garage da mo khoa." : "~g~Da mua thanh cong bat dong san!");
                    } else {
                        PlaySoundUI("ERROR", "HUD_FRONTEND_DEFAULT_SOUNDSET");
                        ShowNotification("~r~Khong du tien mua can ho nay!");
                    }
                }
                CloseMenu();
            }
        } else {
            // So dong tuy theo tinh nang can ho
            const char* labels[5];
            int actions[5]; // 0=Enter, 1=Garage, 2=IPL, 3=Sell, 4=Close
            int count = 0;

            if (p.useElevator) { labels[count] = "Vao can ho (thang may)"; actions[count++] = 0; }
            if (p.garageCapacity > 0) {
                labels[count] = (p.garageCapacity == 6) ? "Vao Garage 6 xe" : "Vao Garage 10 xe";
                actions[count++] = 1;
            }
            static char styleRow[64];
            if (p.supportsIpl) {
                std::snprintf(styleRow, sizeof(styleRow), "Doi phong cach IPL (%s)", kPenthouseStyleNames[p.styleIdx]);
                labels[count] = styleRow;
                actions[count++] = 2;
            }
            static char sellRow[64];
            std::snprintf(sellRow, sizeof(sellRow), "Ban nha (+$%d)", p.price / 2);
            labels[count] = sellRow; actions[count++] = 3;
            labels[count] = "Dong menu"; actions[count++] = 4;

            for (int i = 0; i < count; ++i) DrawMenuRow(bx, rowStart + i * rowStep, bw, labels[i], g_MenuCursor == i);

            if (CONTROLS::IS_CONTROL_JUST_PRESSED(0, INPUT_UP))   { g_MenuCursor = (g_MenuCursor - 1 + count) % count; PlaySoundUI("NAV_UP_DOWN", "HUD_FRONTEND_DEFAULT_SOUNDSET"); }
            if (CONTROLS::IS_CONTROL_JUST_PRESSED(0, INPUT_DOWN)) { g_MenuCursor = (g_MenuCursor + 1) % count; PlaySoundUI("NAV_UP_DOWN", "HUD_FRONTEND_DEFAULT_SOUNDSET"); }
            if (CONTROLS::IS_CONTROL_JUST_PRESSED(0, INPUT_CANCEL)) CloseMenu();
            if (CONTROLS::IS_CONTROL_JUST_PRESSED(0, INPUT_SELECT)) {
                int act = actions[g_MenuCursor];
                if (act == 0) EnterApartment(g_SelectedIdx);
                else if (act == 1) EnterGarage(g_SelectedIdx);
                else if (act == 2) { g_MenuMode = MENU_STYLE; g_MenuCursor = p.styleIdx; }
                else if (act == 3) {
                    AddCharCash(myChar, p.price / 2);
                    p.ownerChar = -1;
                    SaveData();
                    RefreshBlips();
                    PlaySoundUI("PROPERTY_PURCHASE", "HUD_AWARDS");
                    ShowNotification("~y~Da ban can ho (+50% gia tri).");
                    CloseMenu();
                } else CloseMenu();
            }
        }
    } else if (g_MenuMode == MENU_STYLE) {
        DrawDynastyBanner(bx, by, bw, "Chon phong cach IPL (8 kieu)");
        for (int i = 0; i < kNumPenthouseStyles; ++i) {
            char row[64];
            std::snprintf(row, sizeof(row), "%s%s", kPenthouseStyleNames[i], i == p.styleIdx ? "  [DANG DUNG]" : "");
            DrawMenuRow(bx, rowStart + i * rowStep, bw, row, g_MenuCursor == i);
        }
        if (CONTROLS::IS_CONTROL_JUST_PRESSED(0, INPUT_UP))   { g_MenuCursor = (g_MenuCursor - 1 + kNumPenthouseStyles) % kNumPenthouseStyles; PlaySoundUI("NAV_UP_DOWN", "HUD_FRONTEND_DEFAULT_SOUNDSET"); }
        if (CONTROLS::IS_CONTROL_JUST_PRESSED(0, INPUT_DOWN)) { g_MenuCursor = (g_MenuCursor + 1) % kNumPenthouseStyles; PlaySoundUI("NAV_UP_DOWN", "HUD_FRONTEND_DEFAULT_SOUNDSET"); }
        if (CONTROLS::IS_CONTROL_JUST_PRESSED(0, INPUT_CANCEL)) { g_MenuMode = MENU_PROPERTY; g_MenuCursor = 0; }
        if (CONTROLS::IS_CONTROL_JUST_PRESSED(0, INPUT_SELECT)) {
            ApplyPenthouseStyle(g_SelectedIdx, g_MenuCursor);
            CloseMenu();
        }
    } else if (g_MenuMode == MENU_GARAGE_MGMT) {
        DrawDynastyBanner(bx, by, bw, "Quan ly xe trong Garage");
        int cap = p.garageCapacity;
        for (int s = 0; s < cap; ++s) {
            char row[64];
            if (p.cars[s].used) {
                std::snprintf(row, sizeof(row), "%d. Lay xe [%s]", s + 1, p.cars[s].plate[0] ? p.cars[s].plate : "KHONG BIEN");
            } else {
                std::snprintf(row, sizeof(row), "%d. (Trong)", s + 1);
            }
            DrawMenuRow(bx, rowStart + s * rowStep, bw, row, g_MenuCursor == s);
        }
        if (CONTROLS::IS_CONTROL_JUST_PRESSED(0, INPUT_UP))   { g_MenuCursor = (g_MenuCursor - 1 + cap) % cap; PlaySoundUI("NAV_UP_DOWN", "HUD_FRONTEND_DEFAULT_SOUNDSET"); }
        if (CONTROLS::IS_CONTROL_JUST_PRESSED(0, INPUT_DOWN)) { g_MenuCursor = (g_MenuCursor + 1) % cap; PlaySoundUI("NAV_UP_DOWN", "HUD_FRONTEND_DEFAULT_SOUNDSET"); }
        if (CONTROLS::IS_CONTROL_JUST_PRESSED(0, INPUT_CANCEL)) CloseMenu();
        if (CONTROLS::IS_CONTROL_JUST_PRESSED(0, INPUT_SELECT)) {
            if (p.cars[g_MenuCursor].used) ExitGarage(g_MenuCursor);
            else ShowNotification("~r~O nay dang trong.");
        }
    }
}

static Chuong2::SitPose MapSeatType(Chuong2::SeatType t) {
    switch (t) {
        case Chuong2::SeatType::Armchair:     return Chuong2::SitPose::Armchair;
        case Chuong2::SeatType::Bar:          return Chuong2::SitPose::Bar;
        case Chuong2::SeatType::ChairDrink:   return Chuong2::SitPose::ChairDrink;
        case Chuong2::SeatType::SunbatheBack: return Chuong2::SitPose::SunbatheBack;
        default:                              return Chuong2::SitPose::Bench;
    }
}

// ============================================================================
// VONG LAP CHINH
// ============================================================================
void ScriptMain() {
    InitPropertiesFromApartments();
    LoadData();
    g_Chuong2Save = Chuong2::SaveSystem(ResolveChuong2SavePath());
    g_Chuong2Save.Load(Chuong2::State());
    g_Chuong2Apts.RegisterZones(g_Chuong2Streamer);
    Chuong2::State().currentCharacter = static_cast<Chuong2::CharacterId>(GetCurrentCharIndex());
    SyncOwnershipToChuong2();
    RefreshBlips();
    ShowNotification("~g~Chuong 2: 5 can ho moi & SPA II da san sang!");

    int lastChar = GetCurrentCharIndex();
    DWORD lastSlowTick = 0;

    while (true) {
        scriptWait(0);

        if (!CanInteract()) {
            CloseMenu();
            continue;
        }

        DWORD now = GAMEPLAY::GET_GAME_TIMER();
        g_Chuong2Streamer.Tick(Chuong2::State());
        g_Chuong2Lifestyle.Tick(Chuong2::State(), g_Chuong2Save);
        Chuong2::State().menuOpen = (g_MenuMode != MENU_NONE) || g_Chuong2Lifestyle.IsMenuOpen();
        Chuong2::State().inputLocked = (g_MenuMode != MENU_NONE);

        if (now - lastSlowTick >= 1000) {
            lastSlowTick = now;
            int curChar = GetCurrentCharIndex();
            if (curChar != lastChar) {
                lastChar = curChar;
                Chuong2::State().currentCharacter = static_cast<Chuong2::CharacterId>(curChar);
                SyncOwnershipToChuong2();
                RefreshBlips();
            }
        }

        if (g_MenuMode != MENU_NONE) {
            RenderMenu();
            continue;
        }

        Ped ped = PLAYER::PLAYER_PED_ID();
        Vector3 pos = ENTITY::GET_ENTITY_COORDS(ped, TRUE);
        int myChar = GetCurrentCharIndex();
        bool inVeh = (PED::IS_PED_IN_ANY_VEHICLE(ped, FALSE) != FALSE);

        // 1. BEN TRONG GARAGE
        if (g_InGarage && g_CurrentPropIdx >= 0) {
            Property& p = g_Props[g_CurrentPropIdx];
            bool isSix = (p.garageCapacity == 6);
            const Vec3f& exitPos = isSix ? kSixCarExit : kTenCarExit;
            const Vec3f& mgmtPos = isSix ? kSixCarMgmt : kTenCarMgmt;

            DrawSafeMarker(exitPos.x, exitPos.y, exitPos.z, 70, 180, 255, 165);
            if (DistSq(pos.x, pos.y, pos.z, exitPos.x, exitPos.y, exitPos.z) < 4.5f) {
                ShowHelp("Bam ~INPUT_CONTEXT~ de di bo ra ngoai");
                if (CONTROLS::IS_CONTROL_JUST_PRESSED(0, INPUT_CONTEXT)) { ExitGarage(-1); continue; }
            }

            DrawSafeMarker(mgmtPos.x, mgmtPos.y, mgmtPos.z, 255, 200, 60, 155, 0.95f);
            if (DistSq(pos.x, pos.y, pos.z, mgmtPos.x, mgmtPos.y, mgmtPos.z) < 4.0f) {
                ShowHelp("Bam ~INPUT_CONTEXT~ de quan ly & lay xe");
                if (CONTROLS::IS_CONTROL_JUST_PRESSED(0, INPUT_CONTEXT)) {
                    g_SelectedIdx = g_CurrentPropIdx;
                    g_MenuCursor = 0;
                    g_MenuMode = MENU_GARAGE_MGMT;
                    continue;
                }
            }

            if (inVeh) {
                Vehicle cur = PED::GET_VEHICLE_PED_IS_IN(ped, FALSE);
                ShowHelp("Bam ~INPUT_CONTEXT~ de lai xe ra duong");
                if (CONTROLS::IS_CONTROL_JUST_PRESSED(0, INPUT_CONTEXT)) {
                    int slot = -1;
                    for (int s = 0; s < p.garageCapacity; ++s) {
                        if (g_SpawnedCars[s] == cur) { slot = s; break; }
                    }
                    ExitGarage(slot);
                    continue;
                }
            }
            continue;
        }

        // 2. BEN NGOAI & BEN TRONG 5 CAN HO MOI (CHUNG CHO CA MLO MO & THANG MAY)
        for (int i = 0; i < kMaxProperties; ++i) {
            Property& p = g_Props[i];
            const bool owned = (p.ownerChar == myChar);

            // (A) Khoa cong khi CHUA MUA (chi ap dung cho #2 Malibu, #3 vbh, #4 Villa 6086)
            if (p.hasGateLock && !owned) {
                float dGate = DistSq(pos.x, pos.y, pos.z, p.gatePos.x, p.gatePos.y, p.gatePos.z);
                if (dGate < (p.lockZoneRadius * p.lockZoneRadius)) {
                    ShowHelp("~y~Cong dang khoa. Mua nha tai bang/diem truoc cong!");
                }
                // Day nhe neu co vuot qua nguong trong san truoc khi mua
                float dIn = DistSq(pos.x, pos.y, pos.z, p.aptInPos.x, p.aptInPos.y, p.aptInPos.z);
                if (!inVeh && dIn < 22.0f * 22.0f && std::fabs(pos.z - p.aptInPos.z) < 8.0f) {
                    ENTITY::SET_ENTITY_COORDS_NO_OFFSET(ped, p.buildInPos.x, p.buildInPos.y, p.buildInPos.z + 0.35f, FALSE, FALSE, FALSE);
                    ShowNotification("~y~Hay mua nha truoc khi vao ben trong!");
                }
            }

            // (B) Diem mua nha / cua vao ngoai duong
            float dDoor = DistSq(pos.x, pos.y, pos.z, p.buildInPos.x, p.buildInPos.y, p.buildInPos.z);
            if (dDoor < 225.0f) {
                DrawSafeMarker(p.buildInPos.x, p.buildInPos.y, p.buildInPos.z,
                               owned ? 60 : 80, owned ? 220 : 165, owned ? 120 : 255, 155);
                if (dDoor < 6.25f && !inVeh) {
                    ShowHelp("Bam ~INPUT_CONTEXT~ de mo Dynasty 8");
                    if (CONTROLS::IS_CONTROL_JUST_PRESSED(0, INPUT_CONTEXT)) {
                        if (p.ownerChar != -1 && p.ownerChar != myChar) {
                            ShowNotification("~r~Can ho nay thuoc ve nhan vat khac.");
                        } else {
                            g_SelectedIdx = i;
                            g_MenuCursor = 0;
                            g_MenuMode = MENU_PROPERTY;
                            PlaySoundUI("SELECT", "HUD_FRONTEND_DEFAULT_SOUNDSET");
                        }
                        break;
                    }
                }
            }

            // (C) Cua ra thang may (chi danh cho #1 dp_remake & #5 Del Perro Studio)
            if (p.useElevator && owned && !inVeh) {
                float dElev = DistSq(pos.x, pos.y, pos.z, p.aptDoorPos.x, p.aptDoorPos.y, p.aptDoorPos.z);
                if (dElev < 100.0f) {
                    DrawSafeMarker(p.aptDoorPos.x, p.aptDoorPos.y, p.aptDoorPos.z, 70, 180, 255, 165);
                    if (dElev < 5.0f) {
                        ShowHelp("Bam ~INPUT_CONTEXT~ de xuong duong (Thang may)");
                        if (CONTROLS::IS_CONTROL_JUST_PRESSED(0, INPUT_CONTEXT)) {
                            g_InApartment = true;
                            g_CurrentPropIdx = i;
                            ExitApartment();
                            break;
                        }
                    }
                }
            }

            // (D) Cat xe vao Garage (khi da mua)
            if (owned && p.garageCapacity > 0 && inVeh) {
                float dGar = DistSq(pos.x, pos.y, pos.z, p.garInPos.x, p.garInPos.y, p.garInPos.z);
                if (dGar < 225.0f) {
                    DrawSafeMarker(p.garInPos.x, p.garInPos.y, p.garInPos.z, 255, 200, 50, 155, 1.4f);
                    if (dGar < 12.25f) {
                        ShowHelp("Bam ~INPUT_CONTEXT~ de cat xe vao Garage");
                        if (CONTROLS::IS_CONTROL_JUST_PRESSED(0, INPUT_CONTEXT)) {
                            StoreCurrentVehicle(i);
                            break;
                        }
                    }
                }
            }

            // (E) Tu do goc theo nhan vat (5 can deu co)
            if (!inVeh && owned) {
                float dWard = DistSq(pos.x, pos.y, pos.z, p.wardrobePos.x, p.wardrobePos.y, p.wardrobePos.z);
                if (dWard < 100.0f) {
                    DrawSafeMarker(p.wardrobePos.x, p.wardrobePos.y, p.wardrobePos.z, 255, 220, 90, 155, 0.90f);
                    if (dWard < 3.6f) {
                        ShowHelp("Bam ~INPUT_CONTEXT~ de mo Tu do goc");
                        if (CONTROLS::IS_CONTROL_JUST_PRESSED(0, INPUT_CONTEXT)) {
                            g_SelectedIdx = i;
                            g_MenuCursor = 0;
                            g_MenuMode = MENU_WARDROBE;
                            PlaySoundUI("SELECT", "HUD_FRONTEND_DEFAULT_SOUNDSET");
                            break;
                        }
                    }
                }
            }

            // (F) Giuong ngu (4 can co giuong)
            if (!inVeh && owned && p.hasBed) {
                float dBed = DistSq(pos.x, pos.y, pos.z, p.bedPos.x, p.bedPos.y, p.bedPos.z);
                if (dBed < 64.0f) {
                    DrawSafeMarker(p.bedPos.x, p.bedPos.y, p.bedPos.z, 180, 140, 255, 140, 0.85f);
                    if (dBed < 3.6f) {
                        ShowHelp("Bam ~INPUT_CONTEXT~ de ngu / nghi ngoi (+6 gio)");
                        if (CONTROLS::IS_CONTROL_JUST_PRESSED(0, INPUT_CONTEXT)) {
                            SleepOnBed();
                            break;
                        }
                    }
                }
            }
        }

        // 3. 24 DIEM NGOI RIENG BIET (minDist, khong dinh ghe, co chill cam)
        if (!inVeh && !g_Chuong2Lifestyle.IsMenuOpen() && !g_Chuong2Lifestyle.IsSitting()) {
            const Chuong2::SeatSpot* seat = g_Chuong2Apts.FindClosestSeat(pos.x, pos.y, pos.z);
            if (seat) {
                char msg[96];
                std::snprintf(msg, sizeof(msg), "Bam ~INPUT_CONTEXT~ de ngoi: %s", seat->label);
                ShowHelp(msg);
                if (CONTROLS::IS_CONTROL_JUST_PRESSED(0, INPUT_CONTEXT)) {
                    g_Chuong2Lifestyle.StartSeatSpot(
                        Chuong2::State(),
                        seat->x, seat->y, seat->z, seat->zOffset, seat->heading,
                        MapSeatType(seat->type)
                    );
                }
            }
        }
    }
}

extern "C" __attribute__((visibility("default")))
void DllMain(void* hInstance, unsigned int reason, void* reserved) {
    switch (reason) {
        case DLL_PROCESS_ATTACH:
            scriptRegister(hInstance, ScriptMain);
            break;
        case DLL_PROCESS_DETACH:
            g_Chuong2Streamer.Shutdown(Chuong2::State());
            g_Chuong2Lifestyle.Shutdown(Chuong2::State());
            ClearGarageCars();
            ReleaseActiveInterior();
            scriptUnregister(hInstance);
            break;
    }
}
