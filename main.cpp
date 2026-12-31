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
#include "fuel_script.h"
#include "autoshop_cutscenes.h"
#include "autoshop_base.h"
#include "autoshop_services.h"
#include "contract_union_depository.h"
#include "contract_superdollar.h"
#include "contract_agency_deal.h"
#include "contract_lost.h"
#include "contract_bank.h"
#include "contract_prison.h"
#include "contract_ecu_job.h"
#include "contract_data.h"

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
// CHUONG 2 - PHASE 2.0: BAN PORT C++ BAM SAT 99% CO CHE SPA II GOC (iOS arm64)
// Nguon tham chieu: spa2.txt (SPA2), tencar.txt (TenCarGarage), mechanic.txt (Mechanic)
// - Giu 100% 5 bat dong san LA moi trong apartments.h (zOffset chuan, 24 diem ngoi)
// - Giu 100% ngoi truc tiep khong tu bat menu trong lifestyle.h
// - Giu 100% SPAII_IOS_V3 (mau RGB, neon, khoi lop, livery, 49 mod)
// - Giu 100% Hop thu hop dong email Dynasty 8 (< 95 ky tu khong cat tien)
// - BO SUNG CHUAN SPA II GOC:
//   1. Quan ly Garage 3 tang: MgmtMenu (camera xoay theo o xe + marker sang duoi gam)
//      -> MgmtOptMenu (Chuyen cho / Doi bien so / Lay xe / Xoa xe)
//      -> MgmtMoveMenu (Di chuyen / Hoan doi 2 o xe)
//   2. 2 cua di bo ra ngoai Garage (GarageDoorL + GarageDoorR) + tu lai ra khi ga >= 0.5
//   3. Dich vu Tho giao xe (Mechanic): giao xe V3 den duong gan nhat <= 50m + gan Blip rieng
//   4. Bao hiem Mors Mutual ($500): phuc hoi xe ca nhan bi pha huy
//   5. An blip nha khi dang lam nhiem vu (HideBlipsOnMission) + an blip xe khi dang ngoi trong xe
//   6. Camera cinematic khi mo menu Dynasty 8 / Garage Mgmt
//   7. Che do lay Hash + Toa do cua/cong khi ngam (chuan SPA II debug3rdLine)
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
static const int kNumVehicleModSlots = 49; // 0..48
static const int kMaxMails           = 32;
static const int kMaxOutVehicles     = 10;
static const int   kInsuranceFee       = 500;    // Phi bao hiem Mors Mutual goc SPA II
static const float kSellRefundRate     = 0.995f; // Cong thuc mechanic.txt L602 (Price - Price * 0.005)
static const int   kFadeMs             = 1000;   // Thoi gian fade goc spa2.txt / tencar.txt
static const int   kGarageExitWaitMs   = 1000;   // Thoi gian cho goc tencar.txt L590, L608, L664
#define INPUT_VEH_STATS 20 // Z / DPAD_DOWN xem thong so xe trong garage (tencar.txt L488)
#define VK_F5_MENU      0x74 // Phim ao F5 mo menu dien thoai iFruit 3 danh ba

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

static const char* const kGatePropNames[] = {
    "prop_lrggate_01_l", "prop_lrggate_01_r", "prop_lrggate_02",
    "prop_lrggate_03a", "prop_lrggate_03b", "prop_gate_airport_01",
    "prop_facgate_07b", "prop_fnclink_02gate6_l", "prop_fnclink_02gate6_r",
    "prop_sec_gate_01c", "prop_ch2_09c_garage_door", "prop_com_gar_door_01",
    "v_ilev_fh_frontdoor", "v_ilev_mm_doorm_l", "v_ilev_mm_doorm_r",
    "prop_ld_garaged_01", "prop_gate_cult_01_l", "prop_gate_cult_01_r",
    "hei_prop_hei_securitypanel"
};
static const int kNumGatePropNames = (int)(sizeof(kGatePropNames) / sizeof(kGatePropNames[0]));

// ============================================================================
// TOA DO GARAGE GOC CHINH XAC TU TENCAR.TXT & 6-CAR SPA II
// ============================================================================
struct Vec3f { float x, y, z; };
struct SlotCoord { float x, y, z, h; };

static const Vec3f     kTenCarCenter  = { 222.592f,  -968.100f,  -99.000f };
static const SlotCoord kTenCarSpawn   = { 228.1478f, -1005.017f, -99.99989f, 359.533f };
static const Vec3f     kTenCarDoorL   = { 231.848f,  -1006.707f, -99.992f };
static const Vec3f     kTenCarDoorR   = { 224.4288f, -1006.6892f,-99.9999f };
static const Vec3f     kTenCarElev    = { 238.7097f, -1004.8488f,-99.9999f };
static const Vec3f     kTenCarMgmt    = { 225.0141f, -975.5068f, -99.9999f };
static const SlotCoord kTenCarElevIn  = { 240.7239f, -1004.832f, -99.99996f, 91.21181f };
static const Vec3f     kTenCarCamPos  = { 228.0524f, -1006.765f, -97.99995f };
static const Vec3f     kTenCarCamRot  = { -16.10759f, 5.554127e-08f, -2.235886f };

static const SlotCoord kTenCarSlots[10] = {
    { 223.4f, -1001.0f, -99.99999f, 241.3f },
    { 223.4f,  -996.0f, -99.99999f, 241.3f },
    { 223.4f,  -991.0f, -99.99999f, 241.3f },
    { 223.4f,  -986.0f, -99.99999f, 241.3f },
    { 223.4f,  -981.0f, -99.99999f, 241.3f },
    { 232.7f, -1001.0f, -99.99999f, 116.3f },
    { 232.7f,  -996.0f, -99.99999f, 116.3f },
    { 232.7f,  -991.0f, -99.99999f, 116.3f },
    { 232.7f,  -986.0f, -99.99999f, 116.3f },
    { 232.7f,  -981.0f, -99.99999f, 116.3f },
};

static const Vec3f     kSixCarCenter  = { 193.949f,  -1004.425f, -99.999f };
static const SlotCoord kSixCarSpawn   = { 198.332f,  -1007.227f, -99.999f,   21.4f };
static const Vec3f     kSixCarDoorL   = { 198.332f,  -1007.227f, -99.999f };
static const Vec3f     kSixCarDoorR   = { 198.332f,  -1007.227f, -99.999f };
static const Vec3f     kSixCarElev    = { 198.332f,  -1007.227f, -99.999f };
static const Vec3f     kSixCarMgmt    = { 204.177f,  -995.318f,  -99.999f };
static const Vec3f     kSixCarCamPos  = { 201.5f,    -1007.5f,   -97.9f };

static const SlotCoord kSixCarSlots[6] = {
    { 197.5f, -1004.425f, -99.999f,  -4.0f },
    { 197.5f,  -999.425f, -99.999f,  -4.0f },
    { 197.5f,  -994.425f, -99.999f,  -4.0f },
    { 206.5f, -1004.425f, -99.999f, 180.0f },
    { 206.5f,  -999.425f, -99.999f, 180.0f },
    { 206.5f,  -994.425f, -99.999f, 180.0f },
};

// ============================================================================
// CAU TRUC XE V3 & XE CA NHAN NGOAI MAP (MECHANIC / BAO HIEM)
// ============================================================================
struct SavedCar {
    bool used;
    Hash model;
    int  primaryColor;
    int  secondaryColor;
    int  pearlColor;
    int  wheelColor;
    bool hasCustomPrimary;
    int  cpR, cpG, cpB;
    bool hasCustomSecondary;
    int  csR, csG, csB;
    bool tyreSmokeEnabled;
    int  tsR, tsG, tsB;
    bool neonEnabled[4];
    int  nR, nG, nB;
    int  windowTint;
    int  wheelType;
    bool customWheels;
    int  livery;
    int  plateIndex;
    bool turbo;
    bool xenon;
    int  mods[kNumVehicleModSlots];
    char plate[16];
};

// Theo doi xe dang mang ra ngoai duong (giong Helper.outVehicleList trong SPA II)
struct OutVehicle {
    bool     used;
    int      propIdx;
    int      slotIdx;
    int      ownerChar;
    Vehicle  handle;
    Blip     blip;
    SavedCar snapshot;
};

struct MailEntry {
    bool used;
    bool isPurchase;
    int  contractSeq;
    int  amount;
    char ownerName[24];
    char propName[64];
    char location[80];
    char timestamp[32];
};

struct Property {
    int         id;
    const char* name;
    const char* location;
    int         price;
    int         garageCapacity;
    bool        useElevator;
    bool        hasGateLock;
    bool        hasBuiltInGarageDoor;
    bool        hasBed;
    bool        supportsIpl;

    Vec3f buildInPos;  float buildInH;
    Vec3f gatePos;
    Vec3f elevOutPos;
    Vec3f buildOutPos; float buildOutH;
    Vec3f garInPos;
    Vec3f garOutPos;   float garOutH;
    Vec3f aptInPos;
    Vec3f aptDoorPos;
    Vec3f wardrobePos; float wardrobeH;
    Vec3f bedPos;
    float lockZoneRadius;
    float blockRadius;

    int      ownerChar;
    int      styleIdx;
    bool     lastGateLocked;
    Blip     blip;
    SavedCar cars[kMaxCarsPerGarage];
};

static Property   g_Props[kMaxProperties] = {};
static OutVehicle g_OutVehs[kMaxOutVehicles] = {};
static MailEntry  g_Mails[kMaxMails] = {};
static int        g_MailCount = 0;
static int        g_NextContractSeq = 1;
static int        g_SelectedMailIdx = 0;

static void ResetSavedCar(SavedCar& sc) {
    std::memset(&sc, 0, sizeof(SavedCar));
    sc.windowTint = -1;
    sc.wheelType  = -1;
    sc.livery     = -1;
    sc.tsR = 255; sc.tsG = 255; sc.tsB = 255;
    sc.nR  = 255; sc.nG  = 255; sc.nB  = 255;
    for (int m = 0; m < kNumVehicleModSlots; ++m) sc.mods[m] = -1;
}

static void InitPropertiesFromApartments() {
    for (int i = 0; i < kMaxProperties; ++i) {
        const Chuong2::ApartmentDef& a = Chuong2::kApartments[i];
        Property& p = g_Props[i];
        p.id             = a.spaId;
        p.name           = a.name;
        p.location       = a.location;
        p.price          = a.price;
        p.garageCapacity = a.garageCapacity;
        p.useElevator          = a.useElevator;
        p.hasGateLock          = a.hasGateLock;
        p.hasBuiltInGarageDoor = a.hasBuiltInGarageDoor;
        p.hasBed               = a.hasBed;
        p.supportsIpl          = a.supportsIpl;
        p.buildInPos           = { a.doorOut.x, a.doorOut.y, a.doorOut.z };
        p.buildInH             = a.doorOutHeading;
        p.gatePos              = { a.gatePos.x, a.gatePos.y, a.gatePos.z };
        p.elevOutPos           = { a.elevOutPos.x, a.elevOutPos.y, a.elevOutPos.z };
        p.buildOutPos          = a.useElevator
            ? Vec3f{ a.elevOutPos.x, a.elevOutPos.y, a.elevOutPos.z }
            : Vec3f{ a.doorOut.x, a.doorOut.y, a.doorOut.z };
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
        p.blockRadius    = a.blockRadius;
        p.ownerChar      = -1;
        p.styleIdx       = a.defaultIplStyle;
        p.lastGateLocked = false;
        p.blip           = 0;
        for (int s = 0; s < kMaxCarsPerGarage; ++s) ResetSavedCar(p.cars[s]);
    }
    std::memset(g_OutVehs, 0, sizeof(g_OutVehs));
}

// ============================================================================
// TRANG THAI RUNTIME & MENU (BAM SAT SPA2 / TENCAR / MECHANIC)
// ============================================================================
enum MenuMode {
    MENU_NONE          = 0,
    MENU_PROPERTY      = 1,
    MENU_STYLE         = 2,
    MENU_GARAGE_MGMT   = 3,  // Danh sach 6 / 10 xe + camera xoay theo o
    MENU_GARAGE_OPT    = 4,  // Move / Lay xe / Doi bien so / Xoa xe
    MENU_GARAGE_MOVE   = 5,  // Chon o moi de chuyen / hoan doi
    MENU_WARDROBE      = 6,
    MENU_MAILBOX       = 7,
    MENU_MAIL_DETAIL   = 8,
    MENU_MECHANIC_PROP = 9,  // Chon nha co xe (Mechanic)
    MENU_MECHANIC_CAR  = 10, // Chon xe de tho giao den duong <= 50m
    MENU_INSURANCE     = 11, // Mors Mutual Insurance ($500)
    MENU_PHONE         = 12, // Dien thoai F5 (0x74): 3 danh ba iFruit
    MENU_D8_PHONE      = 13, // Dynasty 8 tu dien thoai (Mua / Ban)
    MENU_D8_BUY        = 14, // Danh sach nha chua mua
    MENU_D8_SELL       = 15, // Danh sach nha da mua (ban lai)
};

struct WardrobeSlot {
    const char* label;
    bool isProp;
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
static int      g_SelectedSlot      = -1;
static int      g_MechPropIdx       = -1;
static int      g_MenuCursor        = 0;
static bool     g_InApartment       = false;
static bool     g_InGarage          = false;
static int      g_CurrentPropIdx    = -1;
static int      g_PinnedInteriorId  = 0;
static int      g_ActiveIplIdx      = -1;
static bool     g_BannerRequested   = false;
static bool     g_F5PressedFlag     = false;
static bool     g_MenuFromPhone     = false;
static Cam      g_GarageCam         = 0;
static Vec3f    g_GarageMarkerPos   = { 0.0f, 0.0f, 0.0f };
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

static void SanitizeCsvField(char* s) {
    for (; *s; ++s) {
        if (*s == ',' || *s == '\n' || *s == '\r' || *s == ';' || *s == '|') *s = ' ';
    }
}

static void ShowNotification(const char* msg) {
    UI::_SET_NOTIFICATION_TEXT_ENTRY((char*)"STRING");
    UI::_ADD_TEXT_COMPONENT_STRING((char*)msg);
    UI::_DRAW_NOTIFICATION(FALSE, TRUE);
}

static void FormatMoney(int amount, char* out, size_t outSize) {
    char raw[32];
    std::snprintf(raw, sizeof(raw), "%d", amount < 0 ? -amount : amount);
    size_t len = std::strlen(raw);
    size_t pos = 0;
    if (amount < 0 && pos + 1 < outSize) out[pos++] = '-';
    for (size_t i = 0; i < len && pos + 1 < outSize; ++i) {
        if (i > 0 && (len - i) % 3 == 0 && pos + 1 < outSize) out[pos++] = ',';
        out[pos++] = raw[i];
    }
    out[pos] = '\0';
}

static void ShowPhoneEmailToast(const char* sender, const char* subject, const char* body) {
    UI::_SET_NOTIFICATION_TEXT_ENTRY((char*)"STRING");
    UI::_ADD_TEXT_COMPONENT_STRING((char*)body);
    UI::_SET_NOTIFICATION_MESSAGE(
        (char*)"CHAR_DEFAULT", (char*)"CHAR_DEFAULT", TRUE, 4,
        (char*)sender, (char*)subject
    );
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

static int GetCharBlipColor(int charIdx) {
    // Dung ma mau blip goc SPA II (mechanic.txt & tencar.txt)
    if (charIdx == 0) return 42; // Michael
    if (charIdx == 1) return 43; // Franklin
    if (charIdx == 2) return 44; // Trevor
    return 66;
}

static const char* GetCharName(int charIdx) {
    if (charIdx == 0) return "Michael De Santa";
    if (charIdx == 2) return "Trevor Philips";
    return "Franklin Clinton";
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

static void DestroyGarageCam() {
    if (g_GarageCam) {
        CAM::RENDER_SCRIPT_CAMS(FALSE, TRUE, 350, TRUE, FALSE);
        CAM::SET_CAM_ACTIVE(g_GarageCam, FALSE);
        CAM::DESTROY_CAM(g_GarageCam, FALSE);
        g_GarageCam = 0;
    }
}

static void UpdateGarageCamTarget(int propIdx, int slotIdx) {
    if (propIdx < 0 || propIdx >= kMaxProperties) return;
    bool isSix = (g_Props[propIdx].garageCapacity == 6);
    int maxSlots = isSix ? 6 : 10;
    if (slotIdx < 0 || slotIdx >= maxSlots) slotIdx = 0;
    const SlotCoord& sc = isSix ? kSixCarSlots[slotIdx] : kTenCarSlots[slotIdx];
    const Vec3f& camPos = isSix ? kSixCarCamPos : kTenCarCamPos;
    g_GarageMarkerPos = { sc.x, sc.y, sc.z };
    if (!g_GarageCam) {
        g_GarageCam = CAM::CREATE_CAM((char*)"DEFAULT_SCRIPTED_CAMERA", TRUE);
        if (g_GarageCam) {
            CAM::SET_CAM_COORD(g_GarageCam, camPos.x, camPos.y, camPos.z);
            if (!isSix) CAM::SET_CAM_ROT(g_GarageCam, kTenCarCamRot.x, kTenCarCamRot.y, kTenCarCamRot.z, 2);
            CAM::SET_CAM_FOV(g_GarageCam, 50.0f);
            CAM::SET_CAM_ACTIVE(g_GarageCam, TRUE);
            CAM::RENDER_SCRIPT_CAMS(TRUE, TRUE, 400, TRUE, FALSE);
        }
    }
    if (g_GarageCam) {
        CAM::POINT_CAM_AT_COORD(g_GarageCam, sc.x, sc.y, sc.z + 0.4f);
    }
}

static void CloseMenu() {
    DestroyGarageCam();
    g_MenuMode = MENU_NONE;
    g_MenuCursor = 0;
    g_MenuFromPhone = false;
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
// HE THONG EMAIL HOP DONG DYNASTY 8
// ============================================================================
static FILE* OpenMailboxFile(const char* mode) {
    const char* home = std::getenv("HOME");
    if (home && home[0] != '\0') {
        char p[512];
        std::snprintf(p, sizeof(p), "%s/Documents/Dynasty8_Inbox.txt", home);
        FILE* f = std::fopen(p, mode);
        if (f) return f;
    }
    FILE* f = std::fopen("scripts/Dynasty8_Inbox.txt", mode);
    if (f) return f;
    return std::fopen("Dynasty8_Inbox.txt", mode);
}

static void SaveMailbox() {
    FILE* f = OpenMailboxFile("w");
    if (!f) return;
    std::fprintf(f, "D8MAIL_V1 %d %d\n", g_MailCount, g_NextContractSeq);
    for (int i = 0; i < g_MailCount; ++i) {
        if (!g_Mails[i].used) continue;
        MailEntry m = g_Mails[i];
        SanitizeCsvField(m.ownerName);
        SanitizeCsvField(m.propName);
        SanitizeCsvField(m.location);
        SanitizeCsvField(m.timestamp);
        std::fprintf(f, "M,%d,%d,%d,%s,%s,%s,%s\n",
                     m.isPurchase ? 1 : 0, m.contractSeq, m.amount,
                     m.ownerName, m.propName, m.location, m.timestamp);
    }
    std::fclose(f);
}

static void LoadMailbox() {
    FILE* f = OpenMailboxFile("r");
    if (!f) return;
    g_MailCount = 0;
    g_NextContractSeq = 1;
    char line[512];
    while (std::fgets(line, sizeof(line), f)) {
        if (std::strncmp(line, "D8MAIL_V1 ", 10) == 0) {
            int cnt = 0, nextSeq = 1;
            if (std::sscanf(line + 10, "%d %d", &cnt, &nextSeq) == 2 && nextSeq > 0) {
                g_NextContractSeq = nextSeq;
            }
        } else if (line[0] == 'M' && line[1] == ',' && g_MailCount < kMaxMails) {
            int isBuy = 1, seq = 1, amount = 0;
            char owner[24] = {}, pname[64] = {}, loc[80] = {}, ts[32] = {};
            if (std::sscanf(line, "M,%d,%d,%d,%23[^,],%63[^,],%79[^,],%31[^\r\n]",
                            &isBuy, &seq, &amount, owner, pname, loc, ts) == 7) {
                MailEntry& m = g_Mails[g_MailCount++];
                m.used = true;
                m.isPurchase = (isBuy != 0);
                m.contractSeq = seq;
                m.amount = amount;
                std::strncpy(m.ownerName, owner, 23); m.ownerName[23] = '\0';
                std::strncpy(m.propName,  pname, 63); m.propName[63]  = '\0';
                std::strncpy(m.location,  loc,   79); m.location[79]  = '\0';
                std::strncpy(m.timestamp, ts,    31); m.timestamp[31] = '\0';
                if (seq >= g_NextContractSeq) g_NextContractSeq = seq + 1;
            }
        }
    }
    std::fclose(f);
}

static void SendPropertyContractMail(const Property& p, int charIdx, bool isPurchase, int amount) {
    int limit = (g_MailCount < kMaxMails) ? g_MailCount : (kMaxMails - 1);
    for (int i = limit; i > 0; --i) g_Mails[i] = g_Mails[i - 1];
    if (g_MailCount < kMaxMails) ++g_MailCount;

    MailEntry& m = g_Mails[0];
    std::memset(&m, 0, sizeof(MailEntry));
    m.used = true;
    m.isPurchase = isPurchase;
    m.contractSeq = g_NextContractSeq++;
    m.amount = amount;
    std::strncpy(m.ownerName, GetCharName(charIdx), 23); m.ownerName[23] = '\0';
    std::strncpy(m.propName,  p.name, 63);               m.propName[63]  = '\0';
    std::strncpy(m.location,  p.location, 79);           m.location[79]  = '\0';

    int hh = TIME::GET_CLOCK_HOURS();
    int mm = TIME::GET_CLOCK_MINUTES();
    int dd = TIME::GET_CLOCK_DAY_OF_MONTH();
    int mo = TIME::GET_CLOCK_MONTH() + 1;
    int yr = TIME::GET_CLOCK_YEAR();
    if (yr < 2000) yr = 2026;
    std::snprintf(m.timestamp, sizeof(m.timestamp), "%02d:%02d %02d/%02d/%04d", hh, mm, dd, mo, yr);

    SaveMailbox();

    char subject[96], moneyStr[32], body[160];
    FormatMoney(m.amount, moneyStr, sizeof(moneyStr));
    if (isPurchase) {
        std::snprintf(subject, sizeof(subject), "Hop dong mua #D8-%04d", m.contractSeq);
        std::snprintf(body, sizeof(body), "~g~%s~s~\nChu moi: %s\nGia tri: ~g~$%s~s~",
                      m.propName, m.ownerName, moneyStr);
    } else {
        std::snprintf(subject, sizeof(subject), "Xac nhan ban #D8-%04d", m.contractSeq);
        std::snprintf(body, sizeof(body), "~y~%s~s~\nBen ban: %s\nNhan ve: ~y~+$%s~s~",
                      m.propName, m.ownerName, moneyStr);
    }
    PlaySoundUI("Text_Arrive_Tone", "Phone_SoundSet_Default");
    ShowPhoneEmailToast("Dynasty 8 Real Estate", subject, body);
}

// ============================================================================
// KHOA VAT LY CONG / CUA GARA KHI CHUA MUA NHA
// ============================================================================
static void LockNearbyGateProps(const Vec3f& pos, float radius, bool locked) {
    for (int k = 0; k < kNumGatePropNames; ++k) {
        Hash h = GAMEPLAY::GET_HASH_KEY((char*)kGatePropNames[k]);
        OBJECT::SET_STATE_OF_CLOSEST_DOOR_OF_TYPE(h, pos.x, pos.y, pos.z, locked ? TRUE : FALSE, 0.0f, FALSE);
        Object obj = OBJECT::GET_CLOSEST_OBJECT_OF_TYPE(pos.x, pos.y, pos.z, radius, h, FALSE, FALSE, FALSE);
        if (obj && ENTITY::DOES_ENTITY_EXIST(obj)) {
            ENTITY::FREEZE_ENTITY_POSITION(obj, locked ? TRUE : FALSE);
        }
    }
}

// ============================================================================
// LUU / TAI FILE SAVE V3 (DAY DU MAU RGB, NEON, KHOI LOP, LIVERY, 49 MOD)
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
    std::fprintf(f, "SPAII_IOS_V3 %d\n", kMaxProperties);
    for (int i = 0; i < kMaxProperties; ++i) {
        Property& p = g_Props[i];
        std::fprintf(f, "P,%d,%d,%d\n", i, p.ownerChar, p.styleIdx);
        for (int s = 0; s < kMaxCarsPerGarage; ++s) {
            if (!p.cars[s].used) continue;
            const SavedCar& sc = p.cars[s];
            char plate[16];
            std::strncpy(plate, sc.plate, 15); plate[15] = '\0';
            SanitizeCsvField(plate);
            std::fprintf(f,
                "V3,%d,%d,%u,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%s",
                i, s, (unsigned int)sc.model,
                sc.primaryColor, sc.secondaryColor, sc.pearlColor, sc.wheelColor,
                sc.hasCustomPrimary ? 1 : 0, sc.cpR, sc.cpG, sc.cpB,
                sc.hasCustomSecondary ? 1 : 0, sc.csR, sc.csG, sc.csB,
                sc.tyreSmokeEnabled ? 1 : 0, sc.tsR, sc.tsG, sc.tsB,
                sc.neonEnabled[0] ? 1 : 0, sc.neonEnabled[1] ? 1 : 0,
                sc.neonEnabled[2] ? 1 : 0, sc.neonEnabled[3] ? 1 : 0,
                sc.nR, sc.nG, sc.nB,
                sc.windowTint, sc.wheelType, sc.customWheels ? 1 : 0,
                sc.livery, sc.plateIndex, sc.turbo ? 1 : 0, sc.xenon ? 1 : 0,
                plate[0] ? plate : "NONE");
            for (int m = 0; m < kNumVehicleModSlots; ++m) std::fprintf(f, ",%d", sc.mods[m]);
            std::fprintf(f, "\n");
        }
    }
    std::fclose(f);
    SyncOwnershipToChuong2();
}

static void LoadData() {
    FILE* f = OpenSaveFile("r");
    if (!f) return;
    char line[1536];
    while (std::fgets(line, sizeof(line), f)) {
        if (line[0] == 'P' && line[1] == ',') {
            int i = -1, owner = -1, style = 0;
            if (std::sscanf(line, "P,%d,%d,%d", &i, &owner, &style) == 3 &&
                i >= 0 && i < kMaxProperties) {
                g_Props[i].ownerChar = owner;
                if (style >= 0 && style < kNumPenthouseStyles) g_Props[i].styleIdx = style;
            }
        } else if (std::strncmp(line, "V3,", 3) == 0) {
            int ti = 0, ts = 0;
            unsigned int model = 0;
            if (std::sscanf(line, "V3,%d,%d,%u", &ti, &ts, &model) != 3) continue;
            char* tok = std::strtok(line + 3, ",\r\n");
            int vals[33] = {};
            int idx = 0;
            while (tok && idx < 33) { vals[idx++] = std::atoi(tok); tok = std::strtok(nullptr, ",\r\n"); }
            if (idx < 33 || ti < 0 || ti >= kMaxProperties || ts < 0 || ts >= kMaxCarsPerGarage || model == 0) continue;
            SavedCar& sc = g_Props[ti].cars[ts];
            ResetSavedCar(sc);
            sc.used = true; sc.model = (Hash)model;
            sc.primaryColor = vals[3]; sc.secondaryColor = vals[4];
            sc.pearlColor = vals[5]; sc.wheelColor = vals[6];
            sc.hasCustomPrimary = (vals[7] != 0); sc.cpR = vals[8]; sc.cpG = vals[9]; sc.cpB = vals[10];
            sc.hasCustomSecondary = (vals[11] != 0); sc.csR = vals[12]; sc.csG = vals[13]; sc.csB = vals[14];
            sc.tyreSmokeEnabled = (vals[15] != 0); sc.tsR = vals[16]; sc.tsG = vals[17]; sc.tsB = vals[18];
            sc.neonEnabled[0] = (vals[19] != 0); sc.neonEnabled[1] = (vals[20] != 0);
            sc.neonEnabled[2] = (vals[21] != 0); sc.neonEnabled[3] = (vals[22] != 0);
            sc.nR = vals[23]; sc.nG = vals[24]; sc.nB = vals[25];
            sc.windowTint = vals[26]; sc.wheelType = vals[27]; sc.customWheels = (vals[28] != 0);
            sc.livery = vals[29]; sc.plateIndex = vals[30];
            sc.turbo = (vals[31] != 0); sc.xenon = (vals[32] != 0);
            if (tok) {
                if (std::strcmp(tok, "NONE") == 0) sc.plate[0] = '\0';
                else { std::strncpy(sc.plate, tok, 15); sc.plate[15] = '\0'; }
                tok = std::strtok(nullptr, ",\r\n");
            }
            for (int m = 0; m < kNumVehicleModSlots; ++m) {
                if (tok) { sc.mods[m] = std::atoi(tok); tok = std::strtok(nullptr, ",\r\n"); }
                else sc.mods[m] = -1;
            }
        } else if (std::strncmp(line, "V2,", 3) == 0) {
            int ti = 0, ts = 0;
            unsigned int model = 0;
            if (std::sscanf(line, "V2,%d,%d,%u", &ti, &ts, &model) != 3) continue;
            char* tok = std::strtok(line + 3, ",\r\n");
            int vals[12] = {};
            int idx = 0;
            while (tok && idx < 12) { vals[idx++] = std::atoi(tok); tok = std::strtok(nullptr, ",\r\n"); }
            if (idx < 12 || ti < 0 || ti >= kMaxProperties || ts < 0 || ts >= kMaxCarsPerGarage || model == 0) continue;
            SavedCar& sc = g_Props[ti].cars[ts];
            ResetSavedCar(sc);
            sc.used = true; sc.model = (Hash)model;
            sc.primaryColor = vals[3]; sc.secondaryColor = vals[4];
            sc.pearlColor = vals[5]; sc.wheelColor = vals[6];
            sc.windowTint = vals[7]; sc.wheelType = vals[8];
            sc.plateIndex = vals[9]; sc.turbo = (vals[10] != 0); sc.xenon = (vals[11] != 0);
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
            int i = -1, s = -1, c1 = 0, c2 = 0;
            unsigned int model = 0;
            char plate[16] = {};
            if (std::sscanf(line, "V,%d,%d,%u,%d,%d,%15[^\n\r]", &i, &s, &model, &c1, &c2, plate) >= 5 &&
                i >= 0 && i < kMaxProperties && s >= 0 && s < kMaxCarsPerGarage && model != 0) {
                SavedCar& sc = g_Props[i].cars[s];
                ResetSavedCar(sc);
                sc.used = true; sc.model = (Hash)model;
                sc.primaryColor = c1; sc.secondaryColor = c2; sc.pearlColor = c1;
                if (std::strcmp(plate, "NONE") == 0) sc.plate[0] = '\0';
                else { std::strncpy(sc.plate, plate, 15); sc.plate[15] = '\0'; }
            }
        }
    }
    std::fclose(f);
}

// ============================================================================
// BLIP BAN DO + AN BLIP KHI LAM NHIEM VU (HideBlipsOnMission TU SPA2.TXT)
// ============================================================================
static void RefreshBlips() {
    int myChar = GetCurrentCharIndex();
    for (int i = 0; i < kMaxProperties; ++i) {
        Property& p = g_Props[i];
        if (p.blip && UI::DOES_BLIP_EXIST(p.blip)) UI::REMOVE_BLIP(&p.blip);
        p.blip = UI::ADD_BLIP_FOR_COORD(p.buildInPos.x, p.buildInPos.y, p.buildInPos.z);
        UI::SET_BLIP_SPRITE(p.blip, 40);
        UI::SET_BLIP_SCALE(p.blip, 0.80f);
        UI::SET_BLIP_AS_SHORT_RANGE(p.blip, TRUE);
        if (p.ownerChar == myChar)  UI::SET_BLIP_COLOUR(p.blip, 2);
        else if (p.ownerChar != -1) UI::SET_BLIP_COLOUR(p.blip, 1);
        else                        UI::SET_BLIP_COLOUR(p.blip, 3);
        UI::BEGIN_TEXT_COMMAND_SET_BLIP_NAME((char*)"STRING");
        UI::_ADD_TEXT_COMPONENT_STRING((char*)p.name);
        UI::END_TEXT_COMMAND_SET_BLIP_NAME(p.blip);
    }
}

static void UpdateMissionAndVehicleBlips(Ped ped, bool inVeh) {
    const int alpha = GAMEPLAY::GET_MISSION_FLAG() ? 0 : 255;
    for (int i = 0; i < kMaxProperties; ++i) {
        if (g_Props[i].blip && UI::DOES_BLIP_EXIST(g_Props[i].blip)) {
            UI::SET_BLIP_ALPHA(g_Props[i].blip, alpha);
        }
    }
    Vehicle curVeh = inVeh ? PED::GET_VEHICLE_PED_IS_IN(ped, FALSE) : 0;
    for (int i = 0; i < kMaxOutVehicles; ++i) {
        OutVehicle& ov = g_OutVehs[i];
        if (!ov.used || !ov.blip || !UI::DOES_BLIP_EXIST(ov.blip)) continue;
        if (!ov.handle || !ENTITY::DOES_ENTITY_EXIST(ov.handle)) continue;
        const bool isInside = (inVeh && curVeh == ov.handle);
        UI::SET_BLIP_ALPHA(ov.blip, isInside ? 0 : 255);
    }
}

// ============================================================================
// QUAN LY RAM / INTERIOR / IPL
// ============================================================================
static void UnloadAllPenthouseIpls() {
    for (int i = 0; i < kNumPenthouseStyles; ++i) {
        if (STREAMING::IS_IPL_ACTIVE((char*)kPenthouseIpls[i])) STREAMING::REMOVE_IPL((char*)kPenthouseIpls[i]);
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

static void ClearOutVehicles() {
    for (int i = 0; i < kMaxOutVehicles; ++i) {
        if (g_OutVehs[i].blip && UI::DOES_BLIP_EXIST(g_OutVehs[i].blip)) UI::REMOVE_BLIP(&g_OutVehs[i].blip);
        if (g_OutVehs[i].handle && ENTITY::DOES_ENTITY_EXIST(g_OutVehs[i].handle)) {
            VEHICLE::DELETE_VEHICLE(&g_OutVehs[i].handle);
        }
        std::memset(&g_OutVehs[i], 0, sizeof(OutVehicle));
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
        INTERIOR::_0x2CA429C029CCF247(id);
        INTERIOR::REFRESH_INTERIOR(id);
        int tries = 0;
        while (!INTERIOR::IS_INTERIOR_READY(id) && tries < 40) { scriptWait(25); ++tries; }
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
// GARAGE V3 + THEO DOI XE CA NHAN + MECHANIC + BAO HIEM MORS MUTUAL
// ============================================================================
static Vehicle SpawnSavedCar(const SavedCar& sc, float x, float y, float z, float h) {
    if (!sc.used || sc.model == 0) return 0;
    if (!STREAMING::IS_MODEL_IN_CDIMAGE(sc.model) || !STREAMING::IS_MODEL_A_VEHICLE(sc.model)) return 0;

    STREAMING::REQUEST_MODEL(sc.model);
    int tries = 0;
    while (!STREAMING::HAS_MODEL_LOADED(sc.model) && tries < 50) { scriptWait(20); ++tries; }
    if (!STREAMING::HAS_MODEL_LOADED(sc.model)) return 0;

    Vehicle v = VEHICLE::CREATE_VEHICLE(sc.model, x, y, z + 0.3f, h, FALSE, TRUE);
    if (v && ENTITY::DOES_ENTITY_EXIST(v)) {
        VEHICLE::SET_VEHICLE_MOD_KIT(v, 0);
        VEHICLE::SET_VEHICLE_ON_GROUND_PROPERLY(v);
        VEHICLE::SET_VEHICLE_COLOURS(v, sc.primaryColor, sc.secondaryColor);
        VEHICLE::SET_VEHICLE_EXTRA_COLOURS(v, sc.pearlColor, sc.wheelColor);
        if (sc.hasCustomPrimary)   VEHICLE::SET_VEHICLE_CUSTOM_PRIMARY_COLOUR(v, sc.cpR, sc.cpG, sc.cpB);
        if (sc.hasCustomSecondary) VEHICLE::SET_VEHICLE_CUSTOM_SECONDARY_COLOUR(v, sc.csR, sc.csG, sc.csB);
        if (sc.windowTint >= 0)    VEHICLE::SET_VEHICLE_WINDOW_TINT(v, sc.windowTint);
        if (sc.wheelType >= 0)     VEHICLE::SET_VEHICLE_WHEEL_TYPE(v, sc.wheelType);
        if (sc.livery >= 0)        VEHICLE::SET_VEHICLE_LIVERY(v, sc.livery);
        VEHICLE::SET_VEHICLE_NUMBER_PLATE_TEXT_INDEX(v, sc.plateIndex);
        if (sc.plate[0] != '\0')   VEHICLE::SET_VEHICLE_NUMBER_PLATE_TEXT(v, (char*)sc.plate);

        for (int m = 0; m < kNumVehicleModSlots; ++m) {
            if (m == 18)      VEHICLE::TOGGLE_VEHICLE_MOD(v, 18, sc.turbo ? TRUE : FALSE);
            else if (m == 20) VEHICLE::TOGGLE_VEHICLE_MOD(v, 20, sc.tyreSmokeEnabled ? TRUE : FALSE);
            else if (m == 22) VEHICLE::TOGGLE_VEHICLE_MOD(v, 22, sc.xenon ? TRUE : FALSE);
            else if (m == 23 && sc.mods[m] >= 0) VEHICLE::SET_VEHICLE_MOD(v, 23, sc.mods[m], sc.customWheels ? TRUE : FALSE);
            else if (sc.mods[m] >= 0) VEHICLE::SET_VEHICLE_MOD(v, m, sc.mods[m], FALSE);
        }
        if (sc.tyreSmokeEnabled) VEHICLE::SET_VEHICLE_TYRE_SMOKE_COLOR(v, sc.tsR, sc.tsG, sc.tsB);
        for (int n = 0; n < 4; ++n) VEHICLE::_SET_VEHICLE_NEON_LIGHT_ENABLED(v, n, sc.neonEnabled[n] ? TRUE : FALSE);
        VEHICLE::_SET_VEHICLE_NEON_LIGHTS_COLOUR(v, sc.nR, sc.nG, sc.nB);
        ENTITY::SET_ENTITY_AS_MISSION_ENTITY(v, TRUE, TRUE);
    }
    STREAMING::SET_MODEL_AS_NO_LONGER_NEEDED(sc.model);
    return v;
}

static void RegisterOutVehicle(Vehicle v, int propIdx, int slotIdx, int ownerChar, const SavedCar& sc) {
    int freeIdx = -1;
    for (int i = 0; i < kMaxOutVehicles; ++i) {
        if (!g_OutVehs[i].used) { freeIdx = i; break; }
    }
    if (freeIdx == -1) freeIdx = 0;
    if (g_OutVehs[freeIdx].blip && UI::DOES_BLIP_EXIST(g_OutVehs[freeIdx].blip)) {
        UI::REMOVE_BLIP(&g_OutVehs[freeIdx].blip);
    }
    OutVehicle& ov = g_OutVehs[freeIdx];
    ov.used = true;
    ov.propIdx = propIdx;
    ov.slotIdx = slotIdx;
    ov.ownerChar = ownerChar;
    ov.handle = v;
    ov.snapshot = sc;
    ov.blip = UI::ADD_BLIP_FOR_ENTITY(v);
    if (ov.blip && UI::DOES_BLIP_EXIST(ov.blip)) {
        UI::SET_BLIP_SPRITE(ov.blip, 225); // Personal vehicle car blip
        UI::SET_BLIP_COLOUR(ov.blip, GetCharBlipColor(ownerChar));
        UI::SET_BLIP_AS_SHORT_RANGE(ov.blip, TRUE);
        UI::BEGIN_TEXT_COMMAND_SET_BLIP_NAME((char*)"STRING");
        UI::_ADD_TEXT_COMPONENT_STRING((char*)(sc.plate[0] ? sc.plate : "Xe ca nhan"));
        UI::END_TEXT_COMMAND_SET_BLIP_NAME(ov.blip);
    }
}

static int FindOutVehicleIndex(int propIdx, int slotIdx) {
    for (int i = 0; i < kMaxOutVehicles; ++i) {
        OutVehicle& ov = g_OutVehs[i];
        if (ov.used && ov.propIdx == propIdx && ov.slotIdx == slotIdx) {
            if (ov.handle && ENTITY::DOES_ENTITY_EXIST(ov.handle)) return i;
        }
    }
    return -1;
}

static bool IsGarageVehicleDeadInWorld(int propIdx, int slotIdx) {
    int idx = FindOutVehicleIndex(propIdx, slotIdx);
    if (idx < 0) return false;
    return ENTITY::IS_ENTITY_DEAD(g_OutVehs[idx].handle) != FALSE;
}

static void ReloadGarageSpawnedCars(int idx) {
    if (idx < 0 || idx >= kMaxProperties) return;
    Property& p = g_Props[idx];
    bool isSix = (p.garageCapacity == 6);
    const SlotCoord* slots = isSix ? kSixCarSlots : kTenCarSlots;
    ClearGarageCars();
    for (int s = 0; s < p.garageCapacity; ++s) {
        // Chuan tencar.txt L370: chi spawn xe chua ton tai ngoai map
        if (p.cars[s].used && FindOutVehicleIndex(idx, s) < 0) {
            g_SpawnedCars[s] = SpawnSavedCar(p.cars[s], slots[s].x, slots[s].y, slots[s].z, slots[s].h);
        }
    }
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

    ENTITY::FREEZE_ENTITY_POSITION(ped, TRUE);
    LoadInteriorAt(center, -1);
    ReloadGarageSpawnedCars(idx);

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
    int myChar = GetCurrentCharIndex();

    SavedCar outCar = {};
    bool driving = (driveOutSlot >= 0 && driveOutSlot < p.garageCapacity && p.cars[driveOutSlot].used);
    if (driving) {
        // Chuan tencar.txt L618-652: GIU NGUYEN ban goc xe trong Garage, clone ra outVehicleList
        outCar = p.cars[driveOutSlot];
    }

    CloseMenu();
    PlaySoundUI("GARAGE_DOOR_CLOSE", "MP_PROPERTIES_ELEVATOR_DOORS");
    CAM::DO_SCREEN_FADE_OUT(kFadeMs);
    scriptWait(kGarageExitWaitMs);

    ClearGarageCars();
    ReleaseActiveInterior();

    if (driving) {
        Vehicle v = SpawnSavedCar(outCar, p.garOutPos.x, p.garOutPos.y, p.garOutPos.z, p.garOutH);
        if (v && ENTITY::DOES_ENTITY_EXIST(v)) {
            PED::SET_PED_INTO_VEHICLE(ped, v, -1);
            VEHICLE::SET_VEHICLE_ENGINE_ON(v, TRUE, TRUE, FALSE);
            RegisterOutVehicle(v, g_CurrentPropIdx, driveOutSlot, myChar, outCar);
        } else {
            ENTITY::SET_ENTITY_COORDS_NO_OFFSET(ped, p.garOutPos.x, p.garOutPos.y, p.garOutPos.z + 0.3f, FALSE, FALSE, FALSE);
        }
    } else {
        ENTITY::SET_ENTITY_COORDS_NO_OFFSET(ped, p.buildOutPos.x, p.buildOutPos.y, p.buildOutPos.z + 0.3f, FALSE, FALSE, FALSE);
        ENTITY::SET_ENTITY_HEADING(ped, p.buildOutH);
    }

    g_InGarage = false;
    g_CurrentPropIdx = -1;
    scriptWait(kGarageExitWaitMs);
    CAM::DO_SCREEN_FADE_IN(kFadeMs);
}

static void CaptureVehicleToSlot(Vehicle veh, SavedCar& sc) {
    ResetSavedCar(sc);
    sc.used  = true;
    sc.model = ENTITY::GET_ENTITY_MODEL(veh);
    VEHICLE::GET_VEHICLE_COLOURS(veh, &sc.primaryColor, &sc.secondaryColor);
    VEHICLE::GET_VEHICLE_EXTRA_COLOURS(veh, &sc.pearlColor, &sc.wheelColor);

    sc.hasCustomPrimary = (VEHICLE::GET_IS_VEHICLE_PRIMARY_COLOUR_CUSTOM(veh) != FALSE);
    if (sc.hasCustomPrimary) VEHICLE::GET_VEHICLE_CUSTOM_PRIMARY_COLOUR(veh, &sc.cpR, &sc.cpG, &sc.cpB);
    sc.hasCustomSecondary = (VEHICLE::GET_IS_VEHICLE_SECONDARY_COLOUR_CUSTOM(veh) != FALSE);
    if (sc.hasCustomSecondary) VEHICLE::GET_VEHICLE_CUSTOM_SECONDARY_COLOUR(veh, &sc.csR, &sc.csG, &sc.csB);
    sc.tyreSmokeEnabled = (VEHICLE::IS_TOGGLE_MOD_ON(veh, 20) != FALSE);
    if (sc.tyreSmokeEnabled) VEHICLE::GET_VEHICLE_TYRE_SMOKE_COLOR(veh, &sc.tsR, &sc.tsG, &sc.tsB);
    for (int n = 0; n < 4; ++n) sc.neonEnabled[n] = (VEHICLE::_IS_VEHICLE_NEON_LIGHT_ENABLED(veh, n) != FALSE);
    VEHICLE::_GET_VEHICLE_NEON_LIGHTS_COLOUR(veh, &sc.nR, &sc.nG, &sc.nB);

    sc.windowTint   = VEHICLE::GET_VEHICLE_WINDOW_TINT(veh);
    sc.wheelType    = VEHICLE::GET_VEHICLE_WHEEL_TYPE(veh);
    sc.customWheels = (VEHICLE::GET_VEHICLE_MOD_VARIATION(veh, 23) != FALSE);
    sc.livery       = VEHICLE::GET_VEHICLE_LIVERY(veh);
    sc.plateIndex   = VEHICLE::GET_VEHICLE_NUMBER_PLATE_TEXT_INDEX(veh);
    sc.turbo        = (VEHICLE::IS_TOGGLE_MOD_ON(veh, 18) != FALSE);
    sc.xenon        = (VEHICLE::IS_TOGGLE_MOD_ON(veh, 22) != FALSE);
    for (int m = 0; m < kNumVehicleModSlots; ++m) sc.mods[m] = VEHICLE::GET_VEHICLE_MOD(veh, m);

    const char* plate = VEHICLE::GET_VEHICLE_NUMBER_PLATE_TEXT(veh);
    if (plate) { std::strncpy(sc.plate, plate, 15); sc.plate[15] = '\0'; SanitizeCsvField(sc.plate); }
    else sc.plate[0] = '\0';
}

static bool AutoSaveParkedVehicleInGarage(int idx, Vehicle veh) {
    Property& p = g_Props[idx];
    if (p.garageCapacity <= 0 || !ENTITY::DOES_ENTITY_EXIST(veh)) return false;

    const Hash model = ENTITY::GET_ENTITY_MODEL(veh);
    char cleanPlate[16] = {};
    const char* rawPlate = VEHICLE::GET_VEHICLE_NUMBER_PLATE_TEXT(veh);
    if (rawPlate) {
        std::strncpy(cleanPlate, rawPlate, 15);
        cleanPlate[15] = '\0';
        SanitizeCsvField(cleanPlate);
    }

    int slot = -1;
    // Uu tien cap nhat dung slot neu trung bien so + model
    for (int s = 0; s < p.garageCapacity; ++s) {
        if (p.cars[s].used && p.cars[s].model == model && std::strcmp(p.cars[s].plate, cleanPlate) == 0) {
            slot = s;
            break;
        }
    }
    if (slot == -1) {
        for (int s = 0; s < p.garageCapacity; ++s) {
            if (!p.cars[s].used) { slot = s; break; }
        }
    }
    if (slot == -1) {
        ShowNotification("~y~Garage nha mat dat da day slot luu.");
        return false;
    }

    CaptureVehicleToSlot(veh, p.cars[slot]);
    SaveData();
    char msg[96];
    std::snprintf(msg, sizeof(msg), "~g~Da tu dong luu xe trong garage (Slot %d).", slot + 1);
    ShowNotification(msg);
    return true;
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
    CaptureVehicleToSlot(veh, p.cars[slot]);

    // Neu xe nay dang co blip ngoai map thi go bo
    for (int i = 0; i < kMaxOutVehicles; ++i) {
        if (g_OutVehs[i].used && g_OutVehs[i].handle == veh) {
            if (g_OutVehs[i].blip && UI::DOES_BLIP_EXIST(g_OutVehs[i].blip)) UI::REMOVE_BLIP(&g_OutVehs[i].blip);
            std::memset(&g_OutVehs[i], 0, sizeof(OutVehicle));
        }
    }

    AI::TASK_LEAVE_VEHICLE(ped, veh, 16);
    ENTITY::SET_ENTITY_AS_NO_LONGER_NEEDED(&veh);
    VEHICLE::DELETE_VEHICLE(&veh);
    SaveData();
    EnterGarage(idx);
}

// MECHANIC: Giao xe V3 toi duong gan nhat (<= 50m) - bam sat mechanic.txt
static void DeliverVehicleByMechanic(int propIdx, int slotIdx) {
    if (propIdx < 0 || propIdx >= kMaxProperties) return;
    Property& p = g_Props[propIdx];
    if (slotIdx < 0 || slotIdx >= p.garageCapacity || !p.cars[slotIdx].used) return;

    Ped ped = PLAYER::PLAYER_PED_ID();
    Vector3 pp = ENTITY::GET_ENTITY_COORDS(ped, TRUE);
    Vector3 nodePos = pp;
    float nodeHeading = ENTITY::GET_ENTITY_HEADING(ped);
    BOOL found = PATHFIND::GET_CLOSEST_VEHICLE_NODE_WITH_HEADING(pp.x, pp.y, pp.z, &nodePos, &nodeHeading, 1, 3.0f, 0.0f);
    if (!found || DistSq(pp.x, pp.y, pp.z, nodePos.x, nodePos.y, nodePos.z) > 50.0f * 50.0f) {
        ShowNotification("~r~Mechanic: Khong tim thay duong gan ban (<=50m) de giao xe!");
        PlaySoundUI("ERROR", "HUD_FRONTEND_DEFAULT_SOUNDSET");
        return;
    }

    // Chuan mechanic.txt L399-407: chan giao xe da no
    if (IsGarageVehicleDeadInWorld(propIdx, slotIdx)) {
        ShowNotification("~r~Mechanic: Xe da bi pha huy! Hay goi Mors Mutual ($500).");
        PlaySoundUI("ERROR", "HUD_FRONTEND_DEFAULT_SOUNDSET");
        return;
    }

    // Chuan mechanic.txt L459-466: xoa xe NPC chan cho trong ban kinh 5m
    Vehicle blocker = VEHICLE::GET_CLOSEST_VEHICLE(nodePos.x, nodePos.y, nodePos.z, 5.0f, 0, 70);
    if (blocker && ENTITY::DOES_ENTITY_EXIST(blocker) && !ENTITY::IS_ENTITY_A_MISSION_ENTITY(blocker)) {
        ENTITY::SET_ENTITY_AS_MISSION_ENTITY(blocker, TRUE, TRUE);
        VEHICLE::DELETE_VEHICLE(&blocker);
    }

    // Chuan mechanic.txt L467-471: neu xe dang ton tai ngoai map thi teleport lai thay vi spawn trung
    int existIdx = FindOutVehicleIndex(propIdx, slotIdx);
    if (existIdx >= 0) {
        Vehicle ev = g_OutVehs[existIdx].handle;
        ENTITY::SET_ENTITY_COORDS_NO_OFFSET(ev, nodePos.x, nodePos.y, nodePos.z + 0.5f, FALSE, FALSE, FALSE);
        ENTITY::SET_ENTITY_HEADING(ev, nodeHeading);
        VEHICLE::SET_VEHICLE_ON_GROUND_PROPERLY(ev);
        ShowNotification("~g~Mechanic: Da dua xe cua ban toi duong gan nhat!");
        PlaySoundUI("Text_Arrive_Tone", "Phone_SoundSet_Default");
        return;
    }

    const SavedCar& sc = p.cars[slotIdx];
    Vehicle v = SpawnSavedCar(sc, nodePos.x, nodePos.y, nodePos.z, nodeHeading);
    if (v && ENTITY::DOES_ENTITY_EXIST(v)) {
        VEHICLE::SET_VEHICLE_ON_GROUND_PROPERLY(v);
        RegisterOutVehicle(v, propIdx, slotIdx, GetCurrentCharIndex(), sc);
        ShowNotification("~g~Mechanic: Xe cua ban da duoc giao toi gan do!");
        PlaySoundUI("Text_Arrive_Tone", "Phone_SoundSet_Default");
    } else {
        ShowNotification("~r~Khong the giao xe luc nay.");
    }
}

static void EditGaragePlate(int propIdx, int slotIdx) {
    if (propIdx < 0 || propIdx >= kMaxProperties) return;
    Property& p = g_Props[propIdx];
    if (slotIdx < 0 || slotIdx >= p.garageCapacity || !p.cars[slotIdx].used) return;

    GAMEPLAY::DISPLAY_ONSCREEN_KEYBOARD(1, (char*)"FMMC_KEY_TIP8", (char*)"", (char*)p.cars[slotIdx].plate, (char*)"", (char*)"", (char*)"", 8);
    while (GAMEPLAY::UPDATE_ONSCREEN_KEYBOARD() == 0) scriptWait(0);
    if (GAMEPLAY::UPDATE_ONSCREEN_KEYBOARD() == 1) {
        const char* txt = GAMEPLAY::GET_ONSCREEN_KEYBOARD_RESULT();
        if (txt && txt[0] != '\0') {
            std::strncpy(p.cars[slotIdx].plate, txt, 8);
            p.cars[slotIdx].plate[8] = '\0';
            for (int k = 0; p.cars[slotIdx].plate[k] != '\0'; ++k) {
                char c = p.cars[slotIdx].plate[k];
                if (c >= 'a' && c <= 'z') p.cars[slotIdx].plate[k] = (char)(c - 32);
            }
            SanitizeCsvField(p.cars[slotIdx].plate);
            SaveData();
            ReloadGarageSpawnedCars(propIdx);
            ShowNotification("~g~Da cap nhat bien so xe!");
        }
    }
}

// ============================================================================
// GIUONG NGU & TU DO GOC THEO NHAN VAT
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
// HE THONG VE MENU (DYNASTY 8 + GARAGE 3 TANG + MECHANIC + BAO HIEM + EMAIL)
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
    DrawText2D(subtitle, bx - bw * 0.46f, by + bannerH + 0.002f, 0.29f, 255, 220, 120, 255, 1);
}

static void DrawMenuRow(float bx, float y, float bw, const char* label, bool selected) {
    if (selected) {
        GRAPHICS::DRAW_RECT(bx, y + 0.017f, bw, 0.034f, 240, 240, 240, 235);
        DrawText2D(label, bx - bw * 0.46f, y + 0.003f, 0.30f, 15, 15, 15, 255, 1);
    } else {
        GRAPHICS::DRAW_RECT(bx, y + 0.017f, bw, 0.034f, 12, 14, 18, 200);
        DrawText2D(label, bx - bw * 0.46f, y + 0.003f, 0.30f, 240, 240, 240, 255, 1);
    }
}

static void RenderMenu() {
    if (g_MenuMode == MENU_NONE) return;
    const float bx = 0.50f, by = 0.14f, bw = 0.46f;
    const float rowStart = by + 0.118f;
    const float rowStep  = 0.036f;
    const int myChar = GetCurrentCharIndex();

    // --- MENU HOP THU HOP DONG ---
    if (g_MenuMode == MENU_MAILBOX) {
        char sub[64];
        std::snprintf(sub, sizeof(sub), "Hop thu Dynasty 8 (%d hop dong)", g_MailCount);
        DrawDynastyBanner(bx, by, bw, sub);

        if (g_MailCount <= 0) {
            DrawMenuRow(bx, rowStart, bw, "Chua co hop dong mua/ban nao.", false);
            DrawMenuRow(bx, rowStart + rowStep, bw, "Quay lai", true);
            if (CONTROLS::IS_CONTROL_JUST_PRESSED(0, INPUT_CANCEL) || CONTROLS::IS_CONTROL_JUST_PRESSED(0, INPUT_SELECT)) {
                g_MenuMode = MENU_PROPERTY; g_MenuCursor = 0;
            }
            return;
        }
        const int maxVis = (g_MailCount < 8) ? g_MailCount : 8;
        for (int i = 0; i < maxVis; ++i) {
            const MailEntry& m = g_Mails[i];
            char row[96], mStr[32];
            FormatMoney(m.amount, mStr, sizeof(mStr));
            std::snprintf(row, sizeof(row), "[%s] #D8-%04d %s ($%s)", m.isPurchase ? "MUA" : "BAN", m.contractSeq, m.propName, mStr);
            DrawMenuRow(bx, rowStart + i * rowStep, bw, row, g_MenuCursor == i);
        }
        DrawMenuRow(bx, rowStart + maxVis * rowStep, bw, "Quay lai", g_MenuCursor == maxVis);
        const int totalRows = maxVis + 1;
        if (CONTROLS::IS_CONTROL_JUST_PRESSED(0, INPUT_UP))   { g_MenuCursor = (g_MenuCursor - 1 + totalRows) % totalRows; PlaySoundUI("NAV_UP_DOWN", "HUD_FRONTEND_DEFAULT_SOUNDSET"); }
        if (CONTROLS::IS_CONTROL_JUST_PRESSED(0, INPUT_DOWN)) { g_MenuCursor = (g_MenuCursor + 1) % totalRows; PlaySoundUI("NAV_UP_DOWN", "HUD_FRONTEND_DEFAULT_SOUNDSET"); }
        if (CONTROLS::IS_CONTROL_JUST_PRESSED(0, INPUT_CANCEL)) { g_MenuMode = MENU_PROPERTY; g_MenuCursor = 0; }
        if (CONTROLS::IS_CONTROL_JUST_PRESSED(0, INPUT_SELECT)) {
            if (g_MenuCursor < maxVis) { g_SelectedMailIdx = g_MenuCursor; g_MenuMode = MENU_MAIL_DETAIL; PlaySoundUI("SELECT", "HUD_FRONTEND_DEFAULT_SOUNDSET"); }
            else { g_MenuMode = MENU_PROPERTY; g_MenuCursor = 0; }
        }
        return;
    }

    if (g_MenuMode == MENU_MAIL_DETAIL) {
        if (g_SelectedMailIdx < 0 || g_SelectedMailIdx >= g_MailCount) { g_MenuMode = MENU_MAILBOX; return; }
        const MailEntry& m = g_Mails[g_SelectedMailIdx];
        char sub[64], mStr[32];
        FormatMoney(m.amount, mStr, sizeof(mStr));
        std::snprintf(sub, sizeof(sub), "%s #D8-%04d", m.isPurchase ? "HOP DONG MUA BAN" : "XAC NHAN CHUYEN NHUONG", m.contractSeq);
        DrawDynastyBanner(bx, by, bw, sub);
        GRAPHICS::DRAW_RECT(bx, rowStart + 0.128f, bw, 0.256f, 12, 16, 22, 235);
        char l1[96], l2[96], l3[96], l4[112], l5[112], l6[96];
        std::snprintf(l1, sizeof(l1), "Tu: Dynasty 8 Real Estate <contracts@dynasty8.ls>");
        std::snprintf(l2, sizeof(l2), "Thoi gian: %s", m.timestamp);
        std::snprintf(l3, sizeof(l3), "Chu so huu / Nhan vat: %s", m.ownerName);
        std::snprintf(l4, sizeof(l4), "Tai san: %s", m.propName);
        std::snprintf(l5, sizeof(l5), "Vi tri: %s", m.location);
        std::snprintf(l6, sizeof(l6), "Gia tri: $%s  |  %s", mStr, m.isPurchase ? "DA SANG TEN & MO KHOA" : "DA CHUYEN NHUONG");
        DrawText2D(l1, bx - bw * 0.46f, rowStart + 0.012f, 0.27f, 160, 220, 255, 255, 1);
        DrawText2D(l2, bx - bw * 0.46f, rowStart + 0.044f, 0.27f, 200, 200, 200, 255, 1);
        DrawText2D(l3, bx - bw * 0.46f, rowStart + 0.080f, 0.29f, 255, 255, 255, 255, 1);
        DrawText2D(l4, bx - bw * 0.46f, rowStart + 0.114f, 0.29f, 120, 255, 150, 255, 1);
        DrawText2D(l5, bx - bw * 0.46f, rowStart + 0.148f, 0.26f, 235, 235, 235, 255, 1);
        DrawText2D(l6, bx - bw * 0.46f, rowStart + 0.186f, 0.29f, 255, 220, 120, 255, 1);
        DrawText2D("Bam A/B de quay lai hop thu", bx, rowStart + 0.226f, 0.25f, 180, 180, 180, 255, 0);
        if (CONTROLS::IS_CONTROL_JUST_PRESSED(0, INPUT_CANCEL) || CONTROLS::IS_CONTROL_JUST_PRESSED(0, INPUT_SELECT)) {
            g_MenuMode = MENU_MAILBOX; g_MenuCursor = g_SelectedMailIdx;
            PlaySoundUI("BACK", "HUD_FRONTEND_DEFAULT_SOUNDSET");
        }
        return;
    }

    // --- MENU DIEN THOAI F5 (0x74) — 3 DANH BA IFRUIT CHUAN MECHANIC.TXT ---
    if (g_MenuMode == MENU_PHONE) {
        DrawDynastyBanner(bx, by, bw, "iFruit — Danh ba Dich vu");
        const char* items[4] = {
            "Mechanic (Tho giao xe)",
            "Mors Mutual Insurance ($500)",
            "Dynasty 8 Real Estate",
            "Dong dien thoai"
        };
        for (int i = 0; i < 4; ++i) DrawMenuRow(bx, rowStart + i * rowStep, bw, items[i], g_MenuCursor == i);
        if (CONTROLS::IS_CONTROL_JUST_PRESSED(0, INPUT_UP))   { g_MenuCursor = (g_MenuCursor - 1 + 4) % 4; PlaySoundUI("NAV_UP_DOWN", "HUD_FRONTEND_DEFAULT_SOUNDSET"); }
        if (CONTROLS::IS_CONTROL_JUST_PRESSED(0, INPUT_DOWN)) { g_MenuCursor = (g_MenuCursor + 1) % 4; PlaySoundUI("NAV_UP_DOWN", "HUD_FRONTEND_DEFAULT_SOUNDSET"); }
        if (CONTROLS::IS_CONTROL_JUST_PRESSED(0, INPUT_CANCEL)) CloseMenu();
        if (CONTROLS::IS_CONTROL_JUST_PRESSED(0, INPUT_SELECT)) {
            g_MenuFromPhone = true;
            if (g_MenuCursor == 0)      { g_MenuMode = MENU_MECHANIC_PROP; g_MenuCursor = 0; PlaySoundUI("SELECT", "HUD_FRONTEND_DEFAULT_SOUNDSET"); }
            else if (g_MenuCursor == 1) { g_MenuMode = MENU_INSURANCE; g_MenuCursor = 0; PlaySoundUI("SELECT", "HUD_FRONTEND_DEFAULT_SOUNDSET"); }
            else if (g_MenuCursor == 2) { g_MenuMode = MENU_D8_PHONE; g_MenuCursor = 0; PlaySoundUI("SELECT", "HUD_FRONTEND_DEFAULT_SOUNDSET"); }
            else CloseMenu();
        }
        return;
    }

    if (g_MenuMode == MENU_D8_PHONE) {
        DrawDynastyBanner(bx, by, bw, "Dynasty 8 Real Estate");
        const char* items[3] = { "Mua bat dong san", "Ban bat dong san (99.5%)", "Quay lai" };
        for (int i = 0; i < 3; ++i) DrawMenuRow(bx, rowStart + i * rowStep, bw, items[i], g_MenuCursor == i);
        if (CONTROLS::IS_CONTROL_JUST_PRESSED(0, INPUT_UP))   { g_MenuCursor = (g_MenuCursor - 1 + 3) % 3; PlaySoundUI("NAV_UP_DOWN", "HUD_FRONTEND_DEFAULT_SOUNDSET"); }
        if (CONTROLS::IS_CONTROL_JUST_PRESSED(0, INPUT_DOWN)) { g_MenuCursor = (g_MenuCursor + 1) % 3; PlaySoundUI("NAV_UP_DOWN", "HUD_FRONTEND_DEFAULT_SOUNDSET"); }
        if (CONTROLS::IS_CONTROL_JUST_PRESSED(0, INPUT_CANCEL)) { g_MenuMode = MENU_PHONE; g_MenuCursor = 2; }
        if (CONTROLS::IS_CONTROL_JUST_PRESSED(0, INPUT_SELECT)) {
            if (g_MenuCursor == 0)      { g_MenuMode = MENU_D8_BUY; g_MenuCursor = 0; PlaySoundUI("SELECT", "HUD_FRONTEND_DEFAULT_SOUNDSET"); }
            else if (g_MenuCursor == 1) { g_MenuMode = MENU_D8_SELL; g_MenuCursor = 0; PlaySoundUI("SELECT", "HUD_FRONTEND_DEFAULT_SOUNDSET"); }
            else { g_MenuMode = MENU_PHONE; g_MenuCursor = 2; }
        }
        return;
    }

    if (g_MenuMode == MENU_D8_BUY) {
        DrawDynastyBanner(bx, by, bw, "Dynasty 8 — Mua nha");
        int indices[kMaxProperties]; int count = 0;
        for (int i = 0; i < kMaxProperties; ++i) {
            if (g_Props[i].ownerChar == -1) {
                char row[96], mBuf[32];
                FormatMoney(g_Props[i].price, mBuf, sizeof(mBuf));
                std::snprintf(row, sizeof(row), "%s ($%s)", g_Props[i].name, mBuf);
                DrawMenuRow(bx, rowStart + count * rowStep, bw, row, g_MenuCursor == count);
                indices[count++] = i;
            }
        }
        DrawMenuRow(bx, rowStart + count * rowStep, bw, "Quay lai", g_MenuCursor == count);
        int totalRows = count + 1;
        if (CONTROLS::IS_CONTROL_JUST_PRESSED(0, INPUT_UP))   { g_MenuCursor = (g_MenuCursor - 1 + totalRows) % totalRows; PlaySoundUI("NAV_UP_DOWN", "HUD_FRONTEND_DEFAULT_SOUNDSET"); }
        if (CONTROLS::IS_CONTROL_JUST_PRESSED(0, INPUT_DOWN)) { g_MenuCursor = (g_MenuCursor + 1) % totalRows; PlaySoundUI("NAV_UP_DOWN", "HUD_FRONTEND_DEFAULT_SOUNDSET"); }
        if (CONTROLS::IS_CONTROL_JUST_PRESSED(0, INPUT_CANCEL)) { g_MenuMode = MENU_D8_PHONE; g_MenuCursor = 0; }
        if (CONTROLS::IS_CONTROL_JUST_PRESSED(0, INPUT_SELECT)) {
            if (g_MenuCursor < count) {
                Property& p = g_Props[indices[g_MenuCursor]];
                if (GetCharCash(myChar) >= p.price) {
                    AddCharCash(myChar, -p.price);
                    p.ownerChar = myChar;
                    if (p.hasGateLock) {
                        LockNearbyGateProps(p.gatePos, p.lockZoneRadius, false);
                        if (p.garageCapacity > 0) LockNearbyGateProps(p.garInPos, p.lockZoneRadius, false);
                        p.lastGateLocked = false;
                    }
                    SaveData();
                    SendPropertyContractMail(p, myChar, true, p.price);
                    RefreshBlips();
                    PlaySoundUI("PROPERTY_PURCHASE", "HUD_AWARDS");
                } else {
                    ShowNotification("~r~Khong du tien de mua bat dong san nay!");
                }
                CloseMenu();
            } else { g_MenuMode = MENU_D8_PHONE; g_MenuCursor = 0; }
        }
        return;
    }

    if (g_MenuMode == MENU_D8_SELL) {
        DrawDynastyBanner(bx, by, bw, "Dynasty 8 — Ban nha");
        int indices[kMaxProperties]; int count = 0;
        for (int i = 0; i < kMaxProperties; ++i) {
            if (g_Props[i].ownerChar == myChar) {
                int refund = (int)std::llround((double)g_Props[i].price * (double)kSellRefundRate);
                char row[96], mBuf[32];
                FormatMoney(refund, mBuf, sizeof(mBuf));
                std::snprintf(row, sizeof(row), "%s (+$%s)", g_Props[i].name, mBuf);
                DrawMenuRow(bx, rowStart + count * rowStep, bw, row, g_MenuCursor == count);
                indices[count++] = i;
            }
        }
        DrawMenuRow(bx, rowStart + count * rowStep, bw, "Quay lai", g_MenuCursor == count);
        int totalRows = count + 1;
        if (CONTROLS::IS_CONTROL_JUST_PRESSED(0, INPUT_UP))   { g_MenuCursor = (g_MenuCursor - 1 + totalRows) % totalRows; PlaySoundUI("NAV_UP_DOWN", "HUD_FRONTEND_DEFAULT_SOUNDSET"); }
        if (CONTROLS::IS_CONTROL_JUST_PRESSED(0, INPUT_DOWN)) { g_MenuCursor = (g_MenuCursor + 1) % totalRows; PlaySoundUI("NAV_UP_DOWN", "HUD_FRONTEND_DEFAULT_SOUNDSET"); }
        if (CONTROLS::IS_CONTROL_JUST_PRESSED(0, INPUT_CANCEL)) { g_MenuMode = MENU_D8_PHONE; g_MenuCursor = 1; }
        if (CONTROLS::IS_CONTROL_JUST_PRESSED(0, INPUT_SELECT)) {
            if (g_MenuCursor < count) {
                Property& p = g_Props[indices[g_MenuCursor]];
                int refund = (int)std::llround((double)p.price * (double)kSellRefundRate);
                AddCharCash(myChar, refund);
                p.ownerChar = -1;
                if (p.hasGateLock) {
                    LockNearbyGateProps(p.gatePos, p.lockZoneRadius, true);
                    if (p.garageCapacity > 0) LockNearbyGateProps(p.garInPos, p.lockZoneRadius, true);
                    p.lastGateLocked = true;
                }
                SaveData();
                RefreshBlips();
                PlaySoundUI("PROPERTY_PURCHASE", "HUD_AWARDS");
                SendPropertyContractMail(p, myChar, false, refund);
                CloseMenu();
            } else { g_MenuMode = MENU_D8_PHONE; g_MenuCursor = 1; }
        }
        return;
    }

    // --- MENU MECHANIC (GIAO XE DEN DUONG <= 50m) ---
    if (g_MenuMode == MENU_MECHANIC_PROP) {
        DrawDynastyBanner(bx, by, bw, "Mechanic — Chon Garage co xe");
        int indices[kMaxProperties]; int count = 0;
        for (int i = 0; i < kMaxProperties; ++i) {
            if (g_Props[i].ownerChar == myChar && g_Props[i].garageCapacity > 0) {
                int usedCars = 0;
                for (int s = 0; s < g_Props[i].garageCapacity; ++s) if (g_Props[i].cars[s].used) ++usedCars;
                if (usedCars > 0) {
                    char row[80];
                    std::snprintf(row, sizeof(row), "%s (%d xe)", g_Props[i].name, usedCars);
                    DrawMenuRow(bx, rowStart + count * rowStep, bw, row, g_MenuCursor == count);
                    indices[count++] = i;
                }
            }
        }
        if (count == 0) {
            DrawMenuRow(bx, rowStart, bw, "Chua co xe nao trong Garage.", false);
            DrawMenuRow(bx, rowStart + rowStep, bw, "Quay lai", true);
            if (CONTROLS::IS_CONTROL_JUST_PRESSED(0, INPUT_CANCEL) || CONTROLS::IS_CONTROL_JUST_PRESSED(0, INPUT_SELECT)) {
                if (g_MenuFromPhone) { g_MenuMode = MENU_PHONE; g_MenuCursor = 0; } else { g_MenuMode = MENU_PROPERTY; g_MenuCursor = 0; }
            }
            return;
        }
        DrawMenuRow(bx, rowStart + count * rowStep, bw, "Quay lai", g_MenuCursor == count);
        int totalRows = count + 1;
        if (CONTROLS::IS_CONTROL_JUST_PRESSED(0, INPUT_UP))   { g_MenuCursor = (g_MenuCursor - 1 + totalRows) % totalRows; PlaySoundUI("NAV_UP_DOWN", "HUD_FRONTEND_DEFAULT_SOUNDSET"); }
        if (CONTROLS::IS_CONTROL_JUST_PRESSED(0, INPUT_DOWN)) { g_MenuCursor = (g_MenuCursor + 1) % totalRows; PlaySoundUI("NAV_UP_DOWN", "HUD_FRONTEND_DEFAULT_SOUNDSET"); }
        if (CONTROLS::IS_CONTROL_JUST_PRESSED(0, INPUT_CANCEL)) { if (g_MenuFromPhone) { g_MenuMode = MENU_PHONE; g_MenuCursor = 0; } else { g_MenuMode = MENU_PROPERTY; g_MenuCursor = 0; } }
        if (CONTROLS::IS_CONTROL_JUST_PRESSED(0, INPUT_SELECT)) {
            if (g_MenuCursor < count) { g_MechPropIdx = indices[g_MenuCursor]; g_MenuCursor = 0; g_MenuMode = MENU_MECHANIC_CAR; PlaySoundUI("SELECT", "HUD_FRONTEND_DEFAULT_SOUNDSET"); }
            else { if (g_MenuFromPhone) { g_MenuMode = MENU_PHONE; g_MenuCursor = 0; } else { g_MenuMode = MENU_PROPERTY; g_MenuCursor = 0; } }
        }
        return;
    }

    if (g_MenuMode == MENU_MECHANIC_CAR) {
        Property& mp = g_Props[g_MechPropIdx];
        DrawDynastyBanner(bx, by, bw, "Mechanic — Chon xe giao toi");
        int slots[kMaxCarsPerGarage]; int count = 0;
        for (int s = 0; s < mp.garageCapacity; ++s) {
            if (!mp.cars[s].used) continue;
            char row[64];
            bool isDead = IsGarageVehicleDeadInWorld(g_MechPropIdx, s);
            if (isDead) std::snprintf(row, sizeof(row), "%d. [%s] (DA NO - Goi bao hiem)", s + 1, mp.cars[s].plate[0] ? mp.cars[s].plate : "XE");
            else        std::snprintf(row, sizeof(row), "%d. Giao xe [%s]", s + 1, mp.cars[s].plate[0] ? mp.cars[s].plate : "KHONG BIEN");
            DrawMenuRow(bx, rowStart + count * rowStep, bw, row, g_MenuCursor == count);
            slots[count++] = s;
        }
        DrawMenuRow(bx, rowStart + count * rowStep, bw, "Quay lai", g_MenuCursor == count);
        int totalRows = count + 1;
        if (CONTROLS::IS_CONTROL_JUST_PRESSED(0, INPUT_UP))   { g_MenuCursor = (g_MenuCursor - 1 + totalRows) % totalRows; PlaySoundUI("NAV_UP_DOWN", "HUD_FRONTEND_DEFAULT_SOUNDSET"); }
        if (CONTROLS::IS_CONTROL_JUST_PRESSED(0, INPUT_DOWN)) { g_MenuCursor = (g_MenuCursor + 1) % totalRows; PlaySoundUI("NAV_UP_DOWN", "HUD_FRONTEND_DEFAULT_SOUNDSET"); }
        if (CONTROLS::IS_CONTROL_JUST_PRESSED(0, INPUT_CANCEL)) { g_MenuMode = MENU_MECHANIC_PROP; g_MenuCursor = 0; }
        if (CONTROLS::IS_CONTROL_JUST_PRESSED(0, INPUT_SELECT)) {
            if (g_MenuCursor < count) { DeliverVehicleByMechanic(g_MechPropIdx, slots[g_MenuCursor]); CloseMenu(); }
            else { g_MenuMode = MENU_MECHANIC_PROP; g_MenuCursor = 0; }
        }
        return;
    }

    // --- MENU BAO HIEM MORS MUTUAL ($500) ---
    if (g_MenuMode == MENU_INSURANCE) {
        DrawDynastyBanner(bx, by, bw, "Mors Mutual Insurance ($500)");
        int outIdx[kMaxOutVehicles]; int count = 0;
        for (int i = 0; i < kMaxOutVehicles; ++i) {
            OutVehicle& ov = g_OutVehs[i];
            if (!ov.used || ov.ownerChar != myChar) continue;
            bool dead = (!ov.handle || !ENTITY::DOES_ENTITY_EXIST(ov.handle) || ENTITY::IS_ENTITY_DEAD(ov.handle));
            if (dead) {
                char row[80];
                std::snprintf(row, sizeof(row), "Phuc hoi [%s] ($%d)", ov.snapshot.plate[0] ? ov.snapshot.plate : "XE CA NHAN", kInsuranceFee);
                DrawMenuRow(bx, rowStart + count * rowStep, bw, row, g_MenuCursor == count);
                outIdx[count++] = i;
            }
        }
        if (count == 0) {
            DrawMenuRow(bx, rowStart, bw, "Khong co xe nao can boi thuong.", false);
            DrawMenuRow(bx, rowStart + rowStep, bw, "Quay lai", true);
            if (CONTROLS::IS_CONTROL_JUST_PRESSED(0, INPUT_CANCEL) || CONTROLS::IS_CONTROL_JUST_PRESSED(0, INPUT_SELECT)) {
                if (g_MenuFromPhone) { g_MenuMode = MENU_PHONE; g_MenuCursor = 1; } else { g_MenuMode = MENU_PROPERTY; g_MenuCursor = 0; }
            }
            return;
        }
        DrawMenuRow(bx, rowStart + count * rowStep, bw, "Quay lai", g_MenuCursor == count);
        int totalRows = count + 1;
        if (CONTROLS::IS_CONTROL_JUST_PRESSED(0, INPUT_UP))   { g_MenuCursor = (g_MenuCursor - 1 + totalRows) % totalRows; PlaySoundUI("NAV_UP_DOWN", "HUD_FRONTEND_DEFAULT_SOUNDSET"); }
        if (CONTROLS::IS_CONTROL_JUST_PRESSED(0, INPUT_DOWN)) { g_MenuCursor = (g_MenuCursor + 1) % totalRows; PlaySoundUI("NAV_UP_DOWN", "HUD_FRONTEND_DEFAULT_SOUNDSET"); }
        if (CONTROLS::IS_CONTROL_JUST_PRESSED(0, INPUT_CANCEL)) { if (g_MenuFromPhone) { g_MenuMode = MENU_PHONE; g_MenuCursor = 1; } else { g_MenuMode = MENU_PROPERTY; g_MenuCursor = 0; } }
        if (CONTROLS::IS_CONTROL_JUST_PRESSED(0, INPUT_SELECT)) {
            if (g_MenuCursor < count) {
                OutVehicle& ov = g_OutVehs[outIdx[g_MenuCursor]];
                if (ov.propIdx < 0 || ov.propIdx >= kMaxProperties || ov.slotIdx < 0 || ov.slotIdx >= kMaxCarsPerGarage) {
                    ShowNotification("~r~Du lieu xe khong hop le!");
                } else if (GetCharCash(myChar) < kInsuranceFee) {
                    ShowNotification("~r~Khong du $500 de boi thuong xe!");
                } else {
                    // Chuan mechanic.txt L549-555: xoa blip, xoa xac xe, tru $500 (ban goc luon nam trong Garage)
                    Property& p = g_Props[ov.propIdx];
                    if (!p.cars[ov.slotIdx].used) {
                        p.cars[ov.slotIdx] = ov.snapshot;
                        SaveData();
                    }
                    AddCharCash(myChar, -kInsuranceFee);
                    if (ov.blip && UI::DOES_BLIP_EXIST(ov.blip)) UI::REMOVE_BLIP(&ov.blip);
                    if (ov.handle && ENTITY::DOES_ENTITY_EXIST(ov.handle)) VEHICLE::DELETE_VEHICLE(&ov.handle);
                    std::memset(&ov, 0, sizeof(OutVehicle));
                    ShowNotification("~g~Mors Mutual: Xe da san sang trong Garage (-$500)!");
                }
                CloseMenu();
            } else { if (g_MenuFromPhone) { g_MenuMode = MENU_PHONE; g_MenuCursor = 1; } else { g_MenuMode = MENU_PROPERTY; g_MenuCursor = 0; } }
        }
        return;
    }

    // --- TU DO CA NHAN ---
    if (g_MenuMode == MENU_WARDROBE) {
        Ped ped = PLAYER::PLAYER_PED_ID();
        char title[64];
        std::snprintf(title, sizeof(title), "Tu do (%s) - Trai/Phai de doi", GetCharName(myChar));
        GRAPHICS::DRAW_RECT(bx, by + 0.042f, bw, 0.068f, 24, 34, 48, 240);
        DrawText2D("TU DO CA NHAN", bx, by + 0.020f, 0.44f, 255, 255, 255, 255, 0);
        GRAPHICS::DRAW_RECT(bx, by + 0.095f, bw, 0.032f, 0, 0, 0, 235);
        DrawText2D(title, bx - bw * 0.46f, by + 0.081f, 0.28f, 180, 220, 255, 255, 1);

        const int totalRows = 10;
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
    bool owned = (p.ownerChar == myChar);

    // --- MENU DYNASTY 8 CHINH ---
    if (g_MenuMode == MENU_PROPERTY) {
        DrawDynastyBanner(bx, by, bw, p.name);
        static char mailRow[64], sellRow[64], styleRow[64], buyRow[96], mStr[32];
        std::snprintf(mailRow, sizeof(mailRow), "Hop thu hop dong (%d email)", g_MailCount);

        if (!owned) {
            FormatMoney(p.price, mStr, sizeof(mStr));
            std::snprintf(buyRow, sizeof(buyRow), "Mua can ho ($%s)", mStr);
            DrawMenuRow(bx, rowStart + 0 * rowStep, bw, buyRow, g_MenuCursor == 0);
            DrawMenuRow(bx, rowStart + 1 * rowStep, bw, mailRow, g_MenuCursor == 1);
            DrawMenuRow(bx, rowStart + 2 * rowStep, bw, "Dong menu", g_MenuCursor == 2);
            if (CONTROLS::IS_CONTROL_JUST_PRESSED(0, INPUT_UP))   { g_MenuCursor = (g_MenuCursor - 1 + 3) % 3; PlaySoundUI("NAV_UP_DOWN", "HUD_FRONTEND_DEFAULT_SOUNDSET"); }
            if (CONTROLS::IS_CONTROL_JUST_PRESSED(0, INPUT_DOWN)) { g_MenuCursor = (g_MenuCursor + 1) % 3; PlaySoundUI("NAV_UP_DOWN", "HUD_FRONTEND_DEFAULT_SOUNDSET"); }
            if (CONTROLS::IS_CONTROL_JUST_PRESSED(0, INPUT_CANCEL)) CloseMenu();
            if (CONTROLS::IS_CONTROL_JUST_PRESSED(0, INPUT_SELECT)) {
                if (g_MenuCursor == 0) {
                    if (GetCharCash(myChar) >= p.price) {
                        AddCharCash(myChar, -p.price);
                        p.ownerChar = myChar;
                        if (p.hasGateLock) {
                            LockNearbyGateProps(p.gatePos, p.lockZoneRadius, false);
                            if (p.garageCapacity > 0) LockNearbyGateProps(p.garInPos, p.lockZoneRadius, false);
                            p.lastGateLocked = false;
                        }
                        SaveData(); RefreshBlips();
                        PlaySoundUI("PROPERTY_PURCHASE", "HUD_AWARDS");
                        SendPropertyContractMail(p, myChar, true, p.price);
                    } else {
                        PlaySoundUI("ERROR", "HUD_FRONTEND_DEFAULT_SOUNDSET");
                        ShowNotification("~r~Khong du tien mua can ho nay!");
                    }
                    CloseMenu();
                } else if (g_MenuCursor == 1) { g_MenuMode = MENU_MAILBOX; g_MenuCursor = 0; PlaySoundUI("SELECT", "HUD_FRONTEND_DEFAULT_SOUNDSET"); }
                else CloseMenu();
            }
        } else {
            const char* labels[8];
            int actions[8]; // 0=Enter,1=Garage,2=IPL,3=Mechanic,4=Insurance,5=Mailbox,6=Sell,7=Close
            int count = 0;
            if (p.useElevator) { labels[count] = "Vao can ho (thang may)"; actions[count++] = 0; }
            else               { labels[count] = "Vao nha (Mo cong / Di qua)"; actions[count++] = 0; }
            if (p.garageCapacity > 0) {
                labels[count] = (p.garageCapacity == 6) ? "Vao Garage 6 xe" : "Vao Garage 10 xe";
                actions[count++] = 1;
            }
            if (p.supportsIpl) {
                std::snprintf(styleRow, sizeof(styleRow), "Doi phong cach IPL (%s)", kPenthouseStyleNames[p.styleIdx]);
                labels[count] = styleRow; actions[count++] = 2;
            }
            labels[count] = "Goi tho giao xe (Mechanic)"; actions[count++] = 3;
            labels[count] = "Bao hiem Mors Mutual ($500)"; actions[count++] = 4;
            labels[count] = mailRow; actions[count++] = 5;
            FormatMoney((int)std::llround((double)p.price * (double)kSellRefundRate), mStr, sizeof(mStr));
            std::snprintf(sellRow, sizeof(sellRow), "Ban nha (+$%s)", mStr);
            labels[count] = sellRow; actions[count++] = 6;
            labels[count] = "Dong menu"; actions[count++] = 7;

            for (int i = 0; i < count; ++i) DrawMenuRow(bx, rowStart + i * rowStep, bw, labels[i], g_MenuCursor == i);
            if (CONTROLS::IS_CONTROL_JUST_PRESSED(0, INPUT_UP))   { g_MenuCursor = (g_MenuCursor - 1 + count) % count; PlaySoundUI("NAV_UP_DOWN", "HUD_FRONTEND_DEFAULT_SOUNDSET"); }
            if (CONTROLS::IS_CONTROL_JUST_PRESSED(0, INPUT_DOWN)) { g_MenuCursor = (g_MenuCursor + 1) % count; PlaySoundUI("NAV_UP_DOWN", "HUD_FRONTEND_DEFAULT_SOUNDSET"); }
            if (CONTROLS::IS_CONTROL_JUST_PRESSED(0, INPUT_CANCEL)) CloseMenu();
            if (CONTROLS::IS_CONTROL_JUST_PRESSED(0, INPUT_SELECT)) {
                int act = actions[g_MenuCursor];
                if (act == 0) EnterApartment(g_SelectedIdx);
                else if (act == 1) EnterGarage(g_SelectedIdx);
                else if (act == 2) { g_MenuMode = MENU_STYLE; g_MenuCursor = p.styleIdx; }
                else if (act == 3) { g_MenuMode = MENU_MECHANIC_PROP; g_MenuCursor = 0; PlaySoundUI("SELECT", "HUD_FRONTEND_DEFAULT_SOUNDSET"); }
                else if (act == 4) { g_MenuMode = MENU_INSURANCE; g_MenuCursor = 0; PlaySoundUI("SELECT", "HUD_FRONTEND_DEFAULT_SOUNDSET"); }
                else if (act == 5) { g_MenuMode = MENU_MAILBOX; g_MenuCursor = 0; PlaySoundUI("SELECT", "HUD_FRONTEND_DEFAULT_SOUNDSET"); }
                else if (act == 6) {
                    int refund = (int)std::llround((double)p.price * (double)kSellRefundRate);
                    AddCharCash(myChar, refund);
                    p.ownerChar = -1;
                    if (p.hasGateLock) {
                        LockNearbyGateProps(p.gatePos, p.lockZoneRadius, true);
                        if (p.garageCapacity > 0) LockNearbyGateProps(p.garInPos, p.lockZoneRadius, true);
                        p.lastGateLocked = true;
                    }
                    SaveData(); RefreshBlips();
                    PlaySoundUI("PROPERTY_PURCHASE", "HUD_AWARDS");
                    SendPropertyContractMail(p, myChar, false, refund);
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
        if (CONTROLS::IS_CONTROL_JUST_PRESSED(0, INPUT_SELECT)) { ApplyPenthouseStyle(g_SelectedIdx, g_MenuCursor); CloseMenu(); }
    }
    // --- QUAN LY GARAGE 3 TANG GOC TENCAR.TXT (Mgmt -> Opt -> Move) ---
    else if (g_MenuMode == MENU_GARAGE_MGMT) {
        DrawDynastyBanner(bx, by, bw, "Quan ly xe (Chon o de tuy chinh)");
        int cap = p.garageCapacity;
        DrawSafeMarker(g_GarageMarkerPos.x, g_GarageMarkerPos.y, g_GarageMarkerPos.z, 255, 220, 60, 175, 2.2f);
        for (int s = 0; s < cap; ++s) {
            char row[64];
            if (p.cars[s].used) std::snprintf(row, sizeof(row), "%d. [%s]", s + 1, p.cars[s].plate[0] ? p.cars[s].plate : "KHONG BIEN");
            else                std::snprintf(row, sizeof(row), "%d. (Trong)", s + 1);
            DrawMenuRow(bx, rowStart + s * rowStep, bw, row, g_MenuCursor == s);
        }
        if (CONTROLS::IS_CONTROL_JUST_PRESSED(0, INPUT_UP))   { g_MenuCursor = (g_MenuCursor - 1 + cap) % cap; UpdateGarageCamTarget(g_SelectedIdx, g_MenuCursor); PlaySoundUI("NAV_UP_DOWN", "HUD_FRONTEND_DEFAULT_SOUNDSET"); }
        if (CONTROLS::IS_CONTROL_JUST_PRESSED(0, INPUT_DOWN)) { g_MenuCursor = (g_MenuCursor + 1) % cap; UpdateGarageCamTarget(g_SelectedIdx, g_MenuCursor); PlaySoundUI("NAV_UP_DOWN", "HUD_FRONTEND_DEFAULT_SOUNDSET"); }
        if (CONTROLS::IS_CONTROL_JUST_PRESSED(0, INPUT_CANCEL)) CloseMenu();
        if (CONTROLS::IS_CONTROL_JUST_PRESSED(0, INPUT_SELECT)) {
            if (p.cars[g_MenuCursor].used) { g_SelectedSlot = g_MenuCursor; g_MenuCursor = 0; g_MenuMode = MENU_GARAGE_OPT; PlaySoundUI("SELECT", "HUD_FRONTEND_DEFAULT_SOUNDSET"); }
            else ShowNotification("~r~O nay dang trong.");
        }
    } else if (g_MenuMode == MENU_GARAGE_OPT) {
        DrawDynastyBanner(bx, by, bw, "Tuy chon xe trong Garage");
        DrawSafeMarker(g_GarageMarkerPos.x, g_GarageMarkerPos.y, g_GarageMarkerPos.z, 255, 220, 60, 175, 2.2f);
        static const char* const opts[5] = {
            "Lay xe ra duong",
            "Chuyen cho / Hoan doi o xe",
            "Doi bien so xe",
            "Xoa xe khoi Garage",
            "Quay lai"
        };
        for (int i = 0; i < 5; ++i) DrawMenuRow(bx, rowStart + i * rowStep, bw, opts[i], g_MenuCursor == i);
        if (CONTROLS::IS_CONTROL_JUST_PRESSED(0, INPUT_UP))   { g_MenuCursor = (g_MenuCursor - 1 + 5) % 5; PlaySoundUI("NAV_UP_DOWN", "HUD_FRONTEND_DEFAULT_SOUNDSET"); }
        if (CONTROLS::IS_CONTROL_JUST_PRESSED(0, INPUT_DOWN)) { g_MenuCursor = (g_MenuCursor + 1) % 5; PlaySoundUI("NAV_UP_DOWN", "HUD_FRONTEND_DEFAULT_SOUNDSET"); }
        if (CONTROLS::IS_CONTROL_JUST_PRESSED(0, INPUT_CANCEL)) { g_MenuMode = MENU_GARAGE_MGMT; g_MenuCursor = g_SelectedSlot; }
        if (CONTROLS::IS_CONTROL_JUST_PRESSED(0, INPUT_SELECT)) {
            if (g_MenuCursor == 0)      ExitGarage(g_SelectedSlot);
            else if (g_MenuCursor == 1) { g_MenuMode = MENU_GARAGE_MOVE; g_MenuCursor = g_SelectedSlot; UpdateGarageCamTarget(g_SelectedIdx, g_MenuCursor); }
            else if (g_MenuCursor == 2) { EditGaragePlate(g_SelectedIdx, g_SelectedSlot); g_MenuMode = MENU_GARAGE_MGMT; g_MenuCursor = g_SelectedSlot; }
            else if (g_MenuCursor == 3) {
                ResetSavedCar(p.cars[g_SelectedSlot]);
                SaveData(); ReloadGarageSpawnedCars(g_SelectedIdx);
                ShowNotification("~r~Da xoa xe khoi Garage.");
                g_MenuMode = MENU_GARAGE_MGMT; g_MenuCursor = g_SelectedSlot;
            } else { g_MenuMode = MENU_GARAGE_MGMT; g_MenuCursor = g_SelectedSlot; }
        }
    } else if (g_MenuMode == MENU_GARAGE_MOVE) {
        DrawDynastyBanner(bx, by, bw, "Chon o de chuyen / hoan doi");
        int cap = p.garageCapacity;
        DrawSafeMarker(g_GarageMarkerPos.x, g_GarageMarkerPos.y, g_GarageMarkerPos.z, 80, 255, 120, 185, 2.2f);
        for (int s = 0; s < cap; ++s) {
            char row[64];
            if (p.cars[s].used) std::snprintf(row, sizeof(row), "%d. Hoan doi [%s]", s + 1, p.cars[s].plate[0] ? p.cars[s].plate : "KHONG BIEN");
            else                std::snprintf(row, sizeof(row), "%d. Chuyen vao o trong", s + 1);
            DrawMenuRow(bx, rowStart + s * rowStep, bw, row, g_MenuCursor == s);
        }
        if (CONTROLS::IS_CONTROL_JUST_PRESSED(0, INPUT_UP))   { g_MenuCursor = (g_MenuCursor - 1 + cap) % cap; UpdateGarageCamTarget(g_SelectedIdx, g_MenuCursor); PlaySoundUI("NAV_UP_DOWN", "HUD_FRONTEND_DEFAULT_SOUNDSET"); }
        if (CONTROLS::IS_CONTROL_JUST_PRESSED(0, INPUT_DOWN)) { g_MenuCursor = (g_MenuCursor + 1) % cap; UpdateGarageCamTarget(g_SelectedIdx, g_MenuCursor); PlaySoundUI("NAV_UP_DOWN", "HUD_FRONTEND_DEFAULT_SOUNDSET"); }
        if (CONTROLS::IS_CONTROL_JUST_PRESSED(0, INPUT_CANCEL)) { g_MenuMode = MENU_GARAGE_OPT; g_MenuCursor = 1; }
        if (CONTROLS::IS_CONTROL_JUST_PRESSED(0, INPUT_SELECT)) {
            if (g_MenuCursor != g_SelectedSlot) {
                SavedCar tmp = p.cars[g_MenuCursor];
                p.cars[g_MenuCursor] = p.cars[g_SelectedSlot];
                p.cars[g_SelectedSlot] = tmp;
                SaveData(); ReloadGarageSpawnedCars(g_SelectedIdx);
                ShowNotification("~g~Da chuyen / hoan doi vi tri xe!");
            }
            g_MenuMode = MENU_GARAGE_MGMT;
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
    LoadMailbox();
    g_Chuong2Save = Chuong2::SaveSystem(ResolveChuong2SavePath());
    g_Chuong2Save.Load(Chuong2::State());
    g_Chuong2Apts.RegisterZones(g_Chuong2Streamer);
    Chuong2::State().currentCharacter = static_cast<Chuong2::CharacterId>(GetCurrentCharIndex());
    SyncOwnershipToChuong2();
    RefreshBlips();
    ShowNotification("~g~Chuong 2: SPA II V3 (Mechanic + Bao hiem + Garage 3 tang) san sang!");

    int lastChar = GetCurrentCharIndex();
    DWORD lastSlowTick = 0;

    while (true) {
        scriptWait(0);

        if (!CanInteract()) {
            UpdateMissionAndVehicleBlips(PLAYER::PLAYER_PED_ID(), false);
            CloseMenu();
            continue;
        }

        DWORD now = GAMEPLAY::GET_GAME_TIMER();
        g_Chuong2Streamer.Tick(Chuong2::State());
        g_Chuong2Lifestyle.Tick(Chuong2::State(), g_Chuong2Save);
        Chuong2::State().menuOpen = (g_MenuMode != MENU_NONE) || g_Chuong2Lifestyle.IsMenuOpen();
        Chuong2::State().inputLocked = (g_MenuMode != MENU_NONE);

        Ped ped = PLAYER::PLAYER_PED_ID();
        Vector3 pos = ENTITY::GET_ENTITY_COORDS(ped, TRUE);
        int myChar = GetCurrentCharIndex();
        bool inVeh = (PED::IS_PED_IN_ANY_VEHICLE(ped, FALSE) != FALSE);

        if (now - lastSlowTick >= 1000) {
            lastSlowTick = now;
            if (myChar != lastChar) {
                lastChar = myChar;
                Chuong2::State().currentCharacter = static_cast<Chuong2::CharacterId>(myChar);
                SyncOwnershipToChuong2();
                RefreshBlips();
            }
            UpdateMissionAndVehicleBlips(ped, inVeh);
            for (int i = 0; i < kMaxProperties; ++i) {
                Property& p = g_Props[i];
                if (!p.hasGateLock) continue;
                bool shouldLock = (p.ownerChar != myChar);
                float dGate = DistSq(pos.x, pos.y, pos.z, p.gatePos.x, p.gatePos.y, p.gatePos.z);
                if (dGate < 75.0f * 75.0f) {
                    LockNearbyGateProps(p.gatePos, p.lockZoneRadius, shouldLock);
                    if (p.garageCapacity > 0) LockNearbyGateProps(p.garInPos, p.lockZoneRadius, shouldLock);
                    p.lastGateLocked = shouldLock;
                }
            }
        }

                // 1. Mod Do xang
        FuelMod::Tick();

            // 2. He thong Auto Shop & 8 Hop dong cuop Online
    AutoShopMod::Tick();
    AutoShopServices::Tick();
    ContractUD::Tick();
    ContractSuperdollar::Tick();
    ContractAgencyDeal::Tick();
    ContractLost::Tick();
    ContractBank::Tick();
    ContractPrison::Tick();
    ContractECUJob::Tick();
    ContractData::Tick();

    // 3. Mo dien thoai iFruit (F5)
    if (g_F5PressedFlag) {
        g_F5PressedFlag = false;
        if (g_MenuMode == MENU_NONE) {
            g_MenuFromPhone = true;
            g_MenuCursor = 0;
            g_MenuMode = MENU_PHONE;
            PlaySoundUI("SELECT", "HUD_FRONTEND_DEFAULT_SOUNDSET");
        } else if (g_MenuMode == MENU_PHONE || g_MenuMode == MENU_D8_PHONE || g_MenuMode == MENU_D8_BUY || g_MenuMode == MENU_D8_SELL) {
            CloseMenu();
        }
    }


        if (g_MenuMode != MENU_NONE) {
            RenderMenu();
            continue;
        }

        // Chuan spa2.txt L154-158: khoa phim 19, 166, 167, 168, 169 khi o trong nha/garage
        if (g_InApartment || g_InGarage) {
            CONTROLS::DISABLE_CONTROL_ACTION(0, 19, TRUE);
            CONTROLS::DISABLE_CONTROL_ACTION(0, 166, TRUE);
            CONTROLS::DISABLE_CONTROL_ACTION(0, 167, TRUE);
            CONTROLS::DISABLE_CONTROL_ACTION(0, 168, TRUE);
            CONTROLS::DISABLE_CONTROL_ACTION(0, 169, TRUE);
        }

        // 1. BEN TRONG GARAGE (BAM SAT TENCAR.TXT: 2 cua L/R + thang may + auto drive-out >= 0.5)
        if (g_InGarage && g_CurrentPropIdx >= 0) {
            // Chuan tencar.txt L488-530: giu phim 20 xem thong so xe trong garage (DRAW_RECT nhe)
            if (CONTROLS::IS_CONTROL_PRESSED(0, INPUT_VEH_STATS)) {
                Property& gp = g_Props[g_CurrentPropIdx];
                GRAPHICS::DRAW_RECT(0.84f, 0.30f, 0.24f, 0.04f, 16, 98, 56, 230);
                DrawText2D("THONG SO GARAGE", 0.73f, 0.287f, 0.33f, 255, 255, 255, 255, 1);
                int row = 0;
                for (int s = 0; s < gp.garageCapacity; ++s) {
                    if (!gp.cars[s].used) continue;
                    char stBuf[64];
                    std::snprintf(stBuf, sizeof(stBuf), "#%d [%s] %s", s + 1,
                                  gp.cars[s].plate[0] ? gp.cars[s].plate : "NO-PL",
                                  IsGarageVehicleDeadInWorld(g_CurrentPropIdx, s) ? "(NO)" : (FindOutVehicleIndex(g_CurrentPropIdx, s) >= 0 ? "(NGOAI)" : "(OK)"));
                    float ry = 0.335f + row * 0.026f;
                    GRAPHICS::DRAW_RECT(0.84f, ry + 0.011f, 0.24f, 0.024f, 0, 0, 0, 175);
                    DrawText2D(stBuf, 0.73f, ry, 0.26f, 240, 240, 240, 255, 1);
                    ++row;
                }
            }
            Property& p = g_Props[g_CurrentPropIdx];
            bool isSix = (p.garageCapacity == 6);
            const Vec3f& doorL = isSix ? kSixCarDoorL : kTenCarDoorL;
            const Vec3f& doorR = isSix ? kSixCarDoorR : kTenCarDoorR;
            const Vec3f& elev  = isSix ? kSixCarElev  : kTenCarElev;
            const Vec3f& mgmt  = isSix ? kSixCarMgmt  : kTenCarMgmt;

            DrawSafeMarker(doorL.x, doorL.y, doorL.z, 70, 180, 255, 165);
            if (!isSix) DrawSafeMarker(doorR.x, doorR.y, doorR.z, 70, 180, 255, 165);
            if (!inVeh && (DistSq(pos.x, pos.y, pos.z, doorL.x, doorL.y, doorL.z) < 4.0f ||
                           DistSq(pos.x, pos.y, pos.z, doorR.x, doorR.y, doorR.z) < 4.0f)) {
                ExitGarage(-1);
                continue;
            }

            if (!isSix && p.useElevator && !inVeh) {
                if (DistSq(pos.x, pos.y, pos.z, elev.x, elev.y, elev.z) < 4.0f) {
                    ShowHelp("Bam ~INPUT_CONTEXT~ de len can ho");
                    if (CONTROLS::IS_CONTROL_JUST_PRESSED(0, INPUT_CONTEXT)) {
                        int targetIdx = g_CurrentPropIdx;
                        ClearGarageCars();
                        g_InGarage = false;
                        EnterApartment(targetIdx);
                        continue;
                    }
                }
            }

            DrawSafeMarker(mgmt.x, mgmt.y, mgmt.z, 255, 200, 60, 155, 0.95f);
            if (DistSq(pos.x, pos.y, pos.z, mgmt.x, mgmt.y, mgmt.z) < 4.0f) {
                ShowHelp("Bam ~INPUT_CONTEXT~ de quan ly xe");
                if (CONTROLS::IS_CONTROL_JUST_PRESSED(0, INPUT_CONTEXT)) {
                    g_SelectedIdx = g_CurrentPropIdx;
                    g_MenuCursor = 0;
                    g_MenuMode = MENU_GARAGE_MGMT;
                    UpdateGarageCamTarget(g_SelectedIdx, 0);
                    continue;
                }
            }

            // Giong SPA II goc (tencar.txt): len xe dap ga speed >= 0.5 la TU CHAY RA DUONG
            if (inVeh) {
                Vehicle cur = PED::GET_VEHICLE_PED_IS_IN(ped, FALSE);
                float spd = ENTITY::GET_ENTITY_SPEED(cur);
                ShowHelp("Dap ga de lai xe ra duong (hoac bam ~INPUT_CONTEXT~)");
                if (spd >= 0.5f || CONTROLS::IS_CONTROL_JUST_PRESSED(0, INPUT_CONTEXT)) {
                    int slot = -1;
                    for (int s = 0; s < p.garageCapacity; ++s) {
                        if (g_SpawnedCars[s] == cur) { slot = s; break; }
                    }
                    if (slot >= 0) { ExitGarage(slot); continue; }
                }
            }
            continue;
        }

        // Tu dong luu xe khi chu nha buoc xuong xe ben trong garage cua nha mat dat (khong can bam nut)
        static bool s_WasInVeh = false;
        static Vehicle s_LastVeh = 0;
        if (inVeh) {
            s_WasInVeh = true;
            s_LastVeh = PED::GET_VEHICLE_PED_IS_IN(ped, FALSE);
        } else if (s_WasInVeh) {
            s_WasInVeh = false;
            if (s_LastVeh && ENTITY::DOES_ENTITY_EXIST(s_LastVeh)) {
                Vector3 vpos = ENTITY::GET_ENTITY_COORDS(s_LastVeh, TRUE);
                for (int gi = 0; gi < kMaxProperties; ++gi) {
                    Property& gp = g_Props[gi];
                    if (gp.ownerChar == myChar && !gp.useElevator && gp.hasBuiltInGarageDoor && gp.garageCapacity > 0) {
                        float dVehGar = DistSq(vpos.x, vpos.y, vpos.z, gp.garInPos.x, gp.garInPos.y, gp.garInPos.z);
                        if (dVehGar <= 144.0f && std::fabs(vpos.z - gp.garInPos.z) < 4.5f) {
                            AutoSaveParkedVehicleInGarage(gi, s_LastVeh);
                            break;
                        }
                    }
                }
            }
            s_LastVeh = 0;
        }

        // 2. BEN NGOAI & BEN TRONG 5 CAN HO MOI
        for (int i = 0; i < kMaxProperties; ++i) {
            Property& p = g_Props[i];
            const bool owned = (p.ownerChar == myChar);

            if (p.hasGateLock && !owned) {
                float dGate = DistSq(pos.x, pos.y, pos.z, p.gatePos.x, p.gatePos.y, p.gatePos.z);
                if (dGate < (p.lockZoneRadius * p.lockZoneRadius)) {
                    ShowHelp("~y~Cong dang khoa. Mua nha tai bang/diem Dynasty 8!");
                }
                const Vec3f& blockCenter = (p.useElevator && p.hasGateLock) ? p.elevOutPos : p.aptInPos;
                float dIn = DistSq(pos.x, pos.y, pos.z, blockCenter.x, blockCenter.y, blockCenter.z);
                if (p.blockRadius > 0.0f && dIn < (p.blockRadius * p.blockRadius) && std::fabs(pos.z - blockCenter.z) < 12.0f) {
                    if (inVeh) {
                        Vehicle veh = PED::GET_VEHICLE_PED_IS_IN(ped, FALSE);
                        ENTITY::SET_ENTITY_VELOCITY(veh, 0.0f, 0.0f, 0.0f);
                        ENTITY::SET_ENTITY_COORDS_NO_OFFSET(veh, p.buildInPos.x, p.buildInPos.y, p.buildInPos.z + 1.0f, FALSE, FALSE, FALSE);
                        ShowNotification("~y~Cong dang khoa! Hay mua nha truoc khi lai xe vao.");
                    } else {
                        ENTITY::SET_ENTITY_COORDS_NO_OFFSET(ped, p.buildInPos.x, p.buildInPos.y, p.buildInPos.z + 0.35f, FALSE, FALSE, FALSE);
                        ShowNotification("~y~Hay mua nha truoc khi vao ben trong!");
                    }
                }
            }

            float dDoor = DistSq(pos.x, pos.y, pos.z, p.buildInPos.x, p.buildInPos.y, p.buildInPos.z);

            if (p.useElevator && owned && !inVeh) {
                float dElevOut = DistSq(pos.x, pos.y, pos.z, p.elevOutPos.x, p.elevOutPos.y, p.elevOutPos.z);
                if (dElevOut < 100.0f && dDoor >= 9.0f) {
                    DrawSafeMarker(p.elevOutPos.x, p.elevOutPos.y, p.elevOutPos.z, 70, 180, 255, 165);
                    if (dElevOut < 5.0f) {
                        ShowHelp("Bam ~INPUT_CONTEXT~ de len can ho (Thang may)");
                        if (CONTROLS::IS_CONTROL_JUST_PRESSED(0, INPUT_CONTEXT)) { EnterApartment(i); break; }
                    }
                }
            } // Nha mat dat (!useElevator): chu nha di bo ra/vao hoan toan tu nhien, KHONG hoi nut bam!

            if (dDoor < 225.0f) {
                if (!g_BannerRequested) {
                    GRAPHICS::REQUEST_STREAMED_TEXTURE_DICT(kDynastyBannerDict, FALSE);
                    g_BannerRequested = true;
                }
                DrawSafeMarker(p.buildInPos.x, p.buildInPos.y, p.buildInPos.z,
                               owned ? 60 : 80, owned ? 220 : 165, owned ? 120 : 255, 155);
                if (dDoor < 9.0f && !inVeh) { // 3m chuan SPA2.txt SaleSignDistance
                    ShowHelp("Bam ~INPUT_CONTEXT~ de mo Dynasty 8");
                    if (CONTROLS::IS_CONTROL_JUST_RELEASED(0, INPUT_CONTEXT)) {
                        if (p.ownerChar != -1 && p.ownerChar != myChar) {
                            ShowNotification("~r~Can ho nay thuoc ve nhan vat khac.");
                        } else {
                            g_SelectedIdx = i; g_MenuCursor = 0; g_MenuMode = MENU_PROPERTY;
                            PlaySoundUI("SELECT", "HUD_FRONTEND_DEFAULT_SOUNDSET");
                        }
                        break;
                    }
                }
            }

            if (p.useElevator && owned && !inVeh) {
                float dElev = DistSq(pos.x, pos.y, pos.z, p.aptDoorPos.x, p.aptDoorPos.y, p.aptDoorPos.z);
                if (dElev < 100.0f) {
                    DrawSafeMarker(p.aptDoorPos.x, p.aptDoorPos.y, p.aptDoorPos.z, 70, 180, 255, 165);
                    if (dElev < 5.0f) {
                        ShowHelp("Bam ~INPUT_CONTEXT~ de xuong duong (Thang may)");
                        if (CONTROLS::IS_CONTROL_JUST_PRESSED(0, INPUT_CONTEXT)) {
                            g_InApartment = true; g_CurrentPropIdx = i;
                            ExitApartment(); break;
                        }
                    }
                }
            }

            if (owned && p.garageCapacity > 0 && !p.hasBuiltInGarageDoor && inVeh) {
                float dGar = DistSq(pos.x, pos.y, pos.z, p.garInPos.x, p.garInPos.y, p.garInPos.z);
                if (dGar < 225.0f) {
                    DrawSafeMarker(p.garInPos.x, p.garInPos.y, p.garInPos.z, 255, 200, 50, 155, 1.4f);
                    if (dGar < 12.25f) {
                        ShowHelp("Bam ~INPUT_CONTEXT~ de cat xe vao Garage");
                        if (CONTROLS::IS_CONTROL_JUST_PRESSED(0, INPUT_CONTEXT)) { StoreCurrentVehicle(i); break; }
                    }
                }
            }

            if (!inVeh && owned) {
                float dWard = DistSq(pos.x, pos.y, pos.z, p.wardrobePos.x, p.wardrobePos.y, p.wardrobePos.z);
                if (dWard < 100.0f) {
                    DrawSafeMarker(p.wardrobePos.x, p.wardrobePos.y, p.wardrobePos.z, 255, 220, 90, 155, 0.90f);
                    if (dWard < 3.6f) {
                        ShowHelp("Bam ~INPUT_CONTEXT~ de mo Tu do goc");
                        if (CONTROLS::IS_CONTROL_JUST_PRESSED(0, INPUT_CONTEXT)) {
                            g_SelectedIdx = i; g_MenuCursor = 0; g_MenuMode = MENU_WARDROBE;
                            PlaySoundUI("SELECT", "HUD_FRONTEND_DEFAULT_SOUNDSET");
                            break;
                        }
                    }
                }
            }

            if (!inVeh && owned && p.hasBed) {
                float dBed = DistSq(pos.x, pos.y, pos.z, p.bedPos.x, p.bedPos.y, p.bedPos.z);
                if (dBed < 64.0f) {
                    DrawSafeMarker(p.bedPos.x, p.bedPos.y, p.bedPos.z, 180, 140, 255, 140, 0.85f);
                    if (dBed < 3.6f) {
                        ShowHelp("Bam ~INPUT_CONTEXT~ de ngu / nghi ngoi (+6 gio)");
                        if (CONTROLS::IS_CONTROL_JUST_PRESSED(0, INPUT_CONTEXT)) { SleepOnBed(); break; }
                    }
                }
            }
        }

        // 3. 24 DIEM NGOI RIENG BIET (bam E ngoi ngay khong tu bat menu)
        if (!inVeh && !g_Chuong2Lifestyle.IsMenuOpen() && !g_Chuong2Lifestyle.IsSitting()) {
            const Chuong2::SeatSpot* seat = g_Chuong2Apts.FindClosestSeat(pos.x, pos.y, pos.z);
            if (seat) {
                const Property& sp = g_Props[seat->aptIdx];
                if (!sp.hasGateLock || sp.ownerChar == myChar) {
                    char msg[96];
                    std::snprintf(msg, sizeof(msg), "Bam ~INPUT_CONTEXT~ de ngoi (%s)", seat->label);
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
}

static void OnKeyboardMessage(DWORD key, WORD repeats, BYTE scanCode, BOOL isExtended, BOOL isWithAlt, BOOL wasDownBefore, BOOL isUpNow) {
    if (!isUpNow && !wasDownBefore && key == VK_F5_MENU) {
        g_F5PressedFlag = true;
    }
}

extern "C" __attribute__((visibility("default")))
void DllMain(void* hInstance, unsigned int reason, void* reserved) {
    switch (reason) {
        case DLL_PROCESS_ATTACH:
            keyboardHandlerRegister(OnKeyboardMessage);
            scriptRegister(hInstance, ScriptMain);
            break;
        case DLL_PROCESS_DETACH:
            keyboardHandlerUnregister(OnKeyboardMessage);
            DestroyGarageCam();
            g_Chuong2Streamer.Shutdown(Chuong2::State());
            g_Chuong2Lifestyle.Shutdown(Chuong2::State());
            ClearGarageCars();
            ClearOutVehicles();
            ReleaseActiveInterior();
                     AutoShopMod::Shutdown();
         AutoShopServices::Shutdown();
         ContractUD::Cleanup();
         ContractSuperdollar::Cleanup();
         ContractAgencyDeal::Cleanup();
         ContractLost::Cleanup();
         ContractBank::Cleanup();
         ContractPrison::Cleanup();
         ContractECUJob::Cleanup();
         ContractData::Cleanup();

            scriptUnregister(hInstance);
            break;
    }
}
