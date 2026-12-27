#pragma once
#include "inc/natives.h"
#include "inc/types.h"
#include "inc/enums.h"
#include "inc/main.h"
#include "autoshop_base.h"
#include "autoshop_cutscenes.h"
#include <vector>
#include <cstdio>

namespace ContractLost {
    static Blip objBlip = 0;
    static Vehicle truckCab = 0;
    static Vehicle tankerTrailer = 0;
    static std::vector<Ped> enemies;
    static bool labBombed[4] = {false, false, false, false};

    static const AutoShopMod::Vec3 kMethLabs[4] = {
        {1559.3f, -2144.7f, 77.5f},  // Lab A: El Burro Heights
        {967.1f, -127.7f, 74.3f},    // Lab B: East Vinewood
        {1208.6f, 1838.0f, 78.9f},   // Lab C: Grand Senora Desert
        {820.1f, 2179.0f, 52.3f}     // Lab D: Harmony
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
        Vehicle* vs[2] = { &truckCab, &tankerTrailer };
        for (int i = 0; i < 2; i++) {
            if (*vs[i] != 0 && ENTITY::DOES_ENTITY_EXIST(*vs[i])) {
                ENTITY::SET_ENTITY_AS_MISSION_ENTITY(*vs[i], TRUE, TRUE);
                VEHICLE::DELETE_VEHICLE(vs[i]);
            }
            *vs[i] = 0;
        }
        for (int i = 0; i < 4; i++) labBombed[i] = false;
    }

    inline Ped SpawnBiker(const char* modelName, float x, float y, float z, float h, const char* wep) {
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
        int cBit = (1 << AutoShopMod::CONTRACT_LOST_CONTRACT);
        if (stageType == 1) {
            AutoShopMod::prep1DoneMask |= cBit;
            AutoShopMod::AddCash(playerPed, 10000);
            AutoShopMod::totalEarnings += 10000;
            AutoShopMod::Notify("~g~Hoan thanh Lost Prep 1: Tai lieu & Thuoc no C4 (+$10,000)!");
        } else if (stageType == 2) {
            AutoShopMod::prep2DoneMask |= cBit;
            AutoShopMod::AddCash(playerPed, 10000);
            AutoShopMod::totalEarnings += 10000;
            AutoShopMod::Notify("~g~Hoan thanh Lost Prep 2: Giau xe dau keo Phantom (+$10,000)!");
        } else if (stageType == 3) {
            AutoShopMod::completedContractsMask |= cBit;
            AutoShopMod::prep1DoneMask &= ~cBit;
            AutoShopMod::prep2DoneMask &= ~cBit;
            int pay = AutoShopMod::GetContractFinalePay(AutoShopMod::CONTRACT_LOST_CONTRACT);
            AutoShopMod::AddCash(playerPed, pay);
            AutoShopMod::totalEarnings += pay;
            AutoShopMod::Notify("~g~PHI VU THE LOST CONTRACT THANH CONG (+$180,000)!");
        }
        AutoShopMod::isMissionRunning = false;
        AutoShopMod::activeContract = AutoShopMod::CONTRACT_NONE;
        AutoShopMod::activeStageType = 0;
        AutoShopMod::missionSubStage = 0.0f;
        AutoShopMod::SaveProgress();
        if (AutoShopMod::ownedShopIndex >= 0) AutoShopMod::EnterAutoShop(AutoShopMod::ownedShopIndex);
    }

    // PREP 1: Dot nhap tru so Lost MC lay tai lieu & tui thuoc no C4
    inline void TickPrep1(Ped playerPed, Vector3 pos) {
        float& st = AutoShopMod::missionSubStage;
        if (st == 0.0f) {
            SetObjBlip(981.5f, -101.2f, 74.8f);
            st = 1.0f;
        } else if (st == 1.0f) {
            AutoShopMod::Subtitle("Den ~y~Tru so bang Lost MC~w~ (981, -101) lay tai lieu & thuoc no C4.", 2500);
            if (GAMEPLAY::GET_DISTANCE_BETWEEN_COORDS(pos.x, pos.y, pos.z, 981.5f, -101.2f, 74.8f, TRUE) < 75.0f && enemies.empty()) {
                SpawnBiker("g_m_y_lost_01", 985.0f, -98.0f, 74.8f, 120.0f, "WEAPON_SAWNOFFSHOTGUN");
                SpawnBiker("g_m_y_lost_02", 978.0f, -105.0f, 74.8f, 240.0f, "WEAPON_MICROSMG");
                SpawnBiker("g_m_y_lost_03", 988.0f, -108.0f, 74.8f, 45.0f, "WEAPON_ASSAULTRIFLE");
                SpawnBiker("g_f_y_lost_01", 974.0f, -96.0f, 74.8f, 180.0f, "WEAPON_PISTOL");
            }
            GRAPHICS::DRAW_MARKER(1, 981.5f, -101.2f, 73.85f, 0,0,0, 0,0,0, 1.5f,1.5f,1.0f, 0,255,100,180, FALSE,FALSE,2,FALSE,NULL,NULL,FALSE);
            if (GAMEPLAY::GET_DISTANCE_BETWEEN_COORDS(pos.x, pos.y, pos.z, 981.5f, -101.2f, 74.8f, TRUE) < 2.2f) {
                AutoShopMod::ShowHelp("Bam ~INPUT_CONTEXT~ de pha ket & lay tui thuoc no C4");
                if (CONTROLS::IS_CONTROL_JUST_PRESSED(0, 51)) {
                    AI::TASK_START_SCENARIO_IN_PLACE(playerPed, (char*)"WORLD_HUMAN_WELDING", 0, TRUE);
                    scriptWait(3000);
                    AI::CLEAR_PED_TASKS_IMMEDIATELY(playerPed);
                    PLAYER::SET_PLAYER_WANTED_LEVEL(PLAYER::PLAYER_ID(), 3, FALSE);
                    PLAYER::SET_PLAYER_WANTED_LEVEL_NOW(PLAYER::PLAYER_ID(), FALSE);
                    const AutoShopMod::AutoShopLocation& shop = AutoShopMod::kAutoShops[AutoShopMod::ownedShopIndex];
                    SetObjBlip(shop.doorEnter.x, shop.doorEnter.y, shop.doorEnter.z);
                    st = 2.0f;
                }
            }
        } else if (st == 2.0f) {
            if (PLAYER::GET_PLAYER_WANTED_LEVEL(PLAYER::PLAYER_ID()) > 0) {
                AutoShopMod::Subtitle("Cat duoi ~r~canh sat & bang Lost MC~w~!", 2500);
            } else {
                AutoShopMod::Subtitle("Giao tai lieu & thuoc no C4 ve ~y~Auto Shop~w~.", 2500);
                const AutoShopMod::AutoShopLocation& shop = AutoShopMod::kAutoShops[AutoShopMod::ownedShopIndex];
                if (GAMEPLAY::GET_DISTANCE_BETWEEN_COORDS(pos.x, pos.y, pos.z, shop.doorEnter.x, shop.doorEnter.y, shop.doorEnter.z, TRUE) < 5.0f) {
                    CompleteStage(playerPed, 1);
                }
            }
        }
    }

    // PREP 2: Cuop xe dau keo Phantom tai ben cang & giau tai bai chua Harmony
    inline void TickPrep2(Ped playerPed, Vector3 pos) {
        float& st = AutoShopMod::missionSubStage;
        if (st == 0.0f) {
            SetObjBlip(275.4f, -3095.2f, 5.8f);
            st = 1.0f;
        } else if (st == 1.0f) {
            AutoShopMod::Subtitle("Den ~y~Ben cang Elysian Island~w~ (275, -3095) cuop xe dau keo Phantom.", 2500);
            if (GAMEPLAY::GET_DISTANCE_BETWEEN_COORDS(pos.x, pos.y, pos.z, 275.4f, -3095.2f, 5.8f, TRUE) < 90.0f && truckCab == 0) {
                Hash hTrk = GAMEPLAY::GET_HASH_KEY((char*)"phantom");
                STREAMING::REQUEST_MODEL(hTrk);
                int t = 0; while (!STREAMING::HAS_MODEL_LOADED(hTrk) && t < 30) { scriptWait(10); t++; }
                if (STREAMING::HAS_MODEL_LOADED(hTrk)) {
                    truckCab = VEHICLE::CREATE_VEHICLE(hTrk, 275.4f, -3095.2f, 5.8f, 90.0f, TRUE, TRUE);
                    STREAMING::SET_MODEL_AS_NO_LONGER_NEEDED(hTrk);
                }
                SpawnBiker("g_m_y_lost_01", 280.0f, -3090.0f, 5.8f, 180.0f, "WEAPON_SAWNOFFSHOTGUN");
                SpawnBiker("g_m_y_lost_02", 270.0f, -3100.0f, 5.8f, 0.0f, "WEAPON_CARBINERIFLE");
                if (objBlip != 0) UI::REMOVE_BLIP(&objBlip);
                objBlip = UI::ADD_BLIP_FOR_ENTITY(truckCab);
                UI::SET_BLIP_COLOUR(objBlip, 3);
                st = 2.0f;
            }
        } else if (st == 2.0f) {
            AutoShopMod::Subtitle("Cuop chiec ~b~xe dau keo Phantom~w~.", 2500);
            if (truckCab != 0 && PED::GET_VEHICLE_PED_IS_IN(playerPed, FALSE) == truckCab) {
                PLAYER::SET_PLAYER_WANTED_LEVEL(PLAYER::PLAYER_ID(), 3, FALSE);
                PLAYER::SET_PLAYER_WANTED_LEVEL_NOW(PLAYER::PLAYER_ID(), FALSE);
                SetObjBlip(194.09f, 2757.56f, 43.41f);
                st = 3.0f;
            }
        } else if (st == 3.0f) {
            if (PLAYER::GET_PLAYER_WANTED_LEVEL(PLAYER::PLAYER_ID()) > 0) {
                AutoShopMod::Subtitle("Cat duoi ~r~canh sat~w~!", 2500);
            } else {
                AutoShopMod::Subtitle("Dem xe dau keo giau tai ~y~bai chua Harmony~w~ (194, 2757).", 2500);
                Vector3 vPos = ENTITY::GET_ENTITY_COORDS(truckCab, TRUE);
                if (GAMEPLAY::GET_DISTANCE_BETWEEN_COORDS(vPos.x, vPos.y, vPos.z, 194.09f, 2757.56f, 43.41f, TRUE) < 5.0f) {
                    CompleteStage(playerPed, 2);
                }
            }
        }
    }

    // FINALE: Danh bom 4 xuong dieu che & Cuop bon cho hang tai Stab City ($180,000)
    inline void TickFinale(Ped playerPed, Vector3 pos) {
        float& st = AutoShopMod::missionSubStage;
        if (st == 0.0f) {
            for (int i = 0; i < 4; i++) labBombed[i] = false;
            SetObjBlip(kMethLabs[0].x, kMethLabs[0].y, kMethLabs[0].z);
            st = 1.0f;
        } else if (st == 1.0f) {
            int doneCount = 0;
            int nextLab = -1;
            for (int i = 0; i < 4; i++) {
                if (labBombed[i]) doneCount++;
                else if (nextLab == -1) nextLab = i;
            }

            if (doneCount >= 4) {
                // Sinh xe dau keo tai Harmony & bon hang Tanker tai Stab City
                Hash hTrk = GAMEPLAY::GET_HASH_KEY((char*)"phantom");
                Hash hTnk = GAMEPLAY::GET_HASH_KEY((char*)"tanker");
                STREAMING::REQUEST_MODEL(hTrk);
                STREAMING::REQUEST_MODEL(hTnk);
                int t = 0; while ((!STREAMING::HAS_MODEL_LOADED(hTrk) || !STREAMING::HAS_MODEL_LOADED(hTnk)) && t < 35) { scriptWait(10); t++; }
                if (STREAMING::HAS_MODEL_LOADED(hTrk) && STREAMING::HAS_MODEL_LOADED(hTnk)) {
                    truckCab = VEHICLE::CREATE_VEHICLE(hTrk, 194.09f, 2757.56f, 43.41f, 270.0f, TRUE, TRUE);
                    tankerTrailer = VEHICLE::CREATE_VEHICLE(hTnk, 58.5f, 3692.4f, 39.8f, 55.0f, TRUE, TRUE);
                    STREAMING::SET_MODEL_AS_NO_LONGER_NEEDED(hTrk);
                    STREAMING::SET_MODEL_AS_NO_LONGER_NEEDED(hTnk);
                }
                SetObjBlip(194.09f, 2757.56f, 43.41f, 477, 3, true);
                AutoShopMod::Notify("~g~Da pha huy ca 4 xuong! Lay xe dau keo tai Harmony!");
                st = 2.0f;
                return;
            }

            char sub[96];
            std::snprintf(sub, sizeof(sub), "Dat bom pha huy ~y~4 xuong dieu che Lost MC~w~ (%d/4)", doneCount);
            AutoShopMod::Subtitle(sub, 1500);

            AutoShopMod::Vec3 targetLab = kMethLabs[nextLab];
            float dist = GAMEPLAY::GET_DISTANCE_BETWEEN_COORDS(pos.x, pos.y, pos.z, targetLab.x, targetLab.y, targetLab.z, TRUE);
            if (dist < 40.0f) {
                GRAPHICS::DRAW_MARKER(1, targetLab.x, targetLab.y, targetLab.z - 0.95f, 0,0,0, 0,0,0, 1.5f,1.5f,1.0f, 255,80,0,180, FALSE,FALSE,2,FALSE,NULL,NULL,FALSE);
            }
            if (dist < 2.2f && !PED::IS_PED_IN_ANY_VEHICLE(playerPed, FALSE)) {
                AutoShopMod::ShowHelp("Bam ~INPUT_CONTEXT~ de dat bom hen gio pha xuong");
                if (CONTROLS::IS_CONTROL_JUST_PRESSED(0, 51)) {
                    AI::TASK_START_SCENARIO_IN_PLACE(playerPed, (char*)"CODE_HUMAN_MEDIC_TEND_TO_DEAD", 0, TRUE);
                    scriptWait(2500);
                    AI::CLEAR_PED_TASKS_IMMEDIATELY(playerPed);
                    FIRE::ADD_EXPLOSION(targetLab.x, targetLab.y, targetLab.z, 2, 12.0f, TRUE, FALSE, 1.0f);
                    labBombed[nextLab] = true;
                    SpawnBiker("g_m_y_lost_01", targetLab.x + 12.0f, targetLab.y, targetLab.z, 0.0f, "WEAPON_SAWNOFFSHOTGUN");
                    SpawnBiker("g_m_y_lost_02", targetLab.x - 12.0f, targetLab.y, targetLab.z, 180.0f, "WEAPON_MICROSMG");
                    if (nextLab + 1 < 4) {
                        SetObjBlip(kMethLabs[nextLab + 1].x, kMethLabs[nextLab + 1].y, kMethLabs[nextLab + 1].z);
                    }
                }
            }
        } else if (st == 2.0f) {
            AutoShopMod::Subtitle("Len chiec ~b~xe dau keo Phantom~w~ tai Harmony (194, 2757).", 2500);
            if (truckCab != 0 && PED::GET_VEHICLE_PED_IS_IN(playerPed, FALSE) == truckCab) {
                SetObjBlip(58.5f, 3692.4f, 39.8f, 479, 2, true);
                st = 3.0f;
            }
        } else if (st == 3.0f) {
            AutoShopMod::Subtitle("Den ~y~Stab City~w~ (58.5, 3692.4) moc ro-mooc bon cho hang.", 2500);
            if (GAMEPLAY::GET_DISTANCE_BETWEEN_COORDS(pos.x, pos.y, pos.z, 58.5f, 3692.4f, 39.8f, TRUE) < 90.0f && enemies.size() < 4) {
                SpawnBiker("g_m_y_lost_01", 64.0f, 3688.0f, 39.8f, 90.0f, "WEAPON_ASSAULTRIFLE");
                SpawnBiker("g_m_y_lost_02", 52.0f, 3698.0f, 39.8f, 270.0f, "WEAPON_SAWNOFFSHOTGUN");
            }
            if (truckCab != 0 && VEHICLE::IS_VEHICLE_ATTACHED_TO_TRAILER(truckCab)) {
                PLAYER::SET_PLAYER_WANTED_LEVEL(PLAYER::PLAYER_ID(), 3, FALSE);
                PLAYER::SET_PLAYER_WANTED_LEVEL_NOW(PLAYER::PLAYER_ID(), FALSE);
                SetObjBlip(-667.1f, -625.5f, 25.1f);
                st = 4.0f;
            }
        } else if (st == 4.0f) {
            if (PLAYER::GET_PLAYER_WANTED_LEVEL(PLAYER::PLAYER_ID()) > 0) {
                AutoShopMod::Subtitle("Cat duoi ~r~canh sat & bang Lost MC~w~!", 2500);
            } else {
                AutoShopMod::Subtitle("Giao bon cho hang cho khach tai ~y~Little Seoul~w~ (-667, -625).", 2500);
                if (GAMEPLAY::GET_DISTANCE_BETWEEN_COORDS(pos.x, pos.y, pos.z, -667.1f, -625.5f, 25.1f, TRUE) < 6.0f) {
                    AutoShopCutscenes::StartCutscene(AutoShopCutscenes::CS_END_BAG);
                    CompleteStage(playerPed, 3);
                }
            }
        }
    }

    inline void Tick() {
        if (!AutoShopMod::isMissionRunning || AutoShopMod::activeContract != AutoShopMod::CONTRACT_LOST_CONTRACT) return;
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
