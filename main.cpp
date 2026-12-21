#include "inc/main.h"
#include "inc/natives.h"
#include "inc/types.h"
#include "inc/enums.h"
#include "HouseMaps.h"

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
// CẤU HÌNH ĐIỀU KHIỂN (TƯƠNG THÍCH CẢM ỨNG IPHONE & PC)
// ============================================================================
#define INPUT_CONTEXT 51    // E / D-Pad Phải (Tương tác cửa nhà, gara, giường, tủ, bếp)
#define INPUT_UP      172   // D-Pad Lên
#define INPUT_DOWN    173   // D-Pad Xuống
#define INPUT_SELECT  176   // A / Xác nhận
#define INPUT_CANCEL  177   // B / Quay lại / Đóng menu

// Bật = 1 để dùng icon nhà gốc (40) đổi màu cho chắc chắn không bị lỗi ô vuông trên iOS
#define USE_SAFE_BLIP_ICON 1

static const int   kMaxHouses       = 4;
static const int   kMaxCarsPerHouse = 2;    // Gara ngoài trời nhẹ: tối đa 2 xe/nhà
static const int   kMaxSpawnedObjs  = 600;  // Đủ chứa Beach Apartment (528 props)
static const float kRentRate        = 0.025f; // 2.5% giá trị nhà mỗi ngày game

// ============================================================================
// CẤU TRÚC DỮ LIỆU
// ============================================================================
enum HouseMapType {
    MAP_VON_CRASTENBURG_BLUE = 0, // Penthouse cao cấp (116 props, 0 MP IPL)
    MAP_LOFT_APARTMENT       = 1, // Căn hộ tầm trung (460 props, 4 MP IPL)
    MAP_BEACH_APARTMENT      = 2, // Nhà biển (528 props sau lọc, 0 MP IPL)
    MAP_NATIVE_SANDY         = 3, // Nhà gỗ gốc v2 Sandy Shores (0 XML props)
};

struct Vec3f {
    float x, y, z;
};

struct SavedCar {
    bool  used;
    Hash  model;
    int   primaryColor;
    int   secondaryColor;
    char  plate[16];
};

struct HouseInfo {
    const char*  name;
    int          price;
    HouseMapType mapType;

    // Tọa độ bên ngoài
    Vec3f doorPos;       // Cửa vào / mở menu quản lý
    float doorHeading;
    Vec3f garagePos;     // Điểm gara ngoài trời (sân/lề đường ngay cạnh nhà)
    float garageHeading;

    // Tọa độ BÊN TRONG nhà (dễ dàng tự sửa 3 điểm giường/tủ/bếp nếu thấy lệch)
    Vec3f exitPos;       // Điểm xuất hiện khi vào nhà & vòng sáng cửa ra
    float exitHeading;
    Vec3f bedPos;        // Giường ngủ (hồi máu + tua tới sáng)
    Vec3f wardrobePos;   // Tủ đồ (đổi nhanh trang phục)
    Vec3f kitchenPos;    // Bếp / tủ lạnh (uống nước hồi máu)

    // Trạng thái sở hữu & lưu file
    int      ownerChar;  // -1 = chưa mua, 0 = Michael, 1 = Franklin, 2 = Trevor
    bool     isRenting;  // true = Đang cho thuê, false = Để ở
    Blip     blip;
    SavedCar cars[kMaxCarsPerHouse];
};

// ============================================================================
// DANH SÁCH 4 CĂN NHÀ ĐÃ PHÂN BỔ MAP XML
// MẸO CHỈNH TỌA ĐỘ: Nếu vào game thấy lệch, bạn chỉ cần sửa 3 cụm
// bedPos, wardrobePos, kitchenPos ở từng dòng bên dưới rồi build lại.
// ============================================================================
static HouseInfo g_Houses[kMaxHouses] = {
    {
        "Penthouse Von Crastenburg", 500000, MAP_VON_CRASTENBURG_BLUE,
        { -879.76f, -2175.45f,   9.60f }, 320.0f,  // doorPos (cửa dưới đất)
        { -885.50f, -2179.00f,   8.60f }, 320.0f,  // garagePos (lề đường cạnh cửa)
        { -866.63f, -2117.06f,  82.26f },  45.0f,  // exitPos (tầng cao view xanh)
        { -866.44f, -2111.31f,  82.24f },          // bedPos
        { -869.49f, -2116.91f,  82.26f },          // wardrobePos
        { -864.22f, -2121.81f,  82.20f },          // kitchenPos
        -1, false, 0, {}
    },
    {
        "Loft Apartment", 220000, MAP_LOFT_APARTMENT,
        {  707.09f,  -681.62f,  26.47f }, 180.0f,  // doorPos
        {  702.00f,  -678.50f,  26.50f }, 180.0f,  // garagePos
        {  710.28f,  -693.89f,  31.98f },   0.0f,  // exitPos
        {  703.14f,  -696.25f,  31.97f },          // bedPos
        {  706.50f,  -695.00f,  31.98f },          // wardrobePos
        {  714.07f,  -692.61f,  31.95f },          // kitchenPos
        -1, false, 0, {}
    },
    {
        "Beach Apartment", 320000, MAP_BEACH_APARTMENT,
        { -1394.53f, -992.40f,  19.07f }, 127.0f,  // doorPos
        { -1384.81f, -975.75f,   8.86f }, 127.0f,  // garagePos (mặt đường dưới nhà)
        { -1397.15f, -1001.40f, 24.70f }, 127.0f,  // exitPos
        { -1399.49f, -1016.45f, 24.70f },          // bedPos
        { -1401.52f, -1013.55f, 24.84f },          // wardrobePos
        { -1394.84f, -1002.31f, 24.72f },          // kitchenPos
        -1, false, 0, {}
    },
    {
        "Sandy Shores Cabin", 95000, MAP_NATIVE_SANDY,
        { 1972.76f,  3816.10f,  33.43f }, 300.0f,  // doorPos
        { 1982.50f,  3819.50f,  32.39f }, 300.0f,  // garagePos (sân cạnh nhà gỗ)
        { 1972.60f,  3818.60f,  33.43f },  30.0f,  // exitPos
        { 1975.60f,  3819.80f,  33.43f },          // bedPos
        { 1973.80f,  3821.10f,  33.43f },          // wardrobePos
        { 1970.40f,  3818.20f,  33.43f },          // kitchenPos
        -1, false, 0, {}
    },
};

// Trạng thái runtime
enum ActiveMenu {
    MENU_NONE   = 0,
    MENU_HOUSE  = 1,
    MENU_GARAGE = 2,
};

static ActiveMenu g_ActiveMenu      = MENU_NONE;
static int        g_SelectedHouse   = -1;
static int        g_MenuCursor      = 0;
static bool       g_InInterior      = false;
static int        g_InsideHouseIdx  = -1;
static int        g_LastRentDay     = -1;
static int        g_OutfitIdx       = 0;
static bool       g_LoftIplsLoaded  = false;
static DWORD      g_LastRentTick    = 0; // Dự phòng 48 phút chơi thực tế

static Object     g_SpawnedObjs[kMaxSpawnedObjs] = {};
static int        g_SpawnedObjCount = 0;

// ============================================================================
// HÀM TIỆN ÍCH CƠ BẢN
// ============================================================================
static float DistSq(float x1, float y1, float z1, float x2, float y2, float z2) {
    float dx = x1 - x2, dy = y1 - y2, dz = z1 - z2;
    return dx * dx + dy * dy + dz * dz;
}

static void SanitizeField(char* s) {
    for (; *s; ++s) {
        if (*s == ',' || *s == '\n' || *s == '\r' || *s == ';') *s = ' ';
    }
}

static void ShowNotification(const char* msg) {
    UI::_SET_NOTIFICATION_TEXT_ENTRY((char*)"STRING");
    UI::ADD_TEXT_COMPONENT_SUBSTRING_PLAYER_NAME((char*)msg);
    UI::_DRAW_NOTIFICATION(FALSE, TRUE);
}

static void ShowHelp(const char* msg) {
    UI::BEGIN_TEXT_COMMAND_DISPLAY_HELP((char*)"STRING");
    UI::ADD_TEXT_COMPONENT_SUBSTRING_PLAYER_NAME((char*)msg);
    UI::END_TEXT_COMMAND_DISPLAY_HELP(0, FALSE, TRUE, -1);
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
    UI::BEGIN_TEXT_COMMAND_DISPLAY_TEXT((char*)"STRING");
    UI::ADD_TEXT_COMPONENT_SUBSTRING_PLAYER_NAME((char*)text);
    UI::END_TEXT_COMMAND_DISPLAY_TEXT(x, y);
}

static void DrawSafeMarker(float x, float y, float z, int r, int g, int b, int a, float radius = 1.15f) {
    GRAPHICS::DRAW_MARKER(
        1, x, y, z - 0.96f,
        0.0f, 0.0f, 0.0f,
        0.0f, 0.0f, 0.0f,
        radius, radius, 0.45f,
        r, g, b, a,
        FALSE, FALSE, 2, FALSE, NULL, NULL, FALSE
    );
}

static void CloseMenu() {
    g_ActiveMenu = MENU_NONE;
    g_MenuCursor = 0;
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

// Ẩn toàn bộ vòng tròn, nút bấm & menu khi làm nhiệm vụ hoặc xem cắt cảnh
static bool CanInteract() {
    if (UI::IS_PAUSE_MENU_ACTIVE()) return false;
    if (CAM::IS_SCREEN_FADED_OUT()) return false;
    if (GAMEPLAY::GET_MISSION_FLAG()) return false;
    if (CUTSCENE::IS_CUTSCENE_ACTIVE() || CUTSCENE::IS_CUTSCENE_PLAYING()) return false;
    return true;
}

// ============================================================================
// LƯU / TẢI DỮ LIỆU RA FILE TEXT (AN TOÀN TRÊN IPHONE & DỄ XEM)
// ============================================================================
static FILE* OpenSaveFile(const char* mode) {
    const char* home = std::getenv("HOME");
    if (home && home[0] != '\0') {
        char docPath[512];
        std::snprintf(docPath, sizeof(docPath), "%s/Documents/HouseModV3_Save.txt", home);
        FILE* f = std::fopen(docPath, mode);
        if (f) return f;
    }
    FILE* f = std::fopen("scripts/HouseModV3_Save.txt", mode);
    if (f) return f;
    return std::fopen("HouseModV3_Save.txt", mode);
}

static void SaveHouseData() {
    FILE* f = OpenSaveFile("w");
    if (!f) return;

    std::fprintf(f, "HOUSEMOD_V3 %d\n", kMaxHouses);
    for (int i = 0; i < kMaxHouses; ++i) {
        HouseInfo& h = g_Houses[i];
        std::fprintf(f, "H,%d,%d,%d\n", i, h.ownerChar, h.isRenting ? 1 : 0);
        for (int s = 0; s < kMaxCarsPerHouse; ++s) {
            SavedCar& c = h.cars[s];
            if (c.used) {
                char safePlate[16];
                std::strncpy(safePlate, c.plate, sizeof(safePlate) - 1);
                safePlate[sizeof(safePlate) - 1] = '\0';
                SanitizeField(safePlate);
                std::fprintf(f, "C,%d,%d,%u,%d,%d,%s\n",
                             i, s, (unsigned int)c.model, c.primaryColor, c.secondaryColor,
                             safePlate[0] ? safePlate : "NONE");
            }
        }
    }
    std::fclose(f);
}

static void LoadHouseData() {
    FILE* f = OpenSaveFile("r");
    if (!f) return;

    char line[256];
    while (std::fgets(line, sizeof(line), f)) {
        if (line[0] == 'H' && line[1] == ',') {
            int idx = -1, owner = -1, renting = 0;
            if (std::sscanf(line, "H,%d,%d,%d", &idx, &owner, &renting) == 3) {
                if (idx >= 0 && idx < kMaxHouses) {
                    g_Houses[idx].ownerChar = owner;
                    g_Houses[idx].isRenting = (renting != 0);
                }
            }
        } else if (line[0] == 'C' && line[1] == ',') {
            int idx = -1, slot = -1, c1 = 0, c2 = 0;
            unsigned int model = 0;
            char plate[16] = {};
            if (std::sscanf(line, "C,%d,%d,%u,%d,%d,%15[^\n\r]", &idx, &slot, &model, &c1, &c2, plate) >= 5) {
                if (idx >= 0 && idx < kMaxHouses && slot >= 0 && slot < kMaxCarsPerHouse && model != 0) {
                    SavedCar& sc = g_Houses[idx].cars[slot];
                    sc.used = true;
                    sc.model = (Hash)model;
                    sc.primaryColor = c1;
                    sc.secondaryColor = c2;
                    if (std::strcmp(plate, "NONE") == 0) sc.plate[0] = '\0';
                    else {
                        std::strncpy(sc.plate, plate, sizeof(sc.plate) - 1);
                        sc.plate[sizeof(sc.plate) - 1] = '\0';
                    }
                }
            }
        }
    }
    std::fclose(f);
}

// ============================================================================
// BLIP BẢN ĐỒ (ICON NHÀ CHƯA MUA / ĐÃ MUA / ĐANG CHO THUÊ)
// ============================================================================
static void RefreshBlips() {
    int myChar = GetCurrentCharIndex();
    for (int i = 0; i < kMaxHouses; ++i) {
        HouseInfo& h = g_Houses[i];
        if (h.blip && UI::DOES_BLIP_EXIST(h.blip)) {
            UI::REMOVE_BLIP(&h.blip);
        }
        h.blip = UI::ADD_BLIP_FOR_COORD(h.doorPos.x, h.doorPos.y, h.doorPos.z);

        bool ownedByMe = (h.ownerChar == myChar);
        bool ownedByOther = (h.ownerChar != -1 && h.ownerChar != myChar);

#if USE_SAFE_BLIP_ICON
        UI::SET_BLIP_SPRITE(h.blip, 40);
#else
        UI::SET_BLIP_SPRITE(h.blip, ownedByMe ? 40 : 350);
#endif
        UI::SET_BLIP_SCALE(h.blip, 0.80f);
        UI::SET_BLIP_AS_SHORT_RANGE(h.blip, TRUE);

        if (ownedByMe) {
            UI::SET_BLIP_COLOUR(h.blip, h.isRenting ? 5 : 2); // Vàng: cho thuê, Xanh lá: đang ở
        } else if (ownedByOther) {
            UI::SET_BLIP_COLOUR(h.blip, 1); // Đỏ: của nhân vật khác
        } else {
            UI::SET_BLIP_COLOUR(h.blip, 3); // Xanh dương: chưa mua
        }

        UI::BEGIN_TEXT_COMMAND_SET_BLIP_NAME((char*)"STRING");
        UI::ADD_TEXT_COMPONENT_SUBSTRING_PLAYER_NAME((char*)h.name);
        UI::END_TEXT_COMMAND_SET_BLIP_NAME(h.blip);
    }
}

// ============================================================================
// QUẢN LÝ NỘI THẤT XML (LAZY LOAD, XÓA SẠCH KHI RA, CHỐNG TÉ XUYÊN SÀN)
// ============================================================================
static void LoadLoftIpls() {
    if (g_LoftIplsLoaded) return;
    for (int i = 0; i < kLoftApartmentIplCount; ++i) {
        STREAMING::REQUEST_IPL((char*)kLoftApartmentIpls[i]);
    }
    g_LoftIplsLoaded = true;
}

static void UnloadLoftIpls() {
    if (!g_LoftIplsLoaded) return;
    for (int i = 0; i < kLoftApartmentIplCount; ++i) {
        STREAMING::REMOVE_IPL((char*)kLoftApartmentIpls[i]);
    }
    g_LoftIplsLoaded = false;
}

static void ReleaseInterior() {
    for (int i =
