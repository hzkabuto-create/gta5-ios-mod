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

struct Property {
    const char* name;
    int price;
    float outX, outY, outZ;
    float inX, inY, inZ;
    bool owned;
    Blip blip;
};

// Danh sach 3 bat dong san: Eclipse Towers, Del Perro Heights, Wild Oats Villa
Property houses[3] = {
    { "Eclipse Towers Apt 3", 500000, -777.05f, 312.95f, 85.70f, -773.41f, 341.77f, 211.40f, false, 0 },
    { "Del Perro Heights Apt 4", 468000, -1447.20f, -537.85f, 34.74f, -1468.14f, -541.82f, 73.44f, false, 0 },
    { "3655 Wild Oats Villa", 800000, -174.15f, 497.10f, 137.65f, -169.29f, 486.49f, 137.44f, false, 0 }
};

void ShowNotify(const char* text) {
    UI::_SET_NOTIFICATION_TEXT_ENTRY((char*)"STRING");
    UI::_ADD_TEXT_COMPONENT_STRING((char*)text);
    UI::_DRAW_NOTIFICATION(false, true);
}

void ShowHelp(const char* text) {
    UI::_SET_TEXT_COMPONENT_FORMAT((char*)"STRING");
    UI::_ADD_TEXT_COMPONENT_STRING((char*)text);
    UI::_DISPLAY_HELP_TEXT_FROM_STRING_LABEL(0, 0, 1, -1);
}

Hash GetCashStat(Ped ped) {
    Hash model = ENTITY::GET_ENTITY_MODEL(ped);
    if (model == GAMEPLAY::GET_HASH_KEY((char*)"player_one")) return GAMEPLAY::GET_HASH_KEY((char*)"SP1_TOTAL_CASH");
    if (model == GAMEPLAY::GET_HASH_KEY((char*)"player_two")) return GAMEPLAY::GET_HASH_KEY((char*)"SP2_TOTAL_CASH");
    return GAMEPLAY::GET_HASH_KEY((char*)"SP0_TOTAL_CASH");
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

void ScriptMain() {
    bool initialized = false;

    while (true) {
        Ped playerPed = PLAYER::PLAYER_PED_ID();

        if (ENTITY::DOES_ENTITY_EXIST(playerPed) && !ENTITY::IS_ENTITY_DEAD(playerPed)) {
            if (!initialized) {
                for (int i = 0; i < 3; i++) {
                    houses[i].blip = UI::ADD_BLIP_FOR_COORD(houses[i].outX, houses[i].outY, houses[i].outZ);
                    UI::SET_BLIP_SPRITE(houses[i].blip, 374); // Bieu tuong ngoi nha
                    UI::SET_BLIP_COLOUR(houses[i].blip, 2);  // Mau xanh la (chua mua)
                    UI::SET_BLIP_AS_SHORT_RANGE(houses[i].blip, true);
                }
                ShowNotify((char*)"~g~Da tai mod Bat Dong San (iOS)!");
                initialized = true;
            }

            Vector3 pos = ENTITY::GET_ENTITY_COORDS(playerPed, true);

            for (int i = 0; i < 3; i++) {
                // 1. Vong tron truoc cua nha (Mua / Vao nha)
                float distOut = SYSTEM::VDIST(pos.x, pos.y, pos.z, houses[i].outX, houses[i].outY, houses[i].outZ);
                if (distOut < 35.0f) {
                    GRAPHICS::DRAW_MARKER(1, houses[i].outX, houses[i].outY, houses[i].outZ - 1.0f,
                        0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f,
                        1.2f, 1.2f, 0.8f, 0, 200, 100, 150, false, true, 2, false, nullptr, nullptr, false);

                    if (distOut < 1.8f) {
                        if (!houses[i].owned) {
                            ShowHelp((char*)"Nhan ~INPUT_CONTEXT~ (E) de mua nha nay.");
                            if (CONTROLS::IS_CONTROL_JUST_PRESSED(0, 51)) {
                                Hash cashStat = GetCashStat(playerPed);
                                int currentCash = 0;
                                STATS::STAT_GET_INT(cashStat, &currentCash, -1);

                                if (currentCash >= houses[i].price) {
                                    STATS::STAT_SET_INT(cashStat, currentCash - houses[i].price, true);
                                    houses[i].owned = true;
                                    UI::SET_BLIP_SPRITE(houses[i].blip, 40); // Bieu tuong Safehouse
                                    UI::SET_BLIP_COLOUR(houses[i].blip, 3);  // Mau xanh duong (da so huu)
                                    ShowNotify((char*)"~g~Mua nha thanh cong! Nhan E lan nua de vao.");
                                } else {
                                    ShowNotify((char*)"~r~Khong du tien de mua can nha nay!");
                                }
                            }
                        } else {
                            ShowHelp((char*)"Nhan ~INPUT_CONTEXT~ (E) de vao nha.");
                            if (CONTROLS::IS_CONTROL_JUST_PRESSED(0, 51)) {
                                TeleportPed(playerPed, houses[i].inX, houses[i].inY, houses[i].inZ);
                            }
                        }
                    }
                }

                // 2. Vong tron ben trong cua nha (Ra ngoai)
                if (houses[i].owned) {
                    float distIn = SYSTEM::VDIST(pos.x, pos.y, pos.z, houses[i].inX, houses[i].inY, houses[i].inZ);
                    if (distIn < 15.0f) {
                        GRAPHICS::DRAW_MARKER(1, houses[i].inX, houses[i].inY, houses[i].inZ - 1.0f,
                            0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f,
                            1.0f, 1.0f, 0.6f, 255, 180, 0, 150, false, true, 2, false, nullptr, nullptr, false);

                        if (distIn < 1.6f) {
                            ShowHelp((char*)"Nhan ~INPUT_CONTEXT~ (E) de ra ngoai.");
                            if (CONTROLS::IS_CONTROL_JUST_PRESSED(0, 51)) {
                                TeleportPed(playerPed, houses[i].outX, houses[i].outY, houses[i].outZ);
                            }
                        }
                    }
                }
            }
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
