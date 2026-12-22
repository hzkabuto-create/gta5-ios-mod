#include "inc/main.h"
#include "inc/natives.h"
#include "inc/types.h"
#include "inc/enums.h"

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <cmath>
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
// CẤU HÌNH ĐIỀU KHIỂN CHUẨN CẢM ỨNG IPHONE (GTA V Control IDs)
// ============================================================================
#define INPUT_CONTEXT 51    // E / D-Pad Phải (Tương tác cửa, tủ đồ, garage)
#define INPUT_UP      172   // D-Pad Lên
#define INPUT_DOWN    173   // D-Pad Xuống
#define INPUT_SELECT  176   // A / Xác nhận
#define INPUT_CANCEL  177   // B / Quay lại / Đóng menu

// Bật = 1 để dùng icon nhà gốc (40) đổi màu tránh lỗi ô vuông trên iOS
#define USE_SAFE_BLIP_ICON 1

static const int kMaxProperties     = 5;
static const int kMaxCarsPerGarage  = 10; // 10 xe (Tower) hoặc 6 xe (Stilt House)
static const int kNumPenthouseStyles = 8;

// Banner gốc của game (Dynasty 8)
static char kDynastyBannerDict[] = "shopui_title_dynasty8";
static char kDynastyBannerTex[]  = "shopui_title_dynasty8";

// 8 phong cách nội thất IPL của Eclipse Towers Penthouse Suite 3 (trích từ Helper.cs)
static const char* const kPenthouseIpls[kNumPenthouseStyles] = {
    "apa_v_mp_h_01_c", // Modern
    "apa_v_mp_h_02_c", // Moody
    "apa_v_mp_h_03_c", // Vibrant
    "apa_v_mp_h_04_c", // Sharp
    "apa_v_mp_h_05_c", // Monochrome
    "apa_v_mp_h_06_c", // Seductive
    "apa_v_mp_h_07_c", // Regal
    "apa_v_mp_h_08_c", // Aqua
};
static const char* const kPenthouseStyleNames[kNumPenthouseStyles] = {
    "Modern", "Moody", "Vibrant", "Sharp",
    "Monochrome", "Seductive", "Regal", "Aqua"
};

// ============================================================================
// TỌA ĐỘ GARAGE GỐC TRÍCH TỪ SPA II (TenCarGarage.cs & SixCarGarage.cs)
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
// CẤU TRÚC BẤT ĐỘNG SẢN & XE
// ============================================================================
struct SavedCar {
    bool used;
    Hash model;
    int  primaryColor;
    int  secondaryColor;
    char plate[16];
};

struct Property {
    int         id;             // ID gốc trong SPA II
    const char* name;
    int         price;
    int         garageCapacity; // 10 hoặc 6
    bool        supportsIpl;    // true cho Eclipse Towers PH Suite 3

    // Tọa độ bên ngoài (BuildingList.cs)
    Vec3f buildInPos;  float buildInH;
    Vec3f buildOutPos; float buildOutH;
    Vec3f garInPos;
    Vec3f garOutPos;   float garOutH;

    // Tọa độ bên trong căn hộ (BuildingList.cs)
    Vec3f aptInPos;    // Điểm xuất hiện khi vào nhà
    Vec3f aptDoorPos;  // Cửa ra bên trong
    Vec3f wardrobePos; float wardrobeH;

    // Dữ liệu lưu trữ
    int      ownerChar;   // -1 = chưa mua, 0 = Michael, 1 = Franklin, 2 = Trevor
    int      styleIdx;    // 0..7 (dành cho Eclipse PH Suite 3)
    Blip     blip;
    SavedCar cars[kMaxCarsPerGarage];
};

static Property g_Props[kMaxProperties] = {
    {
        81, "Eclipse Towers PH Suite 3", 1100000, 10, true,
        { -778.813f,  312.663f,  84.698f },  12.4f,
        { -777.369f,  310.210f,  84.698f }, 185.7f,
        { -796.119f,  308.407f,  84.966f },
        { -796.265f,  302.510f,  85.154f }, 179.5f,
        { -781.560f,  320.620f, 186.949f },
        { -781.684f,  314.919f, 186.914f },
        { -796.890f,  328.286f, 189.705f },   1.6f,
        -1, 0, 0, {}
    },
    {
        83, "3655 Wild Oats Drive", 800000, 6, false,
        { -176.128f,  501.820f, 136.420f }, 181.9f,
        { -177.775f,  504.334f, 135.864f },  18.0f,
        { -189.307f,  502.660f, 133.909f },
        { -187.563f,  502.250f, 134.130f }, 332.1f,
        { -173.286f,  495.018f, 137.667f },
        { -175.311f,  500.590f, 136.654f },
        { -167.389f,  487.811f, 132.844f }, 191.5f,
        -1, 0, 0, {}
    },
    {
        38, "4 Integrity Way Apt 30", 476000, 10, false,
        {  -48.775f, -589.661f,  36.953f }, 154.7f,
        {  -51.944f, -586.449f,  35.619f },  69.1f,
        {  -31.382f, -622.336f,  35.192f },
        {  -24.074f, -624.983f,  35.091f }, 251.6f,
        {  -21.097f, -580.488f,  90.115f },
        {  -15.535f, -582.835f,  89.115f },
        {  -37.885f, -583.831f,  82.923f }, 256.1f,
        -1, 0, 0, {}
    },
    {
        70, "Tinsel Towers Apt 42", 984000, 10, false,
        { -614.350f,   36.951f,  42.570f }, 267.8f,
        { -615.476f,   34.851f,  42.533f }, 177.5f,
        { -634.395f,   56.086f,  43.713f },
        { -641.866f,   57.050f,  43.413f },  84.9f,
        { -614.032f,   58.944f,  98.236f },
        { -607.331f,   58.780f,  97.200f },
        { -594.663f,   55.686f,  95.998f }, 175.7f,
        -1, 0, 0, {}
    },
    {
        5, "3 Alta St Apt 10", 217000, 10, false,
        { -259.806f, -969.440f,  30.220f },  70.9f,
        { -261.124f, -972.857f,  30.220f }, 203.1f,
        { -279.759f, -995.955f,  24.531f },
        { -271.563f, -999.223f,  26.022f }, 249.7f,
        { -262.972f, -965.515f,  76.231f },
        { -264.744f, -969.711f,  76.231f },
        { -265.474f, -947.671f,  70.039f }, 160.7f,
        -1, 0, 0, {}
    },
};

// Trạng thái runtime
enum MenuMode {
    MENU_NONE = 0,
    MENU_PROPERTY = 1,
    MENU_STYLE = 2,
    MENU_GARAGE_MGMT = 3,
};

static MenuMode g_MenuMode          = MENU_NONE;
static int      g_SelectedIdx       = -1;
static int      g_MenuCursor        = 0;
static bool     g_InApartment       = false;
static bool     g_InGarage          = false;
static int      g_CurrentPropIdx    = -1;
static int      g_PinnedInteriorId  = 0;
static int      g_ActiveIplIdx      = -1;
static int      g_OutfitIdx         = 0;
static bool     g_BannerRequested   = false;
static Vehicle  g_SpawnedCars[kMaxCarsPerGarage] = {};
// ============================================================================
// [CHUONG 2 - PHASE 0] BO KHUNG LOI (CORE STATE / SAVE / STREAMER)
// ============================================================================
static std::string ResolveChuong2SavePath() {
    const char* home = std::getenv("HOME");
    if (home && home[0] != '\0') {
        char p[512];
        std::snprintf(p, sizeof(p), "%s/Documents/%s", home, Chuong2::kSaveFileName);
        return std::string(p);
    }
    return std::string(Chuong2::kSaveFileName);
}

static Chuong2::SaveSystem   g_Chuong2Save;
static Chuong2::ZoneStreamer g_Chuong2Streamer;
static Chuong2::ApartmentManager g_Chuong2Apts;
static Chuong2::LifestyleSystem  g_Chuong2Lifestyle;
// ============================================================================
// HÀM TIỆN ÍCH (CHUẨN NATIVES.H IOS)
// ============================================================================
static float DistSq(float x1, float y1, float z1, float x2, float y2, float z2) {
    float dx = x1 - x2, dy = y1 - y2, dz = z1 - z2;
    return dx * dx + dy * dy + dz * dz;
}

static void SanitizePlate(char* s) {
    for (; *s; ++s) {
        if (*s == ',' || *s == '\n' || *s == '\r' || *s == ';') *s = ' ';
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
    // justify: 0 = center, 1 = left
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

// ============================================================================
// LƯU / TẢI FILE SAVE CỤC BỘ TRÊN IOS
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
    std::fprintf(f, "SPAII_IOS_V1 %d\n", kMaxProperties);
    for (int i = 0; i < kMaxProperties; ++i) {
        Property& p = g_Props[i];
        std::fprintf(f, "P,%d,%d,%d\n", i, p.ownerChar, p.styleIdx);
        for (int s = 0; s < p.garageCapacity; ++s) {
            if (p.cars[s].used) {
                char plate[16];
                std::strncpy(plate, p.cars[s].plate, 15);
                plate[15] = '\0';
                SanitizePlate(plate);
                std::fprintf(f, "V,%d,%d,%u,%d,%d,%s\n",
                             i, s, (unsigned int)p.cars[s].model,
                             p.cars[s].primaryColor, p.cars[s].secondaryColor,
                             plate[0] ? plate : "NONE");
            }
        }
    }
    std::fclose(f);
}

static void LoadData() {
    FILE* f = OpenSaveFile("r");
    if (!f) return;
    char line[256];
    while (std::fgets(line, sizeof(line), f)) {
        if (line[0] == 'P' && line[1] == ',') {
            int i = -1, owner = -1, style = 0;
            if (std::sscanf(line, "P,%d,%d,%d", &i, &owner, &style) == 3 &&
                i >= 0 && i < kMaxProperties) {
                g_Props[i].ownerChar = owner;
                if (style >= 0 && style < kNumPenthouseStyles) g_Props[i].styleIdx = style;
            }
        } else if (line[0] == 'V' && line[1] == ',') {
            int i = -1, s = -1, c1 = 0, c2 = 0;
            unsigned int model = 0;
            char plate[16] = {};
            if (std::sscanf(line, "V,%d,%d,%u,%d,%d,%15[^\n\r]", &i, &s, &model, &c1, &c2, plate) >= 5 &&
                i >= 0 && i < kMaxProperties && s >= 0 && s < g_Props[i].garageCapacity && model != 0) {
                SavedCar& sc = g_Props[i].cars[s];
                sc.used = true;
                sc.model = (Hash)model;
                sc.primaryColor = c1;
                sc.secondaryColor = c2;
                if (std::strcmp(plate, "NONE") == 0) sc.plate[0] = '\0';
                else {
                    std::strncpy(sc.plate, plate, 15);
                    sc.plate[15] = '\0';
                }
            }
        }
    }
    std::fclose(f);
}

// ============================================================================
// BLIP BẢN ĐỒ
// ============================================================================
static void RefreshBlips() {
    int myChar = GetCurrentCharIndex();
    for (int i = 0; i < kMaxProperties; ++i) {
        Property& p = g_Props[i];
        if (p.blip && UI::DOES_BLIP_EXIST(p.blip)) {
            UI::REMOVE_BLIP(&p.blip);
        }
        p.blip = UI::ADD_BLIP_FOR_COORD(p.buildInPos.x, p.buildInPos.y, p.buildInPos.z);
#if USE_SAFE_BLIP_ICON
        UI::SET_BLIP_SPRITE(p.blip, 40);
#else
        UI::SET_BLIP_SPRITE(p.blip, p.ownerChar == myChar ? 40 : 350);
#endif
        UI::SET_BLIP_SCALE(p.blip, 0.80f);
        UI::SET_BLIP_AS_SHORT_RANGE(p.blip, TRUE);
        if (p.ownerChar == myChar)        UI::SET_BLIP_COLOUR(p.blip, 2); // Xanh lá: của mình
        else if (p.ownerChar != -1)       UI::SET_BLIP_COLOUR(p.blip, 1); // Đỏ: nhân vật khác
        else                              UI::SET_BLIP_COLOUR(p.blip, 3); // Xanh dương: đang bán

        UI::BEGIN_TEXT_COMMAND_SET_BLIP_NAME((char*)"STRING");
        UI::_ADD_TEXT_COMPONENT_STRING((char*)p.name);
        UI::END_TEXT_COMMAND_SET_BLIP_NAME(p.blip);
    }
}

// ============================================================================
// QUẢN LÝ RAM & IPL NGHIÊM NGẶT CHO IPHONE (4 GB RAM)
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
// VÀO / RA CĂN HỘ & ĐỔI PHONG CÁCH IPL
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
    CAM::DO_SCREEN_FADE_OUT(250);
    scriptWait(280);

    ENTITY::FREEZE_ENTITY_POSITION(ped, TRUE);
    STREAMING::REQUEST_COLLISION_AT_COORD(p.buildOutPos.x, p.buildOutPos.y, p.buildOutPos.z);
    ENTITY::SET_ENTITY_COORDS_NO_OFFSET(ped, p.buildOutPos.x, p.buildOutPos.y, p.buildOutPos.z + 0.3f, FALSE, FALSE, FALSE);
    ENTITY::SET_ENTITY_HEADING(ped, p.buildOutH);

    ReleaseActiveInterior(); // Xóa IPL & bỏ pin RAM ngay khi rời nhà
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
    if (p.styleIdx == newStyleIdx && g_ActiveIplIdx == newStyleIdx) return;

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
    std::snprintf(msg, sizeof(msg), "~b~Da doi phong cach: %s", kPenthouseStyleNames[newStyleIdx]);
    ShowNotification(msg);
}

// ============================================================================
// GARAGE 10 XE / 6 XE (GỐC SPA II, GIẢI PHÓNG ENTITY KHI RA)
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
        VEHICLE::SET_VEHICLE_ON_GROUND_PROPERLY(v);
        VEHICLE::SET_VEHICLE_COLOURS(v, sc.primaryColor, sc.secondaryColor);
        if (sc.plate[0] != '\0') VEHICLE::SET_VEHICLE_NUMBER_PLATE_TEXT(v, (char*)sc.plate);
        ENTITY::SET_ENTITY_AS_MISSION_ENTITY(v, TRUE, TRUE);
    }
    STREAMING::SET_MODEL_AS_NO_LONGER_NEEDED(sc.model);
    return v;
}

static void EnterGarage(int idx) {
    if (idx < 0 || idx >= kMaxProperties) return;
    Property& p = g_Props[idx];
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
// MENU PHONG CÁCH DYNASTY 8 (VẼ TAY, KHÔNG DÙNG INMNativeUI)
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
    if (g_MenuMode == MENU_NONE || g_SelectedIdx < 0 || g_SelectedIdx >= kMaxProperties) return;
    Property& p = g_Props[g_SelectedIdx];
    int myChar = GetCurrentCharIndex();
    bool owned = (p.ownerChar == myChar);

    const float bx = 0.50f, by = 0.16f, bw = 0.38f;
    const float rowStart = by + 0.118f;
    const float rowStep  = 0.036f;

    if (g_MenuMode == MENU_PROPERTY) {
        DrawDynastyBanner(bx, by, bw, p.name);
        if (!owned) {
            char buf[96];
            std::snprintf(buf, sizeof(buf), "Mua can ho ($%d)", p.price);
            DrawMenuRow(bx, rowStart + 0 * rowStep, bw, buf, g_MenuCursor == 0);
            DrawMenuRow(bx, rowStart + 1 * rowStep, bw, "Dong menu", g_MenuCursor == 1);

            if (CONTROLS::IS_CONTROL_JUST_PRESSED(0, INPUT_UP))   { g_MenuCursor = (g_MenuCursor + 1) % 2; PlaySoundUI("NAV_UP_DOWN", "HUD_FRONTEND_DEFAULT_SOUNDSET"); }
            if (CONTROLS::IS_CONTROL_JUST_PRESSED(0, INPUT_DOWN)) { g_MenuCursor = (g_MenuCursor + 1) % 2; PlaySoundUI("NAV_UP_DOWN", "HUD_FRONTEND_DEFAULT_SOUNDSET"); }
            if (CONTROLS::IS_CONTROL_JUST_PRESSED(0, INPUT_CANCEL)) CloseMenu();
            if (CONTROLS::IS_CONTROL_JUST_PRESSED(0, INPUT_SELECT)) {
                if (g_MenuCursor == 0) {
                    if (GetCharCash(myChar) >= p.price) {
                        AddCharCash(myChar, -p.price);
                        p.ownerChar = myChar;
                        SaveData();
                        RefreshBlips();
                        PlaySoundUI("PROPERTY_PURCHASE", "HUD_AWARDS");
                        ShowNotification("~g~Da mua thanh cong bat dong san!");
                    } else {
                        PlaySoundUI("ERROR", "HUD_FRONTEND_DEFAULT_SOUNDSET");
                        ShowNotification("~r~Khong du tien mua can ho nay!");
                    }
                }
                CloseMenu();
            }
        } else {
            int maxItems = p.supportsIpl ? 5 : 4;
            int r = 0;
            DrawMenuRow(bx, rowStart + (r++) * rowStep, bw, "Vao can ho", g_MenuCursor == 0);
            DrawMenuRow(bx, rowStart + (r++) * rowStep, bw, p.garageCapacity == 6 ? "Vao Garage 6 xe" : "Vao Garage 10 xe", g_MenuCursor == 1);
            if (p.supportsIpl) {
                char st[64];
                std::snprintf(st, sizeof(st), "Doi phong cach IPL (%s)", kPenthouseStyleNames[p.styleIdx]);
                DrawMenuRow(bx, rowStart + (r++) * rowStep, bw, st, g_MenuCursor == 2);
            }
            char sell[64];
            std::snprintf(sell, sizeof(sell), "Ban nha (+$%d)", p.price / 2);
            DrawMenuRow(bx, rowStart + (r++) * rowStep, bw, sell, g_MenuCursor == (p.supportsIpl ? 3 : 2));
            DrawMenuRow(bx, rowStart + (r++) * rowStep, bw, "Dong menu", g_MenuCursor == (maxItems - 1));

            if (CONTROLS::IS_CONTROL_JUST_PRESSED(0, INPUT_UP))   { g_MenuCursor = (g_MenuCursor - 1 + maxItems) % maxItems; PlaySoundUI("NAV_UP_DOWN", "HUD_FRONTEND_DEFAULT_SOUNDSET"); }
            if (CONTROLS::IS_CONTROL_JUST_PRESSED(0, INPUT_DOWN)) { g_MenuCursor = (g_MenuCursor + 1) % maxItems; PlaySoundUI("NAV_UP_DOWN", "HUD_FRONTEND_DEFAULT_SOUNDSET"); }
            if (CONTROLS::IS_CONTROL_JUST_PRESSED(0, INPUT_CANCEL)) CloseMenu();
            if (CONTROLS::IS_CONTROL_JUST_PRESSED(0, INPUT_SELECT)) {
                if (g_MenuCursor == 0) EnterApartment(g_SelectedIdx);
                else if (g_MenuCursor == 1) EnterGarage(g_SelectedIdx);
                else if (p.supportsIpl && g_MenuCursor == 2) { g_MenuMode = MENU_STYLE; g_MenuCursor = p.styleIdx; }
                else if (g_MenuCursor == (p.supportsIpl ? 3 : 2)) {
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
        DrawDynastyBanner(bx, by, bw, "Chon phong cach IPL");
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

// ============================================================================
// VÒNG LẶP CHÍNH
// ============================================================================
void ScriptMain() {
    LoadData();
    RefreshBlips();
    ShowNotification("~g~SPA II iOS (Dynasty 8) da san sang!");
// [CHUONG 2 - PHASE 0] Nap file save thong nhat GTAV_Chuong2_Save.ini
    g_Chuong2Save = Chuong2::SaveSystem(ResolveChuong2SavePath());
    g_Chuong2Save.Load(Chuong2::State());
    g_Chuong2Apts.RegisterZones(g_Chuong2Streamer);
    Chuong2::State().currentCharacter = static_cast<Chuong2::CharacterId>(GetCurrentCharIndex());
    int lastChar = GetCurrentCharIndex();
    DWORD lastSlowTick = 0;

    while (true) {
        scriptWait(0);

        if (!CanInteract()) {
            CloseMenu();
            continue;
        }

        DWORD now = GAMEPLAY::GET_GAME_TIMER();
        // [CHUONG 2 - PHASE 0] Tick streaming thua (300ms) & dong bo trang thai chung
        g_Chuong2Streamer.Tick(Chuong2::State());
        // [CHUONG 2 - PHASE 1] Diem tuong tac & menu Sinh hoat
        const int activeApt = g_Chuong2Apts.FindActiveApartmentIndex();
        if (activeApt >= 0 && g_MenuMode == MENU_NONE && !g_Chuong2Lifestyle.IsMenuOpen()) {
            const auto* apt = g_Chuong2Apts.Get(activeApt);
            if (apt) {
                Chuong2::UiInput::DrawMarkerDot(apt->chillSpot.x, apt->chillSpot.y, apt->chillSpot.z, 80, 180, 255, 140);
                if (Chuong2::UiInput::IsPlayerNear(apt->chillSpot.x, apt->chillSpot.y, apt->chillSpot.z, 2.2f)) {
                    ShowHelp("~INPUT_CONTEXT~ Mo menu Sinh hoat (ngoi / ca phe / whisky / can sa)");
                    if (CONTROLS::IS_CONTROL_JUST_PRESSED(0, INPUT_CONTEXT)) {
                        g_Chuong2Lifestyle.ToggleMenu(Chuong2::State());
                    }
                }
            }
        }
        g_Chuong2Lifestyle.Tick(Chuong2::State(), g_Chuong2Save);
        Chuong2::State().menuOpen = (g_MenuMode != MENU_NONE) || g_Chuong2Lifestyle.IsMenuOpen();
        Chuong2::State().inputLocked = (g_MenuMode != MENU_NONE);
        if (now - lastSlowTick >= 1000) {
            lastSlowTick = now;
            int curChar = GetCurrentCharIndex();
            if (curChar != lastChar) {
                lastChar = curChar;
                Chuong2::State().currentCharacter = static_cast<Chuong2::CharacterId>(curChar);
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

        // 1. BÊN TRONG CĂN HỘ
        if (g_InApartment && g_CurrentPropIdx >= 0) {
            Property& p = g_Props[g_CurrentPropIdx];

            DrawSafeMarker(p.aptDoorPos.x, p.aptDoorPos.y, p.aptDoorPos.z, 70, 180, 255, 165);
            if (DistSq(pos.x, pos.y, pos.z, p.aptDoorPos.x, p.aptDoorPos.y, p.aptDoorPos.z) < 4.5f) {
                ShowHelp("Bam ~INPUT_CONTEXT~ de ra ngoai");
                if (CONTROLS::IS_CONTROL_JUST_PRESSED(0, INPUT_CONTEXT)) { ExitApartment(); continue; }
            }

            DrawSafeMarker(p.wardrobePos.x, p.wardrobePos.y, p.wardrobePos.z, 255, 220, 90, 155, 0.95f);
            if (DistSq(pos.x, pos.y, pos.z, p.wardrobePos.x, p.wardrobePos.y, p.wardrobePos.z) < 4.0f) {
                ShowHelp(p.supportsIpl ? "Bam ~INPUT_CONTEXT~ de thay do / doi phong cach" : "Bam ~INPUT_CONTEXT~ de thay trang phuc");
                if (CONTROLS::IS_CONTROL_JUST_PRESSED(0, INPUT_CONTEXT)) {
                    g_OutfitIdx = (g_OutfitIdx + 1) % 3;
                    if (g_OutfitIdx == 0) PED::SET_PED_DEFAULT_COMPONENT_VARIATION(ped);
                    else {
                        PED::SET_PED_COMPONENT_VARIATION(ped, 11, g_OutfitIdx, 0, 0);
                        PED::SET_PED_COMPONENT_VARIATION(ped, 4,  g_OutfitIdx, 0, 0);
                    }
                    PlaySoundUI("SELECT", "HUD_FRONTEND_DEFAULT_SOUNDSET");
                    ShowNotification("~b~Da thay trang phuc.");
                }
            }
            continue;
        }

        // 2. BÊN TRONG GARAGE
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

            if (PED::IS_PED_IN_ANY_VEHICLE(ped, FALSE)) {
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

        // 3. BÊN NGOÀI THẾ GIỚI
        bool inVeh = (PED::IS_PED_IN_ANY_VEHICLE(ped, FALSE) != FALSE);
        for (int i = 0; i < kMaxProperties; ++i) {
            Property& p = g_Props[i];

            float dDoor = DistSq(pos.x, pos.y, pos.z, p.buildInPos.x, p.buildInPos.y, p.buildInPos.z);
            if (dDoor < 225.0f) {
                DrawSafeMarker(p.buildInPos.x, p.buildInPos.y, p.buildInPos.z,
                               p.ownerChar == myChar ? 60 : 80,
                               p.ownerChar == myChar ? 220 : 165,
                               p.ownerChar == myChar ? 120 : 255, 155);
                if (dDoor < 5.0f && !inVeh) {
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

            if (p.ownerChar == myChar && inVeh) {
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
