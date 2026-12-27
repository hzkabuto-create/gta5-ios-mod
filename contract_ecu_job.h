#pragma once
#include "inc/natives.h"
#include "inc/types.h"
#include "inc/enums.h"
#include "inc/main.h"
#include "autoshop_base.h"
#include "autoshop_cutscenes.h"
#include <vector>
#include <cstdio>

namespace ContractECUJob {
    static Blip objBlip = 0;
    static Vehicle trainEngine = 0;
    static std::vector<Ped> enemies;
    static int brakesDestroyed = 0;
    static int ecusCollected = 0;
    static float trainSpeed = 15.0f;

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
        if (trainEngine != 0 && ENTITY::DOES_ENTITY_EXIST(trainEngine)) {
            ENTITY::SET_ENTITY_AS_MISSION_ENTITY(trainEngine, TRUE, TRUE);
            VEHICLE::DELETE_MISSION_TRAIN(&trainEngine);
        }
        trainEngine = 0;
        brakesDestroyed = 0;
        ecusCollected = 0;
        trainSpeed = 15.0f;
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
        int cBit = (1 << AutoShopMod::CONTRACT_ECU_JOB);
        if (stageType == 1) {
            AutoShopMod::prep1DoneMask |= cBit;
            AutoShopMod::AddCash(playerPed, 10000);
            AutoShopMod::totalEarnings += 10000;
            AutoShopMod::Notify("~g~Hoan thanh ECU Prep 1: May cat cong nghiep (+$10,000)!");
        } else if (stageType == 2) {
            AutoShopMod::prep2DoneMask |= cBit;
            AutoShopMod::AddCash(playerPed, 10000);
            AutoShopMod::totalEarnings += 10000;
            AutoShopMod::Notify("~g~Hoan thanh ECU Prep 2: Lich trinh doan tau (+$10,000)!");
        } else if (stageType == 3) {
            AutoShopMod::completedContractsMask |= cBit;
            AutoShopMod::prep1DoneMask &= ~cBit;
            AutoShopMod::prep2DoneMask &= ~cBit;
            int pay = AutoShopMod::GetContractFinalePay(AutoShopMod::CONTRACT_ECU_JOB);
            AutoShopMod::AddCash(playerPed, pay);
            AutoShopMod::totalEarnings += pay;
            AutoShopMod::Notify("~g~PHI VU THE ECU JOB THANH CONG (+$172,000)!");
        }
        AutoShopMod::isMissionRunning = false;
        AutoShopMod::activeContract = AutoShopMod::CONTRACT_NONE;
        AutoShopMod::activeStageType = 0;
        AutoShopMod::missionSubStage = 0.0f;
        AutoShopMod::SaveProgress();
        if (AutoShopMod::ownedShopIndex >= 0) AutoShopMod::EnterAutoShop(AutoShopMod::ownedShopIndex);
    }

    // PREP 1: Len tau hang Elysian Island (-162.2, -2365.4) cuop tui may cat
    inline void TickPrep1(Ped playerPed, Vector3 pos) {
        float& st = AutoShopMod::missionSubStage;
        if (st == 0.0f) {
            SetObjBlip(-162.27f, -2365.40f, 10.90f);
            st = 1.0f;
        } else if (st == 1.0f) {
            AutoShopMod::Subtitle("Den ~y~Ben cang Elysian Island~w~ (-162, -2365) tim may cat tren tau hang.", 2500);
            if (GAMEPLAY::GET_DISTANCE_BETWEEN_COORDS(pos.x, pos.y, pos.z, -162.27f, -2365.40f, 10.90f, TRUE) < 85.0f && enemies.empty()) {
                SpawnMerc("s_m_y_blackops_01", -155.0f, -2360.0f, 10.9f, 90.0f, "WEAPON_CARBINERIFLE");
                SpawnMerc("s_m_y_blackops_02", -170.0f, -2370.0f, 10.9f, 270.0f, "WEAPON_SMG");
                SpawnMerc("s_m_y_blackops_03", -148.0f, -2368.0f, 10.9f, 180.0f, "WEAPON_ASSAULTSHOTGUN");
            }
            GRAPHICS::DRAW_MARKER(1, -162.27f, -2365.40f, 9.95f, 0,0,0, 0,0,0, 1.5f,1.5f,1.0f, 0,255,100,180, FALSE,FALSE,2,FALSE,NULL,NULL,FALSE);
            if (GAMEPLAY::GET_DISTANCE_BETWEEN_COORDS(pos.x, pos.y, pos.z, -162.27f, -2365.40f, 10.90f, TRUE) < 2.2f) {
                AutoShopMod::ShowHelp("Bam ~INPUT_CONTEXT~ de nhat tui may cat cong nghiep");
                if (CONTROLS::IS_CONTROL_JUST_PRESSED(0, 51)) {
                    PLAYER::SET_PLAYER_WANTED_LEVEL(PLAYER::PLAYER_ID(), 3, FALSE);
                    PLAYER::SET_PLAYER_WANTED_LEVEL_NOW(PLAYER::PLAYER_ID(), FALSE);
                    const AutoShopMod::AutoShopLocation& shop = AutoShopMod::kAutoShops[AutoShopMod::ownedShopIndex];
                    SetObjBlip(shop.doorEnter.x, shop.doorEnter.y, shop.doorEnter.z);
                    st = 2.0f;
                }
            }
        } else if (st == 2.0f) {
            if (PLAYER::GET_PLAYER_WANTED_LEVEL(PLAYER::PLAYER_ID()) > 0) {
                AutoShopMod::Subtitle("Cat duoi ~r~canh sat & linh Merryweather~w~!", 2500);
            } else {
                AutoShopMod::Subtitle("Giao may cat ve ~y~Auto Shop~w~.", 2500);
                const AutoShopMod::AutoShopLocation& shop = AutoShopMod::kAutoShops[AutoShopMod::ownedShopIndex];
                if (GAMEPLAY::GET_DISTANCE_BETWEEN_COORDS(pos.x, pos.y, pos.z, shop.doorEnter.x, shop.doorEnter.y, shop.doorEnter.z, TRUE) < 5.0f) {
                    CompleteStage(playerPed, 1);
                }
            }
        }
    }

    // PREP 2: Nha may dien Palmer-Taylor lay lich trinh doan tau
    inline void TickPrep2(Ped playerPed, Vector3 pos) {
        float& st = AutoShopMod::missionSubStage;
        if (st == 0.0f) {
            SetObjBlip(2752.4f, 1518.2f, 24.5f);
            st = 1.0f;
        } else if (st == 1.0f) {
            AutoShopMod::Subtitle("Den ~y~Nha may dien Palmer-Taylor~w~ (2752, 1518) lay lich trinh tau.", 2500);
            if (GAMEPLAY::GET_DISTANCE_BETWEEN_COORDS(pos.x, pos.y, pos.z, 2752.4f, 1518.2f, 24.5f, TRUE) < 85.0f && enemies.empty()) {
                SpawnMerc("s_m_y_blackops_01", 2758.0f, 1522.0f, 24.5f, 180.0f, "WEAPON_CARBINERIFLE");
                SpawnMerc("s_m_y_blackops_02", 2746.0f, 1512.0f, 24.5f, 0.0f, "WEAPON_SMG");
            }
            GRAPHICS::DRAW_MARKER(1, 2752.4f, 1518.2f, 23.55f, 0,0,0, 0,0,0, 1.5f,1.5f,1.0f, 0,150,255,180, FALSE,FALSE,2,FALSE,NULL,NULL,FALSE);
            if (GAMEPLAY::GET_DISTANCE_BETWEEN_COORDS(pos.x, pos.y, pos.z, 2752.4f, 1518.2f, 24.5f, TRUE) < 2.2f) {
                AutoShopMod::ShowHelp("Bam ~INPUT_CONTEXT~ de lay lich trinh doan tau");
                if (CONTROLS::IS_CONTROL_JUST_PRESSED(0, 51)) {
                    PLAYER::SET_PLAYER_WANTED_LEVEL(PLAYER::PLAYER_ID(), 3, FALSE);
                    PLAYER::SET_PLAYER_WANTED_LEVEL_NOW(PLAYER::PLAYER_ID(), FALSE);
                    const AutoShopMod::AutoShopLocation& shop = AutoShopMod::kAutoShops[AutoShopMod::ownedShopIndex];
                    SetObjBlip(shop.doorEnter.x, shop.doorEnter.y, shop.doorEnter.z);
                    st = 2.0f;
                }
            }
        } else if (st == 2.0f) {
            if (PLAYER::GET_PLAYER_WANTED_LEVEL(PLAYER::PLAYER_ID()) > 0) {
                AutoShopMod::Subtitle("Cat duoi ~r~canh sat~w~!", 2500);
            } else {
                AutoShopMod::Subtitle("Giao lich trinh tau ve ~y~Auto Shop~w~.", 2500);
                const AutoShopMod::AutoShopLocation& shop = AutoShopMod::kAutoShops[AutoShopMod::ownedShopIndex];
                if (GAMEPLAY::GET_DISTANCE_BETWEEN_COORDS(pos.x, pos.y, pos.z, shop.doorEnter.x, shop.doorEnter.y, shop.doorEnter.z, TRUE) < 5.0f) {
                    CompleteStage(playerPed, 2);
                }
            }
        }
    }

    // FINALE: Phuc kich doan tau boc thep Merryweather & Cat container lay 2 bo ECU ($172,000)
    inline void TickFinale(Ped playerPed, Vector3 pos) {
        float& st = AutoShopMod::missionSubStage;
        if (st == 0.0f) {
            SetObjBlip(560.5f, 3183.63f, 41.6f);
            st = 1.0f;
        } else if (st == 1.0f) {
            AutoShopMod::Subtitle("Den diem phuc kich duong ray ~y~Grand Senora~w~ (560, 3183).", 2500);
            if (GAMEPLAY::GET_DISTANCE_BETWEEN_COORDS(pos.x, pos.y, pos.z, 560.5f, 3183.63f, 41.6f, TRUE) < 120.0f && trainEngine == 0) {
                Hash m1 = GAMEPLAY::GET_HASH_KEY((char*)"freight");
                Hash m2 = GAMEPLAY::GET_HASH_KEY((char*)"freightcar");
                Hash m3 = GAMEPLAY::GET_HASH_KEY((char*)"freightcont1");
                Hash m4 = GAMEPLAY::GET_HASH_KEY((char*)"freightcont2");
                STREAMING::REQUEST_MODEL(m1);
                STREAMING::REQUEST_MODEL(m2);
                STREAMING::REQUEST_MODEL(m3);
                STREAMING::REQUEST_MODEL(m4);
                int t = 0; while ((!STREAMING::HAS_MODEL_LOADED(m1) || !STREAMING::HAS_MODEL_LOADED(m3)) && t < 35) { scriptWait(10); t++; }
                if (STREAMING::HAS_MODEL_LOADED(m1)) {
                    trainEngine = VEHICLE::CREATE_MISSION_TRAIN(15, 420.0f, 3260.0f, 41.2f, TRUE);
                    VEHICLE::SET_TRAIN_SPEED(trainEngine, 14.0f);
                    VEHICLE::SET_TRAIN_CRUISE_SPEED(trainEngine, 14.0f);
                }
                if (objBlip != 0) UI::REMOVE_BLIP(&objBlip);
                objBlip = UI::ADD_BLIP_FOR_ENTITY(trainEngine);
                UI::SET_BLIP_SPRITE(objBlip, 795);
                UI::SET_BLIP_COLOUR(objBlip, 1);
                brakesDestroyed = 0;
                trainSpeed = 14.0f;
                st = 2.0f;
            }
        } else if (st == 2.0f) {
            if (trainEngine != 0 && ENTITY::DOES_ENTITY_EXIST(trainEngine)) {
                Vector3 tPos = ENTITY::GET_ENTITY_COORDS(trainEngine, TRUE);
                if (GAMEPLAY::GET_DISTANCE_BETWEEN_COORDS(pos.x, pos.y, pos.z, tPos.x, tPos.y, tPos.z, TRUE) < 40.0f && PED::IS_PED_SHOOTING(playerPed)) {
                    brakesDestroyed++;
                }
                char sub[96];
                std::snprintf(sub, sizeof(sub), "Ban hong ~r~4 xi-lanh phanh~w~ de dung doan tau (%d / 100)", brakesDestroyed);
                AutoShopMod::Subtitle(sub, 1000);

                if (brakesDestroyed >= 100) {
                    VEHICLE::SET_TRAIN_SPEED(trainEngine, 0.0f);
                    VEHICLE::SET_TRAIN_CRUISE_SPEED(trainEngine, 0.0f);
                    ENTITY::FREEZE_ENTITY_POSITION(trainEngine, TRUE);
                    SpawnMerc("s_m_y_blackops_01", tPos.x + 6.0f, tPos.y, tPos.z, 90.0f, "WEAPON_CARBINERIFLE");
                    SpawnMerc("s_m_y_blackops_02", tPos.x - 6.0f, tPos.y, tPos.z, 270.0f, "WEAPON_ASSAULTSHOTGUN");
                    ecusCollected = 0;
                    st = 3.0f;
                }
            }
        } else if (st == 3.0f) {
            Vector3 tPos = ENTITY::GET_ENTITY_COORDS(trainEngine, TRUE);
            char sub[96];
            std::snprintf(sub, sizeof(sub), "Dung may cat pha khoa container tau lay ~g~2 bo ECU~w~ (%d/2)", ecusCollected);
            AutoShopMod::Subtitle(sub, 1500);

            if (GAMEPLAY::GET_DISTANCE_BETWEEN_COORDS(pos.x, pos.y, pos.z, tPos.x, tPos.y, tPos.z, TRUE) < 28.0f && !PED::IS_PED_IN_ANY_VEHICLE(playerPed, FALSE)) {
                AutoShopMod::ShowHelp("Bam ~INPUT_CONTEXT~ de cat khoa container lay bo ECU");
                if (CONTROLS::IS_CONTROL_JUST_PRESSED(0, 51)) {
                    AI::TASK_START_SCENARIO_IN_PLACE(playerPed, (char*)"WORLD_HUMAN_WELDING", 0, TRUE);
                    scriptWait(3000);
                    AI::CLEAR_PED_TASKS_IMMEDIATELY(playerPed);
                    ecusCollected++;
                    PED::SET_PED_COMPONENT_VARIATION(playerPed, 9, 6, 0, 2);
                    char msg[64];
                    std::snprintf(msg, sizeof(msg), "~g~Da thu thap bo ECU (%d/2)!", ecusCollected);
                    AutoShopMod::Notify(msg);

                    if (ecusCollected >= 2) {
                        PLAYER::SET_PLAYER_WANTED_LEVEL(PLAYER::PLAYER_ID(), 3, FALSE);
                        PLAYER::SET_PLAYER_WANTED_LEVEL_NOW(PLAYER::PLAYER_ID(), FALSE);
                        SetObjBlip(-275.02f, -768.53f, 32.94f);
                        st = 4.0f;
                    }
                }
            }
        } else if (st == 4.0f) {
            if (PLAYER::GET_PLAYER_WANTED_LEVEL(PLAYER::PLAYER_ID()) > 0) {
                AutoShopMod::Subtitle("Cat duoi ~r~Merryweather & 3 sao canh sat~w~!", 2500);
            } else {
                AutoShopMod::Subtitle("Giao 2 bo ECU cho KDJ tai ~y~Downtown~w~ (-275, -768).", 2500);
                if (GAMEPLAY::GET_DISTANCE_BETWEEN_COORDS(pos.x, pos.y, pos.z, -275.02f, -768.53f, 32.94f, TRUE) < 5.0f) {
                    AutoShopCutscenes::StartCutscene(AutoShopCutscenes::CS_END_BAG);
                    PED::SET_PED_COMPONENT_VARIATION(playerPed, 9, 0, 0, 0);
                    CompleteStage(playerPed, 3);
                }
            }
        }
    }

    inline void Tick() {
        if (!AutoShopMod::isMissionRunning || AutoShopMod::activeContract != AutoShopMod::CONTRACT_ECU_JOB) return;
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
