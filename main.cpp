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
// 1. CAU TRUC DU LIEU NEN TANG
// =========================================================================
struct Asset {
    const char* name;
    int basePrice;
    int currentPrice;
    int dailyIncome;
    float outX, outY, outZ;
    float inX, inY, inZ;
    bool isBusiness;
    bool owned;
    bool rentedOut;
    Blip blip;
};

Asset assets[12] = {
    // --- 6 NHA O ---
    { "Eclipse Towers Apt 3", 500000, 500000, 8500, -777.05f, 312.95f, 85.70f, -773.41f, 341.77f, 211.40f, false, false, false, 0 },
    { "Del Perro Heights Apt 4", 468000, 468000, 7800, -1447.20f, -537.85f, 34.74f, -1468.14f, -541.82f, 73.44f, false, false, false, 0 },
    { "3655 Wild Oats Villa", 800000, 800000, 14000, -174.15f, 497.10f, 137.65f, -169.29f, 486.49f, 137.44f, false, false, false, 0 },
    { "4 Hangman Ave Villa", 650000, 650000, 11000, -823.40f, 179.20f, 71.30f, -812.10f, 179.50f, 72.15f, false, false, false, 0 },
    { "4401 Procopio Dr (Paleto)", 220000, 220000, 3800, -14.80f, 6557.80f, 31.90f, -14.10f, 6550.20f, 31.90f, false, false, false, 0 },
    { "1920 Senora Way (Sandy)", 150000, 150000, 2600, 1972.60f, 3816.10f, 33.40f, 1973.10f, 3819.50f, 33.43f, false, false, false, 0 },

    // --- 6 CO SO KINH DOANH ---
    { "Tiem Thao Duoc Smoke on the Water", 204000, 204000, 9300, -1171.80f, -1572.20f, 4.66f, 0.0f, 0.0f, 0.0f, true, false, false, 0 },
    { "San Bay Sandy Shores", 350000, 350000, 12500, 1735.50f, 3294.20f, 41.10f, 0.0f, 0.0f, 0.0f, true, false, false, 0 },
    { "Rap Phim Tivoli Cinema", 600000, 600000, 18000, -1423.20f, -214.50f, 46.50f, 0.0f, 0.0f, 0.0f, true, false, false, 0 },
    { "Quan Bar Tequi-la-la", 450000, 450000, 14500, -564.50f, 276.80f, 83.10f, 0.0f, 0.0f, 0.0f, true, false, false, 0 },
    { "Xuong Do Xe LS Customs", 349000, 349000, 11500, 731.20f, -1088.80f, 22.16f, 0.0f, 0.0f, 0.0f, true, false, false, 0 },
    { "Cua Hang Tien Loi 24/7", 180000, 180000, 6500, 373.80f, 325.80f, 103.56f, 0.0f, 0.0f, 0.0f, true, false, false, 0 }
};

const int MAX_VEH = 32;
Vehicle fuelVehs[MAX_VEH];
float fuelLevels[MAX_VEH];
int fuelCount = 0;

const Hash pumpHashes[7] = {
    0x4FBE8211, 0x72496215, 0x85989169, 0x277396D9,
    0x64628E36, 0x65553E14, 0x73307500
};

float hunger = 100.0f;
float thirst = 100.0f;
bool isSitting = false;
const Hash chairHashes[10] = {
    0xC6103C44, 0x52124096, 0x1A68C163, 0x9F1601E6, 0x22684664,
    0x6959326A, 0x0516C66A, 0x7C9E64C7, 0x336C8926, 0xB3984019
};

int mechanicMenuStep = 0;
bool dynastyAppOpen = false;
int selectedOwnedIdx = 0;

// =========================================================================
// 2. CAC HAM TIEN ICH AN TOAN TUYET DOI TREN iOS
// =========================================================================
void SendPhoneReceipt(const char* sender, const char* subject, const char* body) {
    UI::_SET_NOTIFICATION_TEXT_ENTRY((char*)"STRING");
    UI::_ADD_TEXT_COMPONENT_STRING((char*)body);
    nativeInit(0x1CCD9A37359072CFULL); // _SET_NOTIFICATION_MESSAGE
    nativePush64((UINT64)"CHAR_BANK_MAZE");
    nativePush64((UINT64)"CHAR_BANK_MAZE");
    nativePush64(1);
    nativePush64(1);
    nativePush64((UINT64)sender);
    nativePush64((UINT64)subject);
    nativeCall();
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

Hash GetCashStat(Ped ped) {
    Hash model = ENTITY::GET_ENTITY_MODEL(ped);
    if (model == GAMEPLAY::GET_HASH_KEY((char*)"player_one")) return GAMEPLAY::GET_HASH_KEY((char*)"SP1_TOTAL_CASH");
    if (model == GAMEPLAY::GET_HASH_KEY((char*)"player_two")) return GAMEPLAY::GET_HASH_KEY((char*)"SP2_TOTAL_CASH");
    return GAMEPLAY::GET_HASH_KEY((char*)"SP0_TOTAL_CASH");
}

int GetPlayerCash(Ped ped) {
    int cash = 0;
    STATS::STAT_GET_INT(GetCashStat(ped), &cash, -1);
    return cash;
}

void AddPlayerCash(Ped ped, int delta) {
    Hash stat = GetCashStat(ped);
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
// 3. MODULE XANG XE MAT DAT (O TO, XE MAY & XE MOD)
// =========================================================================
int GetFuelSlot(Vehicle veh) {
    for (int i = 0; i < fuelCount; i++) {
        if (fuelVehs[i] == veh) return i;
    }
    if (fuelCount < MAX_VEH) {
        fuelVehs[fuelCount] = veh;
        fuelLevels[fuelCount] = 65.0f + (float)GAMEPLAY::GET_RANDOM_INT_IN_RANGE(0, 35);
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

bool IsNearGroundPump(Vector3 pos) {
    for (int i = 0; i < 7; i++) {
        nativeInit(0xE143FA2249364369ULL); // GET_CLOSEST_OBJECT_OF_TYPE
        nativePush64(*(UINT32*)&pos.x);
        nativePush64(*(UINT32*)&pos.y);
        nativePush64(*(UINT32*)&pos.z);
        float rad = 6.5f;
        nativePush64(*(UINT32*)&rad);
        nativePush64(pumpHashes[i]);
        nativePush64(0); nativePush64(0); nativePush64(1);
        Object obj = (Object)(*nativeCall());
        if (obj != 0 && ENTITY::DOES_ENTITY_EXIST(obj)) return true;
    }
    return false;
}

void UpdateFuelSystem(Ped playerPed, Vector3 pos, float dt) {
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

    nativeInit(0xAE31E7DF9B5B132EULL); // GET_IS_VEHICLE_ENGINE_RUNNING
    nativePush64(veh);
    bool engineOn = (*nativeCall()) != 0;

    if (engineOn && fuelLevels[slot] > 0.0f) {
        fuelLevels[slot] -= (0.035f + speed * 0.011f) * dt;
        if (fuelLevels[slot] < 0.0f) fuelLevels[slot] = 0.0f;
    }

    if (fuelLevels[slot] <= 0.0f) {
        nativeInit(0x2497C4717C8B881EULL); // SET_VEHICLE_ENGINE_ON
        nativePush64(veh); nativePush64(0); nativePush64(1); nativePush64(0);
        nativeCall();
    }

    int pct = (int)(fuelLevels[slot] + 0.5f);
    char numBuf[8], hud[20] = "Xang: ";
    IntToStr(pct, numBuf);
    int k = 6, m = 0;
    while (numBuf[m] != '\0') hud[k++] = numBuf[m++];
    hud[k++] = '%'; hud[k] = '\0';

    if (pct <= 15) DrawHUDText(hud, 0.165f, 0.80f, 0.44f, 255, 65, 65);
    else if (pct <= 35) DrawHUDText(hud, 0.165f, 0.80f, 0.44f, 255, 205, 50);
    else DrawHUDText(hud, 0.165f, 0.80f, 0.44f, 100, 240, 120);

    if (speed < 2.0f && pct < 100 && IsNearGroundPump(pos)) {
        ShowHelp((char*)"Bam nut ~INPUT_CONTEXT~ (Goi y) de do day xang ($2/lit).");
        if (CONTROLS::IS_CONTROL_JUST_PRESSED(0, 51)) {
            int cost = (100 - pct) * 2;
            if (GetPlayerCash(playerPed) >= cost) {
                AddPlayerCash(playerPed, -cost);
                fuelLevels[slot] = 100.0f;
                nativeInit(0x2497C4717C8B881EULL);
                nativePush64(veh); nativePush64(1); nativePush64(1); nativePush64(0);
                nativeCall();
                SendPhoneReceipt("TRAM XANG LTD", "Bien lai do nhien lieu", "Da do day 100% binh xang. Cam on quy khach!");
            } else {
                SendPhoneReceipt("TRAM XANG LTD", "Giao dich that bai", "Tai khoan khong du tien thanh toan xang.");
            }
        }
    }
}

// =========================================================================
// 4. MODULE AN UONG, DOI/KHAT & NGOI GHE TUONG TAC
// =========================================================================
void UpdateNeedsAndChairs(Ped playerPed, Vector3 pos, float dt) {
    hunger -= 0.06f * dt;
    thirst -= 0.09f * dt;
    if (hunger < 0.0f) hunger = 0.0f;
    if (thirst < 0.0f) thirst = 0.0f;

    char sHud[32] = "Doi: ";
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
    DrawHUDText(sHud, 0.165f, 0.835f, 0.40f, 230, 230, 230);

    if (PED::IS_PED_IN_ANY_VEHICLE(playerPed, false)) {
        isSitting = false;
        return;
    }

    float distShop = SYSTEM::VDIST(pos.x, pos.y, pos.z, assets[11].outX, assets[11].outY, assets[11].outZ);
    if (distShop < 2.2f) {
        ShowHelp((char*)"Bam ~INPUT_CONTEXT~ (Goi y) mua Combo An Uong ($25).");
        if (CONTROLS::IS_CONTROL_JUST_PRESSED(0, 51)) {
            int price = assets[11].owned ? 0 : 25;
            if (GetPlayerCash(playerPed) >= price) {
                if (price > 0) AddPlayerCash(playerPed, -price);
                hunger = 100.0f;
                thirst = 100.0f;
                int maxHp = ENTITY::GET_ENTITY_MAX_HEALTH(playerPed);
                ENTITY::SET_ENTITY_HEALTH(playerPed, maxHp);
                RestoreStaminaSafe(100.0f);
                SendPhoneReceipt("CUA HANG 24/7", "Bien lai mua hang",
                    assets[11].owned ? "Mien phi cho Chu cua hang! Da hoi day Doi/Khat & Mau."
                                     : "Da thanh toan $25 Combo Banh mi & Nuoc suoi.");
            }
        }
        return;
    }

    if (isSitting) {
        ShowHelp((char*)"Dang ngoi nghi & ngam canh. Bam ~INPUT_CONTEXT~ (Goi y) de dung day.");
        RestoreStaminaSafe(1.5f * dt);
        int hp = ENTITY::GET_ENTITY_HEALTH(playerPed);
        int maxHp = ENTITY::GET_ENTITY_MAX_HEALTH(playerPed);
        if (hp < maxHp) ENTITY::SET_ENTITY_HEALTH(playerPed, hp + 1);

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
        float rad = 1.6f;
        nativePush64(*(UINT32*)&rad);
        nativePush64(chairHashes[c]);
        nativePush64(0); nativePush64(0); nativePush64(1);
        Object chair = (Object)(*nativeCall());
        if (chair != 0 && ENTITY::DOES_ENTITY_EXIST(chair)) {
            ShowHelp((char*)"Bam ~INPUT_CONTEXT~ (Goi y) de ngoi ghe nghi ngoi / an uong.");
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
// 5. MODULE BAT DONG SAN, KINH DOANH & UNG DUNG QUAN LY DIEN THOAI
// =========================================================================
void UpdatePropertiesAndPhone(Ped playerPed, Vector3 pos, int now, int& lastMarketTick) {
    if (now - lastMarketTick > 300000) {
        lastMarketTick = now;
        int totalIncome = 0;
        for (int i = 0; i < 12; i++) {
            int pctChange = GAMEPLAY::GET_RANDOM_INT_IN_RANGE(-12, 22);
            assets[i].currentPrice = assets[i].basePrice + (assets[i].basePrice * pctChange) / 100;
            if (assets[i].owned && (assets[i].isBusiness || assets[i].rentedOut)) {
                totalIncome += assets[i].dailyIncome;
            }
        }
        if (totalIncome > 0) {
            AddPlayerCash(playerPed, totalIncome);
            SendPhoneReceipt("DYNASTY 8 & MAZE", "Sao ke thu nhap tai san", "Da chuyen khoan tien thue nha & loi nhuan kinh doanh vao tai khoan!");
        } else {
            SendPhoneReceipt("DYNASTY 8 NEWS", "Bien dong thi truong dat", "Gia bat dong san toan thanh pho vua cap nhat theo thi truong.");
        }
    }

    if (!PED::IS_PED_IN_ANY_VEHICLE(playerPed, false)) {
        for (int i = 0; i < 12; i++) {
            float dOut = SYSTEM::VDIST(pos.x, pos.y, pos.z, assets[i].outX, assets[i].outY, assets[i].outZ);
            if (dOut < 30.0f) {
                GRAPHICS::DRAW_MARKER(1, assets[i].outX, assets[i].outY, assets[i].outZ - 1.0f,
                    0, 0, 0, 0, 0, 0, 1.2f, 1.2f, 0.8f,
                    assets[i].isBusiness ? 255 : 0, 200, 80, 140, false, true, 2, false, nullptr, nullptr, false);

                if (dOut < 1.8f) {
                    if (!assets[i].owned) {
                        ShowHelp((char*)"Bam ~INPUT_CONTEXT~ (Goi y) de mua tai san / co so nay.");
                        if (CONTROLS::IS_CONTROL_JUST_PRESSED(0, 51)) {
                            if (GetPlayerCash(playerPed) >= assets[i].currentPrice) {
                                AddPlayerCash(playerPed, -assets[i].currentPrice);
                                assets[i].owned = true;
                                UI::SET_BLIP_SPRITE(assets[i].blip, assets[i].isBusiness ? 375 : 40);
                                UI::SET_BLIP_COLOUR(assets[i].blip, 3);
                                SendPhoneReceipt("DYNASTY 8 CORP", "Hop dong mua ban", "Da so huu tai san moi! Mo Dien thoai bam Nap dan (B) de quan ly.");
                            } else {
                                SendPhoneReceipt("DYNASTY 8 CORP", "Tu choi giao dich", "Ban khong du tien mat de mua tai san nay.");
                            }
                        }
                    } else if (!assets[i].isBusiness && !assets[i].rentedOut) {
                        ShowHelp((char*)"Bam ~INPUT_CONTEXT~ (Goi y) de vao nha.");
                        if (CONTROLS::IS_CONTROL_JUST_PRESSED(0, 51)) {
                            TeleportPed(playerPed, assets[i].inX, assets[i].inY, assets[i].inZ);
                        }
                    } else if (assets[i].rentedOut) {
                        ShowHelp((char*)"Nha dang cho thue. Mo Dien thoai bam Nap dan (B) de ngung cho thue.");
                    } else {
                        ShowHelp((char*)"Ban la chu co so nay. Loi nhuan tu dong chuyen ve Dien thoai.");
                    }
                }
            }

            if (assets[i].owned && !assets[i].isBusiness && !assets[i].rentedOut) {
                float dIn = SYSTEM::VDIST(pos.x, pos.y, pos.z, assets[i].inX, assets[i].inY, assets[i].inZ);
                if (dIn < 12.0f) {
                    GRAPHICS::DRAW_MARKER(1, assets[i].inX, assets[i].inY, assets[i].inZ - 1.0f,
                        0, 0, 0, 0, 0, 0, 1.0f, 1.0f, 0.6f, 255, 180, 0, 140, false, true, 2, false, nullptr, nullptr, false);
                    if (dIn < 1.6f) {
                        ShowHelp((char*)"Bam ~INPUT_CONTEXT~ (Goi y) de ra ngoai.");
                        if (CONTROLS::IS_CONTROL_JUST_PRESSED(0, 51)) {
                            TeleportPed(playerPed, assets[i].outX, assets[i].outY, assets[i].outZ);
                        }
                    }
                }
            }
        }
    }

    // Kiem tra trang thai mo Dien thoai
    bool phoneOpen = PED::IS_PED_RUNNING_MOBILE_PHONE_TASK(playerPed);
    if (phoneOpen && mechanicMenuStep == 0 && !dynastyAppOpen) {
        ShowHelp((char*)"Dien thoai: Bam ~INPUT_CONTEXT~ (Goi y) goi Tho may Hao | Bam ~INPUT_RELOAD~ (B) mo App Nha Dat.");
        if (CONTROLS::IS_CONTROL_JUST_PRESSED(0, 51)) {
            mechanicMenuStep = 1;
        } else if (CONTROLS::IS_CONTROL_JUST_PRESSED(0, 45)) {
            dynastyAppOpen = true;
            selectedOwnedIdx = 0;
        }
    }

    if (dynastyAppOpen) {
        int ownedList[12], oCount = 0;
        for (int i = 0; i < 12; i++) if (assets[i].owned) ownedList[oCount++] = i;

        if (oCount == 0) {
            SendPhoneReceipt("DYNASTY 8 APP", "Danh muc trong", "Ban chua so huu can nha hay co so kinh doanh nao.");
            dynastyAppOpen = false;
        } else {
            if (selectedOwnedIdx >= oCount) selectedOwnedIdx = 0;
            int idx = ownedList[selectedOwnedIdx];
            DrawHUDText("=== DYNASTY 8 & KINH DOANH ===", 0.35f, 0.25f, 0.50f, 100, 220, 255);
            DrawHUDText(assets[idx].name, 0.35f, 0.30f, 0.48f, 255, 255, 255);
            DrawHUDText(assets[idx].isBusiness ? "Loai: Co so kinh doanh"
                       : (assets[idx].rentedOut ? "Trang thai: Dang cho thue" : "Trang thai: Dang o"),
                       0.35f, 0.35f, 0.44f, 180, 255, 180);
            ShowHelp((char*)"[Goi y]: Cho thue/O | [Nap dan (B)]: Ban tai san | [Nhay (X)]: Chuyen muc | [Nap (RB)]: Dong");

            if (CONTROLS::IS_CONTROL_JUST_PRESSED(0, 51) && !assets[idx].isBusiness) {
                assets[idx].rentedOut = !assets[idx].rentedOut;
                SendPhoneReceipt("DYNASTY 8 APP", "Cap nhat trang thai",
                    assets[idx].rentedOut ? "Da chuyen nha sang che do CHO THUE sinh loi." : "Da thu hoi nha de O TRUC TIEP.");
            } else if (CONTROLS::IS_CONTROL_JUST_PRESSED(0, 45)) {
                AddPlayerCash(playerPed, assets[idx].currentPrice);
                assets[idx].owned = false;
                assets[idx].rentedOut = false;
                UI::SET_BLIP_SPRITE(assets[idx].blip, assets[idx].isBusiness ? 375 : 374);
                UI::SET_BLIP_COLOUR(assets[idx].blip, assets[idx].isBusiness ? 5 : 2);
                SendPhoneReceipt("DYNASTY 8 APP", "Bien lai ban tai san", "Da ban tai san theo gia thi truong va nhan tien vao tai khoan!");
            } else if (CONTROLS::IS_CONTROL_JUST_PRESSED(0, 22)) {
                selectedOwnedIdx = (selectedOwnedIdx + 1) % oCount;
            } else if (CONTROLS::IS_CONTROL_JUST_PRESSED(0, 44)) {
                dynastyAppOpen = false;
            }
        }
    }

    if (mechanicMenuStep == 1) {
        ShowHelp((char*)"HAO GARAGE: [Goi y] Giao tai cho | [Nap dan (B)] Giao diem cham Map | [Nhay (X)] Ve nha | [RB] Huy");
        int destMode = 0;
        if (CONTROLS::IS_CONTROL_JUST_PRESSED(0, 51)) destMode = 1;
        else if (CONTROLS::IS_CONTROL_JUST_PRESSED(0, 45)) destMode = 2;
        else if (CONTROLS::IS_CONTROL_JUST_PRESSED(0, 22)) destMode = 3;
        else if (CONTROLS::IS_CONTROL_JUST_PRESSED(0, 44)) mechanicMenuStep = 0;

        if (destMode > 0) {
            mechanicMenuStep = 0;
            Vehicle lastVeh = PLAYER::GET_PLAYERS_LAST_VEHICLE();
            if (lastVeh == 0 || !ENTITY::DOES_ENTITY_EXIST(lastVeh)) {
                SendPhoneReceipt("HAO GARAGE", "Khong tim thay xe", "Ban can lai mot chiec xe truoc khi goi dich vu Hao.");
                return;
            }

            int fee = assets[10].owned ? 0 : 500;
            if (GetPlayerCash(playerPed) < fee) {
                SendPhoneReceipt("HAO GARAGE", "Khong du chi phi", "Can $500 de Hao sua chua, do xe va giao tan noi.");
                return;
            }

            Vector3 target = pos;
            if (destMode == 2 && UI::IS_WAYPOINT_ACTIVE()) {
                Blip wp = UI::GET_FIRST_BLIP_INFO_ID(8);
                if (UI::DOES_BLIP_EXIST(wp)) target = UI::GET_BLIP_COORDS(wp);
            } else if (destMode == 3) {
                for (int i = 0; i < 6; i++) {
                    if (assets[i].owned) {
                        target.x = assets[i].outX + 3.0f;
                        target.y = assets[i].outY + 3.0f;
                        target.z = assets[i].outZ;
                        break;
                    }
                }
            } else {
                Vector3 fwd = ENTITY::GET_ENTITY_FORWARD_VECTOR(playerPed);
                target.x = pos.x + fwd.x * 4.5f;
                target.y = pos.y + fwd.y * 4.5f;
                target.z = pos.z + 0.5f;
            }

            if (fee > 0) AddPlayerCash(playerPed, -fee);
            VEHICLE::SET_VEHICLE_FIXED(lastVeh);
            nativeInit(0x953DA1E1B12C0491ULL); // SET_VEHICLE_DEFORMATION_FIXED
            nativePush64(lastVeh);
            nativeCall();
            VEHICLE::SET_VEHICLE_DIRT_LEVEL(lastVeh, 0.0f);
            VEHICLE::SET_VEHICLE_MOD_KIT(lastVeh, 0);
            VEHICLE::TOGGLE_VEHICLE_MOD(lastVeh, 18, true);
            ENTITY::SET_ENTITY_COORDS(lastVeh, target.x, target.y, target.z, false, false, false, true);
            VEHICLE::SET_VEHICLE_ON_GROUND_PROPERLY(lastVeh);

            int slot = GetFuelSlot(lastVeh);
            fuelLevels[slot] = 100.0f;

            SendPhoneReceipt("HAO GARAGE", "Bien lai sua & giao xe",
                fee == 0 ? "Mien phi cho Chu Xuong! Xe da sua, nang cap Turbo & do day 100% xang."
                         : "Da thanh toan $500. Xe da sua moi, do Turbo, day 100% xang va giao toi diem hen!");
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
                SendPhoneReceipt("HE THONG RP IOS", "Khoi dong thanh cong", "Da tai: 6 Nha o, 6 Kinh doanh, Xang xe, An uong & Hao Garage!");
                lastTick = GAMEPLAY::GET_GAME_TIMER();
                lastMarketTick = lastTick;
                initialized = true;
            }

            int now = GAMEPLAY::GET_GAME_TIMER();
            float dt = (now - lastTick) / 1000.0f;
            if (dt > 0.5f) dt = 0.05f;
            lastTick = now;

            Vector3 pos = ENTITY::GET_ENTITY_COORDS(playerPed, true);

            UpdatePropertiesAndPhone(playerPed, pos, now, lastMarketTick);
            UpdateFuelSystem(playerPed, pos, dt);
            UpdateNeedsAndChairs(playerPed, pos, dt);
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
