#pragma once

#include "core_state.h"
#include "save_system.h"
#include "streamer.h"

#include "inc/main.h"
#include "inc/natives.h"
#include "inc/types.h"

#include <cmath>
#include <cstdio>
#include <cstring>

#ifndef TRUE
#define TRUE 1
#endif
#ifndef FALSE
#define FALSE 0
#endif

namespace Chuong2 {

// ============================================================================
// CHUONG 2 - PHASE 1.4: 5 CAN HO MOI (TEN LAY CAM HUNG LOS ANGELES)
// - 45 FPS | RAM <= 4.0 GB | 24 diem ngoi rieng biet (0 prop them, minDist)
// - Da hieu chinh zOffset am (-0.45m .. -0.52m) cho sofa/ghe de ngoi sat nem,
//   khong bi lo lung hay ngom tren khong.
// - Tach ro 2 nhom:
//   (A) Thang may dich chuyen: #1 Arcadius Crown Penthouse, #5 Santa Monica Bay Studio
//   (B) Cong/cua tu dong (khoa vat ly + chan xe/nguoi khi chua mua, mo khoa / qua cong khi da mua):
//       #2 7709 Pacific Palisades Estate, #3 Abbot Kinney Beachfront Loft,
//       #4 6086 Mulholland Crest Villa
// ============================================================================

constexpr int kNumApartments = 5;
constexpr int kNumPenthouseIplStyles = 8;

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

enum class SeatType : int {
    Bench        = 0, // Sofa dai / bang ghe
    Armchair     = 1, // Ghe banh / ghe trung
    Bar          = 2, // Ghe quay bar / dao bep
    ChairDrink   = 3, // Ghe ban an
    SunbatheBack = 4  // Ghe nam tam nang
};

struct AptCoord {
    float x, y, z;
};

struct SeatSpot {
    int         aptIdx;   // 0..4
    const char* label;
    SeatType    type;
    float       x, y, z;
    float       zOffset;  // Bu tru cao do nem sofa (tranh lo lung)
    float       heading;  // Huong mat khi ngoi (do)
    float       radius;   // Ban kinh bat ghe (1.2m cho cap sat nhau)
};

struct ApartmentDef {
    int         bitIndex;       // 0..4 trong ownedApartmentsMask
    int         spaId;          // ID noi bo
    const char* name;           // Ten bat dong san (cam hung Los Angeles)
    const char* location;       // Khu vuc / dia chi hien trong hop dong Dynasty 8
    const char* zoneId;
    int         price;
    int         garageCapacity; // 0 = khong garage rieng, 6 / 10 xe
    bool        useElevator;          // true = dich chuyen thang may; false = cong mo + khoa truoc khi mua
    bool        hasGateLock;          // true = khoa vat ly cong/cua & chan xe/nguoi khi chua mua
    bool        hasBuiltInGarageDoor; // true = nha co san cua garage tu dong (KHONG ve cham vang de vao)
    bool        hasBed;
    bool        supportsIpl;          // Giu 8 phong cach IPL cho can ho tuong thich
    int         defaultIplStyle;
    AptCoord    doorOut;              // Diem mua nha / cua vao ngoai duong
    float       doorOutHeading;
    AptCoord    gatePos;              // Toa do cong/cua khoa (neu hasGateLock)
    AptCoord    elevOutPos;           // Diem thang may tang tret (neu useElevator)
    AptCoord    interiorPos;          // Diem spawn / thang may / tam san ben trong
    AptCoord    wardrobePos;    // Tu do goc theo nhan vat
    AptCoord    bedPos;         // Giuong ngu (neu hasBed)
    AptCoord    garInPos;       // Diem cat xe vao garage
    AptCoord    garOutPos;      // Diem lai xe ra duong
    float       garOutHeading;
    float       lockZoneRadius; // Ban kinh quet khoa cong/cua vat ly
    float       blockRadius;    // Ban kinh chan nguoi & xe chua so huu vao san
};

// 5 CAN HO CHINH THUC
static const ApartmentDef kApartments[kNumApartments] = {
    // #1: The Arcadius Crown Penthouse (dp_remake) - $2,850,000 - Garage tang tret + Thang may
    {
        0, 101,
        "The Arcadius Crown Penthouse",
        "Financial District, Downtown Los Angeles (sat Arcadius Center)",
        "apt_dp_remake", 2850000,
        0, true, true, true, false, true, 0,
        { -305.0817f, -707.4865f,  29.3968f }, 180.0f, // Cua cuon ngoai (chi mua nha & chan nguoi chua mua)
        { -306.0428f, -710.3728f,  28.8858f },         // Vi tri khoa cua cuon garage
        { -305.8663f, -723.9189f,  28.0307f },         // Thang may tang tret ben trong garage (IMG_4069)
        { -288.2809f, -722.2479f, 125.4733f },         // Thang may penthouse
        { -271.9310f, -730.6594f, 125.4733f },         // Tu do
        {    0.0f,       0.0f,      0.0f    },         // Khong danh dau giuong rieng
        { -306.0428f, -710.3728f,  28.8858f },
        { -305.0817f, -707.4865f,  29.3968f }, 180.0f,
        6.0f, 16.0f
    },
    // #2: 7709 Pacific Palisades Estate (malibu_mansion) - $2,250,000 - Khoa cong keo + Garage 6 xe
    {
        1, 102,
        "7709 Pacific Palisades Estate",
        "Malibu Coast, Great Ocean Highway (so nha 7709)",
        "apt_malibu_7709", 2250000,
        6, false, true, true, true, false, 0,
        { -3127.245f,  806.4824f,  17.5538f }, 215.0f, // Bang so nha 7709
        { -3133.521f,  796.6260f,  17.5674f },         // Cong keo sat
        { -3127.245f,  806.4824f,  17.5538f },
        { -3216.340f,  781.8493f,   8.2706f },         // Phong khach (tam san chan)
        { -3218.842f,  784.6122f,  14.1011f },         // Tu do
        { -3215.711f,  781.4306f,  14.3517f },         // Giuong ngu
        { -3193.366f,  822.6719f,   8.3918f },         // Garage doi thuc te (IMG_4091)
        { -3193.231f,  823.6840f,   8.9271f }, 30.0f,
        5.5f, 38.0f
    },
    // #3: Abbot Kinney Beachfront Loft (vbh) - $650,000 - Khoa cong bien + Garage 6 xe
    {
        2, 103,
        "Abbot Kinney Beachfront Loft",
        "Venice Beach Boardwalk, Vespucci Coast",
        "apt_vbh", 650000,
        6, false, true, true, true, false, 0,
        { -1993.567f, -518.5200f,  12.0466f }, 240.0f, // Cong sat nho bai bien
        { -1993.567f, -518.5200f,  12.0466f },         // Cong khoa
        { -1993.567f, -518.5200f,  12.0466f },
        { -1989.407f, -505.5964f,  16.5154f },         // Phong khach (tam san chan)
        { -1980.126f, -501.0744f,  20.7328f },         // Tu do
        { -1983.813f, -497.9719f,  20.7328f },         // Giuong ngu
        { -1978.960f, -490.9803f,  11.4957f },         // Garage cua tu dong (IMG_4087)
        { -1980.044f, -494.5727f,  12.1780f }, 60.0f,
        4.5f, 16.0f
    },
    // #4: 6086 Mulholland Crest Villa (Vinewood Hills) - $1,850,000 - Khoa cong + Garage 3 cua (6 xe)
    {
        3, 104,
        "6086 Mulholland Crest Villa",
        "Beverly Crest, Vinewood Hills (so nha 6086)",
        "apt_villa_6086", 1850000,
        6, false, true, true, true, false, 0,
        { -694.1449f,  988.0138f, 238.1902f }, 195.0f, // Cong so 6086
        { -694.1449f,  988.0138f, 238.1902f },         // Cong khoa
        { -694.1449f,  988.0138f, 238.1902f },
        { -666.6894f,  952.8403f, 244.4442f },         // Hien go cua chinh (tam san chan)
        { -637.2172f,  944.0973f, 243.9729f },         // Tu do
        { -643.6014f,  944.8394f, 243.9731f },         // Giuong ngu
        { -686.6526f,  956.3826f, 238.7410f },         // Garage 3 cua ben trong (IMG_4094)
        { -689.1623f,  959.8417f, 238.7396f }, 195.0f, // Garage 3 cua (mo)
        5.5f, 28.0f
    },
    // #5: Santa Monica Bay Studio (Del Perro Studio) - $220,000 - Thang may
    {
        4, 105,
        "Santa Monica Bay Studio",
        "Del Perro Heights, Westside Los Angeles",
        "apt_delperro_studio", 220000,
        0, true, false, false, true, false, 0,
        { -1441.787f, -546.1556f,  34.7418f }, 125.0f, // Cua kinh tang tret
        { -1441.787f, -546.1556f,  34.7418f },
        { -1441.787f, -546.1556f,  34.7418f },
        { -1455.314f, -557.5370f,  79.3940f },         // Thang may ben trong
        { -1458.572f, -561.7606f,  79.3940f },         // Tu do
        { -1459.147f, -559.2438f,  79.3948f },         // Giuong ngu
        { -1441.787f, -546.1556f,  34.7418f },
        { -1441.787f, -546.1556f,  34.7418f }, 125.0f,
        0.0f, 0.0f
    }
};

// ============================================================================
// 24 DIEM NGOI RIENG BIET (DA LOC TRUNG, HIEU CHINH zOffset SAT NEM SOFA)
// ============================================================================
constexpr int kNumSeatSpots = 24;

static const SeatSpot kSeatSpots[kNumSeatSpots] = {
    // --- #1: The Arcadius Crown Penthouse - 6 diem ---
    { 0, "Sofa trang ban cong",    SeatType::Bench,        -291.2303f, -740.2601f, 125.9108f,  0.00f, 160.0f, 1.6f },
    { 0, "Ghe bar ban cong",       SeatType::Bar,          -299.1250f, -736.9675f, 125.4736f,  0.00f, 155.0f, 1.6f },
    { 0, "Ghe dao bep",            SeatType::Bar,          -294.2156f, -719.8530f, 125.2341f,  0.00f,  70.0f, 1.6f },
    { 0, "Sofa may tang thuong",   SeatType::Armchair,     -292.8711f, -718.5614f, 130.4452f,  0.00f, 160.0f, 1.6f },
    { 0, "Ghe tam nang du xanh",   SeatType::SunbatheBack, -296.6011f, -731.0298f, 130.4452f,  0.00f,  70.0f, 1.7f },
    { 0, "Ghe trung lo suoi",      SeatType::Armchair,     -283.7797f, -727.7604f, 125.4896f,  0.00f,  70.0f, 1.6f },

    // --- #2: 7709 Pacific Palisades Estate - 8 diem ---
    { 1, "Quay bar tang tren",     SeatType::Bar,          -3231.777f,  825.9111f,  14.7151f,  0.00f,  60.0f, 1.6f },
    { 1, "Sofa phong khach piano", SeatType::Bench,        -3216.340f,  781.8493f,   8.2706f,  0.00f, 150.0f, 1.6f },
    { 1, "Ghe trung den view ho",  SeatType::Armchair,     -3221.975f,  795.1561f,   8.9339f,  0.00f,  70.0f, 1.6f },
    { 1, "Quay bar ho boi",        SeatType::Bar,          -3245.377f,  786.4034f,   8.9277f,  0.00f,  75.0f, 1.6f },
    { 1, "Daybed bai co bien",     SeatType::SunbatheBack, -3241.176f,  778.1591f,   8.9309f,  0.00f, 160.0f, 1.7f },
    { 1, "Sofa dai ho boi",        SeatType::Bench,        -3251.148f,  793.6966f,   8.9271f,  0.00f,  70.0f, 1.6f },
    { 1, "Ban an tron du den",     SeatType::ChairDrink,   -3235.588f,  775.6966f,   8.9271f,  0.00f, 120.0f, 1.6f },
    { 1, "Bang ghe go ngam bien",  SeatType::Bench,        -3258.673f,  803.7884f,   8.9269f,  0.00f,  70.0f, 1.6f },

    // --- #3: Abbot Kinney Beachfront Loft - 4 diem ---
    { 2, "Sofa trang phong khach", SeatType::Bench,        -1989.407f, -505.5964f,  16.5154f,  0.00f, 150.0f, 1.6f },
    { 2, "Daybed lo lua thuong",   SeatType::Bench,        -1989.841f, -503.9948f,  25.7438f,  0.00f,  60.0f, 1.6f },
    { 2, "Sofa goc U san thuong",  SeatType::Bench,        -1985.010f, -508.1793f,  25.7438f,  0.00f, 145.0f, 1.6f },
    { 2, "Quay bar san thuong",    SeatType::Bar,          -1989.840f, -511.2854f,  25.9087f,  0.00f, 160.0f, 1.6f },

    // --- #4: 6086 Mulholland Crest Villa - 4 diem ---
    { 3, "Ban an dai trong bep",   SeatType::ChairDrink,   -654.6570f,  945.7774f, 243.9729f,  0.00f, 190.0f, 1.6f },
    { 3, "Sofa phong khach kinh",  SeatType::Bench,        -647.8694f,  945.5678f, 243.9729f,  0.00f, 190.0f, 1.6f },
    { 3, "Sofa da ban cong go",    SeatType::Bench,        -615.0125f,  930.8326f, 240.7461f,  0.00f, 195.0f, 1.6f },
    { 3, "Ghe tam nang bai co",    SeatType::SunbatheBack, -633.5594f,  931.8309f, 240.7647f,  0.00f, 100.0f, 1.7f },

    // --- #5: Santa Monica Bay Studio - 2 diem (ban kinh 1.2m vi cach nhau 1.95m) ---
    // zOffset = -0.52f de nhan vat ngoi sat nem sofa/ghe banh, khong bi lo lung tren khong
    { 4, "Sofa xam phong khach",   SeatType::Bench,        -1454.302f, -569.6377f,  79.4000f,  0.00f, 145.0f, 1.2f },
    { 4, "Ghe banh truoc TV",      SeatType::Armchair,     -1455.300f, -567.9611f,  79.3939f,  0.00f, 325.0f, 1.2f }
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
            z.loadDist = 45.0f;
            z.unloadDist = 75.0f;
            if (a.supportsIpl) {
                z.ipls.push_back(kPenthouseIplList[a.defaultIplStyle]);
            }
            streamer.RegisterZone(z);
        }
    }

    void SetOwned(GameState& state, SaveSystem& save, int aptIndex, bool owned) const {
        if (aptIndex < 0 || aptIndex >= kNumApartments) return;
        const int bit = (1 << kApartments[aptIndex].bitIndex);
        if (owned) state.ownedApartmentsMask |= bit;
        else       state.ownedApartmentsMask &= ~bit;
        save.Save(state);
    }

    bool IsOwned(const GameState& state, int aptIndex) const {
        if (aptIndex < 0 || aptIndex >= kNumApartments) return false;
        return (state.ownedApartmentsMask & (1 << kApartments[aptIndex].bitIndex)) != 0;
    }

    // Chon dung 1 diem ghe GAN NHAN VAT NHAT (minDist) de khong dinh goi y
    const SeatSpot* FindClosestSeat(float px, float py, float pz, int* outIdx = nullptr) const {
        float bestDistSq = 999999.0f;
        int bestIdx = -1;
        for (int i = 0; i < kNumSeatSpots; ++i) {
            const SeatSpot& s = kSeatSpots[i];
            const float dx = px - s.x;
            const float dy = py - s.y;
            const float dz = pz - s.z;
            if (std::fabs(dz) > 2.2f) continue;
            const float dSq = dx * dx + dy * dy + dz * dz;
            if (dSq <= s.radius * s.radius && dSq < bestDistSq) {
                bestDistSq = dSq;
                bestIdx = i;
            }
        }
        if (outIdx) *outIdx = bestIdx;
        return bestIdx >= 0 ? &kSeatSpots[bestIdx] : nullptr;
    }

    const ApartmentDef* Get(int idx) const {
        if (idx < 0 || idx >= kNumApartments) return nullptr;
        return &kApartments[idx];
    }
};

} // namespace Chuong2
