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
// CẤU HÌNH PHÍM & NỘI THẤT CƠ BẢN (CHẠY ĐƯỢC TRÊN iOS + BÀN PHÍM F5)
// ============================================================================
#define VK_F5_KEY          0x74
#define VK_ENTER_KEY       0x0D
#define VK_ESC_KEY         0x1B
#define VK_BACK_KEY        0x08
#define VK_UP_KEY          0x26
#define VK_DOWN_KEY        0x28

#define INPUT_CONTEXT      51   // Nút [Dùng] trên iOS / E / D-Pad Phải
#define INPUT_SPRINT_A     21   // Nút [Chạy] (A) -> Chọn
#define INPUT_JUMP_X       22   // Nút [Nhảy] (X) -> Xuống
#define INPUT_ENTER_VEH_Y  23   // Nút [Lên xe] (Y) -> Lên
#define INPUT_MELEE_B      140  // Nút [Đấm] (B) -> Đóng / Quay lại
#define INPUT_CELL_UP      172  // D-Pad Lên (khi bật ĐT)
#define INPUT_CELL_DOWN    173  // D-Pad Xuống
#define INPUT_CELL_SELECT  176  // Chọn trên ĐT
#define INPUT_CELL_CANCEL  177  // Quay lại trên ĐT

// Nội thất căn hộ có sẵn trong GTA 5 bản gốc 2013 (không cần DLC)
static const float kAptSpawnX = 261.46f;
static const float kAptSpawnY = -998.82f;
static const float kAptSpawnZ = -99.01f;
static const float kAptSpawnH = 180.0f;
static const float kAptExitX  = 266.00f;
static const float kAptExitY  = -1007.40f;
static const float kAptExitZ  = -101.00f;

// ============================================================================
// DỮ LIỆU DANH SÁCH NHÀ MẪU (KÈM GIÁ & CHỦ SỞ HỮU TRƯỚC KHI MUA)
// ============================================================================
struct HouseInfo {
    const char* name;
    const char* area;
    const char* prevOwner;
    float x, y, z, heading;
    int price;
    int ownerChar;   // -1: Chưa mua | 0: Michael | 1: Franklin | 2: Trevor
    Blip blip;
};

static const int kNumHouses = 4;
static HouseInfo g_Houses[kNumHouses] = {
    { "Vinewood Hills Villa",   "Vinewood",       "Richard Sterling", -174.30f,  497.80f, 137.65f, 190.0f, 450000, -1, 0 },
    { "Eclipse View Apt",       "Vinewood",       "Marcus Vance",     -773.40f,  312.00f,  85.70f, 180.0f, 500000, -1, 0 },
    { "Vespucci Beach House",   "Vespucci Beach", "Elena Torres",    -1447.00f, -538.00f,  34.74f,  35.0f, 280000, -1, 0 },
    { "Sandy Shores Bungalow",  "Sandy Shores",   "Cletus Miller",    1972.60f, 3816.20f,  33.43f, 300.0f,  85000, -1, 0 }
};

// Trạng thái mod
static bool g_MenuOpen       = false;
static int  g_MenuCursor     = 0;
static int  g_ActiveHouseIdx = -1;
static bool g_InInterior     = false;
static int  g_InsideHouseIdx = -1;
static int  g_PinnedInterior = 0;

// Cờ phím từ keyboardHandler (dùng cho F5 / bàn phím ngoài)
static bool g_KeyF5    = false;
static bool g_KeyUp    = false;
static bool g_KeyDown  = false;
static bool g_KeyEnter = false;
static bool g_KeyBack  = false;

static void OnKeyboardMessage(DWORD key, WORD repeats, BYTE scanCode,
                              BOOL isExtended, BOOL isWithAlt,
                              BOOL wasDownBefore, BOOL isUpNow) {
    if (!isUpNow) return;
    if (key == VK_F5_KEY)                                  g_KeyF5    = true;
    else if (key == VK_UP_KEY)                             g_KeyUp    = true;
    else if (key == VK_DOWN_KEY)                           g_KeyDown  = true;
    else if (key == VK_ENTER_KEY)                          g_KeyEnter = true;
    else if (key == VK_ESC_KEY || key == VK_BACK_KEY)      g_KeyBack  = true;
}

static bool ConsumeKey(bool& flag) {
    if (flag) { flag = false; return true; }
    return false;
}

// ============================================================================
// HÀM TIỆN ÍCH AN TOÀN, TIỀN, NHÂN VẬT & THÔNG BÁO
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
    std::fprintf(f, "# HouseMod Save: house_index,owner (-1=Chua mua, 0=Michael, 1=Franklin, 2=Trevor)\n");
    for (int i = 0; i < kNumHouses; ++i) {
        std::fprintf(f, "%d,%d\n", i, g_Houses[i].ownerChar);
    }
    std::fclose(f);
}

static void LoadHousesFromFile() {
    FILE* f = std::fopen(GetSaveFilePath(), "r");
    if (!f) f = std::fopen("HouseMod_iOS.txt", "r");
    if (!f) return;
    char line[128];
    while (std::fgets(line, sizeof(line), f)) {
        if (line[0] == '#' || line[0] == '\n' || line[0] == '\r') continue;
        int idx = -1, owner = -1;
        if (std::sscanf(line, "%d,%d", &idx, &owner) == 2) {
            if (idx >= 0 && idx < kNumHouses && owner >= -1 && owner <= 2) {
                g_Houses[idx].ownerChar = owner;
            }
        }
    }
    std::fclose(f);
}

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
    int cur = GetCharCash(charIdx);
    int next = cur + delta;
    if (next < 0) next = 0;
    STATS::STAT_SET_INT(stat, next, TRUE);
}

static void ShowNotification(const char* msg) {
    UI::_SET_NOTIFICATION_TEXT_ENTRY((char*)"STRING");
    UI::_ADD_TEXT_COMPONENT_STRING((char*)msg);
    UI::_DRAW_NOTIFICATION(FALSE, TRUE);
}

// Gửi thông báo kiểu Email từ chủ cũ sang nhân vật khi mua thành công
static void ShowEmailContract(const char* fromOwner, const char* toChar,
                              const char* houseName, int price) {
    char subject[64];
    char body[256];
    std::snprintf(subject, sizeof(subject), "Hop dong: %s", houseName);
    std::snprintf(body, sizeof(body),
                  "Gui %s, toi da nhan du $%d tien thanh toan. Quyen so huu %s da duoc sang ten cho ban!",
                  toChar, price, houseName);
    UI::_SET_NOTIFICATION_TEXT_ENTRY((char*)"STRING");
    UI::_ADD_TEXT_COMPONENT_STRING(body);
    UI::_SET_NOTIFICATION_MESSAGE((char*)"CHAR_BANK_MAZE", (char*)"CHAR_BANK_MAZE",
                                  TRUE, 4, (char*)fromOwner, subject);
    UI::_DRAW_NOTIFICATION(FALSE, TRUE);
}

static void ShowHelp(const char* msg) {
    UI::_SET_TEXT_COMPONENT_FORMAT((char*)"STRING");
    UI::_ADD_TEXT_COMPONENT_STRING((char*)msg);
    UI::_DISPLAY_HELP_TEXT_FROM_STRING_LABEL(0, FALSE, FALSE, -1);
}

static void DrawText2D(const char* text, float x, float y, float scale,
                       int r, int g, int b, int a, bool center) {
    UI::SET_TEXT_FONT(0);
    UI::SET_TEXT_SCALE(0.0f, scale);
    UI::SET_TEXT_COLOUR(r, g, b, a);
    UI::SET_TEXT_CENTRE(center ? TRUE : FALSE);
    UI::SET_TEXT_DROPSHADOW(1, 0, 0, 0, 220);
    UI::SET_TEXT_OUTLINE();
    UI::_SET_TEXT_ENTRY((char*)"STRING");
    UI::_ADD_TEXT_COMPONENT_STRING((char*)text);
    UI::_DRAW_TEXT(x, y);
}

static bool IsMissionOrCutsceneActive() {
    if (GAMEPLAY::GET_MISSION_FLAG()) return true;
    if (CUTSCENE::IS_CUTSCENE_ACTIVE() || CUTSCENE::IS_CUTSCENE_PLAYING()) return true;
    if (STREAMING::IS_PLAYER_SWITCH_IN_PROGRESS()) return true;
    return false;
}

static float Dist3D(float ax, float ay, float az, float bx, float by, float bz) {
    float dx = ax - bx, dy = ay - by, dz = az - bz;
    return std::sqrt(dx * dx + dy * dy + dz * dz);
}

// ============================================================================
// BẢN ĐỒ (BLIP): TRẮNG = CHƯA MUA | MICHAEL = XANH LÁ | FRANKLIN = XANH DƯƠNG NHẠT | TREVOR = CAM
// ============================================================================
static void RefreshBlips() {
    for (int i = 0; i < kNumHouses; ++i) {
        HouseInfo& h = g_Houses[i];
        if (h.blip && UI::DOES_BLIP_EXIST(h.blip)) {
            UI::REMOVE_BLIP(&h.blip);
            h.blip = 0;
        }
        Blip b = UI::ADD_BLIP_FOR_COORD(h.x, h.y, h.z);
        UI::SET_BLIP_SPRITE(b, 40); // Icon ngôi nhà giống game gốc
        UI::SET_BLIP_SCALE(b, 0.85f);
        UI::SET_BLIP_AS_SHORT_RANGE(b, TRUE);

        int color = 0; // Trắng (chưa mua)
        if (h.ownerChar == 0)      color = 2;   // Michael -> Xanh lá
        else if (h.ownerChar == 1) color = 3;   // Franklin -> Xanh dương nhạt
        else if (h.ownerChar == 2) color = 17;  // Trevor -> Cam
        UI::SET_BLIP_COLOUR(b, color);

        UI::BEGIN_TEXT_COMMAND_SET_BLIP_NAME((char*)"STRING");
        UI::_ADD_TEXT_COMPONENT_STRING((char*)h.name);
        UI::END_TEXT_COMMAND_SET_BLIP_NAME(b);
        h.blip = b;
    }
}

// ============================================================================
// DỊCH CHUYỂN VÀO / RA NỘI THẤT CĂN HỘ
// ============================================================================
static void ReleaseInterior() {
    if (g_PinnedInterior != 0) {
        INTERIOR::UNPIN_INTERIOR(g_PinnedInterior);
        g_PinnedInterior = 0;
    }
}

static void EnterHouseInterior(int houseIdx) {
    if (houseIdx < 0 || houseIdx >= kNumHouses) return;
    CAM::DO_SCREEN_FADE_OUT(400);
    scriptWait(450);

    ReleaseInterior();
    int interiorId = INTERIOR::GET_INTERIOR_AT_COORDS(kAptSpawnX, kAptSpawnY, kAptSpawnZ);
    if (interiorId != 0) {
        INTERIOR::_0x2CA429C029CCF247(interiorId); // Pin interior trong bộ nhớ
        STREAMING::SET_INTERIOR_ACTIVE(interiorId, TRUE);
        INTERIOR::REFRESH_INTERIOR(interiorId);
        g_PinnedInterior = interiorId;
    }

    Ped ped = PLAYER::PLAYER_PED_ID();
    ENTITY::SET_ENTITY_COORDS_NO_OFFSET(ped, kAptSpawnX, kAptSpawnY, kAptSpawnZ, FALSE, FALSE, FALSE);
    ENTITY::SET_ENTITY_HEADING(ped, kAptSpawnH);
    g_InInterior = true;
    g_InsideHouseIdx = houseIdx;
    scriptWait(250);
    CAM::DO_SCREEN_FADE_IN(400);
}

static void ExitHouseInterior() {
    if (g_InsideHouseIdx < 0 || g_InsideHouseIdx >= kNumHouses) return;
    HouseInfo& h = g_Houses[g_InsideHouseIdx];
    CAM::DO_SCREEN_FADE_OUT(400);
    scriptWait(450);

    Ped ped = PLAYER::PLAYER_PED_ID();
    ENTITY::SET_ENTITY_COORDS_NO_OFFSET(ped, h.x, h.y, h.z, FALSE, FALSE, FALSE);
    ENTITY::SET_ENTITY_HEADING(ped, h.heading);
    ReleaseInterior();
    g_InInterior = false;
    g_InsideHouseIdx = -1;
    scriptWait(250);
    CAM::DO_SCREEN_FADE_IN(400);
}

// ============================================================================
// ĐIỀU KHIỂN MENU (KHÓA NÚT GAME KHI ĐANG MỞ MENU)
// ============================================================================
static void LockMenuControls() {
    CONTROLS::DISABLE_CONTROL_ACTION(0, INPUT_SPRINT_A, TRUE);
    CONTROLS::DISABLE_CONTROL_ACTION(0, INPUT_JUMP_X, TRUE);
    CONTROLS::DISABLE_CONTROL_ACTION(0, INPUT_ENTER_VEH_Y, TRUE);
    CONTROLS::DISABLE_CONTROL_ACTION(0, INPUT_MELEE_B, TRUE);
    CONTROLS::DISABLE_CONTROL_ACTION(0, 24, TRUE); // Bắn / đánh
    CONTROLS::DISABLE_CONTROL_ACTION(0, 25, TRUE); // Ngắm
}

static bool MenuUp() {
    return ConsumeKey(g_KeyUp)
        || CONTROLS::IS_DISABLED_CONTROL_JUST_PRESSED(0, INPUT_ENTER_VEH_Y)
        || CONTROLS::IS_CONTROL_JUST_PRESSED(0, INPUT_CELL_UP);
}
static bool MenuDown() {
    return ConsumeKey(g_KeyDown)
        || CONTROLS::IS_DISABLED_CONTROL_JUST_PRESSED(0, INPUT_JUMP_X)
        || CONTROLS::IS_CONTROL_JUST_PRESSED(0, INPUT_CELL_DOWN);
}
static bool MenuSelect() {
    return ConsumeKey(g_KeyEnter)
        || CONTROLS::IS_DISABLED_CONTROL_JUST_PRESSED(0, INPUT_SPRINT_A)
        || CONTROLS::IS_CONTROL_JUST_PRESSED(0, INPUT_CELL_SELECT);
}
static bool MenuBack() {
    return ConsumeKey(g_KeyBack)
        || CONTROLS::IS_DISABLED_CONTROL_JUST_PRESSED(0, INPUT_MELEE_B)
        || CONTROLS::IS_CONTROL_JUST_PRESSED(0, INPUT_CELL_CANCEL);
}

static void DrawMenuAndHandleInput() {
    if (g_ActiveHouseIdx < 0 || g_ActiveHouseIdx >= kNumHouses) {
        g_MenuOpen = false;
        return;
    }

    LockMenuControls();
    HouseInfo& h = g_Houses[g_ActiveHouseIdx];
    int myChar = GetCurrentCharIndex();
    bool isOwner = (myChar >= 0 && h.ownerChar == myChar);
    bool isOther = (h.ownerChar != -1 && h.ownerChar != myChar);
    int sellPrice = (h.price * 70) / 100;

    // Khung nền menu
    const float bx = 0.50f, by = 0.20f, bw = 0.46f, bh = 0.30f;
    GRAPHICS::DRAW_RECT(bx, by + bh * 0.5f, bw, bh, 15, 20, 28, 228);
    GRAPHICS::DRAW_RECT(bx, by + 0.024f, bw, 0.048f, 34, 118, 76, 240);
    DrawText2D(h.name, bx, by + 0.009f, 0.39f, 255, 255, 255, 255, true);

    char sub[128];
    if (h.ownerChar == -1) {
        std::snprintf(sub, sizeof(sub), "Khu: %s | Chu cu: %s | Gia: $%d", h.area, h.prevOwner, h.price);
    } else {
        std::snprintf(sub, sizeof(sub), "Khu: %s | Chu so huu: %s", h.area, GetCharName(h.ownerChar));
    }
    DrawText2D(sub, bx, by + 0.056f, 0.28f, 255, 230, 120, 255, true);

    // 4 lựa chọn cố định: Mua / Vào / Bán / Đóng
    char rowBuy[96], rowSell[96];
    std::snprintf(rowBuy,  sizeof(rowBuy),  "1. Mua Nha ($%d)", h.price);
    std::snprintf(rowSell, sizeof(rowSell), "3. Ban Lai Nha (+$%d - 70%%)", sellPrice);
    const char* rows[4] = { rowBuy, "2. Vao Nha (Noi That)", rowSell, "4. Dong Menu" };

    for (int i = 0; i < 4; ++i) {
        float ry = by + 0.098f + i * 0.038f;
        bool sel = (g_MenuCursor == i);
        if (sel) GRAPHICS::DRAW_RECT(bx, ry + 0.012f, bw - 0.03f, 0.033f, 50, 75, 98, 210);
        int cr = 230, cg = 230, cb = 230;
        if (sel) { cr = 120; cg = 255; cb = 165; }
        if (i == 3 && sel) { cr = 255; cg = 140; cb = 140; }
        DrawText2D(rows[i], bx, ry, 0.33f, cr, cg, cb, 255, true);
    }

    // Thanh hướng dẫn nút điều hướng ngay trong menu
    DrawText2D("Y: Len  |  X: Xuong  |  A: Chon  |  B / Esc: Dong",
               bx, by + bh - 0.030f, 0.27f, 200, 222, 245, 245, true);

    if (MenuUp())   g_MenuCursor = (g_MenuCursor + 3) % 4;
    if (MenuDown()) g_MenuCursor = (g_MenuCursor + 1) % 4;
    if (MenuBack()) { g_MenuOpen = false; return; }

    if (MenuSelect()) {
        if (g_MenuCursor == 0) { // Mua nhà
            if (myChar < 0) {
                ShowNotification("~r~Chi Michael, Franklin hoac Trevor moi mua duoc nha!");
            } else if (isOwner) {
                ShowNotification("~y~Ban da so huu can nha nay roi.");
            } else if (isOther) {
                ShowNotification("~r~Can nha nay da thuoc ve nhan vat khac.");
            } else if (GetCharCash(myChar) < h.price) {
                ShowNotification("~r~Khong du tien de mua can nha nay!");
            } else {
                AddCharCash(myChar, -h.price);
                h.ownerChar = myChar;
                SaveHousesToFile();
                RefreshBlips();
                ShowEmailContract(h.prevOwner, GetCharName(myChar), h.name, h.price);
            }
            g_MenuOpen = false;
        } else if (g_MenuCursor == 1) { // Vào nhà
            if (!isOwner) {
                ShowNotification("~y~Ban can mua can nha nay truoc khi vao!");
                g_MenuOpen = false;
            } else {
                g_MenuOpen = false;
                EnterHouseInterior(g_ActiveHouseIdx);
            }
        } else if (g_MenuCursor == 2) { // Bán lại nhà (70%)
            if (!isOwner) {
                ShowNotification("~y~Ban khong phai chu so huu can nha nay.");
            } else {
                AddCharCash(myChar, sellPrice);
                h.ownerChar = -1;
                SaveHousesToFile();
                RefreshBlips();
                char msg[128];
                std::snprintf(msg, sizeof(msg), "~g~Da ban %s va nhan lai $%d (70%%)!", h.name, sellPrice);
                ShowNotification(msg);
            }
            g_MenuOpen = false;
        } else {
            g_MenuOpen = false;
        }
    }
}

// ============================================================================
// VÒNG LẶP CHÍNH
// ============================================================================
void ScriptMain() {
    LoadHousesFromFile();
    RefreshBlips();
    ShowNotification("~g~HouseMod iOS san sang! Lai gan cua nha (<2m) bam [Dung] / F5.");

    while (true) {
        scriptWait(0);

        // Tự động tạm tắt mod khi đang làm nhiệm vụ hoặc xem cắt cảnh
        if (IsMissionOrCutsceneActive()) {
            g_MenuOpen = false;
            g_KeyF5 = g_KeyUp = g_KeyDown = g_KeyEnter = g_KeyBack = false;
            continue;
        }

        if (g_MenuOpen) {
            DrawMenuAndHandleInput();
            continue;
        }

        Ped ped = PLAYER::PLAYER_PED_ID();
        Vector3 pos = ENTITY::GET_ENTITY_COORDS(ped, TRUE);
        bool openPressed = ConsumeKey(g_KeyF5) || CONTROLS::IS_CONTROL_JUST_PRESSED(0, INPUT_CONTEXT);

        // Nếu đang ở bên trong nội thất nhà
        if (g_InInterior && g_InsideHouseIdx >= 0) {
            GRAPHICS::DRAW_MARKER(1, kAptExitX, kAptExitY, kAptExitZ - 1.0f,
                                  0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f,
                                  1.2f, 1.2f, 0.8f, 100, 220, 255, 180,
                                  FALSE, FALSE, 2, FALSE, NULL, NULL, FALSE);
            if (Dist3D(pos.x, pos.y, pos.z, kAptExitX, kAptExitY, kAptExitZ) < 2.0f) {
                ShowHelp("Bam ~INPUT_CONTEXT~ hoac [F5] de ra khoi nha.");
                if (openPressed) ExitHouseInterior();
            }
            continue;
        }

        // Ngoài đường: kiểm tra khoảng cách tới từng cửa nhà
        if (PED::IS_PED_IN_ANY_VEHICLE(ped, FALSE)) continue;
        for (int i = 0; i < kNumHouses; ++i) {
            const HouseInfo& h = g_Houses[i];
            float d = Dist3D(pos.x, pos.y, pos.z, h.x, h.y, h.z);
            if (d < 25.0f) {
                int r = (h.ownerChar == -1) ? 255 : (h.ownerChar == 0 ? 60 : (h.ownerChar == 1 ? 80 : 255));
                int g = (h.ownerChar == -1) ? 255 : (h.ownerChar == 0 ? 220 : (h.ownerChar == 1 ? 185 : 140));
                int b = (h.ownerChar == -1) ? 255 : (h.ownerChar == 0 ? 100 : (h.ownerChar == 1 ? 255 : 40));
                GRAPHICS::DRAW_MARKER(1, h.x, h.y, h.z - 1.0f,
                                      0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f,
                                      1.2f, 1.2f, 0.7f, r, g, b, 175,
                                      FALSE, FALSE, 2, FALSE, NULL, NULL, FALSE);
            }
            if (d < 2.0f) {
                char help[128];
                std::snprintf(help, sizeof(help), "%s ($%d) - Bam ~INPUT_CONTEXT~ hoac [F5] de mo menu.", h.name, h.price);
                ShowHelp(help);
                if (openPressed) {
                    g_ActiveHouseIdx = i;
                    g_MenuCursor = 0;
                    g_MenuOpen = true;
                }
                break;
            }
        }
    }
}

// ============================================================================
// ĐĂNG KÝ / HỦY SCRIPT CHO iOS (.shv.dylib) & WINDOWS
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
