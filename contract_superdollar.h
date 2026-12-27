#pragma once
#include "inc/natives.h"
#include "inc/types.h"
#include "inc/enums.h"
#include "inc/main.h"
#include "autoshop_base.h"
#include "autoshop_cutscenes.h"
#include <vector>
#include <cstdio>

namespace ContractSuperdollar {
    static Blip objBlip = 0;
    static Ped hackerPed = 0;
    static Vehicle mocCab = 0;
    static Vehicle mocTrailer = 0;
    static Object missionProp = 0;
    static std::vector<Ped> enemies;
    static float mocDamage = 0.0f;
    static int platesCollected = 0;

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
        if (hackerPed != 0 && ENTITY::DOES_ENTITY_EXIST(hackerPed)) {
            ENTITY::SET_ENTITY_AS_MISSION_ENTITY(hackerPed, TRUE, TRUE);
            PED::DELETE_PED(&hackerPed);
        }
        hackerPed = 0;
        Vehicle* vs[2] = { &mocCab, &mocTrailer };
        for (int i = 0; i < 2; i++) {
            if (*vs[i] != 0 && ENTITY::DOES_ENTITY_EXIST(*vs[i])) {
                ENTITY::SET_ENTITY_AS_MISSION_ENTITY(*vs[i], TRUE, TRUE);
                VEHICLE::DELETE_VEHICLE(vs[i]);
            }
            *vs[i] = 0;
        }
        if (missionProp != 0 && ENTITY::DOES_ENTITY_EXIST(missionProp)) {
            ENTITY::SET_ENTITY_AS_MISSION_ENTITY(missionProp, TRUE, TRUE);
            OBJECT::DELETE_OBJECT(&missionProp);
        }
        missionProp = 0;
        mocDamage = 0.0f;
        platesCollected = 0;
    }

    inline Ped SpawnGuard(const char* modelName, float x, float y, float z, float h, const char* wep) {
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
        int cBit = (1 << AutoShopMod::CONTRACT_SUPERDOLLAR);
        if (stageType == 1) {
            AutoShopMod::prep1DoneMask |= cBit;
            AutoShopMod::AddCash(playerPed, 10000);
            AutoShopMod::totalEarnings += 10000;
            AutoShopMod::Notify("~g~Hoan thanh Superdollar Prep 1: Gan thiet bi theo doi (+$10,000)!");
        } else if (stageType == 2) {
            AutoShopMod::prep2DoneMask |= cBit;
            AutoShopMod::AddCash(playerPed, 10000);
            AutoShopMod::totalEarnings += 10000;
            AutoShopMod::Notify("~g~Hoan thanh Superdollar Prep 2: USB Virus (+$10,000)!");
        } else if (stageType == 3) {
            AutoShopMod::completedContractsMask |= cBit;
            AutoShopMod::prep1DoneMask &= ~cBit;
            AutoShopMod::prep2DoneMask &= ~cBit;
            int pay = AutoShopMod::GetContractFinalePay(AutoShopMod::CONTRACT_SUPERDOLLAR);
            AutoShopMod::AddCash(playerPed, pay);
            AutoShopMod::totalEarnings += pay;
            AutoShopMod::Notify("~g~PHI VU THE SUPERDOLLAR DEAL THANH CONG (+$185,000)!");
        }
        AutoShopMod::isMissionRunning = false;
        AutoShopMod::activeContract = AutoShopMod::CONTRACT_NONE;
        AutoShopMod::activeStageType = 0;
        AutoShopMod::missionSubStage = 0.0f;
        AutoShopMod::SaveProgress();
        if (AutoShopMod::ownedShopIndex >= 0) AutoShopMod::EnterAutoShop(AutoShopMod::ownedShopIndex);
    }

    // PREP 1: Dot nhap Fort Zancudo gan thiet bi theo doi len xe chi huy MOC
    inline void TickPrep1(Ped playerPed, Vector3 pos) {
        float& st = AutoShopMod::missionSubStage;
        if (st == 0.0f) {
            SetObjBlip(-2140.5f, 3255.2f, 32.8f);
            st = 1.0f;
        } else if (st == 1.0f) {
            AutoShopMod::Subtitle("Dot nhap nha chua may bay ~y~Fort Zancudo~w~ (-2140, 3255) tim xe MOC.", 2500);
            if (GAMEPLAY::GET_DISTANCE_BETWEEN_COORDS(pos.x, pos.y, pos.z, -2140.5f, 3255.2f, 32.8f, TRUE) < 110.0f && mocTrailer == 0) {
                Hash hTr = GAMEPLAY::GET_HASH_KEY((char*)"trailerlarge");
                STREAMING::REQUEST_MODEL(hTr);
                int t = 0; while (!STREAMING::HAS_MODEL_LOADED(hTr) && t < 30) { scriptWait(10); t++; }
                if (STREAMING::HAS_MODEL_LOADED(hTr)) {
                    mocTrailer = VEHICLE::CREATE_VEHICLE(hTr, -2140.5f, 3255.2f, 32.8f, 150.0f, TRUE, TRUE);
                    STREAMING::SET_MODEL_AS_NO_LONGER_NEEDED(hTr);
                }
                SpawnGuard("s_m_y_marine_01", -2135.0f, 3250.0f, 32.8f, 90.0f, "WEAPON_CARBINERIFLE");
                SpawnGuard("s_m_y_marine_03", -2146.0f, 3260.0f, 32.8f, 270.0f, "WEAPON_CARBINERIFLE");
                PLAYER::SET_PLAYER_WANTED_LEVEL(PLAYER::PLAYER_ID(), 4, FALSE);
                PLAYER::SET_PLAYER_WANTED_LEVEL_NOW(PLAYER::PLAYER_ID(), FALSE);
                st = 2.0f;
            }
        } else if (st == 2.0f) {
            AutoShopMod::Subtitle("Lai gan duoi xe ~b~MOC~w~ gan thiet bi theo doi.", 2500);
            if (GAMEPLAY::GET_DISTANCE_BETWEEN_COORDS(pos.x, pos.y, pos.z, -2140.5f, 3255.2f, 32.8f, TRUE) < 5.0f) {
                AutoShopMod::ShowHelp("Bam ~INPUT_CONTEXT~ de gan thiet bi theo doi");
                if (CONTROLS::IS_CONTROL_JUST_PRESSED(0, 51)) {
                    AI::TASK_START_SCENARIO_IN_PLACE(playerPed, (char*)"WORLD_HUMAN_WELDING", 0, TRUE);
                    scriptWait(2500);
                    AI::CLEAR_PED_TASKS_IMMEDIATELY(playerPed);
                    AutoShopMod::Notify("~g~Da gan thiet bi theo doi! Hay thoat khoi can cu quan su!");
                    if (objBlip != 0) UI::REMOVE_BLIP(&objBlip);
                    st = 3.0f;
                }
            }
        } else if (st == 3.0f) {
            AutoShopMod::Subtitle("Thoat khoi Fort Zancudo va cat duoi ~r~4 sao truy na~w~.", 2500);
            if (PLAYER::GET_PLAYER_WANTED_LEVEL(PLAYER::PLAYER_ID()) == 0) {
                CompleteStage(playerPed, 1);
            }
        }
    }

    // PREP 2: Ha guc Hacker lay USB Virus
    inline void TickPrep2(Ped playerPed, Vector3 pos) {
        float& st = AutoShopMod::missionSubStage;
        if (st == 0.0f) {
            SetObjBlip(-1192.5f, -892.4f, 13.9f);
            st = 1.0f;
        } else if (st == 1.0f) {
            AutoShopMod::Subtitle("Den ~y~Burger Shot Vespucci~w~ (-1192, -892) tim ten Hacker.", 2500);
            if (GAMEPLAY::GET_DISTANCE_BETWEEN_COORDS(pos.x, pos.y, pos.z, -1192.5f, -892.4f, 13.9f, TRUE) < 70.0f && hackerPed == 0) {
                Hash hHack = GAMEPLAY::GET_HASH_KEY((char*)"ig_lestercrest");
                STREAMING::REQUEST_MODEL(hHack);
                int t = 0; while (!STREAMING::HAS_MODEL_LOADED(hHack) && t < 25) { scriptWait(10); t++; }
                if (STREAMING::HAS_MODEL_LOADED(hHack)) {
                    hackerPed = PED::CREATE_PED(4, hHack, -1192.5f, -892.4f, 13.9f, 30.0f, FALSE, TRUE);
                    AI::TASK_WANDER_STANDARD(hackerPed, 10.0f, 10);
                    STREAMING::SET_MODEL_AS_NO_LONGER_NEEDED(hHack);
                }
                SpawnGuard("g_m_y_mexgoon_01", -1188.0f, -895.0f, 13.9f, 90.0f, "WEAPON_MICROSMG");
                SpawnGuard("g_m_y_mexgoon_02", -1196.0f, -888.0f, 13.9f, 180.0f, "WEAPON_PISTOL");
                if (objBlip != 0) UI::REMOVE_BLIP(&objBlip);
                objBlip = UI::ADD_BLIP_FOR_ENTITY(hackerPed);
                UI::SET_BLIP_COLOUR(objBlip, 1);
                st = 2.0f;
            }
        } else if (st == 2.0f) {
            AutoShopMod::Subtitle("Ha guc ~r~ten Hacker~w~ de lay USB Virus.", 2500);
            if (hackerPed != 0 && ENTITY::IS_ENTITY_DEAD(hackerPed)) {
                st = 3.0f;
            }
        } else if (st == 3.0f) {
            AutoShopMod::Subtitle("Luc xac Hacker lay ~g~USB Virus~w~.", 2500);
            Vector3 hPos = ENTITY::GET_ENTITY_COORDS(hackerPed, TRUE);
            if (GAMEPLAY::GET_DISTANCE_BETWEEN_COORDS(pos.x, pos.y, pos.z, hPos.x, hPos.y, hPos.z, TRUE) < 1.8f) {
                AutoShopMod::ShowHelp("Bam ~INPUT_CONTEXT~ de lay USB Virus");
                if (CONTROLS::IS_CONTROL_JUST_PRESSED(0, 51)) {
                    PLAYER::SET_PLAYER_WANTED_LEVEL(PLAYER::PLAYER_ID(), 3, FALSE);
                    PLAYER::SET_PLAYER_WANTED_LEVEL_NOW(PLAYER::PLAYER_ID(), FALSE);
                    const AutoShopMod::AutoShopLocation& shop = AutoShopMod::kAutoShops[AutoShopMod::ownedShopIndex];
                    SetObjBlip(shop.doorEnter.x, shop.doorEnter.y, shop.doorEnter.z);
                    st = 4.0f;
                }
            }
        } else if (st == 4.0f) {
            if (PLAYER::GET_PLAYER_WANTED_LEVEL(PLAYER::PLAYER_ID()) > 0) {
                AutoShopMod::Subtitle("Cat duoi ~r~canh sat~w~!", 2500);
            } else {
                AutoShopMod::Subtitle("Giao USB Virus ve ~y~Auto Shop~w~.", 2500);
                const AutoShopMod::AutoShopLocation& shop = AutoShopMod::kAutoShops[AutoShopMod::ownedShopIndex];
                if (GAMEPLAY::GET_DISTANCE_BETWEEN_COORDS(pos.x, pos.y, pos.z, shop.doorEnter.x, shop.doorEnter.y, shop.doorEnter.z, TRUE) < 5.0f) {
                    CompleteStage(playerPed, 2);
                }
            }
        }
    }

    // FINALE: Chan cuop doan xe chi huy MOC tren cao toc ($185,000)
    inline void TickFinale(Ped playerPed, Vector3 pos) {
        float& st = AutoShopMod::missionSubStage;
        if (st == 0.0f) {
            SetObjBlip(-2540.0f, 2310.0f, 33.2f);
            st = 1.0f;
        } else if (st == 1.0f) {
            AutoShopMod::Subtitle("Di toi ~y~cao toc Great Ocean~w~ (-2540, 2310) chan doan xe MOC.", 2500);
            if (GAMEPLAY::GET_DISTANCE_BETWEEN_COORDS(pos.x, pos.y, pos.z, -2540.0f, 2310.0f, 33.2f, TRUE) < 250.0f && mocCab == 0) {
                Hash hCab = GAMEPLAY::GET_HASH_KEY((char*)"hauler2");
                Hash hTr = GAMEPLAY::GET_HASH_KEY((char*)"trailerlarge");
                Hash hDrv = GAMEPLAY::GET_HASH_KEY((char*)"s_m_y_blackops_01");
                STREAMING::REQUEST_MODEL(hCab);
                STREAMING::REQUEST_MODEL(hTr);
                STREAMING::REQUEST_MODEL(hDrv);
                int t = 0; while ((!STREAMING::HAS_MODEL_LOADED(hCab) || !STREAMING::HAS_MODEL_LOADED(hTr) || !STREAMING::HAS_MODEL_LOADED(hDrv)) && t < 35) { scriptWait(10); t++; }
                if (STREAMING::HAS_MODEL_LOADED(hCab) && STREAMING::HAS_MODEL_LOADED(hTr)) {
                    mocCab = VEHICLE::CREATE_VEHICLE(hCab, -2540.0f, 2310.0f, 33.2f, 210.0f, TRUE, TRUE);
                    mocTrailer = VEHICLE::CREATE_VEHICLE(hTr, -2534.0f, 2320.0f, 33.2f, 210.0f, TRUE, TRUE);
                    VEHICLE::ATTACH_VEHICLE_TO_TRAILER(mocCab, mocTrailer, 1.0f);
                    hackerPed = PED::CREATE_PED_INSIDE_VEHICLE(mocCab, 4, hDrv, -1, TRUE, TRUE);
                    AI::TASK_VEHICLE_DRIVE_WANDER(hackerPed, mocCab, 28.0f, 786603);
                    STREAMING::SET_MODEL_AS_NO_LONGER_NEEDED(hCab);
                    STREAMING::SET_MODEL_AS_NO_LONGER_NEEDED(hTr);
                    STREAMING::SET_MODEL_AS_NO_LONGER_NEEDED(hDrv);
                }
                if (objBlip != 0) UI::REMOVE_BLIP(&objBlip);
                objBlip = UI::ADD_BLIP_FOR_ENTITY(mocTrailer);
                UI::SET_BLIP_COLOUR(objBlip, 1);
                mocDamage = 0.0f;
                st = 2.0f;
            }
        } else if (st == 2.0f) {
            if (mocTrailer != 0 && ENTITY::DOES_ENTITY_EXIST(mocTrailer)) {
                Vector3 tPos = ENTITY::GET_ENTITY_COORDS(mocTrailer, TRUE);
                if (GAMEPLAY::GET_DISTANCE_BETWEEN_COORDS(pos.x, pos.y, pos.z, tPos.x, tPos.y, tPos.z, TRUE) < 35.0f && PED::IS_PED_SHOOTING(playerPed)) {
                    mocDamage += 4.5f;
                }
                char sub[96];
                std::snprintf(sub, sizeof(sub), "Ban chan xe chi huy ~r~MOC~w~ (Sat thuong: %.0f / 800)", mocDamage);
                AutoShopMod::Subtitle(sub, 1000);

                if (mocDamage >= 800.0f || (hackerPed != 0 && ENTITY::IS_ENTITY_DEAD(hackerPed))) {
                    VEHICLE::SET_VEHICLE_FORWARD_SPEED(mocCab, 0.0f);
                    ENTITY::FREEZE_ENTITY_POSITION(mocCab, TRUE);
                    ENTITY::FREEZE_ENTITY_POSITION(mocTrailer, TRUE);
                    SpawnGuard("s_m_y_blackops_01", tPos.x + 4.0f, tPos.y, tPos.z, 0.0f, "WEAPON_CARBINERIFLE");
                    SpawnGuard("s_m_y_blackops_02", tPos.x - 4.0f, tPos.y, tPos.z, 180.0f, "WEAPON_ASSAULTSHOTGUN");
                    st = 3.0f;
                }
            }
        } else if (st == 3.0f) {
            AutoShopMod::Subtitle("Lai gan duoi xe ~b~MOC~w~ dot nhap lay 4 khuon in tien gia.", 2500);
            Vector3 tPos = ENTITY::GET_ENTITY_COORDS(mocTrailer, TRUE);
            if (GAMEPLAY::GET_DISTANCE_BETWEEN_COORDS(pos.x, pos.y, pos.z, tPos.x, tPos.y, tPos.z, TRUE) < 8.5f) {
                AutoShopMod::ShowHelp("Bam ~INPUT_CONTEXT~ de pha cua khoang sau MOC & lay 4 khuon tien");
                if (CONTROLS::IS_CONTROL_JUST_PRESSED(0, 51)) {
                    AI::TASK_START_SCENARIO_IN_PLACE(playerPed, (char*)"WORLD_HUMAN_WELDING", 0, TRUE);
                    scriptWait(4000);
                    AI::CLEAR_PED_TASKS_IMMEDIATELY(playerPed);
                    PED::SET_PED_COMPONENT_VARIATION(playerPed, 9, 6, 0, 2);
                    PLAYER::SET_PLAYER_WANTED_LEVEL(PLAYER::PLAYER_ID(), 4, FALSE);
                    PLAYER::SET_PLAYER_WANTED_LEVEL_NOW(PLAYER::PLAYER_ID(), FALSE);
                    SetObjBlip(-667.1f, -625.5f, 25.1f);
                    AutoShopMod::Notify("~g~Da lay du 4 khuon in tien gia! Cat duoi 4 sao & giao hang!");
                    st = 4.0f;
                }
            }
        } else if (st == 4.0f) {
            if (PLAYER::GET_PLAYER_WANTED_LEVEL(PLAYER::PLAYER_ID()) > 0) {
                AutoShopMod::Subtitle("Cat duoi ~r~4 sao canh sat & Merryweather~w~!", 2500);
            } else {
                AutoShopMod::Subtitle("Giao 4 khuon in tien cho khach tai ~y~Little Seoul~w~ (-667, -625).", 2500);
                if (GAMEPLAY::GET_DISTANCE_BETWEEN_COORDS(pos.x, pos.y, pos.z, -667.1f, -625.5f, 25.1f, TRUE) < 5.0f) {
                    AutoShopCutscenes::StartCutscene(AutoShopCutscenes::CS_END_BAG);
                    PED::SET_PED_COMPONENT_VARIATION(playerPed, 9, 0, 0, 0);
                    CompleteStage(playerPed, 3);
                }
            }
        }
    }

    inline void Tick() {
        if (!AutoShopMod::isMissionRunning || AutoShopMod::activeContract != AutoShopMod::CONTRACT_SUPERDOLLAR) return;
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
