#pragma once
#include "inc/natives.h"
#include "inc/types.h"
#include "inc/enums.h"
#include "inc/main.h"
#include "autoshop_base.h"
#include "autoshop_cutscenes.h"
#include <vector>
#include <cstdio>

namespace ContractBank {
    static Blip objBlip = 0;
    static Blip bankBlips[6] = {0};
    static Vehicle jammerCar = 0;
    static std::vector<Ped> enemies;
    static bool jammerPlanted[6] = {false, false, false, false, false, false};
    static bool bankRobbed[6] = {false, false, false, false, false, false};
    static int currentBankIdx = -1;
    static DWORD stageDeadline = 0;

    // 6 chi nhanh Fleeca Bank chuan goc
    static const AutoShopMod::Vec3 kFleecaBanks[6] = {
        {146.51f, -1044.74f, 29.37f},   // A: Legion Square
        {310.92f, -283.08f, 54.17f},    // B: Alta / Hawick
        {-354.08f, -54.00f, 49.04f},    // C: Burton
        {-1212.02f, -335.82f, 37.79f},  // D: Rockford Hills / Del Perro
        {-2957.85f, 480.91f, 15.70f},   // E: Great Ocean Hwy
        {1176.74f, 2711.77f, 38.09f}    // F: Route 68 Harmony
    };

    inline void SetObjBlip(float x, float y, float z, int sprite = 1, int color = 5, bool route = true) {
        if (objBlip != 0 && UI::DOES_BLIP_EXIST(objBlip)) UI::REMOVE_BLIP(&objBlip);
        objBlip = UI::ADD_BLIP_FOR_COORD(x, y, z);
        UI::SET_BLIP_SPRITE(objBlip, sprite);
        UI::SET_BLIP_COLOUR(objBlip, color);
        if (route) UI::SET_BLIP_ROUTE(objBlip, TRUE);
    }

    inline void ClearBankBlips() {
        for (int i = 0; i < 6; i++) {
            if (bankBlips[i] != 0 && UI::DOES_BLIP_EXIST(bankBlips[i])) UI::REMOVE_BLIP(&bankBlips[i]);
            bankBlips[i] = 0;
        }
    }

    inline void UpdateAllBankBlips(const bool doneList[6], int color) {
        ClearBankBlips();
        for (int i = 0; i < 6; i++) {
            if (!doneList[i]) {
                bankBlips[i] = UI::ADD_BLIP_FOR_COORD(kFleecaBanks[i].x, kFleecaBanks[i].y, kFleecaBanks[i].z);
                UI::SET_BLIP_SPRITE(bankBlips[i], 431);
                UI::SET_BLIP_COLOUR(bankBlips[i], color);
            }
        }
    }

    inline void Cleanup() {
        if (objBlip != 0 && UI::DOES_BLIP_EXIST(objBlip)) UI::REMOVE_BLIP(&objBlip);
        objBlip = 0;
        ClearBankBlips();
        for (size_t i = 0; i < enemies.size(); i++) {
            if (enemies[i] != 0 && ENTITY::DOES_ENTITY_EXIST(enemies[i])) {
                ENTITY::SET_ENTITY_AS_MISSION_ENTITY(enemies[i], TRUE, TRUE);
                PED::DELETE_PED(&enemies[i]);
            }
        }
        enemies.clear();
        if (jammerCar != 0 && ENTITY::DOES_ENTITY_EXIST(jammerCar)) {
            ENTITY::SET_ENTITY_AS_MISSION_ENTITY(jammerCar, TRUE, TRUE);
            VEHICLE::DELETE_VEHICLE(&jammerCar);
        }
        jammerCar = 0;
        for (int i = 0; i < 6; i++) {
            jammerPlanted[i] = false;
            bankRobbed[i] = false;
        }
        currentBankIdx = -1;
        stageDeadline = 0;
    }

    inline Ped SpawnEnemy(const char* modelName, float x, float y, float z, float h, const char* wep) {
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
        int cBit = (1 << AutoShopMod::CONTRACT_BANK_CONTRACT);
        if (stageType == 1) {
            AutoShopMod::prep1DoneMask |= cBit;
            AutoShopMod::AddCash(playerPed, 10000);
            AutoShopMod::totalEarnings += 10000;
            AutoShopMod::Notify("~g~Hoan thanh Bank Prep 1: Bom nhiet Thermite (+$10,000)!");
        } else if (stageType == 2) {
            AutoShopMod::prep2DoneMask |= cBit;
            AutoShopMod::AddCash(playerPed, 10000);
            AutoShopMod::totalEarnings += 10000;
            AutoShopMod::Notify("~g~Hoan thanh Bank Prep 2: Thiet bi pha song CCTV (+$10,000)!");
        } else if (stageType == 3) {
            AutoShopMod::completedContractsMask |= cBit;
            AutoShopMod::prep1DoneMask &= ~cBit;
            AutoShopMod::prep2DoneMask &= ~cBit;
            int pay = AutoShopMod::GetContractFinalePay(AutoShopMod::CONTRACT_BANK_CONTRACT);
            AutoShopMod::AddCash(playerPed, pay);
            AutoShopMod::totalEarnings += pay;
            AutoShopMod::Notify("~g~PHI VU CUOP 6 NGAN HANG FLEECA THANH CONG (+$178,000)!");
        }
        AutoShopMod::isMissionRunning = false;
        AutoShopMod::activeContract = AutoShopMod::CONTRACT_NONE;
        AutoShopMod::activeStageType = 0;
        AutoShopMod::missionSubStage = 0.0f;
        AutoShopMod::SaveProgress();
        if (AutoShopMod::ownedShopIndex >= 0) AutoShopMod::EnterAutoShop(AutoShopMod::ownedShopIndex);
    }

    // PREP 1: Cuop bom nhiet tai bai dung do o Grapeseed (2261, 4881)
    inline void TickPrep1(Ped playerPed, Vector3 pos) {
        float& st = AutoShopMod::missionSubStage;
        if (st == 0.0f) {
            SetObjBlip(2261.1f, 4881.0f, 40.9f);
            st = 1.0f;
        } else if (st == 1.0f) {
            AutoShopMod::Subtitle("Den ~y~Grapeseed~w~ (2261, 4881) cuop tui bom nhiet Thermite.", 2500);
            if (GAMEPLAY::GET_DISTANCE_BETWEEN_COORDS(pos.x, pos.y, pos.z, 2261.1f, 4881.0f, 40.9f, TRUE) < 85.0f && enemies.empty()) {
                SpawnEnemy("s_m_m_tattoo_01", 2265.0f, 4885.0f, 40.9f, 120.0f, "WEAPON_CARBINERIFLE");
                SpawnEnemy("a_m_m_soucent_03", 2256.0f, 4877.0f, 40.9f, 240.0f, "WEAPON_MICROSMG");
                SpawnEnemy("s_m_y_cop_01", 2270.0f, 4875.0f, 40.9f, 45.0f, "WEAPON_PUMPSHOTGUN");
            }
            GRAPHICS::DRAW_MARKER(1, 2261.1f, 4881.0f, 39.95f, 0,0,0, 0,0,0, 1.5f,1.5f,1.0f, 0,255,100,180, FALSE,FALSE,2,FALSE,NULL,NULL,FALSE);
            if (GAMEPLAY::GET_DISTANCE_BETWEEN_COORDS(pos.x, pos.y, pos.z, 2261.1f, 4881.0f, 40.9f, TRUE) < 2.2f) {
                AutoShopMod::ShowHelp("Bam ~INPUT_CONTEXT~ de nhat tui bom nhiet Thermite");
                if (CONTROLS::IS_CONTROL_JUST_PRESSED(0, 51)) {
                    PLAYER::SET_PLAYER_WANTED_LEVEL(PLAYER::PLAYER_ID(), 4, FALSE);
                    PLAYER::SET_PLAYER_WANTED_LEVEL_NOW(PLAYER::PLAYER_ID(), FALSE);
                    const AutoShopMod::AutoShopLocation& shop = AutoShopMod::kAutoShops[AutoShopMod::ownedShopIndex];
                    SetObjBlip(shop.doorEnter.x, shop.doorEnter.y, shop.doorEnter.z);
                    st = 2.0f;
                }
            }
        } else if (st == 2.0f) {
            if (PLAYER::GET_PLAYER_WANTED_LEVEL(PLAYER::PLAYER_ID()) > 0) {
                AutoShopMod::Subtitle("Cat duoi ~r~4 sao canh sat~w~!", 2500);
            } else {
                AutoShopMod::Subtitle("Giao bom nhiet ve ~y~Auto Shop~w~.", 2500);
                const AutoShopMod::AutoShopLocation& shop = AutoShopMod::kAutoShops[AutoShopMod::ownedShopIndex];
                if (GAMEPLAY::GET_DISTANCE_BETWEEN_COORDS(pos.x, pos.y, pos.z, shop.doorEnter.x, shop.doorEnter.y, shop.doorEnter.z, TRUE) < 5.0f) {
                    CompleteStage(playerPed, 1);
                }
            }
        }
    }

    // PREP 2: Lay thiet bi pha song tu cop xe Emperor & gan len 6 ngan hang Fleeca
    inline void TickPrep2(Ped playerPed, Vector3 pos) {
        float& st = AutoShopMod::missionSubStage;
        if (st == 0.0f) {
            SetObjBlip(-1186.2f, -927.4f, 2.5f);
            st = 1.0f;
        } else if (st == 1.0f) {
            AutoShopMod::Subtitle("Den ~y~Kenh dao Vespucci~w~ (-1186, -927) lay thiet bi pha song tu cop xe Emperor.", 2500);
            if (GAMEPLAY::GET_DISTANCE_BETWEEN_COORDS(pos.x, pos.y, pos.z, -1186.2f, -927.4f, 2.5f, TRUE) < 80.0f && jammerCar == 0) {
                Hash hEmp = GAMEPLAY::GET_HASH_KEY((char*)"emperor");
                STREAMING::REQUEST_MODEL(hEmp);
                int t = 0; while (!STREAMING::HAS_MODEL_LOADED(hEmp) && t < 30) { scriptWait(10); t++; }
                if (STREAMING::HAS_MODEL_LOADED(hEmp)) {
                    jammerCar = VEHICLE::CREATE_VEHICLE(hEmp, -1186.2f, -927.4f, 2.5f, 120.0f, TRUE, TRUE);
                    VEHICLE::SET_VEHICLE_DOOR_OPEN(jammerCar, 5, FALSE, FALSE);
                    STREAMING::SET_MODEL_AS_NO_LONGER_NEEDED(hEmp);
                }
            }
            GRAPHICS::DRAW_MARKER(1, -1186.2f, -927.4f, 1.55f, 0,0,0, 0,0,0, 2.0f,2.0f,1.0f, 0,150,255,180, FALSE,FALSE,2,FALSE,NULL,NULL,FALSE);
            if (GAMEPLAY::GET_DISTANCE_BETWEEN_COORDS(pos.x, pos.y, pos.z, -1186.2f, -927.4f, 2.5f, TRUE) < 3.0f) {
                AutoShopMod::ShowHelp("Bam ~INPUT_CONTEXT~ de lay 6 thiet bi pha song CCTV");
                if (CONTROLS::IS_CONTROL_JUST_PRESSED(0, 51)) {
                    if (objBlip != 0) { UI::REMOVE_BLIP(&objBlip); objBlip = 0; }
                    for (int i = 0; i < 6; i++) jammerPlanted[i] = false;
                    UpdateAllBankBlips(jammerPlanted, 2);
                    stageDeadline = GAMEPLAY::GET_GAME_TIMER() + 600000; // 10 phut
                    st = 2.0f;
                }
            }
        } else if (st == 2.0f) {
            int count = 0;
            for (int i = 0; i < 6; i++) if (jammerPlanted[i]) count++;
            if (count >= 6 || GAMEPLAY::GET_GAME_TIMER() > stageDeadline) {
                CompleteStage(playerPed, 2);
                return;
            }
            char sub[96];
            std::snprintf(sub, sizeof(sub), "Gan thiet bi pha song tai ~y~6 Ngan hang Fleeca~w~ (%d/6)", count);
            AutoShopMod::Subtitle(sub, 1500);

            for (int i = 0; i < 6; i++) {
                if (!jammerPlanted[i]) {
                    float d = GAMEPLAY::GET_DISTANCE_BETWEEN_COORDS(pos.x, pos.y, pos.z, kFleecaBanks[i].x, kFleecaBanks[i].y, kFleecaBanks[i].z, TRUE);
                    if (d < 25.0f) {
                        GRAPHICS::DRAW_MARKER(1, kFleecaBanks[i].x, kFleecaBanks[i].y, kFleecaBanks[i].z - 0.95f, 0,0,0, 0,0,0, 1.5f,1.5f,1.0f, 0,255,120,180, FALSE,FALSE,2,FALSE,NULL,NULL,FALSE);
                    }
                    if (d < 2.5f && !PED::IS_PED_IN_ANY_VEHICLE(playerPed, FALSE)) {
                        AutoShopMod::ShowHelp("Bam ~INPUT_CONTEXT~ de gan thiet bi pha song CCTV");
                        if (CONTROLS::IS_CONTROL_JUST_PRESSED(0, 51)) {
                            AI::TASK_START_SCENARIO_IN_PLACE(playerPed, (char*)"WORLD_HUMAN_STAND_MOBILE", 0, TRUE);
                            scriptWait(2000);
                            AI::CLEAR_PED_TASKS_IMMEDIATELY(playerPed);
                            jammerPlanted[i] = true;
                            UpdateAllBankBlips(jammerPlanted, 2);
                            AutoShopMod::Notify("~g~Da vo hieu hoa he thong bao dong CCTV chi nhanh nay!");
                        }
                    }
                }
            }
        }
    }

    // FINALE: Cuop lien hoan 6/6 Ngan hang Fleeca ($178,000)
    inline void TickFinale(Ped playerPed, Vector3 pos) {
        float& st = AutoShopMod::missionSubStage;
        if (st == 0.0f) {
            for (int i = 0; i < 6; i++) bankRobbed[i] = false;
            UpdateAllBankBlips(bankRobbed, 1);
            st = 1.0f;
        } else if (st == 1.0f) {
            int hitCount = 0;
            for (int i = 0; i < 6; i++) if (bankRobbed[i]) hitCount++;
            if (hitCount >= 6) {
                ClearBankBlips();
                PLAYER::SET_PLAYER_WANTED_LEVEL(PLAYER::PLAYER_ID(), 5, FALSE);
                PLAYER::SET_PLAYER_WANTED_LEVEL_NOW(PLAYER::PLAYER_ID(), FALSE);
                SetObjBlip(-667.1f, -625.5f, 25.1f);
                st = 2.0f;
                return;
            }

            char sub[96];
            std::snprintf(sub, sizeof(sub), "Cuop lien hoan ca ~y~6 Ngan hang Fleeca~w~ (%d/6)", hitCount);
            AutoShopMod::Subtitle(sub, 1500);

            for (int i = 0; i < 6; i++) {
                if (!bankRobbed[i]) {
                    float d = GAMEPLAY::GET_DISTANCE_BETWEEN_COORDS(pos.x, pos.y, pos.z, kFleecaBanks[i].x, kFleecaBanks[i].y, kFleecaBanks[i].z, TRUE);
                    if (d < 25.0f) {
                        GRAPHICS::DRAW_MARKER(1, kFleecaBanks[i].x, kFleecaBanks[i].y, kFleecaBanks[i].z - 0.95f, 0,0,0, 0,0,0, 1.5f,1.5f,1.0f, 255,50,50,180, FALSE,FALSE,2,FALSE,NULL,NULL,FALSE);
                    }
                    if (d < 2.2f && !PED::IS_PED_IN_ANY_VEHICLE(playerPed, FALSE)) {
                        AutoShopMod::ShowHelp("Bam ~INPUT_CONTEXT~ de dat bom nhiet pha ket & hot tien");
                        if (CONTROLS::IS_CONTROL_JUST_PRESSED(0, 51)) {
                            AI::TASK_START_SCENARIO_IN_PLACE(playerPed, (char*)"WORLD_HUMAN_WELDING", 0, TRUE);
                            scriptWait(3500);
                            AI::CLEAR_PED_TASKS_IMMEDIATELY(playerPed);
                            bankRobbed[i] = true;
                            PED::SET_PED_COMPONENT_VARIATION(playerPed, 9, 6, 0, 2);
                            UpdateAllBankBlips(bankRobbed, 1);
                            PLAYER::SET_PLAYER_WANTED_LEVEL(PLAYER::PLAYER_ID(), 4, FALSE);
                            PLAYER::SET_PLAYER_WANTED_LEVEL_NOW(PLAYER::PLAYER_ID(), FALSE);
                            char msg[96];
                            std::snprintf(msg, sizeof(msg), "~g~Da cuop xong chi nhanh Fleeca (%d/6)!", hitCount + 1);
                            AutoShopMod::Notify(msg);
                        }
                    }
                }
            }
        } else if (st == 2.0f) {
            if (PLAYER::GET_PLAYER_WANTED_LEVEL(PLAYER::PLAYER_ID()) > 0) {
                AutoShopMod::Subtitle("Cat duoi ~r~5 sao canh sat~w~!", 2500);
            } else {
                AutoShopMod::Subtitle("Giao toan bo tien cuop cho khach tai ~y~Little Seoul~w~ (-667, -625).", 2500);
                if (GAMEPLAY::GET_DISTANCE_BETWEEN_COORDS(pos.x, pos.y, pos.z, -667.1f, -625.5f, 25.1f, TRUE) < 5.0f) {
                    AutoShopCutscenes::StartCutscene(AutoShopCutscenes::CS_END_BAG);
                    PED::SET_PED_COMPONENT_VARIATION(playerPed, 9, 0, 0, 0);
                    CompleteStage(playerPed, 3);
                }
            }
        }
    }

    inline void Tick() {
        if (!AutoShopMod::isMissionRunning || AutoShopMod::activeContract != AutoShopMod::CONTRACT_BANK_CONTRACT) return;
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
