#pragma once
#include "inc/natives.h"
#include "inc/types.h"
#include "inc/enums.h"
#include "inc/main.h"
#include "autoshop_base.h"
#include "autoshop_cutscenes.h"
#include <vector>
#include <cstdio>

namespace ContractAgencyDeal {
    static Blip objBlip = 0;
    static Blip objBlip2 = 0;
    static Ped targetPed = 0;
    static Object missionProp = 0;
    static std::vector<Ped> enemies;
    static int subTargetsDone = 0;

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

        if (targetPed != 0 && ENTITY::DOES_ENTITY_EXIST(targetPed)) {
            ENTITY::SET_ENTITY_AS_MISSION_ENTITY(targetPed, TRUE, TRUE);
            PED::DELETE_PED(&targetPed);
        }
        targetPed = 0;

        if (missionProp != 0 && ENTITY::DOES_ENTITY_EXIST(missionProp)) {
            ENTITY::SET_ENTITY_AS_MISSION_ENTITY(missionProp, TRUE, TRUE);
            OBJECT::DELETE_OBJECT(&missionProp);
        }
        missionProp = 0;
        subTargetsDone = 0;
    }

    inline Ped SpawnAgent(const char* modelName, float x, float y, float z, float h, const char* wep) {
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
        int cBit = (1 << AutoShopMod::CONTRACT_AGENCY_DEAL);
        if (stageType == 1) {
            AutoShopMod::prep1DoneMask |= cBit;
            AutoShopMod::AddCash(playerPed, 10000);
            AutoShopMod::totalEarnings += 10000;
            AutoShopMod::Notify("~g~Hoan thanh Agency Prep 1: Pha tram bien ap (+$10,000)!");
        } else if (stageType == 2) {
            AutoShopMod::prep2DoneMask |= cBit;
            AutoShopMod::AddCash(playerPed, 10000);
            AutoShopMod::totalEarnings += 10000;
            AutoShopMod::Notify("~g~Hoan thanh Agency Prep 2: The tu & Du lieu IAA (+$10,000)!");
        } else if (stageType == 3) {
            AutoShopMod::completedContractsMask |= cBit;
            AutoShopMod::prep1DoneMask &= ~cBit;
            AutoShopMod::prep2DoneMask &= ~cBit;
            int pay = AutoShopMod::GetContractFinalePay(AutoShopMod::CONTRACT_AGENCY_DEAL);
            AutoShopMod::AddCash(playerPed, pay);
            AutoShopMod::totalEarnings += pay;
            AutoShopMod::Notify("~g~PHI VU THE AGENCY DEAL THANH CONG (+$182,000)!");
        }
        AutoShopMod::isMissionRunning = false;
        AutoShopMod::activeContract = AutoShopMod::CONTRACT_NONE;
        AutoShopMod::activeStageType = 0;
        AutoShopMod::missionSubStage = 0.0f;
        AutoShopMod::SaveProgress();
        if (AutoShopMod::ownedShopIndex >= 0) AutoShopMod::EnterAutoShop(AutoShopMod::ownedShopIndex);
    }

    // PREP 1: Dat bom pha tram bien ap LSDWP cap dien cho tru so IAA
    inline void TickPrep1(Ped playerPed, Vector3 pos) {
        float& st = AutoShopMod::missionSubStage;
        if (st == 0.0f) {
            SetObjBlip(718.5f, 136.2f, 80.7f);
            st = 1.0f;
        } else if (st == 1.0f) {
            AutoShopMod::Subtitle("Den ~y~Tram bien ap LSDWP~w~ (718, 136) gan chat no.", 2500);
            if (GAMEPLAY::GET_DISTANCE_BETWEEN_COORDS(pos.x, pos.y, pos.z, 718.5f, 136.2f, 80.7f, TRUE) < 75.0f && enemies.empty()) {
                SpawnAgent("s_m_m_security_01", 722.0f, 140.0f, 80.7f, 120.0f, "WEAPON_PISTOL");
                SpawnAgent("s_m_m_security_01", 714.0f, 132.0f, 80.7f, 240.0f, "WEAPON_SMG");
                SpawnAgent("s_m_m_highsec_01", 725.0f, 128.0f, 80.7f, 45.0f, "WEAPON_CARBINERIFLE");
                st = 2.0f;
            }
        } else if (st == 2.0f) {
            AutoShopMod::Subtitle("Gan ~g~chat no C4~w~ vao may bien ap trung tam (718, 136).", 2500);
            GRAPHICS::DRAW_MARKER(1, 718.5f, 136.2f, 79.75f, 0,0,0, 0,0,0, 1.5f,1.5f,1.0f, 0,255,100,180, FALSE,FALSE,2,FALSE,NULL,NULL,FALSE);
            if (GAMEPLAY::GET_DISTANCE_BETWEEN_COORDS(pos.x, pos.y, pos.z, 718.5f, 136.2f, 80.7f, TRUE) < 2.2f) {
                AutoShopMod::ShowHelp("Bam ~INPUT_CONTEXT~ de dat chat no C4");
                if (CONTROLS::IS_CONTROL_JUST_PRESSED(0, 51)) {
                    AI::TASK_START_SCENARIO_IN_PLACE(playerPed, (char*)"CODE_HUMAN_MEDIC_TEND_TO_DEAD", 0, TRUE);
                    scriptWait(2500);
                    AI::CLEAR_PED_TASKS_IMMEDIATELY(playerPed);
                    PLAYER::SET_PLAYER_WANTED_LEVEL(PLAYER::PLAYER_ID(), 3, FALSE);
                    PLAYER::SET_PLAYER_WANTED_LEVEL_NOW(PLAYER::PLAYER_ID(), FALSE);
                    AutoShopMod::Notify("~y~Da dat chat no! Chay ra xa (> 80m) de kich no!");
                    st = 3.0f;
                }
            }
        } else if (st == 3.0f) {
            AutoShopMod::Subtitle("Roi khoi tram bien ap (> 80m) va cat duoi ~r~canh sat~w~.", 2500);
            if (GAMEPLAY::GET_DISTANCE_BETWEEN_COORDS(pos.x, pos.y, pos.z, 718.5f, 136.2f, 80.7f, TRUE) > 80.0f && subTargetsDone == 0) {
                FIRE::ADD_EXPLOSION(718.5f, 136.2f, 80.7f, 2, 10.0f, TRUE, FALSE, 1.0f);
                subTargetsDone = 1;
                AutoShopMod::Notify("~g~Tram bien ap da no tung! Cat duoi canh sat de hoan tat!");
            }
            if (subTargetsDone == 1 && PLAYER::GET_PLAYER_WANTED_LEVEL(PLAYER::PLAYER_ID()) == 0) {
                CompleteStage(playerPed, 1);
            }
        }
    }

    // PREP 2: Lay do cai trang & Dot nhap khu an ninh lay the tu IAA
    inline void TickPrep2(Ped playerPed, Vector3 pos) {
        float& st = AutoShopMod::missionSubStage;
        if (st == 0.0f) {
            SetObjBlip(559.4f, -1958.6f, 24.6f);
            st = 1.0f;
        } else if (st == 1.0f) {
            AutoShopMod::Subtitle("Den ~y~La Mesa~w~ (559, -1958) lay tui do cai trang & the quyen truy cap.", 2500);
            if (GAMEPLAY::GET_DISTANCE_BETWEEN_COORDS(pos.x, pos.y, pos.z, 559.4f, -1958.6f, 24.6f, TRUE) < 65.0f && enemies.empty()) {
                SpawnAgent("s_m_y_blackops_01", 562.0f, -1955.0f, 24.6f, 180.0f, "WEAPON_SMG");
                SpawnAgent("s_m_y_blackops_02", 556.0f, -1962.0f, 24.6f, 0.0f, "WEAPON_CARBINERIFLE");
            }
            GRAPHICS::DRAW_MARKER(1, 559.4f, -1958.6f, 23.65f, 0,0,0, 0,0,0, 1.5f,1.5f,1.0f, 0,150,255,180, FALSE,FALSE,2,FALSE,NULL,NULL,FALSE);
            if (GAMEPLAY::GET_DISTANCE_BETWEEN_COORDS(pos.x, pos.y, pos.z, 559.4f, -1958.6f, 24.6f, TRUE) < 2.2f) {
                AutoShopMod::ShowHelp("Bam ~INPUT_CONTEXT~ de nhat tui the tu & thiet bi IAA");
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
                AutoShopMod::Subtitle("Mang the tu IAA ve ~y~Auto Shop~w~.", 2500);
                const AutoShopMod::AutoShopLocation& shop = AutoShopMod::kAutoShops[AutoShopMod::ownedShopIndex];
                if (GAMEPLAY::GET_DISTANCE_BETWEEN_COORDS(pos.x, pos.y, pos.z, shop.doorEnter.x, shop.doorEnter.y, shop.doorEnter.z, TRUE) < 5.0f) {
                    CompleteStage(playerPed, 2);
                }
            }
        }
    }

    // FINALE: Dot nhap tru so ngam IAA cuop cong thuc bi mat ($182,000)
    inline void TickFinale(Ped playerPed, Vector3 pos) {
        float& st = AutoShopMod::missionSubStage;
        if (st == 0.0f) {
            SetObjBlip(118.4f, -601.5f, 206.0f);
            st = 1.0f;
        } else if (st == 1.0f) {
            AutoShopMod::Subtitle("Den toa nha ~y~Tru so IAA~w~ (118.4, -601.5) quet the vao khu ngam.", 2500);
            if (GAMEPLAY::GET_DISTANCE_BETWEEN_COORDS(pos.x, pos.y, pos.z, 118.4f, -601.5f, 206.0f, TRUE) < 25.0f) {
                GRAPHICS::DRAW_MARKER(1, 118.4f, -601.5f, 205.05f, 0,0,0, 0,0,0, 1.5f,1.5f,1.0f, 255,200,0,180, FALSE,FALSE,2,FALSE,NULL,NULL,FALSE);
            }
            if (GAMEPLAY::GET_DISTANCE_BETWEEN_COORDS(pos.x, pos.y, pos.z, 118.4f, -601.5f, 206.0f, TRUE) < 2.2f) {
                AutoShopMod::ShowHelp("Bam ~INPUT_CONTEXT~ de quet the tu vao tru so ngam IAA");
                if (CONTROLS::IS_CONTROL_JUST_PRESSED(0, 51)) {
                    AutoShopCutscenes::StartCutscene(AutoShopCutscenes::CS_IAA_CUTSCENE);
                    CAM::DO_SCREEN_FADE_OUT(500); scriptWait(500);
                    ENTITY::SET_ENTITY_COORDS(playerPed, 2057.5f, 2961.3f, -67.3f, FALSE, FALSE, FALSE, TRUE);
                    SpawnAgent("s_m_m_ciasec_01", 2062.0f, 2968.0f, -67.3f, 180.0f, "WEAPON_CARBINERIFLE");
                    SpawnAgent("s_m_m_ciasec_01", 2052.0f, 2972.0f, -67.3f, 220.0f, "WEAPON_SMG");
                    SpawnAgent("s_m_y_blackops_01", 2066.5f, 2980.0f, -67.3f, 90.0f, "WEAPON_ASSAULTSHOTGUN");
                    SpawnAgent("s_m_y_blackops_02", 2050.0f, 2985.0f, -67.3f, 270.0f, "WEAPON_CARBINERIFLE");
                    CAM::DO_SCREEN_FADE_IN(500);
                    SetObjBlip(2061.2f, 2991.5f, -67.3f, 1, 2, false);
                    st = 2.0f;
                }
            }
        } else if (st == 2.0f) {
            AutoShopMod::Subtitle("Chien dau vuot qua dac vu IAA va lay ~g~tai lieu mat~w~ (2061, 2991).", 2500);
            GRAPHICS::DRAW_MARKER(1, 2061.2f, 2991.5f, -68.25f, 0,0,0, 0,0,0, 1.2f,1.2f,0.8f, 0,255,100,180, FALSE,FALSE,2,FALSE,NULL,NULL,FALSE);
            if (GAMEPLAY::GET_DISTANCE_BETWEEN_COORDS(pos.x, pos.y, pos.z, 2061.2f, 2991.5f, -67.3f, TRUE) < 2.0f) {
                AutoShopMod::ShowHelp("Bam ~INPUT_CONTEXT~ de tai du lieu mat IAA");
                if (CONTROLS::IS_CONTROL_JUST_PRESSED(0, 51)) {
                    AI::TASK_START_SCENARIO_IN_PLACE(playerPed, (char*)"WORLD_HUMAN_STAND_MOBILE", 0, TRUE);
                    scriptWait(3000);
                    AI::CLEAR_PED_TASKS_IMMEDIATELY(playerPed);
                    PED::SET_PED_COMPONENT_VARIATION(playerPed, 9, 6, 0, 2);
                    SetObjBlip(2057.5f, 2961.3f, -67.3f, 1, 5, false);
                    AutoShopMod::Notify("~g~Da lay duoc tai lieu mat IAA! Chay ra cua thoat!");
                    st = 3.0f;
                }
            }
        } else if (st == 3.0f) {
            AutoShopMod::Subtitle("Thoat khoi ~y~tru so ngam IAA~w~ (2057.5, 2961.3).", 2500);
            if (GAMEPLAY::GET_DISTANCE_BETWEEN_COORDS(pos.x, pos.y, pos.z, 2057.5f, 2961.3f, -67.3f, TRUE) < 2.2f) {
                AutoShopMod::ShowHelp("Bam ~INPUT_CONTEXT~ de thoat ra ngoai toa nha");
                if (CONTROLS::IS_CONTROL_JUST_PRESSED(0, 51)) {
                    CAM::DO_SCREEN_FADE_OUT(500); scriptWait(500);
                    Cleanup();
                    ENTITY::SET_ENTITY_COORDS(playerPed, 118.4f, -601.5f, 206.0f, FALSE, FALSE, FALSE, TRUE);
                    CAM::DO_SCREEN_FADE_IN(500);
                    PLAYER::SET_PLAYER_WANTED_LEVEL(PLAYER::PLAYER_ID(), 4, FALSE);
                    PLAYER::SET_PLAYER_WANTED_LEVEL_NOW(PLAYER::PLAYER_ID(), FALSE);
                    SetObjBlip(-1805.0f, 448.2f, 128.5f);
                    st = 4.0f;
                }
            }
        } else if (st == 4.0f) {
            if (PLAYER::GET_PLAYER_WANTED_LEVEL(PLAYER::PLAYER_ID()) > 0) {
                AutoShopMod::Subtitle("Cat duoi ~r~4 sao dac vu & canh sat~w~!", 2500);
            } else {
                AutoShopMod::Subtitle("Giao tai lieu mat cho khach tai ~y~Vinewood Hills~w~ (-1805, 448).", 2500);
                if (GAMEPLAY::GET_DISTANCE_BETWEEN_COORDS(pos.x, pos.y, pos.z, -1805.0f, 448.2f, 128.5f, TRUE) < 5.0f) {
                    AutoShopCutscenes::StartCutscene(AutoShopCutscenes::CS_END_BAG);
                    PED::SET_PED_COMPONENT_VARIATION(playerPed, 9, 0, 0, 0);
                    CompleteStage(playerPed, 3);
                }
            }
        }
    }

    inline void Tick() {
        if (!AutoShopMod::isMissionRunning || AutoShopMod::activeContract != AutoShopMod::CONTRACT_AGENCY_DEAL) return;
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
