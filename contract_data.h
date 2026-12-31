#pragma once
#include "inc/natives.h"
#include "inc/types.h"
#include "inc/enums.h"
#include "inc/main.h"
#include "autoshop_base.h"
#include "autoshop_cutscenes.h"
#include <vector>
#include <cstdio>

namespace ContractData {
    static Blip objBlip = 0;
    static Ped aviPed = 0;
    static Vehicle missionVeh = 0;
    static std::vector<Ped> enemies;
    static bool hddCollected[4] = {false, false, false, false};
    static DWORD uploadEndTime = 0;
    static DWORD nextWaveTime = 0;

    static const AutoShopMod::Vec3 kServerRacks[4] = {
        {892.5f, -3238.2f, -98.2f},
        {898.4f, -3238.2f, -98.2f},
        {892.5f, -3244.5f, -98.2f},
        {898.4f, -3244.5f, -98.2f}
    };

    inline void SetObjBlip(float x, float y, float z, int sprite = 1, int color = 5, bool route = true) {
        if (objBlip != 0 && UI::DOES_BLIP_EXIST(objBlip)) UI::REMOVE_BLIP(&objBlip);
        objBlip = UI::ADD_BLIP_FOR_COORD(x, y, z);
        UI::SET_BLIP_SPRITE(objBlip, sprite);
        UI::SET_BLIP_COLOUR(objBlip, color);
        if (route) UI::SET_BLIP_ROUTE(objBlip, TRUE);
    }

    inline void Cleanup() {
        if (objBlip != 0 && UI::DOES_BLIP_EXIST(objBlip)) UI::REMOVE_BLIP(&objBlip);
        objBlip = 0;
        for (size_t i = 0; i < enemies.size(); i++) {
            if (enemies[i] != 0 && ENTITY::DOES_ENTITY_EXIST(enemies[i])) {
                ENTITY::SET_ENTITY_AS_MISSION_ENTITY(enemies[i], TRUE, TRUE);
                PED::DELETE_PED(&enemies[i]);
            }
        }
        enemies.clear();
        if (aviPed != 0 && ENTITY::DOES_ENTITY_EXIST(aviPed)) {
            ENTITY::SET_ENTITY_AS_MISSION_ENTITY(aviPed, TRUE, TRUE);
            PED::DELETE_PED(&aviPed);
        }
        aviPed = 0;
        if (missionVeh != 0 && ENTITY::DOES_ENTITY_EXIST(missionVeh)) {
            ENTITY::SET_ENTITY_AS_MISSION_ENTITY(missionVeh, TRUE, TRUE);
            VEHICLE::DELETE_VEHICLE(&missionVeh);
        }
        missionVeh = 0;
        for (int i = 0; i < 4; i++) hddCollected[i] = false;
        uploadEndTime = 0;
        nextWaveTime = 0;
    }

    inline Ped SpawnMerc(const char* modelName, float x, float y, float z, float h, const char* wep) {
        Hash m = GAMEPLAY::GET_HASH_KEY((char*)modelName);
        STREAMING::REQUEST_MODEL(m);
        int t = 0; while (!STREAMING::HAS_MODEL_LOADED(m) && t < 25) { scriptWait(10); t++; }
        Ped p = 0;
        if (STREAMING::HAS_MODEL_LOADED(m)) {
            p = PED::CREATE_PED(4, m, x, y, z, h, FALSE, TRUE);
            if (p) {
                WEAPON::GIVE_WEAPON_TO_PED(p, GAMEPLAY::GET_HASH_KEY((char*)wep), 400, TRUE, TRUE);
                PED::SET_PED_COMBAT_ATTRIBUTES(p, 46, TRUE);
                AI::TASK_COMBAT_PED(p, PLAYER::PLAYER_PED_ID(), 0, 16);
                enemies.push_back(p);
            }
            STREAMING::SET_MODEL_AS_NO_LONGER_NEEDED(m);
        }
        return p;
    }

    inline void CompleteStage(Ped playerPed, int stageType) {
        Cleanup();
        int cBit = (1 << AutoShopMod::CONTRACT_DATA_CONTRACT);
        if (stageType == 1) {
            AutoShopMod::prep1DoneMask |= cBit;
            AutoShopMod::AddCash(playerPed, 10000);
            AutoShopMod::totalEarnings += 10000;
            AutoShopMod::Notify("~g~Hoan thanh Data Prep 1: Vi tri Boong-ke & Xe Barrage (+$10,000)!");
        } else if (stageType == 2) {
            AutoShopMod::prep2DoneMask |= cBit;
            AutoShopMod::AddCash(playerPed, 10000);
            AutoShopMod::totalEarnings += 10000;
            AutoShopMod::Notify("~g~Hoan thanh Data Prep 2: Khi tai ho tro (+$10,000)!");
        } else if (stageType == 3) {
            AutoShopMod::completedContractsMask |= cBit;
            AutoShopMod::prep1DoneMask &= ~cBit;
            AutoShopMod::prep2DoneMask &= ~cBit;
            int pay = AutoShopMod::GetContractFinalePay(AutoShopMod::CONTRACT_DATA_CONTRACT);
            AutoShopMod::AddCash(playerPed, pay);
            AutoShopMod::totalEarnings += pay;
            AutoShopMod::Notify("~g~PHI VU THE DATA CONTRACT THANH CONG (+$170,000)!");
        }
        AutoShopMod::isMissionRunning = false;
        AutoShopMod::activeContract = AutoShopMod::CONTRACT_NONE;
        AutoShopMod::activeStageType = 0;
        AutoShopMod::missionSubStage = 0.0f;
        AutoShopMod::SaveProgress();
        if (AutoShopMod::ownedShopIndex >= 0) AutoShopMod::EnterAutoShop(AutoShopMod::ownedShopIndex);
    }

    // PREP 1: Chup anh cua boong-ke (26.3, 2955.6) & cuop xe quan su Barrage
    inline void TickPrep1(Ped playerPed, Vector3 pos) {
        float& st = AutoShopMod::missionSubStage;
        if (st == 0.0f) {
            SetObjBlip(26.31f, 2955.61f, 56.38f);
            st = 1.0f;
        } else if (st == 1.0f) {
            AutoShopMod::Subtitle("Den ~y~Boong-ke sa mac~w~ (26.3, 2955.6) chup anh cua ham & cuop xe Barrage.", 2500);
            if (GAMEPLAY::GET_DISTANCE_BETWEEN_COORDS(pos.x, pos.y, pos.z, 26.31f, 2955.61f, 56.38f, TRUE) < 85.0f && missionVeh == 0) {
                Hash hBar = GAMEPLAY::GET_HASH_KEY((char*)"barrage");
                STREAMING::REQUEST_MODEL(hBar);
                int t = 0; while (!STREAMING::HAS_MODEL_LOADED(hBar) && t < 30) { scriptWait(10); t++; }
                if (STREAMING::HAS_MODEL_LOADED(hBar)) {
                    missionVeh = VEHICLE::CREATE_VEHICLE(hBar, 38.5f, 2948.0f, 55.8f, 180.0f, TRUE, TRUE);
                    STREAMING::SET_MODEL_AS_NO_LONGER_NEEDED(hBar);
                }
                SpawnMerc("s_m_y_blackops_01", 32.0f, 2952.0f, 56.0f, 90.0f, "WEAPON_CARBINERIFLE");
                SpawnMerc("s_m_y_blackops_02", 42.0f, 2945.0f, 56.0f, 270.0f, "WEAPON_ASSAULTSHOTGUN");
            }
            if (missionVeh != 0 && PED::GET_VEHICLE_PED_IS_IN(playerPed, FALSE) == missionVeh) {
                PLAYER::SET_PLAYER_WANTED_LEVEL(PLAYER::PLAYER_ID(), 3, FALSE);
                PLAYER::SET_PLAYER_WANTED_LEVEL_NOW(PLAYER::PLAYER_ID(), FALSE);
                const AutoShopMod::AutoShopLocation& shop = AutoShopMod::kAutoShops[AutoShopMod::ownedShopIndex];
                SetObjBlip(shop.vehEnter.x, shop.vehEnter.y, shop.vehEnter.z);
                st = 2.0f;
            }
        } else if (st == 2.0f) {
            if (PLAYER::GET_PLAYER_WANTED_LEVEL(PLAYER::PLAYER_ID()) > 0) {
                AutoShopMod::Subtitle("Cat duoi ~r~canh sat & Merryweather~w~!", 2500);
            } else {
                AutoShopMod::Subtitle("Giao xe quan su ~b~Barrage~w~ ve Auto Shop.", 2500);
                const AutoShopMod::AutoShopLocation& shop = AutoShopMod::kAutoShops[AutoShopMod::ownedShopIndex];
                if (GAMEPLAY::GET_DISTANCE_BETWEEN_COORDS(pos.x, pos.y, pos.z, shop.vehEnter.x, shop.vehEnter.y, shop.vehEnter.z, TRUE) < 6.0f) {
                    CompleteStage(playerPed, 1);
                }
            }
        }
    }

    // PREP 2: Cuop xe boc thep Insurgent giao ve ben cang Elysian Island
    inline void TickPrep2(Ped playerPed, Vector3 pos) {
        float& st = AutoShopMod::missionSubStage;
        if (st == 0.0f) {
            SetObjBlip(845.2f, -2985.4f, 5.9f);
            st = 1.0f;
        } else if (st == 1.0f) {
            AutoShopMod::Subtitle("Den ~y~Ben cang Terminal~w~ (845, -2985) cuop xe boc thep Insurgent.", 2500);
            if (GAMEPLAY::GET_DISTANCE_BETWEEN_COORDS(pos.x, pos.y, pos.z, 845.2f, -2985.4f, 5.9f, TRUE) < 90.0f && missionVeh == 0) {
                Hash hIns = GAMEPLAY::GET_HASH_KEY((char*)"insurgent3");
                STREAMING::REQUEST_MODEL(hIns);
                int t = 0; while (!STREAMING::HAS_MODEL_LOADED(hIns) && t < 30) { scriptWait(10); t++; }
                if (STREAMING::HAS_MODEL_LOADED(hIns)) {
                    missionVeh = VEHICLE::CREATE_VEHICLE(hIns, 845.2f, -2985.4f, 5.9f, 90.0f, TRUE, TRUE);
                    STREAMING::SET_MODEL_AS_NO_LONGER_NEEDED(hIns);
                }
                SpawnMerc("s_m_y_blackops_01", 850.0f, -2980.0f, 5.9f, 180.0f, "WEAPON_CARBINERIFLE");
                SpawnMerc("s_m_y_blackops_02", 840.0f, -2990.0f, 5.9f, 0.0f, "WEAPON_SMG");
                if (objBlip != 0) UI::REMOVE_BLIP(&objBlip);
                objBlip = UI::ADD_BLIP_FOR_ENTITY(missionVeh);
                UI::SET_BLIP_COLOUR(objBlip, 3);
                st = 2.0f;
            }
        } else if (st == 2.0f) {
            AutoShopMod::Subtitle("Cuop chiec ~b~Insurgent Pick-Up~w~.", 2500);
            if (missionVeh != 0 && PED::GET_VEHICLE_PED_IS_IN(playerPed, FALSE) == missionVeh) {
                PLAYER::SET_PLAYER_WANTED_LEVEL(PLAYER::PLAYER_ID(), 3, FALSE);
                PLAYER::SET_PLAYER_WANTED_LEVEL_NOW(PLAYER::PLAYER_ID(), FALSE);
                SetObjBlip(-53.92f, -2522.70f, 6.40f);
                st = 3.0f;
            }
        } else if (st == 3.0f) {
            if (PLAYER::GET_PLAYER_WANTED_LEVEL(PLAYER::PLAYER_ID()) > 0) {
                AutoShopMod::Subtitle("Cat duoi ~r~canh sat~w~!", 2500);
            } else {
                AutoShopMod::Subtitle("Giao khi tai toi ~y~Elysian Island~w~ (-53.9, -2522.7).", 2500);
                if (GAMEPLAY::GET_DISTANCE_BETWEEN_COORDS(pos.x, pos.y, pos.z, -53.92f, -2522.70f, 6.40f, TRUE) < 6.0f) {
                    CompleteStage(playerPed, 2);
                }
            }
        }
    }

    // FINALE: Dot nhap Boong-ke rut 4 o cung & Bao ve Avi Schwartzman 3 phut ($170,000)
    inline void TickFinale(Ped playerPed, Vector3 pos) {
        float& st = AutoShopMod::missionSubStage;
        if (st == 0.0f) {
            SetObjBlip(26.31f, 2955.61f, 56.38f);
            st = 1.0f;
        } else if (st == 1.0f) {
            AutoShopMod::Subtitle("Den cua ~y~Boong-ke sa mac~w~ (26.3, 2955.6) dot nhap lay 4 o cung.", 2500);
            if (GAMEPLAY::GET_DISTANCE_BETWEEN_COORDS(pos.x, pos.y, pos.z, 26.31f, 2955.61f, 56.38f, TRUE) < 25.0f) {
                GRAPHICS::DRAW_MARKER(1, 26.31f, 2955.61f, 55.40f, 0,0,0, 0,0,0, 1.5f,1.5f,1.0f, 255,200,0,180, FALSE,FALSE,2,FALSE,NULL,NULL,FALSE);
            }
            if (GAMEPLAY::GET_DISTANCE_BETWEEN_COORDS(pos.x, pos.y, pos.z, 26.31f, 2955.61f, 56.38f, TRUE) < 2.2f) {
                AutoShopMod::ShowHelp("Bam ~INPUT_CONTEXT~ de vao ben trong Boong-ke");
                if (CONTROLS::IS_CONTROL_JUST_PRESSED(0, 51)) {
                    CAM::DO_SCREEN_FADE_OUT(500); scriptWait(500);
                    int bId = INTERIOR::GET_INTERIOR_AT_COORDS(895.0f, -3240.0f, -98.0f);
                    if (INTERIOR::IS_VALID_INTERIOR(bId)) INTERIOR::PIN_INTERIOR_IN_MEMORY(bId);
                    ENTITY::SET_ENTITY_COORDS(playerPed, 899.55f, -3246.03f, -98.04f, FALSE, FALSE, FALSE, TRUE);
                    SpawnMerc("s_m_y_blackops_01", 894.0f, -3236.0f, -98.2f, 180.0f, "WEAPON_CARBINERIFLE");
                    SpawnMerc("s_m_y_blackops_02", 890.0f, -3242.0f, -98.2f, 270.0f, "WEAPON_ASSAULTSHOTGUN");
                    SpawnMerc("s_m_y_blackops_03", 898.0f, -3240.0f, -98.2f, 90.0f, "WEAPON_SMG");
                    CAM::DO_SCREEN_FADE_IN(500);
                    for (int i = 0; i < 4; i++) hddCollected[i] = false;
                    if (objBlip != 0) { UI::REMOVE_BLIP(&objBlip); objBlip = 0; }
                    st = 2.0f;
                }
            }
        } else if (st == 2.0f) {
            int got = 0;
            for (int i = 0; i < 4; i++) if (hddCollected[i]) got++;
            if (got >= 4) {
                SetObjBlip(899.55f, -3246.03f, -98.04f, 1, 5, false);
                st = 3.0f;
                return;
            }
            char sub[96];
            std::snprintf(sub, sizeof(sub), "Rut ~g~4 o cung may chu~w~ trong boong-ke (%d/4)", got);
            AutoShopMod::Subtitle(sub, 1500);

            for (int i = 0; i < 4; i++) {
                if (!hddCollected[i]) {
                    float d = GAMEPLAY::GET_DISTANCE_BETWEEN_COORDS(pos.x, pos.y, pos.z, kServerRacks[i].x, kServerRacks[i].y, kServerRacks[i].z, TRUE);
                    if (d < 15.0f) {
                        GRAPHICS::DRAW_MARKER(1, kServerRacks[i].x, kServerRacks[i].y, kServerRacks[i].z - 0.95f, 0,0,0, 0,0,0, 1.0f,1.0f,0.8f, 0,255,100,180, FALSE,FALSE,2,FALSE,NULL,NULL,FALSE);
                    }
                    if (d < 1.8f) {
                        AutoShopMod::ShowHelp("Bam ~INPUT_CONTEXT~ de rut o cung may chu");
                        if (CONTROLS::IS_CONTROL_JUST_PRESSED(0, 51)) {
                            AI::TASK_START_SCENARIO_IN_PLACE(playerPed, (char*)"WORLD_HUMAN_STAND_MOBILE", 0, TRUE);
                            scriptWait(2000);
                            AI::CLEAR_PED_TASKS_IMMEDIATELY(playerPed);
                            hddCollected[i] = true;
                            PED::SET_PED_COMPONENT_VARIATION(playerPed, 9, 6, 0, 2);
                        }
                    }
                }
            }
        } else if (st == 3.0f) {
            AutoShopMod::Subtitle("Chay ra cua thoat ~y~Boong-ke~w~ (899.5, -3246.0).", 2500);
            if (GAMEPLAY::GET_DISTANCE_BETWEEN_COORDS(pos.x, pos.y, pos.z, 899.55f, -3246.03f, -98.04f, TRUE) < 2.2f) {
                AutoShopMod::ShowHelp("Bam ~INPUT_CONTEXT~ de thoat khoi Boong-ke");
                if (CONTROLS::IS_CONTROL_JUST_PRESSED(0, 51)) {
                    CAM::DO_SCREEN_FADE_OUT(500); scriptWait(500);
                    Cleanup();
                    ENTITY::SET_ENTITY_COORDS(playerPed, 26.31f, 2955.61f, 56.38f, FALSE, FALSE, FALSE, TRUE);
                    CAM::DO_SCREEN_FADE_IN(500);
                    SetObjBlip(-53.92f, -2522.70f, 6.40f);
                    st = 4.0f;
                }
            }
        } else if (st == 4.0f) {
            AutoShopMod::Subtitle("Mang 4 o cung toi cho ~b~Avi Schwartzman~w~ tai Elysian Island (-53.9, -2522.7).", 2500);
            float dAvi = GAMEPLAY::GET_DISTANCE_BETWEEN_COORDS(pos.x, pos.y, pos.z, -53.92f, -2522.70f, 6.40f, TRUE);
            if (dAvi < 80.0f && aviPed == 0) {
                Hash hAvi = GAMEPLAY::GET_HASH_KEY((char*)"ig_avischwartzman_02");
                if (!STREAMING::IS_MODEL_VALID(hAvi)) hAvi = GAMEPLAY::GET_HASH_KEY((char*)"ig_lestercrest");
                STREAMING::REQUEST_MODEL(hAvi);
                int t = 0; while (!STREAMING::HAS_MODEL_LOADED(hAvi) && t < 25) { scriptWait(10); t++; }
                if (STREAMING::HAS_MODEL_LOADED(hAvi)) {
                    aviPed = PED::CREATE_PED(4, hAvi, -53.92f, -2522.70f, 6.40f, 336.0f, FALSE, TRUE);
                    ENTITY::SET_ENTITY_INVINCIBLE(aviPed, TRUE);
                    STREAMING::SET_MODEL_AS_NO_LONGER_NEEDED(hAvi);
                }
            }
            if (dAvi < 2.5f && aviPed != 0) {
                AutoShopMod::ShowHelp("Bam ~INPUT_CONTEXT~ de cam o cung & bat dau tai du lieu");
                if (CONTROLS::IS_CONTROL_JUST_PRESSED(0, 51)) {
                    PED::SET_PED_COMPONENT_VARIATION(playerPed, 9, 0, 0, 0);
                    uploadEndTime = GAMEPLAY::GET_GAME_TIMER() + 180000; // 3 phut phong thu
                    nextWaveTime = GAMEPLAY::GET_GAME_TIMER() + 2000;
                    st = 5.0f;
                }
            }
        } else if (st == 5.0f) {
            DWORD now = GAMEPLAY::GET_GAME_TIMER();
            if (now >= uploadEndTime) {
                AutoShopCutscenes::StartCutscene(AutoShopCutscenes::CS_END_AVI);
                CompleteStage(playerPed, 3);
                return;
            }
            int secLeft = (int)((uploadEndTime - now) / 1000);
            char sub[96];
            std::snprintf(sub, sizeof(sub), "Bao ve ~b~Avi Schwartzman~w~ tai du lieu (Con lai: %ds)", secLeft);
            AutoShopMod::Subtitle(sub, 1000);

            if (now >= nextWaveTime && enemies.size() < 6) {
                for (size_t i = 0; i < enemies.size(); i++) {
                    if (enemies[i] != 0 && ENTITY::IS_ENTITY_DEAD(enemies[i])) {
                        PED::DELETE_PED(&enemies[i]);
                        enemies.erase(enemies.begin() + i);
                        break;
                    }
                }
                SpawnMerc("s_m_y_blackops_01", -35.0f, -2495.0f, 6.0f, 160.0f, "WEAPON_CARBINERIFLE");
                SpawnMerc("s_m_y_blackops_02", -75.0f, -2505.0f, 6.0f, 220.0f, "WEAPON_ASSAULTSHOTGUN");
                nextWaveTime = now + 18000;
            }
        }
    }

    inline void Tick() {
        if (!AutoShopMod::isMissionRunning || AutoShopMod::activeContract != AutoShopMod::CONTRACT_DATA_CONTRACT) return;
        Ped playerPed = PLAYER::PLAYER_PED_ID();
        if (!ENTITY::DOES_ENTITY_EXIST(playerPed) || ENTITY::IS_ENTITY_DEAD(playerPed)) {
            Cleanup();
            AutoShopMod::isMissionRunning = false;
            AutoShopMod::Notify("~r~Nhiem vu that bai!");
            return;
        }
        Vector3 pos = ENTITY::GET_ENTITY_COORDS(playerPed, TRUE);
        if (AutoShopMod::activeStageType == 1) TickPrep1(playerPed, pos);
        else if (AutoShopMod::activeStageType == 2) TickPrep2(playerPed, pos);
        else if (AutoShopMod::activeStageType == 3) TickFinale(playerPed, pos);
    }
}
