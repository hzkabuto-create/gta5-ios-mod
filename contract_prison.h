#pragma once
#include "inc/natives.h"
#include "inc/types.h"
#include "inc/enums.h"
#include "inc/main.h"
#include "autoshop_base.h"
#include "autoshop_cutscenes.h"
#include <vector>
#include <cstdio>

namespace ContractPrison {
    static Blip objBlip = 0;
    static Ped lilDee = 0;
    static Vehicle remusCar = 0;
    static Vehicle truckCab = 0;
    static Vehicle rampTrailer = 0;
    static Vehicle prisonBus = 0;
    static std::vector<Ped> targets;
    static std::vector<Ped> enemies;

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

        for (size_t i = 0; i < targets.size(); i++) {
            if (targets[i] != 0 && ENTITY::DOES_ENTITY_EXIST(targets[i])) {
                ENTITY::SET_ENTITY_AS_MISSION_ENTITY(targets[i], TRUE, TRUE);
                PED::DELETE_PED(&targets[i]);
            }
        }
        targets.clear();

        for (size_t i = 0; i < enemies.size(); i++) {
            if (enemies[i] != 0 && ENTITY::DOES_ENTITY_EXIST(enemies[i])) {
                ENTITY::SET_ENTITY_AS_MISSION_ENTITY(enemies[i], TRUE, TRUE);
                PED::DELETE_PED(&enemies[i]);
            }
        }
        enemies.clear();

        if (lilDee != 0 && ENTITY::DOES_ENTITY_EXIST(lilDee)) {
            ENTITY::SET_ENTITY_AS_MISSION_ENTITY(lilDee, TRUE, TRUE);
            PED::DELETE_PED(&lilDee);
        }
        lilDee = 0;

        Vehicle* vs[4] = { &remusCar, &truckCab, &rampTrailer, &prisonBus };
        for (int i = 0; i < 4; i++) {
            if (*vs[i] != 0 && ENTITY::DOES_ENTITY_EXIST(*vs[i])) {
                ENTITY::SET_ENTITY_AS_MISSION_ENTITY(*vs[i], TRUE, TRUE);
                VEHICLE::DELETE_VEHICLE(vs[i]);
            }
            *vs[i] = 0;
        }
    }

    inline Ped SpawnPedArmed(const char* modelName, float x, float y, float z, float h, const char* wep, bool isTarget = false) {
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
                if (isTarget) {
                    Blip b = UI::ADD_BLIP_FOR_ENTITY(p);
                    UI::SET_BLIP_COLOUR(b, 1);
                    targets.push_back(p);
                } else {
                    enemies.push_back(p);
                }
            }
            STREAMING::SET_MODEL_AS_NO_LONGER_NEEDED(m);
        }
        return p;
    }

    inline void CompleteStage(Ped playerPed, int stageType) {
        Cleanup();
        int cBit = (1 << AutoShopMod::CONTRACT_PRISON_CONTRACT);
        if (stageType == 1) {
            AutoShopMod::prep1DoneMask |= cBit;
            AutoShopMod::AddCash(playerPed, 10000);
            AutoShopMod::totalEarnings += 10000;
            AutoShopMod::Notify("~g~Hoan thanh Prison Prep 1: Dua Lil' Dee vao tu & cat xe Remus (+$10,000)!");
        } else if (stageType == 2) {
            AutoShopMod::prep2DoneMask |= cBit;
            AutoShopMod::AddCash(playerPed, 10000);
            AutoShopMod::totalEarnings += 10000;
            AutoShopMod::Notify("~g~Hoan thanh Prison Prep 2: Ro-mooc cau nhay (+$10,000)!");
        } else if (stageType == 3) {
            AutoShopMod::completedContractsMask |= cBit;
            AutoShopMod::prep1DoneMask &= ~cBit;
            AutoShopMod::prep2DoneMask &= ~cBit;
            int pay = AutoShopMod::GetContractFinalePay(AutoShopMod::CONTRACT_PRISON_CONTRACT);
            AutoShopMod::AddCash(playerPed, pay);
            AutoShopMod::totalEarnings += pay;
            AutoShopMod::Notify("~g~PHI VU VUOT NGUC BOLINGBROKE THANH CONG (+$175,000)!");
        }
        AutoShopMod::isMissionRunning = false;
        AutoShopMod::activeContract = AutoShopMod::CONTRACT_NONE;
        AutoShopMod::activeStageType = 0;
        AutoShopMod::missionSubStage = 0.0f;
        AutoShopMod::SaveProgress();
        if (AutoShopMod::ownedShopIndex >= 0) AutoShopMod::EnterAutoShop(AutoShopMod::ownedShopIndex);
    }

    // PREP 1: Gap Lil' Dee, dau sung Grove Street & dua Lil' Dee den don canh sat Mission Row
    inline void TickPrep1(Ped playerPed, Vector3 pos) {
        float& st = AutoShopMod::missionSubStage;
        if (st == 0.0f) {
            SetObjBlip(-459.6f, -58.2f, 44.5f);
            st = 1.0f;
        } else if (st == 1.0f) {
            AutoShopMod::Subtitle("Gap ~b~Lil' Dee~w~ tai Burton (-459.6, -58.2) lay xe Remus.", 2500);
            if (GAMEPLAY::GET_DISTANCE_BETWEEN_COORDS(pos.x, pos.y, pos.z, -459.6f, -58.2f, 44.5f, TRUE) < 80.0f && remusCar == 0) {
                Hash hRem = GAMEPLAY::GET_HASH_KEY((char*)"remus");
                Hash hDee = GAMEPLAY::GET_HASH_KEY((char*)"ig_ramp_gang");
                STREAMING::REQUEST_MODEL(hRem);
                STREAMING::REQUEST_MODEL(hDee);
                int t = 0; while ((!STREAMING::HAS_MODEL_LOADED(hRem) || !STREAMING::HAS_MODEL_LOADED(hDee)) && t < 30) { scriptWait(10); t++; }
                if (STREAMING::HAS_MODEL_LOADED(hRem) && STREAMING::HAS_MODEL_LOADED(hDee)) {
                    remusCar = VEHICLE::CREATE_VEHICLE(hRem, -459.6f, -58.2f, 44.5f, 180.0f, TRUE, TRUE);
                    VEHICLE::SET_VEHICLE_NUMBER_PLATE_TEXT(remusCar, (char*)"LI1DEE");
                    lilDee = PED::CREATE_PED(4, hDee, -457.5f, -58.2f, 44.5f, 90.0f, FALSE, TRUE);
                    ENTITY::SET_ENTITY_INVINCIBLE(lilDee, TRUE);
                    STREAMING::SET_MODEL_AS_NO_LONGER_NEEDED(hRem);
                    STREAMING::SET_MODEL_AS_NO_LONGER_NEEDED(hDee);
                }
                SetObjBlip(115.2f, -1935.4f, 20.6f);
                st = 2.0f;
            }
        } else if (st == 2.0f) {
            AutoShopMod::Subtitle("Len chiec ~b~Remus~w~ cho Lil' Dee toi Grove Street (115, -1935).", 2500);
            if (remusCar != 0 && PED::GET_VEHICLE_PED_IS_IN(playerPed, FALSE) == remusCar) {
                if (!PED::IS_PED_IN_VEHICLE(lilDee, remusCar, FALSE)) {
                    PED::SET_PED_INTO_VEHICLE(lilDee, remusCar, 0);
                }
                if (GAMEPLAY::GET_DISTANCE_BETWEEN_COORDS(pos.x, pos.y, pos.z, 115.2f, -1935.4f, 20.6f, TRUE) < 12.0f) {
                    SpawnPedArmed("g_m_y_ballasout_01", 122.0f, -1930.0f, 20.6f, 180.0f, "WEAPON_MICROSMG", false);
                    SpawnPedArmed("g_m_y_ballaeast_01", 108.0f, -1940.0f, 20.6f, 0.0f, "WEAPON_PISTOL", false);
                    SetObjBlip(425.5f, -979.5f, 30.7f);
                    st = 3.0f;
                }
            }
        } else if (st == 3.0f) {
            AutoShopMod::Subtitle("Cho Lil' Dee toi ~y~Don canh sat Mission Row~w~ (425.5, -979.5).", 2500);
            if (GAMEPLAY::GET_DISTANCE_BETWEEN_COORDS(pos.x, pos.y, pos.z, 425.5f, -979.5f, 30.7f, TRUE) < 10.0f) {
                AI::TASK_LEAVE_VEHICLE(lilDee, remusCar, 0);
                scriptWait(1500);
                PED::DELETE_PED(&lilDee);
                lilDee = 0;
                const AutoShopMod::AutoShopLocation& shop = AutoShopMod::kAutoShops[AutoShopMod::ownedShopIndex];
                SetObjBlip(shop.vehEnter.x, shop.vehEnter.y, shop.vehEnter.z);
                st = 4.0f;
            }
        } else if (st == 4.0f) {
            AutoShopMod::Subtitle("Lai chiec ~b~Remus~w~ ve cat tai Auto Shop.", 2500);
            const AutoShopMod::AutoShopLocation& shop = AutoShopMod::kAutoShops[AutoShopMod::ownedShopIndex];
            if (GAMEPLAY::GET_DISTANCE_BETWEEN_COORDS(pos.x, pos.y, pos.z, shop.vehEnter.x, shop.vehEnter.y, shop.vehEnter.z, TRUE) < 6.0f) {
                CompleteStage(playerPed, 1);
            }
        }
    }

    // PREP 2: Cuop ro-mooc cau nhay tai phim truong Richards Majestic
    inline void TickPrep2(Ped playerPed, Vector3 pos) {
        float& st = AutoShopMod::missionSubStage;
        if (st == 0.0f) {
            SetObjBlip(-1078.0f, -475.5f, 36.6f);
            st = 1.0f;
        } else if (st == 1.0f) {
            AutoShopMod::Subtitle("Den ~y~Phim truong Richards Majestic~w~ (-1078, -475) cuop ro-mooc cau nhay.", 2500);
            if (GAMEPLAY::GET_DISTANCE_BETWEEN_COORDS(pos.x, pos.y, pos.z, -1078.0f, -475.5f, 36.6f, TRUE) < 85.0f && truckCab == 0) {
                Hash hTrk = GAMEPLAY::GET_HASH_KEY((char*)"packer");
                Hash hRmp = GAMEPLAY::GET_HASH_KEY((char*)"trflat");
                STREAMING::REQUEST_MODEL(hTrk);
                STREAMING::REQUEST_MODEL(hRmp);
                int t = 0; while ((!STREAMING::HAS_MODEL_LOADED(hTrk) || !STREAMING::HAS_MODEL_LOADED(hRmp)) && t < 30) { scriptWait(10); t++; }
                if (STREAMING::HAS_MODEL_LOADED(hTrk) && STREAMING::HAS_MODEL_LOADED(hRmp)) {
                    truckCab = VEHICLE::CREATE_VEHICLE(hTrk, -1078.0f, -475.5f, 36.6f, 210.0f, TRUE, TRUE);
                    rampTrailer = VEHICLE::CREATE_VEHICLE(hRmp, -1072.0f, -465.0f, 36.6f, 210.0f, TRUE, TRUE);
                    VEHICLE::ATTACH_VEHICLE_TO_TRAILER(truckCab, rampTrailer, 1.0f);
                    STREAMING::SET_MODEL_AS_NO_LONGER_NEEDED(hTrk);
                    STREAMING::SET_MODEL_AS_NO_LONGER_NEEDED(hRmp);
                }
                SpawnPedArmed("s_m_m_security_01", -1074.0f, -480.0f, 36.6f, 90.0f, "WEAPON_PISTOL", false);
                SpawnPedArmed("s_m_m_security_01", -1084.0f, -470.0f, 36.6f, 270.0f, "WEAPON_SMG", false);
                st = 2.0f;
            }
        } else if (st == 2.0f) {
            AutoShopMod::Subtitle("Cuop xe dau keo cho ~b~ro-mooc cau nhay~w~.", 2500);
            if (truckCab != 0 && PED::GET_VEHICLE_PED_IS_IN(playerPed, FALSE) == truckCab) {
                PLAYER::SET_PLAYER_WANTED_LEVEL(PLAYER::PLAYER_ID(), 3, FALSE);
                PLAYER::SET_PLAYER_WANTED_LEVEL_NOW(PLAYER::PLAYER_ID(), FALSE);
                SetObjBlip(1560.5f, 2215.0f, 78.5f);
                st = 3.0f;
            }
        } else if (st == 3.0f) {
            if (PLAYER::GET_PLAYER_WANTED_LEVEL(PLAYER::PLAYER_ID()) > 0) {
                AutoShopMod::Subtitle("Cat duoi ~r~canh sat~w~!", 2500);
            } else {
                AutoShopMod::Subtitle("Giao ro-mooc cau nhay toi ~y~Grand Senora Desert~w~ (1560, 2215).", 2500);
                if (GAMEPLAY::GET_DISTANCE_BETWEEN_COORDS(pos.x, pos.y, pos.z, 1560.5f, 2215.0f, 78.5f, TRUE) < 8.0f) {
                    CompleteStage(playerPed, 2);
                }
            }
        }
    }

    // FINALE: Dot nhap Nha tu Bolingbroke, am sat 4 muc tieu & giai cuu Lil' Dee ($175,000)
    inline void TickFinale(Ped playerPed, Vector3 pos) {
        float& st = AutoShopMod::missionSubStage;
        if (st == 0.0f) {
            SetObjBlip(1560.5f, 2215.0f, 78.5f);
            st = 1.0f;
        } else if (st == 1.0f) {
            AutoShopMod::Subtitle("Lai xe toi ~y~Nha tu Bolingbroke~w~ (1560, 2215) dot nhap vao san tu.", 2500);
            if (GAMEPLAY::GET_DISTANCE_BETWEEN_COORDS(pos.x, pos.y, pos.z, 1560.5f, 2215.0f, 78.5f, TRUE) < 15.0f) {
                CAM::DO_SCREEN_FADE_OUT(500); scriptWait(500);
                ENTITY::SET_ENTITY_COORDS(playerPed, 1680.5f, 2560.2f, 45.56f, FALSE, FALSE, FALSE, TRUE);
                SpawnPedArmed("g_m_y_lost_01", 1695.0f, 2550.0f, 45.56f, 90.0f, "WEAPON_PISTOL", true);
                SpawnPedArmed("g_m_y_mexgoon_01", 1715.0f, 2575.0f, 45.56f, 180.0f, "WEAPON_MICROSMG", true);
                SpawnPedArmed("g_m_y_ballasout_01", 1665.0f, 2585.0f, 45.56f, 270.0f, "WEAPON_SAWNOFFSHOTGUN", true);
                SpawnPedArmed("g_m_m_armboss_01", 1735.0f, 2540.0f, 45.56f, 0.0f, "WEAPON_ASSAULTRIFLE", true);
                SpawnPedArmed("s_m_m_prisguard_01", 1705.0f, 2595.0f, 45.56f, 180.0f, "WEAPON_CARBINERIFLE", false);
                SpawnPedArmed("s_m_m_prisguard_01", 1745.0f, 2595.0f, 45.56f, 180.0f, "WEAPON_PUMPSHOTGUN", false);
                CAM::DO_SCREEN_FADE_IN(500);
                if (objBlip != 0) { UI::REMOVE_BLIP(&objBlip); objBlip = 0; }
                st = 2.0f;
            }
        } else if (st == 2.0f) {
            int aliveCount = 0;
            for (size_t i = 0; i < targets.size(); i++) {
                if (targets[i] != 0 && ENTITY::DOES_ENTITY_EXIST(targets[i]) && !ENTITY::IS_ENTITY_DEAD(targets[i])) {
                    aliveCount++;
                }
            }
            char sub[96];
            std::snprintf(sub, sizeof(sub), "Am sat ~r~4 muc tieu trong san nha tu~w~ (Con lai: %d/4)", aliveCount);
            AutoShopMod::Subtitle(sub, 1500);

            if (aliveCount == 0) {
                Hash hBus = GAMEPLAY::GET_HASH_KEY((char*)"pbus");
                Hash hDee = GAMEPLAY::GET_HASH_KEY((char*)"ig_ramp_gang");
                STREAMING::REQUEST_MODEL(hBus);
                STREAMING::REQUEST_MODEL(hDee);
                int t = 0; while ((!STREAMING::HAS_MODEL_LOADED(hBus) || !STREAMING::HAS_MODEL_LOADED(hDee)) && t < 30) { scriptWait(10); t++; }
                if (STREAMING::HAS_MODEL_LOADED(hBus) && STREAMING::HAS_MODEL_LOADED(hDee)) {
                    prisonBus = VEHICLE::CREATE_VEHICLE(hBus, 1805.0f, 2605.0f, 45.5f, 270.0f, TRUE, TRUE);
                    lilDee = PED::CREATE_PED_INSIDE_VEHICLE(prisonBus, 4, hDee, 1, TRUE, TRUE);
                    ENTITY::SET_ENTITY_INVINCIBLE(lilDee, TRUE);
                    STREAMING::SET_MODEL_AS_NO_LONGER_NEEDED(hBus);
                    STREAMING::SET_MODEL_AS_NO_LONGER_NEEDED(hDee);
                }
                objBlip = UI::ADD_BLIP_FOR_ENTITY(prisonBus);
                UI::SET_BLIP_COLOUR(objBlip, 3);
                st = 3.0f;
            }
        } else if (st == 3.0f) {
            AutoShopMod::Subtitle("Chay ra cong nha tu cuop ~b~xe buyt cho tu nhan~w~ giai cuu Lil' Dee!", 2500);
            if (prisonBus != 0 && PED::GET_VEHICLE_PED_IS_IN(playerPed, FALSE) == prisonBus) {
                PLAYER::SET_PLAYER_WANTED_LEVEL(PLAYER::PLAYER_ID(), 5, FALSE);
                PLAYER::SET_PLAYER_WANTED_LEVEL_NOW(PLAYER::PLAYER_ID(), FALSE);
                SetObjBlip(-667.1f, -625.5f, 25.1f);
                st = 4.0f;
            }
        } else if (st == 4.0f) {
            if (PLAYER::GET_PLAYER_WANTED_LEVEL(PLAYER::PLAYER_ID()) > 0) {
                AutoShopMod::Subtitle("Cat duoi ~r~5 sao canh sat~w~!", 2500);
            } else {
                AutoShopMod::Subtitle("Dua ~b~Lil' Dee~w~ ve diem hen an toan tai Little Seoul (-667, -625).", 2500);
                if (GAMEPLAY::GET_DISTANCE_BETWEEN_COORDS(pos.x, pos.y, pos.z, -667.1f, -625.5f, 25.1f, TRUE) < 6.0f) {
                    AutoShopCutscenes::StartCutscene(AutoShopCutscenes::CS_END_BAG);
                    CompleteStage(playerPed, 3);
                }
            }
        }
    }

    inline void Tick() {
        if (!AutoShopMod::isMissionRunning || AutoShopMod::activeContract != AutoShopMod::CONTRACT_PRISON_CONTRACT) return;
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
