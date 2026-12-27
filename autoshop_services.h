#pragma once
#include "inc/natives.h"
#include "inc/types.h"
#include "inc/enums.h"
#include "inc/main.h"
#include "autoshop_base.h"
#include "autoshop_cutscenes.h"
#include <vector>
#include <string>
#include <cstdio>

namespace AutoShopServices {
    struct ClientCarDef {
        const char* modelName;
        const char* displayName;
        int servicePay;
        int maxBonus;
    };

    // 40 mau xe khach hang chia 3 hang gia chuan goc
    static const ClientCarDef kClientCars[40] = {
        // High ($50,000 + $30,000 = $80,000)
        {"cheetah2", "Grotti Cheetah Classic", 50000, 30000},
        {"paragon", "Enus Paragon R", 50000, 30000},
        {"entity2", "Overflod Entity XXR", 50000, 30000},
        {"tempesta", "Pegassi Tempesta", 50000, 30000},
        {"toros", "Pegassi Toros", 50000, 30000},
        {"comet2", "Pfister Comet", 50000, 30000},
        {"gp1", "Progen GP1", 50000, 30000},
        {"thrax", "Truffade Thrax", 50000, 30000},
        {"sc1", "Ubermacht SC1", 50000, 30000},
        {"neo", "Vysser Neo", 50000, 30000},
        // Medium ($35,000 + $25,000 = $60,000)
        {"hermes", "Albany Hermes", 35000, 25000},
        {"primo2", "Albany Primo Custom", 35000, 25000},
        {"vstr", "Albany V-STR", 35000, 25000},
        {"glendale2", "Benefactor Glendale Custom", 35000, 25000},
        {"schafter3", "Benefactor Schafter V12", 35000, 25000},
        {"surano", "Benefactor Surano", 35000, 25000},
        {"seminole2", "Canis Seminole Frontier", 35000, 25000},
        {"raiden", "Coil Raiden", 35000, 25000},
        {"vamos", "Declasse Vamos", 35000, 25000},
        {"coquette3", "Invetero Coquette BlackFin", 35000, 25000},
        {"everon", "Karin Everon", 35000, 25000},
        {"penumbra2", "Maibatsu Penumbra FF", 35000, 25000},
        {"jugular", "Ocelot Jugular", 35000, 25000},
        {"swinger", "Ocelot Swinger", 35000, 25000},
        {"rebla", "Ubermacht Rebla GTS", 35000, 25000},
        {"sentinel2", "Ubermacht Sentinel XS", 35000, 25000},
        {"dominator3", "Vapid Dominator GTX", 35000, 25000},
        {"flashgt", "Vapid Flash GT", 35000, 25000},
        {"riata", "Vapid Riata", 35000, 25000},
        {"warrener", "Vulcar Warrener", 35000, 25000},
        // Low ($20,000 + $20,000 = $40,000)
        {"club", "BF Club", 20000, 20000},
        {"weevil", "BF Weevil", 20000, 20000},
        {"rhapsody", "Declasse Rhapsody", 20000, 20000},
        {"brioso2", "Grotti Brioso 300", 20000, 20000},
        {"futo", "Karin Futo", 20000, 20000},
        {"asbo", "Maxwell Asbo", 20000, 20000},
        {"nebula", "Vulcar Nebula Turbo", 20000, 20000},
        {"fagaloa", "Vulcar Fagaloa", 20000, 20000},
        {"dynasty", "Weeny Dynasty", 20000, 20000},
        {"issi3", "Weeny Issi Classic", 20000, 20000}
    };

    // 16 toa do nha khach hang giao xe
    static const AutoShopMod::Vec3 kDeliverySpots[16] = {
        {-3234.31f, 949.52f, 12.57f}, {-1044.69f, -1554.77f, 4.38f},
        {-998.33f, 787.48f, 171.17f}, {-1949.04f, 201.85f, 85.40f},
        {-833.68f, -1317.13f, 4.33f}, {-3081.80f, 222.53f, 13.34f},
        {-538.09f, 485.50f, 102.32f}, {-590.09f, 191.42f, 70.58f},
        {-1565.20f, -285.50f, 47.60f}, {1717.26f, 4669.28f, 42.47f},
        {-1018.80f, -2731.73f, 13.00f}, {875.73f, -507.69f, 56.76f},
        {-1105.76f, -1048.21f, 1.48f}, {51.49f, 562.51f, 179.62f},
        {-1811.80f, -635.79f, 10.27f}, {-1851.92f, -359.32f, 48.63f}
    };

    struct LiftSlot {
        bool active = false;
        int carIdx = 0;
        bool serviced = false;
        int wantedColor = 27;
        int wantedEngine = 2;
        int wantedSpoiler = 1;
        bool staffDelivering = false;
        DWORD staffFinishTime = 0;
        DWORD nextSpawnTime = 0;
        Vehicle spawnedVeh = 0;
    };

    static LiftSlot liftA;
    static LiftSlot liftB;

    // Trang thai tu lai di giao xe
    static bool playerDelivering = false;
    static int deliveringSlot = -1; // 0: A, 1: B
    static Vehicle deliveryVeh = 0;
    static Blip deliveryBlip = 0;
    static AutoShopMod::Vec3 targetDropPos;
    static int deliveryDamagePenalty = 0;
    static float lastVehHealth = 1000.0f;

    // Menu do xe cau nang
    static int serviceMenuSlot = -1;
    static int serviceMenuCursor = 0;

    // Simeon Exotic Imports (Danh sach 10 xe xuat khau)
    struct ExoticTarget {
        const char* model;
        const char* name;
        int reward;
    };
    static const ExoticTarget kExoticPool[10] = {
        {"italirsx", "Grotti Itali RSX", 45000},
        {"krieger", "Benefactor Krieger", 40000},
        {"emerus", "Progen Emerus", 40000},
        {"zorrusso", "Pegassi Zorrusso", 35000},
        {"t20", "Progen T20", 35000},
        {"zentorno", "Pegassi Zentorno", 30000},
        {"osiris", "Pegassi Osiris", 30000},
        {"banshee2", "Bravado Banshee 900R", 25000},
        {"elegy", "Annis Elegy RH8", 22000},
        {"comet3", "Pfister Comet Retro", 25000}
    };
    static Vehicle exoticActiveVeh = 0;
    static int exoticActiveIdx = -1;
    static int exoticOrigColor = -1;
    static Blip simeonDockBlip = 0;

    inline void DespawnLiftVehicles() {
        if (liftA.spawnedVeh != 0 && ENTITY::DOES_ENTITY_EXIST(liftA.spawnedVeh)) {
            ENTITY::SET_ENTITY_AS_MISSION_ENTITY(liftA.spawnedVeh, TRUE, TRUE);
            VEHICLE::DELETE_VEHICLE(&liftA.spawnedVeh);
        }
        liftA.spawnedVeh = 0;

        if (liftB.spawnedVeh != 0 && ENTITY::DOES_ENTITY_EXIST(liftB.spawnedVeh)) {
            ENTITY::SET_ENTITY_AS_MISSION_ENTITY(liftB.spawnedVeh, TRUE, TRUE);
            VEHICLE::DELETE_VEHICLE(&liftB.spawnedVeh);
        }
        liftB.spawnedVeh = 0;
    }

    inline void SetupNewLiftOrder(LiftSlot& slot) {
        slot.active = true;
        slot.carIdx = GAMEPLAY::GET_RANDOM_INT_IN_RANGE(0, 40);
        slot.serviced = false;
        slot.wantedColor = GAMEPLAY::GET_RANDOM_INT_IN_RANGE(1, 140);
        slot.wantedEngine = GAMEPLAY::GET_RANDOM_INT_IN_RANGE(0, 3);
        slot.wantedSpoiler = GAMEPLAY::GET_RANDOM_INT_IN_RANGE(0, 2);
        slot.staffDelivering = false;
    }

    inline void SpawnLiftVehiclesIfNeeded() {
        if (!AutoShopMod::inShop) {
            DespawnLiftVehicles();
            return;
        }
        if (liftA.active && !liftA.staffDelivering && liftA.spawnedVeh == 0) {
            Hash h = GAMEPLAY::GET_HASH_KEY((char*)kClientCars[liftA.carIdx].modelName);
            STREAMING::REQUEST_MODEL(h);
            int t = 0; while (!STREAMING::HAS_MODEL_LOADED(h) && t < 30) { scriptWait(10); t++; }
            if (STREAMING::HAS_MODEL_LOADED(h)) {
                liftA.spawnedVeh = VEHICLE::CREATE_VEHICLE(h, -1353.028f, 165.50f, -99.80f, 180.0f, FALSE, TRUE);
                if (liftA.spawnedVeh) {
                    VEHICLE::SET_VEHICLE_ON_GROUND_PROPERLY(liftA.spawnedVeh);
                    VEHICLE::SET_VEHICLE_DOORS_LOCKED(liftA.spawnedVeh, 2);
                }
                STREAMING::SET_MODEL_AS_NO_LONGER_NEEDED(h);
            }
        }
        if (AutoShopMod::hasSecondLift && liftB.active && !liftB.staffDelivering && liftB.spawnedVeh == 0) {
            Hash h = GAMEPLAY::GET_HASH_KEY((char*)kClientCars[liftB.carIdx].modelName);
            STREAMING::REQUEST_MODEL(h);
            int t = 0; while (!STREAMING::HAS_MODEL_LOADED(h) && t < 30) { scriptWait(10); t++; }
            if (STREAMING::HAS_MODEL_LOADED(h)) {
                liftB.spawnedVeh = VEHICLE::CREATE_VEHICLE(h, -1364.411f, 160.83f, -99.64f, -90.0f, FALSE, TRUE);
                if (liftB.spawnedVeh) {
                    VEHICLE::SET_VEHICLE_ON_GROUND_PROPERLY(liftB.spawnedVeh);
                    VEHICLE::SET_VEHICLE_DOORS_LOCKED(liftB.spawnedVeh, 2);
                }
                STREAMING::SET_MODEL_AS_NO_LONGER_NEEDED(h);
            }
        }
    }

    inline void StartPlayerDelivery(int slotIdx) {
        if (AutoShopMod::ownedShopIndex < 0) return;
        LiftSlot& slot = (slotIdx == 0) ? liftA : liftB;
        const ClientCarDef& def = kClientCars[slot.carIdx];
        const AutoShopMod::AutoShopLocation& shop = AutoShopMod::kAutoShops[AutoShopMod::ownedShopIndex];

        AutoShopMod::ExitAutoShop();

        Hash h = GAMEPLAY::GET_HASH_KEY((char*)def.modelName);
        STREAMING::REQUEST_MODEL(h);
        int t = 0; while (!STREAMING::HAS_MODEL_LOADED(h) && t < 30) { scriptWait(10); t++; }
        if (STREAMING::HAS_MODEL_LOADED(h)) {
            deliveryVeh = VEHICLE::CREATE_VEHICLE(h, shop.vehOut.x, shop.vehOut.y, shop.vehOut.z, shop.vehOutHeading, TRUE, TRUE);
            if (deliveryVeh) {
                VEHICLE::SET_VEHICLE_COLOURS(deliveryVeh, slot.wantedColor, slot.wantedColor);
                VEHICLE::SET_VEHICLE_MOD_KIT(deliveryVeh, 0);
                VEHICLE::SET_VEHICLE_MOD(deliveryVeh, 11, slot.wantedEngine, FALSE);
                VEHICLE::SET_VEHICLE_MOD(deliveryVeh, 0, slot.wantedSpoiler, FALSE);
                VEHICLE::SET_VEHICLE_ON_GROUND_PROPERLY(deliveryVeh);
                PED::SET_PED_INTO_VEHICLE(PLAYER::PLAYER_PED_ID(), deliveryVeh, -1);
                lastVehHealth = ENTITY::GET_ENTITY_HEALTH(deliveryVeh);
            }
            STREAMING::SET_MODEL_AS_NO_LONGER_NEEDED(h);
        }

        int dropIdx = GAMEPLAY::GET_RANDOM_INT_IN_RANGE(0, 16);
        targetDropPos = kDeliverySpots[dropIdx];
        if (deliveryBlip != 0) UI::REMOVE_BLIP(&deliveryBlip);
        deliveryBlip = UI::ADD_BLIP_FOR_COORD(targetDropPos.x, targetDropPos.y, targetDropPos.z);
        UI::SET_BLIP_COLOUR(deliveryBlip, 5);
        UI::SET_BLIP_ROUTE(deliveryBlip, TRUE);

        playerDelivering = true;
        deliveringSlot = slotIdx;
        deliveryDamagePenalty = 0;
        AutoShopMod::Notify("~y~Hay lai xe can than giao cho khach hang!");
    }

    inline void HandleServiceMenu(Ped playerPed) {
        if (serviceMenuSlot == -1) return;
        LiftSlot& slot = (serviceMenuSlot == 0) ? liftA : liftB;
        const ClientCarDef& def = kClientCars[slot.carIdx];

        bool up = CONTROLS::IS_CONTROL_JUST_PRESSED(2, 172) != FALSE;
        bool down = CONTROLS::IS_CONTROL_JUST_PRESSED(2, 173) != FALSE;
        bool accept = CONTROLS::IS_CONTROL_JUST_PRESSED(2, 176) != FALSE;
        bool back = CONTROLS::IS_CONTROL_JUST_PRESSED(2, 177) != FALSE;

        char r1[96], r2[64], r3[64];
        std::snprintf(r1, sizeof(r1), "1. Do xe theo yeu cau khach (%s)", slot.serviced ? "DA XONG" : "CHUA DO");
        std::snprintf(r2, sizeof(r2), "2. Tu lai xe di giao (+$%d)", def.servicePay + def.maxBonus);
        bool hasStaff = (serviceMenuSlot == 0) ? AutoShopMod::hasStaffA : AutoShopMod::hasStaffB;
        std::snprintf(r3, sizeof(r3), "3. Giao cho Tho may giao ho (%s)", hasStaff ? "SAN SANG" : "CHUA THUE THO");

        std::vector<std::string> items = {r1, r2, r3};
        if (up) serviceMenuCursor = (serviceMenuCursor + 2) % 3;
        if (down) serviceMenuCursor = (serviceMenuCursor + 1) % 3;

        AutoShopMod::DrawMenuBox(def.displayName, items, serviceMenuCursor);

        if (back) { serviceMenuSlot = -1; return; }
        if (accept) {
            if (serviceMenuCursor == 0) {
                slot.serviced = true;
                if (slot.spawnedVeh != 0 && ENTITY::DOES_ENTITY_EXIST(slot.spawnedVeh)) {
                    VEHICLE::SET_VEHICLE_COLOURS(slot.spawnedVeh, slot.wantedColor, slot.wantedColor);
                    VEHICLE::SET_VEHICLE_MOD_KIT(slot.spawnedVeh, 0);
                    VEHICLE::SET_VEHICLE_MOD(slot.spawnedVeh, 11, slot.wantedEngine, FALSE);
                    VEHICLE::SET_VEHICLE_MOD(slot.spawnedVeh, 0, slot.wantedSpoiler, FALSE);
                }
                AutoShopMod::Notify("~g~Da do xe dung thong so khach hang yeu cau!");
            } else if (serviceMenuCursor == 1) {
                if (!slot.serviced) {
                    AutoShopMod::Notify("~r~Hay chon muc 1 de do xe truoc khi giao!");
                } else {
                    int s = serviceMenuSlot;
                    serviceMenuSlot = -1;
                    StartPlayerDelivery(s);
                }
            } else if (serviceMenuCursor == 2) {
                if (!slot.serviced) {
                    AutoShopMod::Notify("~r~Hay do xe truoc khi giao cho tho may!");
                } else if (!hasStaff) {
                    AutoShopMod::Notify("~r~Ban chua thue tho may cho cau nang nay!");
                } else {
                    slot.staffDelivering = true;
                    slot.staffFinishTime = GAMEPLAY::GET_GAME_TIMER() + 90000;
                    if (slot.spawnedVeh != 0 && ENTITY::DOES_ENTITY_EXIST(slot.spawnedVeh)) {
                        ENTITY::SET_ENTITY_AS_MISSION_ENTITY(slot.spawnedVeh, TRUE, TRUE);
                        VEHICLE::DELETE_VEHICLE(&slot.spawnedVeh);
                        slot.spawnedVeh = 0;
                    }
                    serviceMenuSlot = -1;
                    AutoShopMod::Notify("~g~Tho may da nhan chia khoa va dang lai xe di giao (90s)!");
                }
            }
        }
    }

    inline void TickExoticExports(Ped playerPed) {
        if (AutoShopMod::ownedShopIndex < 0 || AutoShopMod::isMissionRunning || playerDelivering) return;

        if (PED::IS_PED_IN_ANY_VEHICLE(playerPed, FALSE)) {
            Vehicle v = PED::GET_VEHICLE_PED_IS_IN(playerPed, FALSE);
            Hash m = ENTITY::GET_ENTITY_MODEL(v);

            if (exoticActiveVeh != v) {
                for (int i = 0; i < 10; i++) {
                    if (m == GAMEPLAY::GET_HASH_KEY((char*)kExoticPool[i].model)) {
                        exoticActiveVeh = v;
                        exoticActiveIdx = i;
                        int p = 0, s = 0;
                        VEHICLE::GET_VEHICLE_COLOURS(v, &p, &s);
                        exoticOrigColor = p;

                        PLAYER::SET_PLAYER_WANTED_LEVEL(PLAYER::PLAYER_ID(), 3, FALSE);
                        PLAYER::SET_PLAYER_WANTED_LEVEL_NOW(PLAYER::PLAYER_ID(), FALSE);

                        if (simeonDockBlip != 0) UI::REMOVE_BLIP(&simeonDockBlip);
                        simeonDockBlip = UI::ADD_BLIP_FOR_COORD(1204.83f, -3116.07f, 5.06f);
                        UI::SET_BLIP_SPRITE(simeonDockBlip, 473);
                        UI::SET_BLIP_COLOUR(simeonDockBlip, 2);
                        UI::SET_BLIP_ROUTE(simeonDockBlip, TRUE);

                        char msg[128];
                        std::snprintf(msg, sizeof(msg), "~y~Xe Xuat Khau Simeon:~w~ %s! Son lai mau & giao ve ben cang.", kExoticPool[i].name);
                        AutoShopMod::Notify(msg);
                        break;
                    }
                }
            } else if (exoticActiveIdx >= 0) {
                int p = 0, s = 0;
                VEHICLE::GET_VEHICLE_COLOURS(v, &p, &s);
                bool repainted = (p != exoticOrigColor);
                Vector3 vPos = ENTITY::GET_ENTITY_COORDS(v, TRUE);
                float dDock = GAMEPLAY::GET_DISTANCE_BETWEEN_COORDS(vPos.x, vPos.y, vPos.z, 1204.83f, -3116.07f, 5.06f, TRUE);

                if (dDock < 25.0f) {
                    GRAPHICS::DRAW_MARKER(1, 1204.83f, -3116.07f, 4.10f, 0,0,0, 0,0,0, 3.0f,3.0f,1.5f, 0,255,100,180, FALSE,FALSE,2,FALSE,NULL,NULL,FALSE);
                }
                if (dDock < 4.5f) {
                    if (!repainted) {
                        AutoShopMod::Subtitle("~r~Hay ghe Los Santos Customs son doi mau xe truoc khi giao!", 2500);
                    } else if (PLAYER::GET_PLAYER_WANTED_LEVEL(PLAYER::PLAYER_ID()) > 0) {
                        AutoShopMod::Subtitle("~r~Cat duoi canh sat truoc khi giao xe!", 2500);
                    } else {
                        int reward = kExoticPool[exoticActiveIdx].reward;
                        AutoShopMod::AddCash(playerPed, reward);
                        AutoShopMod::totalEarnings += reward;
                        AutoShopMod::SaveProgress();

                        AI::TASK_LEAVE_VEHICLE(playerPed, v, 0);
                        scriptWait(1000);
                        ENTITY::SET_ENTITY_AS_MISSION_ENTITY(v, TRUE, TRUE);
                        VEHICLE::DELETE_VEHICLE(&v);

                        if (simeonDockBlip != 0) { UI::REMOVE_BLIP(&simeonDockBlip); simeonDockBlip = 0; }
                        exoticActiveVeh = 0;
                        exoticActiveIdx = -1;

                        char doneMsg[128];
                        std::snprintf(doneMsg, sizeof(doneMsg), "~g~Da giao xe xuat khau cho Simeon (+$%d)!", reward);
                        AutoShopMod::Notify(doneMsg);
                    }
                }
            }
        }
    }

    inline void Tick() {
        if (AutoShopMod::ownedShopIndex < 0) return;

        Ped playerPed = PLAYER::PLAYER_PED_ID();
        if (!ENTITY::DOES_ENTITY_EXIST(playerPed) || ENTITY::IS_ENTITY_DEAD(playerPed)) return;

        DWORD now = GAMEPLAY::GET_GAME_TIMER();

        // Tu dong sinh don do xe moi cho cau nang A & B
        if (!liftA.active && !liftA.staffDelivering && now >= liftA.nextSpawnTime) {
            SetupNewLiftOrder(liftA);
            if (AutoShopMod::inShop) SpawnLiftVehiclesIfNeeded();
            else AutoShopMod::Notify("~b~Sessanta:~w~ Co xe khach hang moi vua duoc dua toi Auto Shop!");
        }
        if (AutoShopMod::hasSecondLift && !liftB.active && !liftB.staffDelivering && now >= liftB.nextSpawnTime) {
            SetupNewLiftOrder(liftB);
            if (AutoShopMod::inShop) SpawnLiftVehiclesIfNeeded();
        }

        // Kiem tra tho may giao xe xong
        if (liftA.staffDelivering && now >= liftA.staffFinishTime) {
            int pay = kClientCars[liftA.carIdx].servicePay + (kClientCars[liftA.carIdx].maxBonus / 2);
            AutoShopMod::AddCash(playerPed, pay);
            AutoShopMod::totalEarnings += pay;
            liftA.staffDelivering = false;
            liftA.active = false;
            liftA.nextSpawnTime = now + 300000;
            AutoShopMod::SaveProgress();
            char msg[128];
            std::snprintf(msg, sizeof(msg), "~g~Tho may A da giao xong xe khach (+$%d)!", pay);
            AutoShopMod::Notify(msg);
        }
        if (liftB.staffDelivering && now >= liftB.staffFinishTime) {
            int pay = kClientCars[liftB.carIdx].servicePay + (kClientCars[liftB.carIdx].maxBonus / 2);
            AutoShopMod::AddCash(playerPed, pay);
            AutoShopMod::totalEarnings += pay;
            liftB.staffDelivering = false;
            liftB.active = false;
            liftB.nextSpawnTime = now + 300000;
            AutoShopMod::SaveProgress();
            char msg[128];
            std::snprintf(msg, sizeof(msg), "~g~Tho may B da giao xong xe khach (+$%d)!", pay);
            AutoShopMod::Notify(msg);
        }

        // Tu lai xe di giao cho khach
        if (playerDelivering && deliveryVeh != 0) {
            if (!ENTITY::DOES_ENTITY_EXIST(deliveryVeh) || ENTITY::IS_ENTITY_DEAD(deliveryVeh)) {
                playerDelivering = false;
                if (deliveryBlip != 0) { UI::REMOVE_BLIP(&deliveryBlip); deliveryBlip = 0; }
                AutoShopMod::Notify("~r~Xe cua khach hang da bi pha huy!");
                return;
            }

            float curHp = ENTITY::GET_ENTITY_HEALTH(deliveryVeh);
            if (curHp < lastVehHealth - 5.0f) {
                deliveryDamagePenalty += 1000;
                lastVehHealth = curHp;
            }

            AutoShopMod::Subtitle("Giao xe da do toi diem hen cua ~y~khach hang~w~.", 2500);
            Vector3 vPos = ENTITY::GET_ENTITY_COORDS(deliveryVeh, TRUE);
            float dist = GAMEPLAY::GET_DISTANCE_BETWEEN_COORDS(vPos.x, vPos.y, vPos.z, targetDropPos.x, targetDropPos.y, targetDropPos.z, TRUE);
            if (dist < 40.0f) {
                GRAPHICS::DRAW_MARKER(1, targetDropPos.x, targetDropPos.y, targetDropPos.z - 1.0f, 0,0,0, 0,0,0, 2.5f,2.5f,1.2f, 255,200,0,180, FALSE,FALSE,2,FALSE,NULL,NULL,FALSE);
            }
            if (dist < 3.5f) {
                AutoShopCutscenes::StartCutscene(AutoShopCutscenes::CS_DELIVER_CUSTOMER_CAR, deliveryVeh);
                LiftSlot& slot = (deliveringSlot == 0) ? liftA : liftB;
                const ClientCarDef& def = kClientCars[slot.carIdx];
                int bonus = def.maxBonus - deliveryDamagePenalty;
                if (bonus < 0) bonus = 0;
                int finalPay = def.servicePay + bonus;

                AutoShopMod::AddCash(playerPed, finalPay);
                AutoShopMod::totalEarnings += finalPay;
                slot.active = false;
                slot.nextSpawnTime = now + 300000;
                AutoShopMod::SaveProgress();

                AI::TASK_LEAVE_VEHICLE(playerPed, deliveryVeh, 0);
                scriptWait(800);
                ENTITY::SET_ENTITY_AS_MISSION_ENTITY(deliveryVeh, TRUE, TRUE);
                VEHICLE::DELETE_VEHICLE(&deliveryVeh);
                deliveryVeh = 0;
                playerDelivering = false;
                if (deliveryBlip != 0) { UI::REMOVE_BLIP(&deliveryBlip); deliveryBlip = 0; }

                char msg[128];
                std::snprintf(msg, sizeof(msg), "~g~Da giao xe khach hang thanh cong (+$%d)!", finalPay);
                AutoShopMod::Notify(msg);
            }
            return;
        }

        // Tuong tac ben trong Auto Shop tai 2 cau nang
        if (AutoShopMod::inShop) {
            SpawnLiftVehiclesIfNeeded();
            if (serviceMenuSlot != -1) {
                HandleServiceMenu(playerPed);
                return;
            }
            Vector3 pPos = ENTITY::GET_ENTITY_COORDS(playerPed, TRUE);
            if (liftA.active && !liftA.staffDelivering) {
                float dA = GAMEPLAY::GET_DISTANCE_BETWEEN_COORDS(pPos.x, pPos.y, pPos.z, -1353.028f, 165.50f, -99.80f, TRUE);
                if (dA < 3.2f && !PED::IS_PED_IN_ANY_VEHICLE(playerPed, FALSE)) {
                    AutoShopMod::ShowHelp("Bam ~INPUT_CONTEXT~ de do & giao xe khach (Cau nang A)");
                    if (CONTROLS::IS_CONTROL_JUST_PRESSED(0, 51)) {
                        serviceMenuSlot = 0;
                        serviceMenuCursor = 0;
                    }
                }
            }
            if (AutoShopMod::hasSecondLift && liftB.active && !liftB.staffDelivering) {
                float dB = GAMEPLAY::GET_DISTANCE_BETWEEN_COORDS(pPos.x, pPos.y, pPos.z, -1364.411f, 160.83f, -99.64f, TRUE);
                if (dB < 3.2f && !PED::IS_PED_IN_ANY_VEHICLE(playerPed, FALSE)) {
                    AutoShopMod::ShowHelp("Bam ~INPUT_CONTEXT~ de do & giao xe khach (Cau nang B)");
                    if (CONTROLS::IS_CONTROL_JUST_PRESSED(0, 51)) {
                        serviceMenuSlot = 1;
                        serviceMenuCursor = 0;
                    }
                }
            }
        } else {
            DespawnLiftVehicles();
            TickExoticExports(playerPed);
        }
    }

    inline void Shutdown() {
        DespawnLiftVehicles();
        if (deliveryVeh != 0 && ENTITY::DOES_ENTITY_EXIST(deliveryVeh)) {
            ENTITY::SET_ENTITY_AS_MISSION_ENTITY(deliveryVeh, TRUE, TRUE);
            VEHICLE::DELETE_VEHICLE(&deliveryVeh);
        }
        if (deliveryBlip != 0) UI::REMOVE_BLIP(&deliveryBlip);
        if (simeonDockBlip != 0) UI::REMOVE_BLIP(&simeonDockBlip);
    }
}
