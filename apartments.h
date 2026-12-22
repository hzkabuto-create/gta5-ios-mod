#pragma once

#include "core_state.h"
#include "save_system.h"
#include "streamer.h"

#include "inc/main.h"
#include "inc/natives.h"
#include "inc/types.h"

#include <cstdio>
#include <cstring>

namespace Chuong2 {

// ============================================================================
// CHUONG 2 - PHASE 1: QUAN LY 6 CAN HO DA DANG (CHUAN IOS / RAM <= 4.0 GB)
// ============================================================================
// Luu y:
// - Pillbox Hill 3 dung tam toa do da xac minh cua 4 Integrity Way Apt 30.
// - Rockford Hills 6 dung tam toa do da xac minh cua Eclipse Towers PH Suite 3.
// - Del Perro Heights Apt 4 de tach khoi rieng de sau nay thay nha bien MLO de.
// ============================================================================

constexpr int kNumApartments = 6;
constexpr int kNumPenthouseIplStyles = 8;

enum class AptTheme : int {
    ExecutiveDark  = 0, // Pillbox Hill 3 - toi gian, sang trong trung tam
    PenthouseLounge = 1, // Rockford Hills 6 - lounge tiec nhe, doi 8 style IPL
    HillsideChill  = 2, // 3655 Wild Oats Drive - mo, thoang, view doi kinh
    CoastalLight   = 3, // Del Perro Heights Apt 4 - sang diu, sat bien
    DesertOutlaw   = 4, // 140 Zancudo Avenue - bui bam, noi Phase 3 Trevor
    CoastalRetreat = 5  // 4401 Procopio Drive - yen tinh, nghi duong phia Bac
};

static const char* const kPenthouseIplList[kNumPenthouseIplStyles] = {
    "apa_v_mp_h_01_c", // 0: Modern
    "apa_v_mp_h_02_c", // 1: Moody
    "apa_v_mp_h_03_c", // 2: Vibrant
    "apa_v_mp_h_04_c", // 3: Sharp
    "apa_v_mp_h_05_c", // 4: Monochrome
    "apa_v_mp_h_06_c", // 5: Seductive
    "apa_v_mp_h_07_c", // 6: Regal
    "apa_v_mp_h_08_c"  // 7: Aqua
};

static const char* const kPenthouseStyleLabels[kNumPenthouseIplStyles] = {
    "Modern", "Moody", "Vibrant", "Sharp",
    "Monochrome", "Seductive", "Regal", "Aqua"
};

struct AptCoord {
    float x, y, z;
};

struct ApartmentDef {
    int         bitIndex;        // 0..5 trong ownedApartmentsMask
    int         spaId;           // ID goc tham chieu
    const char* name;
    const char* zoneId;
    const char* themeLabel;
    AptTheme    theme;
    int         price;
    int         garageCapacity;  // 2 / 6 / 10
    bool        supportsIpl;
    int         defaultIplStyle; // 0..7
    AptCoord    doorOut;
    AptCoord    interiorPos;
    AptCoord    chillSpot;       // Vi tri ngoi / uong ca phe / ngam canh goi y
    float       chillHeading;
};

static const ApartmentDef kApartments[kNumApartments] = {
    // 1. Pillbox Hill 3 (Cao cap #1 - Trung tam, Executive Dark)
    {
        0, 38, "Pillbox Hill 3", "apt_pillbox_3", "Executive Dark",
        AptTheme::ExecutiveDark, 476000, 10, false, 0,
        {  -48.775f, -589.661f,  36.953f },
        {  -21.097f, -580.488f,  90.115f },
        {  -15.535f, -582.835f,  89.115f }, 250.0f
    },
    // 2. Rockford Hills 6 (Cao cap #2 - Penthouse Lounge, 8 style IPL)
    {
        1, 81, "Rockford Hills 6", "apt_rockford_6", "Penthouse Lounge",
        AptTheme::PenthouseLounge, 1100000, 10, true, 1, // Mac dinh Moody (khac Pillbox)
        { -778.813f,  312.663f,  84.698f },
        { -781.560f,  320.620f, 186.949f },
        { -781.684f,  314.919f, 186.914f }, 185.0f
    },
    // 3. 3655 Wild Oats Drive (Doi Vinewood - Stilt House view mo)
    {
        2, 83, "3655 Wild Oats Drive", "apt_vinewood_hill", "Hillside Chill",
        AptTheme::HillsideChill, 800000, 6, false, 0,
        { -176.128f,  501.820f, 136.420f },
        { -173.286f,  495.018f, 137.667f },
        { -175.311f,  500.590f, 136.654f }, 180.0f
    },
    // 4. Del Perro Heights Apt 4 (Ven bien - de thay the MLO bien sau nay)
    {
        3, 1, "Del Perro Heights Apt 4", "apt_delperro_beach", "Coastal Light",
        AptTheme::CoastalLight, 205000, 10, false, 0,
        { -1447.06f, -538.28f,  34.74f },
        { -1454.99f, -523.94f,  73.04f },
        { -1452.10f, -529.20f,  73.04f }, 215.0f
    },
    // 5. 140 Zancudo Avenue (Sa mac Sandy Shores - noi Phase 3 Trevor)
    {
        4, 201, "140 Zancudo Avenue", "apt_sandy_desert", "Desert Outlaw",
        AptTheme::DesertOutlaw, 120000, 2, false, 0,
        { 1901.70f, 3777.05f, 32.85f },
        {  266.08f, -1007.31f, -101.01f },
        {  262.10f, -1000.20f, -99.01f }, 0.0f
    },
    // 6. 4401 Procopio Drive (Ven bien phia Bac Paleto Bay - yen tinh)
    {
        5, 202, "4401 Procopio Drive", "apt_paleto_coast", "Coastal Retreat",
        AptTheme::CoastalRetreat, 165000, 6, false, 0,
        { -363.26f, 6260.45f, 31.49f },
        {  346.49f, -1012.41f, -99.19f },
        {  342.10f, -1000.50f, -99.19f }, 180.0f
    }
};

class ApartmentManager {
public:
    void RegisterZones(ZoneStreamer& streamer) const {
        for (int i = 0; i < kNumApartments; ++i) {
            const ApartmentDef& a = kApartments[i];
            ZoneDef z;
            z.id = a.zoneId;
            z.x = a.interiorPos.x;
            z.y = a.interiorPos.y;
            z.z = a.interiorPos.z;
            z.loadDist = 35.0f;
            z.unloadDist = 60.0f;
            if (a.supportsIpl) {
                z.ipls.push_back(kPenthouseIplList[a.defaultIplStyle]);
            }
            streamer.RegisterZone(z);
        }
    }

    // Dong bo bitmask so huu vao file GTAV_Chuong2_Save.ini
    void SetOwned(GameState& state, SaveSystem& save, int aptIndex, bool owned) const {
        if (aptIndex < 0 || aptIndex >= kNumApartments) return;
        const int bit = (1 << kApartments[aptIndex].bitIndex);
        if (owned) {
            state.ownedApartmentsMask |= bit;
        } else {
            state.ownedApartmentsMask &= ~bit;
        }
        save.Save(state);
    }

    bool IsOwned(const GameState& state, int aptIndex) const {
        if (aptIndex < 0 || aptIndex >= kNumApartments) return false;
        return (state.ownedApartmentsMask & (1 << kApartments[aptIndex].bitIndex)) != 0;
    }

    // Nhan dien xem nguoi choi co dang o gan vung can ho nao khong (ban kinh <= 40m)
    int FindActiveApartmentIndex() const {
        const Ped ped = PLAYER::PLAYER_PED_ID();
        if (!ENTITY::DOES_ENTITY_EXIST(ped)) return -1;
        const Vector3 p = ENTITY::GET_ENTITY_COORDS(ped, true);

        for (int i = 0; i < kNumApartments; ++i) {
            const ApartmentDef& a = kApartments[i];
            const float dx = p.x - a.interiorPos.x;
            const float dy = p.y - a.interiorPos.y;
            const float dz = p.z - a.interiorPos.z;
            if ((dx * dx + dy * dy + dz * dz) <= (40.0f * 40.0f)) {
                return i;
            }
        }
        return -1;
    }

    // Doi phong cach IPL cho can ho ho tro (vd: Rockford Hills 6)
    bool ApplyPenthouseStyle(SaveSystem& save, int styleIdx) const {
        if (styleIdx < 0 || styleIdx >= kNumPenthouseIplStyles) return false;
        for (int i = 0; i < kNumPenthouseIplStyles; ++i) {
            char* iplName = const_cast<char*>(kPenthouseIplList[i]);
            if (i == styleIdx) {
                if (!STREAMING::IS_IPL_ACTIVE(iplName)) {
                    STREAMING::REQUEST_IPL(iplName);
                }
            } else {
                if (STREAMING::IS_IPL_ACTIVE(iplName)) {
                    STREAMING::REMOVE_IPL(iplName);
                }
            }
        }
        char buf[16];
        std::snprintf(buf, sizeof(buf), "%d", styleIdx);
        save.SetCustom("rockford_ipl_style", buf);
        return true;
    }

    const ApartmentDef* Get(int idx) const {
        if (idx < 0 || idx >= kNumApartments) return nullptr;
        return &kApartments[idx];
    }
};

} // namespace Chuong2
