#pragma once
#include "inc/natives.h"
#include "inc/types.h"
#include "inc/enums.h"
#include "inc/main.h"
#include "autoshop_base.h"
#include "autoshop_cutscenes.h"
#include <vector>
#include <cstdio>

namespace ContractUD {
    static Blip objBlip = 0;
    static Blip objBlip2 = 0;
    static Ped targetPed = 0;
    static Ped hostessPed = 0;
    static Vehicle missionVeh = 0;
    static Vehicle managerCar = 0;
    static Object goldTrolleyA = 0;
    static Object goldTrolleyB = 0;
    static std::vector<Ped> enemies;
    static int goldCollected = 0;
    static float detectionMeter = 0.0f;
    static DWORD stageTimer = 0;

    inline void SetObjBlip(float x, float y, float z, int sprite = 1, int color = 5, bool route = true) {
        if (objBlip != 0 && UI::DOES_BLIP_EXIST(objBlip)) UI::REMOVE_BLIP(&objBlip);
        objBlip = UI::ADD_BLIP_FOR_COORD(x, y, z);
        UI::SET_BLIP_SPRITE(objBlip, sprite);
        UI::SET_BLIP_COLOUR(objBlip, color);
        if (route) UI::SET_BLIP_ROUTE(objBlip, TRUE);
    }

    inline void Cleanup() {
        if (objBlip != 0 && UI::DOES_BLIP_EXIST(objBlip)) UI::REMOVE_BLIP(&objBlip);
        if (objBlip2 != 0 && UI::DOES_BLIP_EXIST(objBlip2)) UI::REMOVE_BLIP(&objBlip2);
        objBlip = 0; objBlip2 = 0;

        for (size_t i = 0; i < enemies.size(); i++) {
            if (enemies[i] != 0 && ENTITY::DOES_ENTITY_EXIST(enemies[i])) {
                ENTITY::SET_ENTITY_AS_MISSION_ENTITY(enemies[i], TRUE, TRUE);
                PED::DELETE_PED(&enemies[i]);
            }
        }
        enemies.clear();

        Ped* peds[2] = { &targetPed, &hostessPed };
        for (int i = 0; i < 2; i++) {
            if (*peds[i] != 0 && ENTITY::DOES_ENTITY_EXIST(*peds[i])) {
                ENTITY::SET_ENTITY_AS_MISSION_ENTITY(*peds[i], TRUE, TRUE);
                PED::DELETE_PED(peds[i]);
            }
            *peds[i] = 0;
        }

        Vehicle* vehs[2] = { &missionVeh, &managerCar };
        for (int i = 0; i < 2; i++) {
            if (*vehs[i] != 0 && ENTITY::DOES_ENTITY_EXIST(*vehs[i])) {
                ENTITY::SET_ENTITY_AS_MISSION_ENTITY(*vehs[i], TRUE, TRUE);
                VEHICLE::DELETE_VEHICLE(vehs[i]);
            }
            *vehs[i] = 0;
        }

        Object* objs[2] = { &goldTrolleyA, &goldTrolleyB };
        for (int i = 0; i < 2; i++) {
            if (*objs[i] != 0 && ENTITY::DOES_ENTITY_EXIST(*objs[i])) {
                ENTITY::SET_ENTITY_AS_MISSION_ENTITY(*objs[i], TRUE, TRUE);
                OBJECT::DELETE_OBJECT(objs[i]);
            }
            *objs[i] = 0;
        }

        goldCollected = 0;
        detectionMeter = 0.0f;
        PLAYER::SET_PLAYER_RUN_SPRINT_MULTIPLIER_FOR_PLAYER(PLAYER::PLAYER_ID(), 1.0f);
    }

    inline Ped SpawnEnemy(const char* modelName, float x, float y, float z, float h, const char* weaponName) {
        Hash m = GAMEPLAY::GET_HASH_KEY((char*)modelName);
        STREAMING::REQUEST_MODEL(m);
        int t = 0; while (!STREAMING::HAS_MODEL_LOADED(m) && t < 25) { scriptWait(10); t++; }
        Ped p = 0;
        if (STREAMING::HAS_MODEL_LOADED(m)) {
            p = PED::CREATE_PED(4, m, x, y, z, h, FALSE, TRUE);
            if (p) {
                WEAPON::GIVE_WEAPON_TO_PED(p, GAMEPLAY::GET_HASH_KEY((char*)weaponName), 400, TRUE, TRUE);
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
        int cBit = (1 << AutoShopMod::CONTRACT_UNION_DEPOSITORY);
        if (stageType == 1) {
            AutoShopMod::prep1DoneMask |= cBit;
            AutoShopMod::AddCash(playerPed, 10000);
            AutoShopMod::totalEarnings += 10000;
            AutoShopMod::Notify("~g~Hoan thanh UD Prep 1: The thang may (+$10,000)!");
        } else if (stageType == 2) {
            AutoShopMod::prep2DoneMask |= cBit;
            AutoShopMod::AddCash(playerPed, 10000);
            AutoShopMod::totalEarnings += 10000;
            AutoShopMod::Notify("~g~Hoan thanh UD Prep 2: Quet bien so & Chup anh (+$10,000)!");
        } else if (stageType == 3) {
            AutoShopMod::completedContractsMask |= cBit;
            AutoShopMod::prep1DoneMask &= ~cBit;
            AutoShopMod::prep2DoneMask &= ~cBit;
            int pay = AutoShopMod::GetContractFinalePay(AutoShopMod::CONTRACT_UNION_DEPOSITORY);
            AutoShopMod::AddCash(playerPed, pay);
            AutoShopMod::totalEarnings += pay;
            AutoShopMod::Notify("~g~PHI VU UNION DEPOSITORY THANH CONG (+$300,000)!");
        }
        AutoShopMod::isMissionRunning = false;
        AutoShopMod::activeContract = AutoShopMod::CONTRACT_NONE;
        AutoShopMod::activeStageType = 0;
        AutoShopMod::missionSubStage = 0.0f;
        AutoShopMod::SaveProgress();
        if (AutoShopMod::ownedShopIndex >= 0) AutoShopMod::EnterAutoShop(AutoShopMod::ownedShopIndex);
    }

    // PREP 1: Dot nhap can ho Del Perro lay the thang may & cuop xe bao ve
    inline void TickPrep1(Ped playerPed, Vector3 pos) {
        float& st = AutoShopMod::missionSubStage;
        if (st == 0.0f) {
            SetObjBlip(-1443.5f, -545.2f, 34.7f);
            st = 1.0f;
        } else if (st == 1.0f) {
            AutoShopMod::Subtitle("Den ~y~Del Perro Heights~w~ (-1443, -545) dot nhap can ho doanh nhan.", 2500);
            if (GAMEPLAY::GET_DISTANCE_BETWEEN_COORDS(pos.x, pos.y, pos.z, -1443.5f, -545.2f, 34.7f, TRUE) < 12.0f) {
                GRAPHICS::DRAW_MARKER(1, -1443.5f, -545.2f, 33.7f, 0,0,0, 0,0,0, 1.2f,1.2f,0.8f, 255,200,0,180, FALSE,FALSE,2,FALSE,NULL,NULL,FALSE);
                if (GAMEPLAY::GET_DISTANCE_BETWEEN_COORDS(pos.x, pos.y, pos.z, -1443.5f, -545.2f, 34.7f, TRUE) < 1.8f) {
                    AutoShopMod::ShowHelp("Bam ~INPUT_CONTEXT~ de vao can ho");
                    if (CONTROLS::IS_CONTROL_JUST_PRESSED(0, 51)) {
                        CAM::DO_SCREEN_FADE_OUT(500); scriptWait(500);
                        ENTITY::SET_ENTITY_COORDS(playerPed, -1466.8f, -534.0f, 73.44f, FALSE, FALSE, FALSE, TRUE);
                        targetPed = SpawnEnemy("a_m_y_business_01", -1456.2f, -528.4f, 73.44f, 120.0f, "WEAPON_PISTOL");
                        SpawnEnemy("s_m_m_highsec_01", -1460.1f, -531.0f, 73.44f, 90.0f, "WEAPON_SMG");
                        SpawnEnemy("s_m_m_highsec_02", -1454.0f, -535.2f, 73.44f, 45.0f, "WEAPON_CARBINERIFLE");
                        if (objBlip != 0) UI::REMOVE_BLIP(&objBlip);
                        objBlip = UI::ADD_BLIP_FOR_ENTITY(targetPed);
                        UI::SET_BLIP_COLOUR(objBlip, 1);
                        CAM::DO_SCREEN_FADE_IN(500);
                        st = 2.0f;
                    }
                }
            }
        } else if (st == 2.0f) {
            AutoShopMod::Subtitle("Ha guc ~r~doanh nhan tham nhung~w~ trong can ho.", 2500);
            if (targetPed != 0 && ENTITY::IS_ENTITY_DEAD(targetPed)) {
                st = 3.0f;
            }
        } else if (st == 3.0f) {
            AutoShopMod::Subtitle("Luc xac doanh nhan lay ~g~the tu thang may~w~.", 2500);
            Vector3 tPos = ENTITY::GET_ENTITY_COORDS(targetPed, TRUE);
            if (GAMEPLAY::GET_DISTANCE_BETWEEN_COORDS(pos.x, pos.y, pos.z, tPos.x, tPos.y, tPos.z, TRUE) < 1.8f) {
                AutoShopMod::ShowHelp("Bam ~INPUT_CONTEXT~ de luc xac lay the tu");
                if (CONTROLS::IS_CONTROL_JUST_PRESSED(0, 51)) {
                    AI::TASK_START_SCENARIO_IN_PLACE(playerPed, (char*)"CODE_HUMAN_MEDIC_TEND_TO_DEAD", 0, TRUE);
                    scriptWait(2500);
                    AI::CLEAR_PED_TASKS_IMMEDIATELY(playerPed);
                    SetObjBlip(-1466.8f, -534.0f, 73.44f, 1, 5, false);
                    st = 4.0f;
                }
            }
        } else if (st == 4.0f) {
            AutoShopMod::Subtitle("Di thang may xuong ~y~gara ngam~w~.", 2500);
            if (GAMEPLAY::GET_DISTANCE_BETWEEN_COORDS(pos.x, pos.y, pos.z, -1466.8f, -534.0f, 73.44f, TRUE) < 1.8f) {
                AutoShopMod::ShowHelp("Bam ~INPUT_CONTEXT~ de xuong gara ngam");
                if (CONTROLS::IS_CONTROL_JUST_PRESSED(0, 51)) {
                    CAM::DO_SCREEN_FADE_OUT(500); scriptWait(500);
                    Cleanup();
                    ENTITY::SET_ENTITY_COORDS(playerPed, 223.7f, -983.4f, -99.0f, FALSE, FALSE, FALSE, TRUE);
                    Hash hVeh = GAMEPLAY::GET_HASH_KEY((char*)"baller6");
                    STREAMING::REQUEST_MODEL(hVeh);
                    int t = 0; while (!STREAMING::HAS_MODEL_LOADED(hVeh) && t < 30) { scriptWait(10); t++; }
                    if (STREAMING::HAS_MODEL_LOADED(hVeh)) {
                        missionVeh = VEHICLE::CREATE_VEHICLE(hVeh, 228.5f, -990.2f, -99.0f, 90.0f, TRUE, TRUE);
                        VEHICLE::SET_VEHICLE_COLOURS(missionVeh, 12, 12);
                        STREAMING::SET_MODEL_AS_NO_LONGER_NEEDED(hVeh);
                    }
                    SpawnEnemy("s_m_m_highsec_01", 232.0f, -986.5f, -99.0f, 180.0f, "WEAPON_CARBINERIFLE");
                    SpawnEnemy("s_m_m_highsec_02", 225.0f, -995.0f, -99.0f, 0.0f, "WEAPON_SMG");
                    objBlip = UI::ADD_BLIP_FOR_ENTITY(missionVeh);
                    UI::SET_BLIP_COLOUR(objBlip, 3);
                    CAM::DO_SCREEN_FADE_IN(500);
                    st = 5.0f;
                }
            }
        } else if (st == 5.0f) {
            AutoShopMod::Subtitle("Cuop chiec ~b~xe boc thep doi bao ve~w~.", 2500);
            if (missionVeh != 0 && PED::GET_VEHICLE_PED_IS_IN(playerPed, FALSE) == missionVeh) {
                CAM::DO_SCREEN_FADE_OUT(500); scriptWait(500);
                ENTITY::SET_ENTITY_COORDS(missionVeh, -1448.0f, -552.0f, 34.5f, FALSE, FALSE, FALSE, TRUE);
                ENTITY::SET_ENTITY_HEADING(missionVeh, 215.0f);
                CAM::DO_SCREEN_FADE_IN(500);
                PLAYER::SET_PLAYER_WANTED_LEVEL(PLAYER::PLAYER_ID(), 3, FALSE);
                PLAYER::SET_PLAYER_WANTED_LEVEL_NOW(PLAYER::PLAYER_ID(), FALSE);
                SetObjBlip(135.2f, -1050.5f, 29.1f);
                st = 6.0f;
            }
        } else if (st == 6.0f) {
            if (PLAYER::GET_PLAYER_WANTED_LEVEL(PLAYER::PLAYER_ID()) > 0) {
                AutoShopMod::Subtitle("Cat duoi ~r~canh sat & doi truy kich~w~!", 2500);
            } else {
                AutoShopMod::Subtitle("Dem xe boc thep giau tai ~y~bai do xe Legion Square~w~ (135, -1050).", 2500);
                Vector3 vPos = ENTITY::GET_ENTITY_COORDS(missionVeh, TRUE);
                if (GAMEPLAY::GET_DISTANCE_BETWEEN_COORDS(vPos.x, vPos.y, vPos.z, 135.2f, -1050.5f, 29.1f, TRUE) < 4.5f) {
                    CompleteStage(playerPed, 1);
                }
            }
        }
    }

    // PREP 2: Cuop truc thang canh sat, quet xe Quan ly ngan hang & chup anh tong tien
    inline void TickPrep2(Ped playerPed, Vector3 pos) {
        float& st = AutoShopMod::missionSubStage;
        if (st == 0.0f) {
            SetObjBlip(-1178.7f, -2846.4f, 13.9f);
            st = 1.0f;
        } else if (st == 1.0f) {
            AutoShopMod::Subtitle("Den ~y~San bay LSIA~w~ (-1178, -2846) cuop truc thang Police Maverick.", 2500);
            if (GAMEPLAY::GET_DISTANCE_BETWEEN_COORDS(pos.x, pos.y, pos.z, -1178.7f, -2846.4f, 13.9f, TRUE) < 90.0f && missionVeh == 0) {
                Hash hHeli = GAMEPLAY::GET_HASH_KEY((char*)"polmav");
                STREAMING::REQUEST_MODEL(hHeli);
                int t = 0; while (!STREAMING::HAS_MODEL_LOADED(hHeli) && t < 30) { scriptWait(10); t++; }
                if (STREAMING::HAS_MODEL_LOADED(hHeli)) {
                    missionVeh = VEHICLE::CREATE_VEHICLE(hHeli, -1178.7f, -2846.4f, 13.9f, 150.0f, TRUE, TRUE);
                    STREAMING::SET_MODEL_AS_NO_LONGER_NEEDED(hHeli);
                }
                SpawnEnemy("s_m_y_cop_01", -1172.0f, -2842.0f, 13.9f, 90.0f, "WEAPON_PISTOL");
                SpawnEnemy("s_m_y_cop_01", -1184.0f, -2850.0f, 13.9f, 270.0f, "WEAPON_CARBINERIFLE");
                if (objBlip != 0) UI::REMOVE_BLIP(&objBlip);
                objBlip = UI::ADD_BLIP_FOR_ENTITY(missionVeh);
                UI::SET_BLIP_COLOUR(objBlip, 3);
                st = 2.0f;
            }
        } else if (st == 2.0f) {
            AutoShopMod::Subtitle("Cuop truc thang ~b~Police Maverick~w~.", 2500);
            if (missionVeh != 0 && PED::GET_VEHICLE_PED_IS_IN(playerPed, FALSE) == missionVeh) {
                PLAYER::SET_PLAYER_WANTED_LEVEL(PLAYER::PLAYER_ID(), 3, FALSE);
                PLAYER::SET_PLAYER_WANTED_LEVEL_NOW(PLAYER::PLAYER_ID(), FALSE);
                SetObjBlip(45.0f, -660.0f, 110.0f);
                st = 3.0f;
            }
        } else if (st == 3.0f) {
            if (PLAYER::GET_PLAYER_WANTED_LEVEL(PLAYER::PLAYER_ID()) > 0) {
                AutoShopMod::Subtitle("Bay len cao cat duoi ~r~canh sat~w~!", 2500);
            } else {
                AutoShopMod::Subtitle("Bay toi phia tren ~y~Union Depository~w~ (45, -660) quet xe Quan ly.", 2500);
                if (GAMEPLAY::GET_DISTANCE_BETWEEN_COORDS(pos.x, pos.y, pos.z, 45.0f, -660.0f, pos.z, TRUE) < 120.0f) {
                    Hash hCar = GAMEPLAY::GET_HASH_KEY((char*)"comet6");
                    Hash hMgr = GAMEPLAY::GET_HASH_KEY((char*)"a_m_y_business_01");
                    STREAMING::REQUEST_MODEL(hCar);
                    STREAMING::REQUEST_MODEL(hMgr);
                    int t = 0; while ((!STREAMING::HAS_MODEL_LOADED(hCar) || !STREAMING::HAS_MODEL_LOADED(hMgr)) && t < 30) { scriptWait(10); t++; }
                    if (STREAMING::HAS_MODEL_LOADED(hCar) && STREAMING::HAS_MODEL_LOADED(hMgr)) {
                        managerCar = VEHICLE::CREATE_VEHICLE(hCar, 61.18f, -629.33f, 31.6f, 160.0f, TRUE, TRUE);
                        VEHICLE::SET_VEHICLE_NUMBER_PLATE_TEXT(managerCar, (char*)"BO55M4N");
                        targetPed = PED::CREATE_PED_INSIDE_VEHICLE(managerCar, 4, hMgr, -1, TRUE, TRUE);
                        AI::TASK_VEHICLE_DRIVE_TO_COORD_LONGRANGE(targetPed, managerCar, -56.56f, 350.12f, 112.21f, 18.0f, 786603, 10.0f);
                        STREAMING::SET_MODEL_AS_NO_LONGER_NEEDED(hCar);
                        STREAMING::SET_MODEL_AS_NO_LONGER_NEEDED(hMgr);
                    }
                    if (objBlip != 0) UI::REMOVE_BLIP(&objBlip);
                    objBlip = UI::ADD_BLIP_FOR_ENTITY(managerCar);
                    UI::SET_BLIP_COLOUR(objBlip, 3);
                    st = 4.0f;
                }
            }
        } else if (st == 4.0f) {
            AutoShopMod::Subtitle("Bam duoi xe ~b~Comet S2 (BO55M4N)~w~ toi khach san (Giu khoang cach!).", 2500);
            if (managerCar != 0 && ENTITY::DOES_ENTITY_EXIST(managerCar)) {
                Vector3 cPos = ENTITY::GET_ENTITY_COORDS(managerCar, TRUE);
                float d = GAMEPLAY::GET_DISTANCE_BETWEEN_COORDS(pos.x, pos.y, pos.z, cPos.x, cPos.y, cPos.z, TRUE);
                if (d < 45.0f) detectionMeter += 0.15f;
                if (detectionMeter >= 100.0f) {
                    Cleanup();
                    AutoShopMod::isMissionRunning = false;
                    AutoShopMod::Notify("~r~That bai: Quan ly ngan hang da phat hien bi theo doi!");
                    return;
                }
                if (GAMEPLAY::GET_DISTANCE_BETWEEN_COORDS(cPos.x, cPos.y, cPos.z, -56.56f, 350.12f, 112.21f, TRUE) < 25.0f) {
                    ENTITY::SET_ENTITY_COORDS(targetPed, -82.5f, 365.2f, 112.4f, FALSE, FALSE, FALSE, TRUE);
                    Hash hFem = GAMEPLAY::GET_HASH_KEY((char*)"a_f_m_bevhills_02");
                    STREAMING::REQUEST_MODEL(hFem);
                    int t = 0; while (!STREAMING::HAS_MODEL_LOADED(hFem) && t < 25) { scriptWait(10); t++; }
                    if (STREAMING::HAS_MODEL_LOADED(hFem)) {
                        hostessPed = PED::CREATE_PED(4, hFem, -81.8f, 365.8f, 112.4f, 180.0f, FALSE, TRUE);
                        STREAMING::SET_MODEL_AS_NO_LONGER_NEEDED(hFem);
                    }
                    SetObjBlip(-82.5f, 365.2f, 112.4f);
                    st = 5.0f;
                }
            }
        } else if (st == 5.0f) {
            AutoShopMod::Subtitle("Tiep can ~y~khach san~w~ (-82, 365) chup anh tong tien Quan ly ngan hang.", 2500);
            if (GAMEPLAY::GET_DISTANCE_BETWEEN_COORDS(pos.x, pos.y, pos.z, -82.5f, 365.2f, 112.4f, TRUE) < 18.0f) {
                AutoShopMod::ShowHelp("Bam ~INPUT_CONTEXT~ de chup anh bang chung");
                if (CONTROLS::IS_CONTROL_JUST_PRESSED(0, 51)) {
                    AutoShopMod::Notify("~g~Da chup anh gui cho Sessanta! Hay roi khoi khu vuc!");
                    st = 6.0f;
                }
            }
        } else if (st == 6.0f) {
            AutoShopMod::Subtitle("Roi khoi khu vuc khach san (> 250m).", 2500);
            if (GAMEPLAY::GET_DISTANCE_BETWEEN_COORDS(pos.x, pos.y, pos.z, -82.5f, 365.2f, 112.4f, TRUE) > 250.0f) {
                CompleteStage(playerPed, 2);
            }
        }
    }

    // FINALE: Dot nhap Kho vang Union Depository ($300,000)
    inline void TickFinale(Ped playerPed, Vector3 pos) {
        float& st = AutoShopMod::missionSubStage;
        if (st == 0.0f) {
            STREAMING::REMOVE_IPL((char*)"DT1_03_Shutter");
            STREAMING::REQUEST_IPL((char*)"FINBANK");
            // Sinh xe boc thep da giau o bai xe Legion Square
            Hash hVeh = GAMEPLAY::GET_HASH_KEY((char*)"baller6");
            STREAMING::REQUEST_MODEL(hVeh);
            int t = 0; while (!STREAMING::HAS_MODEL_LOADED(hVeh) && t < 30) { scriptWait(10); t++; }
            if (STREAMING::HAS_MODEL_LOADED(hVeh)) {
                missionVeh = VEHICLE::CREATE_VEHICLE(hVeh, 135.2f, -1050.5f, 29.1f, 70.0f, TRUE, TRUE);
                VEHICLE::SET_VEHICLE_COLOURS(missionVeh, 12, 12);
                STREAMING::SET_MODEL_AS_NO_LONGER_NEEDED(hVeh);
            }
            objBlip = UI::ADD_BLIP_FOR_ENTITY(missionVeh);
            UI::SET_BLIP_COLOUR(objBlip, 3);
            st = 1.0f;
        } else if (st == 1.0f) {
            AutoShopMod::Subtitle("Len chiec ~b~xe boc thep~w~ tai Legion Square (135, -1050).", 2500);
            if (missionVeh != 0 && PED::GET_VEHICLE_PED_IS_IN(playerPed, FALSE) == missionVeh) {
                SetObjBlip(5.75f, -708.22f, 45.97f);
                st = 2.0f;
            }
        } else if (st == 2.0f) {
            AutoShopMod::Subtitle("Lai xe toi cua ham ngam ~y~Union Depository~w~ (5.7, -708.2).", 2500);
            if (GAMEPLAY::GET_DISTANCE_BETWEEN_COORDS(pos.x, pos.y, pos.z, 5.75f, -708.22f, 45.97f, TRUE) < 6.0f) {
                AutoShopMod::ShowHelp("Bam ~INPUT_CONTEXT~ de trinh the ID & xuong ham kho vang");
                if (CONTROLS::IS_CONTROL_JUST_PRESSED(0, 51)) {
                    CAM::DO_SCREEN_FADE_OUT(500); scriptWait(500);
                    ENTITY::SET_ENTITY_COORDS(playerPed, -1.75f, -686.61f, 16.13f, FALSE, FALSE, FALSE, TRUE);
                    CAM::DO_SCREEN_FADE_IN(500);
                    AutoShopCutscenes::StartCutscene(AutoShopCutscenes::CS_UD_VAULT);
                    // Sinh 2 xe day vang ben trong ham
                    Hash hGold = GAMEPLAY::GET_HASH_KEY((char*)"h4_prop_h4_gold_stack_01a");
                    STREAMING::REQUEST_MODEL(hGold);
                    int t = 0; while (!STREAMING::HAS_MODEL_LOADED(hGold) && t < 25) { scriptWait(10); t++; }
                    if (STREAMING::HAS_MODEL_LOADED(hGold)) {
                        goldTrolleyA = OBJECT::CREATE_OBJECT(hGold, 1.5f, -665.2f, 15.13f, TRUE, TRUE, FALSE);
                        goldTrolleyB = OBJECT::CREATE_OBJECT(hGold, 6.8f, -667.5f, 15.13f, TRUE, TRUE, FALSE);
                        STREAMING::SET_MODEL_AS_NO_LONGER_NEEDED(hGold);
                    }
                    SetObjBlip(1.5f, -665.2f, 16.13f, 1, 2, false);
                    goldCollected = 0;
                    st = 3.0f;
                }
            }
        } else if (st == 3.0f) {
            AutoShopMod::Subtitle("Hot day ~g~2 xe vang~w~ trong ham ngam!", 2500);
            if (goldTrolleyA != 0 && ENTITY::DOES_ENTITY_EXIST(goldTrolleyA)) {
                Vector3 gA = ENTITY::GET_ENTITY_COORDS(goldTrolleyA, TRUE);
                if (GAMEPLAY::GET_DISTANCE_BETWEEN_COORDS(pos.x, pos.y, pos.z, gA.x, gA.y, gA.z, TRUE) < 2.0f) {
                    AutoShopMod::ShowHelp("Bam ~INPUT_CONTEXT~ de hot xe vang 1");
                    if (CONTROLS::IS_CONTROL_JUST_PRESSED(0, 51)) {
                        AI::TASK_START_SCENARIO_IN_PLACE(playerPed, (char*)"PROP_HUMAN_BUM_BIN", 0, TRUE);
                        scriptWait(3000);
                        AI::CLEAR_PED_TASKS_IMMEDIATELY(playerPed);
                        OBJECT::DELETE_OBJECT(&goldTrolleyA);
                        goldTrolleyA = 0;
                        goldCollected++;
                        PED::SET_PED_COMPONENT_VARIATION(playerPed, 9, 6, 0, 2);
                        PLAYER::SET_PLAYER_RUN_SPRINT_MULTIPLIER_FOR_PLAYER(PLAYER::PLAYER_ID(), 0.85f);
                        AutoShopMod::Notify("~g~Da hot xong xe vang 1/2! Chuong bao dong vang len!");
                    }
                }
            }
            if (goldTrolleyB != 0 && ENTITY::DOES_ENTITY_EXIST(goldTrolleyB)) {
                Vector3 gB = ENTITY::GET_ENTITY_COORDS(goldTrolleyB, TRUE);
                if (GAMEPLAY::GET_DISTANCE_BETWEEN_COORDS(pos.x, pos.y, pos.z, gB.x, gB.y, gB.z, TRUE) < 2.0f) {
                    AutoShopMod::ShowHelp("Bam ~INPUT_CONTEXT~ de hot xe vang 2");
                    if (CONTROLS::IS_CONTROL_JUST_PRESSED(0, 51)) {
                        AI::TASK_START_SCENARIO_IN_PLACE(playerPed, (char*)"PROP_HUMAN_BUM_BIN", 0, TRUE);
                        scriptWait(3000);
                        AI::CLEAR_PED_TASKS_IMMEDIATELY(playerPed);
                        OBJECT::DELETE_OBJECT(&goldTrolleyB);
                        goldTrolleyB = 0;
                        goldCollected++;
                        PLAYER::SET_PLAYER_RUN_SPRINT_MULTIPLIER_FOR_PLAYER(PLAYER::PLAYER_ID(), 0.70f);
                        AutoShopMod::Notify("~g~Da hot day 2/2 xe vang! Chay ra thang may!");
                    }
                }
            }
            if (goldCollected >= 2) {
                SetObjBlip(6.75f, -705.88f, 16.13f, 1, 5, false);
                st = 4.0f;
            }
        } else if (st == 4.0f) {
            AutoShopMod::Subtitle("Chay ra ~y~thang may~w~ (6.7, -705.8) thoat khoi ham!", 2500);
            if (GAMEPLAY::GET_DISTANCE_BETWEEN_COORDS(pos.x, pos.y, pos.z, 6.75f, -705.88f, 16.13f, TRUE) < 2.2f) {
                AutoShopCutscenes::StartCutscene(AutoShopCutscenes::CS_UD_SWAT_ARRIVE);
                CAM::DO_SCREEN_FADE_OUT(500); scriptWait(500);
                ENTITY::SET_ENTITY_COORDS(playerPed, 6.79f, -710.29f, 45.97f, FALSE, FALSE, FALSE, TRUE);
                // Sinh doi SWAT phuc kich ngoai sanh
                SpawnEnemy("s_m_y_swat_01", 12.5f, -715.0f, 45.97f, 45.0f, "WEAPON_CARBINERIFLE");
                SpawnEnemy("s_m_y_swat_01", -2.5f, -718.0f, 45.97f, 320.0f, "WEAPON_ASSAULTSHOTGUN");
                SpawnEnemy("s_m_y_swat_01", 18.0f, -705.0f, 45.97f, 90.0f, "WEAPON_CARBINERIFLE");
                CAM::DO_SCREEN_FADE_IN(500);
                PLAYER::SET_PLAYER_WANTED_LEVEL(PLAYER::PLAYER_ID(), 5, FALSE);
                PLAYER::SET_PLAYER_WANTED_LEVEL_NOW(PLAYER::PLAYER_ID(), FALSE);
                SetObjBlip(3328.9f, 5150.8f, 18.3f);
                st = 5.0f;
            }
        } else if (st == 5.0f) {
            if (PLAYER::GET_PLAYER_WANTED_LEVEL(PLAYER::PLAYER_ID()) > 0) {
                AutoShopMod::Subtitle("Pha vong vay SWAT va cat duoi ~r~5 sao canh sat~w~!", 2500);
            } else {
                AutoShopMod::Subtitle("Giao vang cho khach hang tai ~y~bai bien phia Dong~w~ (3328, 5150).", 2500);
                if (GAMEPLAY::GET_DISTANCE_BETWEEN_COORDS(pos.x, pos.y, pos.z, 3328.9f, 5150.8f, 18.3f, TRUE) < 6.0f) {
                    AutoShopCutscenes::StartCutscene(AutoShopCutscenes::CS_END_CLIENT_HAND);
                    PED::SET_PED_COMPONENT_VARIATION(playerPed, 9, 0, 0, 0);
                    CompleteStage(playerPed, 3);
                }
            }
        }
    }

    inline void Tick() {
        if (!AutoShopMod::isMissionRunning || AutoShopMod::activeContract != AutoShopMod::CONTRACT_UNION_DEPOSITORY) return;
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
