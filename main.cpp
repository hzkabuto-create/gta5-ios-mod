#include "inc/types.h"
#include "inc/enums.h"

extern "C" {
    void scriptRegister(HMODULE module, void(*LP_SCRIPT_MAIN)());
    void scriptUnregister(HMODULE module);
    void nativeInit(UINT64 hash);
    void nativePush64(UINT64 val);
    PUINT64 nativeCall();
    void scriptWait(DWORD time);
}

#include "inc/natives.h"

// =========================================================================
// 1. CAU TRUC DU LIEU HE THONG
// =========================================================================
struct Asset {
    const char* name;
    int basePrice;
    int currentPrice;
    int dailyIncome;
    float outX, outY, outZ;
    float inX, inY, inZ;
    float wardX, wardY, wardZ; // Tu quan ao ben trong nha
    float garX, garY, garZ;    // Diem Garage ngoai nha
    bool isBusiness;
    int ownerChar;             // -1: chua ai mua, 0: Michael, 1: Franklin, 2: Trevor
    bool rentedOut;
    Hash savedVehModel;
    int savedColor1;
    int savedColor2;
    Blip blip;
};

Asset assets[12] = {
    // --- 6 NHA O ---
    { "Eclipse Towers Apt 3", 500000, 500000, 8500,
      -777.05f, 312.95f, 85.70f, -773.41f, 341.77f, 211.40f,
      -763.20f, 328.90f, 211.40f, -795.50f, 308.20f, 85.70f,
      false, -1, false, 0, 0, 0, 0 },
    { "Del Perro Heights Apt 4", 468000, 468000, 7800,
      -1447.20f, -537.85f, 34.74f, -1468.14f, -541.82f, 73.44f,
      -1456.80f, -548.90f, 73.44f, -1454.50f, -518.20f, 34.74f,
      false, -1, false, 0, 0, 0, 0 },
    { "3655 Wild Oats Villa", 800000, 800000, 14000,
      -174.15f, 497.10f, 137.65f, -169.29f, 486.49f, 137.44f,
      -162.50f, 493.80f, 137.44f, -181.20f, 503.40f, 137.40f,
      false, -1, false, 0, 0, 0, 0 },
    { "4 Hangman Ave Villa", 650000, 650000, 11000,
      -823.40f, 179.20f, 71.30f, -812.10f, 179.50f, 72.15f,
      -806.50f, 174.20f, 72.15f, -829.80f, 184.50f, 71.30f,
      false, -1, false, 0, 0, 0, 0 },
    { "4401 Procopio Dr (Paleto)", 220000, 220000, 3800,
      -14.80f, 6557.80f, 31.90f, -14.10f, 6550.20f, 31.90f,
      -11.20f, 6548.50f, 31.90f, -21.50f, 6562.40f, 31.90f,
      false, -1, false, 0, 0, 0, 0 },
    { "1920 Senora Way (Sandy)", 150000, 150000, 2600,
      1972.60f, 3816.10f, 33.40f, 1973.10f, 3819.50f, 33.43f,
      1975.80f, 3818.20f, 33.43f, 1966.20f, 3812.50f, 33.40f,
      false, -1, false, 0, 0, 0, 0 },

    // --- 6 CO SO KINH DOANH ---
    { "Tiem Thao Duoc Smoke on the Water", 204000, 204000, 9300,
      -1171.80f, -1572.20f, 4.66f, 0,0,0, 0,0,0, 0,0,0, true, -1, false, 0,0,0, 0 },
    { "San Bay Sandy Shores", 350000, 350000, 12500,
      1735.50f, 3294.20f, 41.10f, 0,0,0, 0,0,0, 0,0,0, true, -1, false, 0,0,0, 0 },
    { "Rap Phim Tivoli Cinema", 600000, 600000, 18000,
      -1423.20f, -214.50f, 46.50f, 0,0,0, 0,0,0, 0,0,0, true, -1, false, 0,0,0, 0 },
    { "Quan Bar Tequi-la-la", 450000, 450000, 14500,
      -564.50f, 276.80f, 83.10f, 0,0,0, 0,0,0, 0,0,0, true, -1, false, 0,0,0, 0 },
    { "Xuong Do Xe LS Customs", 349000, 349000, 11500,
      731.20f, -1088.80f, 22.16f, 0,0,0, 0,0,0, 0,0,0, true, -1, false, 0,0,0, 0 },
    { "Chuoi Cua Hang 24/7", 180000, 180000, 6500,
      373.80f, 325.80f, 103.56f, 0,0,0, 0,0,0, 0,0,0, true, -1, false, 0,0,0, 0 }
};

// 20 Tram xang mat dat tren toan ban do
const int NUM_GAS_STATIONS = 20;
const float gasStations[NUM_GAS_STATIONS][3] = {
    { 49.41f, 2778.79f, 58.04f },   { 263.89f, 2606.46f, 44.98f },
    { 1039.95f, 2671.13f, 39.55f }, { 1207.26f, 2660.17f, 37.89f },
    { 2539.68f, 2594.19f, 37.94f }, { 2679.85f, 3263.94f, 55.24f },
    { 2005.05f, 3773.88f, 32.40f }, { 1687.15f, 4929.39f, 42.07f },
    { 1701.31f, 6416.02f, 32.76f }, { 179.85f, 6602.83f, 31.86f },
    { -94.46f, 6419.59f, 31.48f },  { -2554.99f, 2334.40f, 33.07f },
    { -1800.37f, 803.66f, 138.65f },{ -1437.62f, -276.74f, 46.20f },
    { -2096.24f, -320.28f, 13.16f },{ -724.61f, -935.16f, 19.21f },
    { -526.01f, -1211.00f, 18.18f },{ -70.21f, -1761.79f, 29.53f },
    { 265.64f, -1261.30f, 29.29f }, { 819.65f, -1028.84f, 26.40f }
};

// 10 Cua hang an uong 24/7 tren ban do
const int NUM_SHOPS = 10;
const float foodShops[NUM_SHOPS][3] = {
    { 373.87f, 325.89f, 103.56f },  { 2557.45f, 382.28f, 108.62f },
    { -3038.93f, 585.95f, 7.90f },  { -3241.92f, 1001.46f, 12.83f },
    { 547.43f, 2671.71f, 42.15f },  { 1961.46f, 3740.67f, 32.34f },
    { 2678.91f, 3280.67f, 55.24f }, { 1729.21f, 6414.13f, 35.03f },
    { 25.72f, -1346.96f, 29.49f },  { -48.51f, -1757.51f, 29.42f }
};

const int MAX_VEH = 32;
Vehicle fuelVehs[MAX_VEH];
float fuelLevels[MAX_VEH];
int fuelCount = 0;

float hunger = 100.0f;
float thirst = 100.0f;
bool isSitting = false;
bool lowNeedFxActive = false;
const Hash chairHashes[10] = {
    0xC6103C44, 0x52124096, 0x1A68C163, 0x9F1601E6, 0x22684664,
    0x6959326A, 0x0516C66A, 0x7C9E64C7, 0x336C8926, 0xB3984019
};

char receiptLog[5][68];
int receiptCount = 0;

int activePhoneApp = 0; // 0: tat, 1: Hao Customs, 2: Dynasty 8 & Sao ke
int appCursor = 0;

// =========================================================================
// 2. CAC HAM TIEN ICH AN TOAN TUYET DOI TREN iOS (ARM64)
// =========================================================================
void CopyStr(char* dst, const char* src, int maxLen) {
    int i = 0;
    while (src[i] != '\0' && i < maxLen - 1) {
        dst[i] = src[i];
        i++;
    }
    dst[i] = '\0';
}

void RecordReceipt(const char* cleanLog, const char* coloredNotify) {
    for (int i = 4; i > 0; i--) {
        CopyStr(receiptLog[i], receiptLog[i - 1], 68);
    }
    CopyStr(receiptLog[0], cleanLog, 68);
    if (receiptCount < 5) receiptCount++;

    UI::_SET_NOTIFICATION_TEXT_ENTRY((char*)"STRING");
    UI::_ADD_TEXT_COMPONENT_STRING((char*)coloredNotify);
    UI::_DRAW_NOTIFICATION(false, true);
}

void ShowHelp(const char* text) {
    UI::_SET_TEXT_COMPONENT_FORMAT((char*)"STRING");
    UI::_ADD_TEXT_COMPONENT_STRING((char*)text);
    UI::_DISPLAY_HELP_TEXT_FROM_STRING_LABEL(0, 0, 1, -1);
}

void DrawHUDText(const char* text, float x, float y, float scale, int r, int g, int b) {
    UI::SET_TEXT_FONT(4);
    UI::SET_TEXT_SCALE(scale, scale);
    UI::SET_TEXT_COLOUR(r, g, b, 255);
    UI::SET_TEXT_OUTLINE();
    UI::_SET_TEXT_ENTRY((char*)"STRING");
    UI::_ADD_TEXT_COMPONENT_STRING((char*)text);
    UI::_DRAW_TEXT(x, y);
}

// Nhan nut X an toan ca khi mo Dien thoai (178) lan khi di bo (22)
bool IsButtonXPressed() {
    return CONTROLS::IS_CONTROL_JUST_PRESSED(0, 22) || CONTROLS::IS_CONTROL_JUST_PRESSED(0, 178);
}

int GetCurrentCharIndex(Ped ped) {
    Hash model = ENTITY::GET_ENTITY_MODEL(ped);
    if (model == GAMEPLAY::GET_HASH_KEY((char*)"player_one")) return 1; // Franklin
    if (model == GAMEPLAY::GET_HASH_KEY((char*)"player_two")) return 2; // Trevor
    return 0; // Michael
}

int GetCharBlipColor(int charIdx) {
    if (charIdx == 1) return 2;  // Xanh la (Franklin)
    if (charIdx == 2) return 17; // Cam (Trevor)
    return 3;                    // Xanh duong (Michael)
}

Hash GetCashStat(int charIdx) {
    if (charIdx == 1) return GAMEPLAY::GET_HASH_KEY((char*)"SP1_TOTAL_CASH");
    if (charIdx == 2) return GAMEPLAY::GET_HASH_KEY((char*)"SP2_TOTAL_CASH");
    return GAMEPLAY::GET_HASH_KEY((char*)"SP0_TOTAL_CASH");
}

int GetPlayerCash(int charIdx) {
    int cash = 0;
    STATS::STAT_GET_INT(GetCashStat(charIdx), &cash, -1);
    return cash;
}

void AddPlayerCash(int charIdx, int delta) {
    Hash stat = GetCashStat(charIdx);
    int cash = 0;
    STATS::STAT_GET_INT(stat, &cash, -1);
    int nextCash = cash + delta;
    if (nextCash < 0) nextCash = 0;
    STATS::STAT_SET_INT(stat, nextCash, true);
}

void TeleportPed(Ped ped, float x, float y, float z) {
    int interior = INTERIOR::GET_INTERIOR_AT_COORDS(x, y, z);
    if (interior != 0) {
        nativeInit(0x2CA429C029CCF247ULL); // PIN_INTERIOR_IN_MEMORY
        nativePush64(interior);
        nativeCall();
        INTERIOR::REFRESH_INTERIOR(interior);
    }
    ENTITY::SET_ENTITY_COORDS(ped, x, y, z, false, false, false, true);
}

void RestoreStaminaSafe(float amount) {
    nativeInit(0xA352C1B864CAEF33ULL); // RESTORE_PLAYER_STAMINA
    nativePush64(PLAYER::PLAYER_ID());
    nativePush64(*(UINT32*)&amount);
    nativeCall();
}

void ClearTimecycleSafe() {
    nativeInit(0x0F07E7745A236711ULL); // CLEAR_TIMECYCLE_MODIFIER
    nativeCall();
}

void IntToStr(int val, char* out) {
    if (val == 0) { out[0] = '0'; out[1] = '\0'; return; }
    char tmp[16];
    int i = 0;
    bool neg = val < 0;
    if (neg) val = -val;
    while (val > 0 && i < 14) {
        tmp[i++] = '0' + (val % 10);
        val /= 10;
    }
    int j = 0;
    if (neg) out[j++] = '-';
    while (i > 0) out[j++] = tmp[--i];
    out[j] = '\0';
}

// =========================================================================
// 3. MODULE XANG XE MAT DAT (AN TOAN KHI LAM NHIEM VU)
// =========================================================================
int GetFuelSlot(Vehicle veh) {
    for (int i = 0; i < fuelCount; i++) {
        if (fuelVehs[i] == veh) return i;
    }
    if (fuelCount < MAX_VEH) {
        fuelVehs[fuelCount] = veh;
        fuelLevels[fuelCount] = 70.0f + (float)GAMEPLAY::GET_RANDOM_INT_IN_RANGE(0, 30);
        return fuelCount++;
    }
    for (int i = 0; i < MAX_VEH - 1; i++) {
        fuelVehs[i] = fuelVehs[i + 1];
        fuelLevels[i] = fuelLevels[i + 1];
    }
    fuelVehs[MAX_VEH - 1] = veh;
    fuelLevels[MAX_VEH - 1] = 85.0f;
    return MAX_VEH - 1;
}

bool IsNearAnyGasStation(Vector3 pos) {
    for (int i = 0; i < NUM_GAS_STATIONS; i++) {
        float d = SYSTEM::VDIST(pos.x, pos.y, pos.z, gasStations[i][0], gasStations[i][1], gasStations[i][2]);
        if (d < 16.0f) return true;
    }
    return false;
}

void UpdateFuelSystem(Ped playerPed, int charIdx, Vector3 pos, float dt, bool inMission) {
    if (!PED::IS_PED_IN_ANY_VEHICLE(playerPed, false)) return;
    Vehicle veh = PED::GET_VEHICLE_PED_IS_IN(playerPed, false);
    if (VEHICLE::GET_PED_IN_VEHICLE_SEAT(veh, -1) != playerPed) return;

    Hash model = ENTITY::GET_ENTITY_MODEL(veh);
    if (VEHICLE::IS_THIS_MODEL_A_BICYCLE(model) ||
        VEHICLE::IS_THIS_MODEL_A_PLANE(model) ||
        VEHICLE::IS_THIS_MODEL_A_HELI(model) ||
        VEHICLE::IS_THIS_MODEL_A_BOAT(model)) return;

    int slot = GetFuelSlot(veh);
    float speed = ENTITY::GET_ENTITY_SPEED(veh);

    if (!inMission) {
        nativeInit(0xAE31E7DF9B5B132EULL); // GET_IS_VEHICLE_ENGINE_RUNNING
        nativePush64(veh);
        bool engineOn = (*nativeCall()) != 0;

        if (engineOn && fuelLevels[slot] > 0.0f) {
            fuelLevels[slot] -= (0.032f + speed * 0.010f) * dt;
            if (fuelLevels[slot] < 0.0f) fuelLevels[slot] = 0.0f;
        }
        if (fuelLevels[slot] <= 0.0f) {
            nativeInit(0x2497C4717C8B881EULL); // SET_VEHICLE_ENGINE_ON
            nativePush64(veh); nativePush64(0); nativePush64(1); nativePush64(0);
            nativeCall();
        }
    }

    int pct = (int)(fuelLevels[slot] + 0.5f);
    char numBuf[8], hud[24] = "Xang: ";
    IntToStr(pct, numBuf);
    int k = 6, m = 0;
    while (numBuf[m] != '\0') hud[k++] = numBuf[m++];
    hud[k++] = '%'; hud[k] = '\0';

    if (pct <= 15) DrawHUDText(hud, 0.165f, 0.80f, 0.44f, 255, 65, 65);
    else if (pct <= 35) DrawHUDText(hud, 0.165f, 0.80f, 0.44f, 255, 205, 50);
    else DrawHUDText(hud, 0.165f, 0.80f, 0.44f, 100, 240, 120);

    if (speed < 2.5f && pct < 100 && IsNearAnyGasStation(pos)) {
        ShowHelp((char*)"Tram xang: Bam nut ~INPUT_CONTEXT~ (Goi y) de do day binh ($2/lit).");
        if (CONTROLS::IS_CONTROL_JUST_PRESSED(0, 51)) {
            int cost = (100 - pct) * 2;
            if (GetPlayerCash(charIdx) >= cost) {
                AddPlayerCash(charIdx, -cost);
                fuelLevels[slot] = 100.0f;
                nativeInit(0x2497C4717C8B881EULL);
                nativePush64(veh); nativePush64(1); nativePush64(1); nativePush64(0);
                nativeCall();
                RecordReceipt("Tram Xang LTD: Do day 100% nhien lieu.", "~y~[TRAM XANG LTD]~w~ Bien lai: Da do day 100% binh xang!");
            } else {
                RecordReceipt("Tram Xang LTD: Giao dich that bai (thieu tien).", "~r~[TRAM XANG LTD]~w~ Tai khoan khong du tien do xang!");
            }
        }
    }
}

// =========================================================================
// 4. MODULE SINH TON DOI/KHAT, HIEU UNG THAT & NGOI GHE
// =========================================================================
void ClearHungerEffects() {
    if (lowNeedFxActive) {
        ClearTimecycleSafe();
        PLAYER::SET_RUN_SPRINT_MULTIPLIER_FOR_PLAYER(PLAYER::PLAYER_ID(), 1.0f);
        lowNeedFxActive = false;
    }
}

void UpdateNeedsAndShops(Ped playerPed, int charIdx, Vector3 pos, float dt, bool inMission) {
    if (inMission) {
        ClearHungerEffects();
        return;
    }

    hunger -= 0.055f * dt;
    thirst -= 0.080f * dt;
    if (hunger < 0.0f) hunger = 0.0f;
    if (thirst < 0.0f) thirst = 0.0f;

    if (hunger < 10.0f || thirst < 10.0f) {
        GRAPHICS::SET_TIMECYCLE_MODIFIER((char*)"drug_wobbly");
        PLAYER::SET_RUN_SPRINT_MULTIPLIER_FOR_PLAYER(PLAYER::PLAYER_ID(), 0.72f);
        lowNeedFxActive = true;
        if (GAMEPLAY::GET_RANDOM_INT_IN_RANGE(0, 120) == 1) {
            int hp = ENTITY::GET_ENTITY_HEALTH(playerPed);
            if (hp > 110) ENTITY::SET_ENTITY_HEALTH(playerPed, hp - 1);
        }
    } else if (hunger < 30.0f || thirst < 30.0f) {
        ClearTimecycleSafe();
        PLAYER::SET_RUN_SPRINT_MULTIPLIER_FOR_PLAYER(PLAYER::PLAYER_ID(), 0.85f);
        lowNeedFxActive = true;
    } else {
        ClearHungerEffects();
    }

    char sHud[36] = "Doi: ";
    char b1[8], b2[8];
    IntToStr((int)hunger, b1);
    IntToStr((int)thirst, b2);
    int p = 5, i = 0;
    while (b1[i]) sHud[p++] = b1[i++];
    sHud[p++] = '%'; sHud[p++] = ' '; sHud[p++] = '|'; sHud[p++] = ' ';
    sHud[p++] = 'K'; sHud[p++] = 'h'; sHud[p++] = 'a'; sHud[p++] = 't'; sHud[p++] = ':'; sHud[p++] = ' ';
    i = 0;
    while (b2[i]) sHud[p++] = b2[i++];
    sHud[p++] = '%'; sHud[p] = '\0';
    DrawHUDText(sHud, 0.165f, 0.835f, 0.40f,
        (hunger < 30.0f || thirst < 30.0f) ? 255 : 230,
        (hunger < 30.0f || thirst < 30.0f) ? 90 : 230, 90);

    if (PED::IS_PED_IN_ANY_VEHICLE(playerPed, false)) {
        isSitting = false;
        return;
    }

    for (int s = 0; s < NUM_SHOPS; s++) {
        float dShop = SYSTEM::VDIST(pos.x, pos.y, pos.z, foodShops[s][0], foodShops[s][1], foodShops[s][2]);
        if (dShop < 2.5f) {
            bool isShopOwner = (assets[11].ownerChar == charIdx);
            ShowHelp((char*)"Cua hang 24/7: Bam ~INPUT_CONTEXT~ (Goi y) an uong hoi phuc ($25).");
            if (CONTROLS::IS_CONTROL_JUST_PRESSED(0, 51)) {
                int price = isShopOwner ? 0 : 25;
                if (GetPlayerCash(charIdx) >= price) {
                    if (price > 0) AddPlayerCash(charIdx, -price);
                    hunger = 100.0f;
                    thirst = 100.0f;
                    ClearHungerEffects();
                    ENTITY::SET_ENTITY_HEALTH(playerPed, ENTITY::GET_ENTITY_MAX_HEALTH(playerPed));
                    RestoreStaminaSafe(100.0f);
                    if (isShopOwner) {
                        RecordReceipt("24/7 Store: Mien phi cho Chu chuoi cua hang ($0).",
                                      "~g~[24/7 STORE]~w~ Mien phi chu cua hang: Da hoi day Doi/Khat!");
                    } else {
                        RecordReceipt("24/7 Store: Combo Banh mi & Nuoc suoi (-$25).",
                                      "~g~[24/7 STORE]~w~ Bien lai -$25: Da hoi day Doi/Khat & Mau!");
                    }
                }
            }
            return;
        }
    }

    if (isSitting) {
        ShowHelp((char*)"Dang ngoi nghi & ngam canh. Bam ~INPUT_CONTEXT~ (Goi y) de dung day.");
        RestoreStaminaSafe(2.0f * dt);
        int hp = ENTITY::GET_ENTITY_HEALTH(playerPed);
        int maxHp = ENTITY::GET_ENTITY_MAX_HEALTH(playerPed);
        if (hp < maxHp && GAMEPLAY::GET_RANDOM_INT_IN_RANGE(0, 40) == 1) {
            ENTITY::SET_ENTITY_HEALTH(playerPed, hp + 1);
        }
        if (CONTROLS::IS_CONTROL_JUST_PRESSED(0, 51) || CONTROLS::IS_CONTROL_JUST_PRESSED(0, 22)) {
            AI::CLEAR_PED_TASKS(playerPed);
            isSitting = false;
        }
        return;
    }

    for (int c = 0; c < 10; c++) {
        nativeInit(0xE143FA2249364369ULL); // GET_CLOSEST_OBJECT_OF_TYPE
        nativePush64(*(UINT32*)&pos.x);
        nativePush64(*(UINT32*)&pos.y);
        nativePush64(*(UINT32*)&pos.z);
        float rad = 1.5f;
        nativePush64(*(UINT32*)&rad);
        nativePush64(chairHashes[c]);
        nativePush64(0); nativePush64(0); nativePush64(1);
        Object chair = (Object)(*nativeCall());
        if (chair != 0 && ENTITY::DOES_ENTITY_EXIST(chair)) {
            ShowHelp((char*)"Bam ~INPUT_CONTEXT~ (Goi y) de ngoi ghe nghi ngoi / ngam canh.");
            if (CONTROLS::IS_CONTROL_JUST_PRESSED(0, 51)) {
                Vector3 cPos = ENTITY::GET_ENTITY_COORDS(chair, true);
                float cHead = ENTITY::GET_ENTITY_HEADING(chair);
                AI::TASK_START_SCENARIO_AT_POSITION(playerPed, (char*)"PROP_HUMAN_SEAT_CHAIR_MP_PLAYER",
                    cPos.x, cPos.y, cPos.z + 0.5f, cHead + 180.0f, 0, true, true);
                isSitting = true;
            }
            break;
        }
    }
}

// =========================================================================
// 5. MODULE BAT DONG SAN, KINH DOANH, TU DO, GARAGE & DIEN THOAI
// =========================================================================
void UpdatePropertiesAndApps(Ped playerPed, int charIdx, Vector3 pos, int now, int& lastMarketTick) {
    if (now - lastMarketTick > 300000) {
        lastMarketTick = now;
        int charIncome = 0;
        for (int i = 0; i < 12; i++) {
            int pctChange = GAMEPLAY::GET_RANDOM_INT_IN_RANGE(-12, 22);
            assets[i].currentPrice = assets[i].basePrice + (assets[i].basePrice * pctChange) / 100;
            if (assets[i].ownerChar == charIdx && (assets[i].isBusiness || assets[i].rentedOut)) {
                charIncome += assets[i].dailyIncome;
            }
        }
        if (charIncome > 0) {
            AddPlayerCash(charIdx, charIncome);
            RecordReceipt("Chi phieu Maze Bank: Da nhan tien thue nha & kinh doanh.",
                          "~b~[MAZE BANK]~w~ Chi phieu thu nhap da chuyen vao tai khoan!");
        }
    }

    for (int i = 0; i < 12; i++) {
        float dOut = SYSTEM::VDIST(pos.x, pos.y, pos.z, assets[i].outX, assets[i].outY, assets[i].outZ);
        if (dOut < 28.0f && !PED::IS_PED_IN_ANY_VEHICLE(playerPed, false)) {
            GRAPHICS::DRAW_MARKER(1, assets[i].outX, assets[i].outY, assets[i].outZ - 1.0f,
                0, 0, 0, 0, 0, 0, 1.2f, 1.2f, 0.8f,
                assets[i].isBusiness ? 255 : 0, 200, 80, 140, false, true, 2, false, nullptr, nullptr, false);

            if (dOut < 1.8f) {
                if (assets[i].ownerChar == -1) {
                    ShowHelp((char*)"Bam ~INPUT_CONTEXT~ (Goi y) de mua bat dong san / co so nay.");
                    if (CONTROLS::IS_CONTROL_JUST_PRESSED(0, 51)) {
                        if (GetPlayerCash(charIdx) >= assets[i].currentPrice) {
                            AddPlayerCash(charIdx, -assets[i].currentPrice);
                            assets[i].ownerChar = charIdx;
                            UI::SET_BLIP_SPRITE(assets[i].blip, assets[i].isBusiness ? 375 : 40);
                            UI::SET_BLIP_COLOUR(assets[i].blip, GetCharBlipColor(charIdx));
                            RecordReceipt("Hop dong Dynasty 8: Da mua tai san thanh cong!",
                                          "~b~[DYNASTY 8]~w~ Hop dong thanh cong! Mo Dien thoai bam X de quan ly.");
                        } else {
                            RecordReceipt("Dynasty 8: Tai khoan khong du tien mua tai san.",
                                          "~r~[DYNASTY 8]~w~ Khong du tien mat de mua tai san nay!");
                        }
                    }
                } else if (assets[i].ownerChar != charIdx) {
                    ShowHelp((char*)"Tai san nay da thuoc quyen so huu cua nhan vat khac.");
                } else if (!assets[i].isBusiness && !assets[i].rentedOut) {
                    ShowHelp((char*)"Bam ~INPUT_CONTEXT~ (Goi y) de vao nha.");
                    if (CONTROLS::IS_CONTROL_JUST_PRESSED(0, 51)) {
                        TeleportPed(playerPed, assets[i].inX, assets[i].inY, assets[i].inZ);
                    }
                } else if (assets[i].rentedOut) {
                    ShowHelp((char*)"Nha dang cho thue. Mo Dien thoai bam X de quan ly.");
                } else {
                    ShowHelp((char*)"Ban la chu co so nay. Loi nhuan gui ve chi phieu Maze Bank.");
                }
            }
        }

        if (!assets[i].isBusiness && assets[i].ownerChar == charIdx && !assets[i].rentedOut) {
            float dIn = SYSTEM::VDIST(pos.x, pos.y, pos.z, assets[i].inX, assets[i].inY, assets[i].inZ);
            if (dIn < 12.0f) {
                GRAPHICS::DRAW_MARKER(1, assets[i].inX, assets[i].inY, assets[i].inZ - 1.0f,
                    0, 0, 0, 0, 0, 0, 1.0f, 1.0f, 0.6f, 255, 180, 0, 140, false, true, 2, false, nullptr, nullptr, false);
                if (dIn < 1.6f) {
                    ShowHelp((char*)"Bam ~INPUT_CONTEXT~ (Goi y) de ra khoi nha.");
                    if (CONTROLS::IS_CONTROL_JUST_PRESSED(0, 51)) {
                        TeleportPed(playerPed, assets[i].outX, assets[i].outY, assets[i].outZ);
                    }
                }
            }

            float dWard = SYSTEM::VDIST(pos.x, pos.y, pos.z, assets[i].wardX, assets[i].wardY, assets[i].wardZ);
            if (dWard < 10.0f) {
                GRAPHICS::DRAW_MARKER(1, assets[i].wardX, assets[i].wardY, assets[i].wardZ - 1.0f,
                    0, 0, 0, 0, 0, 0, 0.9f, 0.9f, 0.6f, 100, 180, 255, 140, false, true, 2, false, nullptr, nullptr, false);
                if (dWard < 1.5f) {
                    ShowHelp((char*)"Tu quan ao: Bam ~INPUT_CONTEXT~ (Goi y) de doi trang phuc.");
                    if (CONTROLS::IS_CONTROL_JUST_PRESSED(0, 51)) {
                        PED::SET_PED_RANDOM_COMPONENT_VARIATION(playerPed, true);
                        RecordReceipt("Tu quan ao: Da thay trang phuc moi.", "~b~[NHA RIENG]~w~ Da doi trang phuc tai tu quan ao!");
                    }
                }
            }

            float dGar = SYSTEM::VDIST(pos.x, pos.y, pos.z, assets[i].garX, assets[i].garY, assets[i].garZ);
            if (dGar < 22.0f) {
                GRAPHICS::DRAW_MARKER(1, assets[i].garX, assets[i].garY, assets[i].garZ - 1.0f,
                    0, 0, 0, 0, 0, 0, 2.2f, 2.2f, 0.8f, 80, 220, 255, 130, false, true, 2, false, nullptr, nullptr, false);
                if (dGar < 2.8f) {
                    if (PED::IS_PED_IN_ANY_VEHICLE(playerPed, false)) {
                        ShowHelp((char*)"Garage Nha: Bam ~INPUT_CONTEXT~ (Goi y) de cat xe nay vao Garage.");
                        if (CONTROLS::IS_CONTROL_JUST_PRESSED(0, 51)) {
                            Vehicle v = PED::GET_VEHICLE_PED_IS_IN(playerPed, false);
                            assets[i].savedVehModel = ENTITY::GET_ENTITY_MODEL(v);
                            VEHICLE::GET_VEHICLE_COLOURS(v, &assets[i].savedColor1, &assets[i].savedColor2);
                            ENTITY::SET_ENTITY_AS_MISSION_ENTITY(v, true, true);
                            VEHICLE::DELETE_VEHICLE(&v);
                            RecordReceipt("Garage Nha: Da cat phuong tien an toan.", "~b~[GARAGE NHA]~w~ Da luu xe vao Garage nha rieng!");
                        }
                    } else if (assets[i].savedVehModel != 0) {
                        ShowHelp((char*)"Garage Nha: Bam ~INPUT_CONTEXT~ (Goi y) de lay xe da luu ra.");
                        if (CONTROLS::IS_CONTROL_JUST_PRESSED(0, 51)) {
                            STREAMING::REQUEST_MODEL(assets[i].savedVehModel);
                            int guard = 0;
                            while (!STREAMING::HAS_MODEL_LOADED(assets[i].savedVehModel) && guard < 100) {
                                scriptWait(10);
                                guard++;
                            }
                            if (STREAMING::HAS_MODEL_LOADED(assets[i].savedVehModel)) {
                                Vehicle spawned = VEHICLE::CREATE_VEHICLE(assets[i].savedVehModel,
                                    assets[i].garX, assets[i].garY, assets[i].garZ + 0.5f,
                                    ENTITY::GET_ENTITY_HEADING(playerPed), true, false);
                                VEHICLE::SET_VEHICLE_COLOURS(spawned, assets[i].savedColor1, assets[i].savedColor2);
                                VEHICLE::SET_VEHICLE_ON_GROUND_PROPERLY(spawned);
                                PED::SET_PED_INTO_VEHICLE(playerPed, spawned, -1);
                                STREAMING::SET_MODEL_AS_NO_LONGER_NEEDED(assets[i].savedVehModel);
                                RecordReceipt("Garage Nha: Da trieu hoi xe ra san.", "~b~[GARAGE NHA]~w~ Da lay xe tu Garage ra san!");
                            }
                        }
                    }
                }
            }
        }
    }

    // Kiem tra trang thai mo Dien thoai (Ho tro nut X ca ID 22 lan 178)
    bool phoneOpen = PED::IS_PED_RUNNING_MOBILE_PHONE_TASK(playerPed);
    if (phoneOpen && activePhoneApp == 0) {
        ShowHelp((char*)"Dien thoai: Bam ~INPUT_CONTEXT~ (Goi y) mo Hao Customs | Bam (X) mo App Nha Dat.");
        if (CONTROLS::IS_CONTROL_JUST_PRESSED(0, 51)) {
            activePhoneApp = 1;
            appCursor = 0;
        } else if (IsButtonXPressed()) {
            activePhoneApp = 2;
            appCursor = 0;
        }
    }

    // --- APP 1: HAO CUSTOMS (SUA, DO XE & GIAO TAN NOI) ---
    if (activePhoneApp == 1) {
        DrawHUDText("=== HAO CUSTOMS & DICH VU XE ===", 0.32f, 0.22f, 0.48f, 255, 210, 70);
        const char* haoOpts[4] = {
            "1. Sua chua, Do Max Turbo & Giao TAI CHO ($500)",
            "2. Sua chua, Do Max Turbo & Giao DIEM CHAM MAP ($500)",
            "3. Sua chua, Do Max Turbo & Giao VE NHA ($500)",
            "4. Son doi mau xe ngau nhien & Do day xang ($200)"
        };
        for (int k = 0; k < 4; k++) {
            DrawHUDText(haoOpts[k], 0.32f, 0.28f + k * 0.045f, 0.42f,
                (appCursor == k) ? 100 : 220, (appCursor == k) ? 255 : 220, (appCursor == k) ? 120 : 220);
        }
        ShowHelp((char*)"Hao App: [Goi y] Chon muc | [X] Chuyen dong | [Nap (RB)] Dong App");

        if (IsButtonXPressed()) {
            appCursor = (appCursor + 1) % 4;
        } else if (CONTROLS::IS_CONTROL_JUST_PRESSED(0, 44)) {
            activePhoneApp = 0;
        } else if (CONTROLS::IS_CONTROL_JUST_PRESSED(0, 51)) {
            Vehicle lastVeh = PLAYER::GET_PLAYERS_LAST_VEHICLE();
            if (lastVeh == 0 || !ENTITY::DOES_ENTITY_EXIST(lastVeh)) {
                RecordReceipt("Hao Customs: Chua tim thay xe gan day.", "~y~[HAO CUSTOMS]~w~ Ban can lai xe truoc khi goi Hao!");
                activePhoneApp = 0;
                return;
            }
            bool freeOwner = (assets[10].ownerChar == charIdx);
            int fee = freeOwner ? 0 : ((appCursor == 3) ? 200 : 500);
            if (GetPlayerCash(charIdx) < fee) {
                RecordReceipt("Hao Customs: Khong du phi dich vu.", "~r~[HAO CUSTOMS]~w~ Tai khoan khong du tien thanh toan!");
                activePhoneApp = 0;
                return;
            }
            if (fee > 0) AddPlayerCash(charIdx, -fee);

            VEHICLE::SET_VEHICLE_FIXED(lastVeh);
            nativeInit(0x953DA1E1B12C0491ULL); // SET_VEHICLE_DEFORMATION_FIXED
            nativePush64(lastVeh);
            nativeCall();
            VEHICLE::SET_VEHICLE_DIRT_LEVEL(lastVeh, 0.0f);
            VEHICLE::SET_VEHICLE_MOD_KIT(lastVeh, 0);
            VEHICLE::TOGGLE_VEHICLE_MOD(lastVeh, 18, true); // Turbo
            int slot = GetFuelSlot(lastVeh);
            fuelLevels[slot] = 100.0f;

            if (appCursor == 3) {
                VEHICLE::SET_VEHICLE_COLOURS(lastVeh,
                    GAMEPLAY::GET_RANDOM_INT_IN_RANGE(0, 150),
                    GAMEPLAY::GET_RANDOM_INT_IN_RANGE(0, 150));
                RecordReceipt("SMS Hao: Da son mau moi & do day xang xong!",
                              "~y~[SMS TU HAO]~w~ Da son mau moi & do day 100% xang cho xe!");
            } else {
                Vector3 target = pos;
                if (appCursor == 1 && UI::IS_WAYPOINT_ACTIVE()) {
                    Blip wp = UI::GET_FIRST_BLIP_INFO_ID(8);
                    if (UI::DOES_BLIP_EXIST(wp)) target = UI::GET_BLIP_COORDS(wp);
                } else if (appCursor == 2) {
                    for (int h = 0; h < 6; h++) {
                        if (assets[h].ownerChar == charIdx) {
                            target.x = assets[h].garX; target.y = assets[h].garY; target.z = assets[h].garZ;
                            break;
                        }
                    }
                } else {
                    Vector3 fwd = ENTITY::GET_ENTITY_FORWARD_VECTOR(playerPed);
                    target.x = pos.x + fwd.x * 4.5f;
                    target.y = pos.y + fwd.y * 4.5f;
                    target.z = pos.z + 0.5f;
                }
                ENTITY::SET_ENTITY_COORDS(lastVeh, target.x, target.y, target.z, false, false, false, true);
                VEHICLE::SET_VEHICLE_ON_GROUND_PROPERLY(lastVeh);
                RecordReceipt("SMS Hao: Xe da sua, do Turbo & giao toi diem hen!",
                              "~y~[SMS TU HAO]~w~ Xe da sua moi, do Turbo & giao toi diem hen!");
            }
            activePhoneApp = 0;
        }
    }

    // --- APP 2: DYNASTY 8, KINH DOANH & SO SAO KE HOA DON ---
    if (activePhoneApp == 2) {
        int ownedList[12], oCount = 0;
        for (int i = 0; i < 12; i++) if (assets[i].ownerChar == charIdx) ownedList[oCount++] = i;

        DrawHUDText("=== DYNASTY 8 & SAO KE TAI CHINH ===", 0.30f, 0.20f, 0.46f, 100, 220, 255);
        if (oCount == 0) {
            DrawHUDText("Ban chua so huu nha o hay co so kinh doanh nao.", 0.30f, 0.25f, 0.42f, 220, 220, 220);
        } else {
            if (appCursor >= oCount) appCursor = 0;
            int idx = ownedList[appCursor];
            DrawHUDText(assets[idx].name, 0.30f, 0.25f, 0.45f, 120, 255, 140);
            DrawHUDText(assets[idx].isBusiness ? "Loai: Co so kinh doanh dang hoat dong"
                       : (assets[idx].rentedOut ? "Trang thai: Dang CHO THUE sinh loi" : "Trang thai: Dang O TRUC TIEP"),
                       0.30f, 0.295f, 0.40f, 255, 255, 255);
        }

        DrawHUDText("--- 3 Hoa don / Chi phieu gan nhat ---", 0.30f, 0.36f, 0.40f, 255, 210, 100);
        int showLogs = (receiptCount < 3) ? receiptCount : 3;
        for (int r = 0; r < showLogs; r++) {
            DrawHUDText(receiptLog[r], 0.30f, 0.405f + r * 0.038f, 0.36f, 210, 210, 210);
        }

        ShowHelp((char*)"Dynasty 8: [Goi y] Cho thue/O | [Vu khi (LB)] Ban tai san | [X] Chuyen | [RB] Dong");

        if (oCount > 0) {
            int idx = ownedList[appCursor];
            if (CONTROLS::IS_CONTROL_JUST_PRESSED(0, 51) && !assets[idx].isBusiness) {
                assets[idx].rentedOut = !assets[idx].rentedOut;
                RecordReceipt(assets[idx].rentedOut ? "Dynasty 8: Chuyen sang CHO THUE." : "Dynasty 8: Thu hoi nha de O.",
                              assets[idx].rentedOut ? "~b~[DYNASTY 8]~w~ Da chuyen nha sang CHO THUE!"
                                                    : "~b~[DYNASTY 8]~w~ Da thu hoi nha de O TRUC TIEP!");
            } else if (CONTROLS::IS_CONTROL_JUST_PRESSED(0, 37)) {
                AddPlayerCash(charIdx, assets[idx].currentPrice);
                assets[idx].ownerChar = -1;
                assets[idx].rentedOut = false;
                UI::SET_BLIP_SPRITE(assets[idx].blip, assets[idx].isBusiness ? 375 : 374);
                UI::SET_BLIP_COLOUR(assets[idx].blip, assets[idx].isBusiness ? 5 : 2);
                RecordReceipt("Chi phieu Dynasty 8: Da ban tai san thanh cong!",
                              "~g~[CHI PHIEU DYNASTY 8]~w~ Da ban tai san & nhan tien vao tai khoan!");
                appCursor = 0;
            } else if (IsButtonXPressed()) {
                appCursor = (appCursor + 1) % oCount;
            }
        }
        if (CONTROLS::IS_CONTROL_JUST_PRESSED(0, 44)) {
            activePhoneApp = 0;
        }
    }
}

// =========================================================================
// 6. VONG LAP CHINH & KHOI TAO PLUGIN
// =========================================================================
void ScriptMain() {
    bool initialized = false;
    int lastTick = 0;
    int lastMarketTick = 0;

    while (true) {
        Ped playerPed = PLAYER::PLAYER_PED_ID();

        if (ENTITY::DOES_ENTITY_EXIST(playerPed) && !ENTITY::IS_ENTITY_DEAD(playerPed)) {
            if (!initialized) {
                for (int i = 0; i < 12; i++) {
                    assets[i].blip = UI::ADD_BLIP_FOR_COORD(assets[i].outX, assets[i].outY, assets[i].outZ);
                    UI::SET_BLIP_SPRITE(assets[i].blip, assets[i].isBusiness ? 375 : 374);
                    UI::SET_BLIP_COLOUR(assets[i].blip, assets[i].isBusiness ? 5 : 2);
                    UI::SET_BLIP_AS_SHORT_RANGE(assets[i].blip, true);
                }
                for (int g = 0; g < NUM_GAS_STATIONS; g++) {
                    Blip gb = UI::ADD_BLIP_FOR_COORD(gasStations[g][0], gasStations[g][1], gasStations[g][2]);
                    UI::SET_BLIP_SPRITE(gb, 361);
                    UI::SET_BLIP_COLOUR(gb, 47);
                    UI::SET_BLIP_AS_SHORT_RANGE(gb, true);
                }
                for (int s = 0; s < NUM_SHOPS; s++) {
                    Blip sb = UI::ADD_BLIP_FOR_COORD(foodShops[s][0], foodShops[s][1], foodShops[s][2]);
                    UI::SET_BLIP_SPRITE(sb, 52);
                    UI::SET_BLIP_COLOUR(sb, 2);
                    UI::SET_BLIP_AS_SHORT_RANGE(sb, true);
                }

                RecordReceipt("Khoi dong RP v2.0 thanh cong!", "~g~[HE THONG RP v2.0]~w~ Da tai thanh cong! An toan khi lam nhiem vu.");
                lastTick = GAMEPLAY::GET_GAME_TIMER();
                lastMarketTick = lastTick;
                initialized = true;
            }

            int now = GAMEPLAY::GET_GAME_TIMER();
            float dt = (now - lastTick) / 1000.0f;
            if (dt > 0.5f) dt = 0.05f;
            lastTick = now;

            bool inMission = (GAMEPLAY::GET_MISSION_FLAG() != 0) || CUTSCENE::IS_CUTSCENE_ACTIVE();
            int charIdx = GetCurrentCharIndex(playerPed);
            Vector3 pos = ENTITY::GET_ENTITY_COORDS(playerPed, true);

            UpdatePropertiesAndApps(playerPed, charIdx, pos, now, lastMarketTick);
            UpdateFuelSystem(playerPed, charIdx, pos, dt, inMission);
            UpdateNeedsAndShops(playerPed, charIdx, pos, dt, inMission);
        }
        scriptWait(0);
    }
}

extern "C" __attribute__((visibility("default"))) bool DllMain(HMODULE hInstance, DWORD reason, void* lpReserved) {
    if (reason == 1) {
        scriptRegister(hInstance, ScriptMain);
    } else if (reason == 0) {
        scriptUnregister(hInstance);
    }
    return true;
}
