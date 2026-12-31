#pragma once
#include "inc/natives.h"
#include "inc/types.h"
#include "inc/enums.h"
#include "inc/main.h"
#include "autoshop_cutscenes.h"
#include <vector>
#include <string>
#include <cstdio>
#include <cstdlib>
#include <cstring>

namespace AutoShopMod {
    struct Vec3 { float x, y, z; };

    struct AutoShopLocation {
        const char* name;
        int price;
        Vec3 doorEnter;
        float doorHeading;
        Vec3 vehEnter;
        float vehHeading;
        Vec3 vehOut;
        float vehOutHeading;
        Vec3 forSaleSign;
        float signHeading;
    };

    static const AutoShopLocation kAutoShops[5] = {
        {"Burton Auto Shop", 1830000, {-172.40f, -33.74f, 51.21f}, 70.0f, {-168.91f, -34.83f, 51.45f}, -108.0f, {-164.5f, -36.5f, 51.4f}, -108.0f, {-170.50f, -28.54f, 51.24f}, 160.0f},
        {"La Mesa Auto Shop", 1920000, {758.88f, -677.85f, 27.85f}, 90.0f, {764.22f, -677.66f, 27.78f}, 258.0f, {769.5f, -677.6f, 27.7f}, 258.0f, {758.96f, -673.10f, 27.90f}, 90.0f},
        {"Mission Row Auto Shop", 1670000, {488.73f, -894.79f, 24.73f}, 85.0f, {493.23f, -894.32f, 24.73f}, 274.0f, {498.5f, -894.2f, 24.7f}, 274.0f, {488.53f, -888.99f, 24.62f}, 85.0f},
        {"Strawberry Auto Shop", 1705000, {-147.29f, -1341.50f, 29.07f}, 0.0f, {-147.02f, -1349.09f, 28.72f}, 178.0f, {-147.0f, -1354.5f, 28.7f}, 178.0f, {-141.10f, -1341.41f, 29.09f}, 0.0f},
        {"Rancho Auto Shop", 1750000, {233.10f, -1873.62f, 25.54f}, 50.0f, {236.09f, -1876.17f, 25.39f}, 228.0f, {240.5f, -1880.2f, 25.3f}, 228.0f, {243.66f, -1861.20f, 25.82f}, 50.0f}
    };

    static const Vec3 kShopSlots[10] = {
        {-1341.50f, 156.75f, -99.80f}, {-1338.50f, 156.75f, -99.80f},
        {-1335.50f, 156.75f, -99.80f}, {-1332.50f, 156.75f, -99.80f},
        {-1325.25f, 149.00f, -99.80f}, {-1325.50f, 141.25f, -99.80f},
        {-1329.50f, 141.25f, -99.80f}, {-1333.50f, 141.25f, -99.80f},
        {-1337.50f, 141.25f, -99.80f}, {-1341.50f, 141.25f, -99.80f}
    };

    static const float kShopSlotHeadings[10] = {
        160.0f, 160.0f, 160.0f, 160.0f, 90.0f, 20.0f, 20.0f, 20.0f, 20.0f, 20.0f
    };

    static const char* kTunerCarNames[17] = {
        "zr350", "vectre", "tailgater2", "sultan3", "rt3000", "remus",
        "previon", "jester4", "growler", "futo2", "euros", "dominator8",
        "dominator7", "cypher", "comet6", "calico", "warrener2"
    };

    enum ContractType {
        CONTRACT_NONE = 0,
        CONTRACT_IMPOUNDED_CAR = 1,
        CONTRACT_UNION_DEPOSITORY = 2,
        CONTRACT_SUPERDOLLAR = 3,
        CONTRACT_AGENCY_DEAL = 4,
        CONTRACT_LOST_CONTRACT = 5,
        CONTRACT_BANK_CONTRACT = 6,
        CONTRACT_PRISON_CONTRACT = 7,
        CONTRACT_ECU_JOB = 8,
        CONTRACT_DATA_CONTRACT = 9
    };

    struct ShopCar {
        bool occupied = false;
        Hash model = 0;
        int primaryColor = 0;
        int secondaryColor = 0;
        char plate[16] = "TUNER01";
    };

    static int ownedShopIndex = -1;
    static bool inShop = false;
    static int interiorStyle = 1;
    static int interiorTint = 0;
    static bool hasBedroom = false;
    static bool hasSecondLift = false;
    static bool hasStaffA = false;
    static bool hasStaffB = false;

    static bool completedImpoundedCar = false;
    static int completedContractsMask = 0;
    static int totalEarnings = 0;

    static ContractType activeContract = CONTRACT_NONE;
    static int activeStageType = 0; // 0: None, 1: Prep 1, 2: Prep 2, 3: Finale
    static float missionSubStage = 0.0f;
    static bool isMissionRunning = false;
    static int prep1DoneMask = 0;
    static int prep2DoneMask = 0;

    static ShopCar garageCars[10];
    static Vehicle spawnedShopCars[10] = {0};
    static Ped pedSessanta = 0;
    static Ped pedStaffA = 0;
    static Ped pedStaffB = 0;
    static Vehicle sessantaTailgater = 0;
    static Blip shopBlips[5] = {0};
    static bool initialized = false;

    enum ShopMenuState {
        SMENU_NONE = 0,
        SMENU_BUY_SHOP,
        SMENU_CUSTOMIZE,
        SMENU_BOARD_MAIN,
        SMENU_BOARD_CONTRACT_DETAIL,
        SMENU_GARAGE_MGMT
    };
    static ShopMenuState menuState = SMENU_NONE;
    static int menuCursor = 0;
    static int selectedContractIdx = 2;

    inline void ShowHelp(const char* text) {
        UI::_SET_TEXT_COMPONENT_FORMAT((char*)"STRING");
        UI::_ADD_TEXT_COMPONENT_STRING((char*)text);
        UI::_DISPLAY_HELP_TEXT_FROM_STRING_LABEL(0, FALSE, TRUE, -1);
    }

    inline void Notify(const char* text) {
        UI::_SET_NOTIFICATION_TEXT_ENTRY((char*)"STRING");
        UI::_ADD_TEXT_COMPONENT_STRING((char*)text);
        UI::_DRAW_NOTIFICATION(FALSE, TRUE);
    }

    inline void Subtitle(const char* text, int ms = 2500) {
        UI::_SET_TEXT_ENTRY_2((char*)"STRING");
        UI::_ADD_TEXT_COMPONENT_STRING((char*)text);
        UI::_DRAW_SUBTITLE_TIMED(ms, 1);
    }

    inline int GetCash(Ped ped) {
        Hash m = ENTITY::GET_ENTITY_MODEL(ped);
        Hash stat = GAMEPLAY::GET_HASH_KEY((char*)"SP0_TOTAL_CASH");
        if (m == GAMEPLAY::GET_HASH_KEY((char*)"player_one")) stat = GAMEPLAY::GET_HASH_KEY((char*)"SP1_TOTAL_CASH");
        else if (m == GAMEPLAY::GET_HASH_KEY((char*)"player_two")) stat = GAMEPLAY::GET_HASH_KEY((char*)"SP2_TOTAL_CASH");
        int cash = 0;
        STATS::STAT_GET_INT(stat, &cash, -1);
        return cash;
    }

    inline void AddCash(Ped ped, int delta) {
        Hash m = ENTITY::GET_ENTITY_MODEL(ped);
        Hash stat = GAMEPLAY::GET_HASH_KEY((char*)"SP0_TOTAL_CASH");
        if (m == GAMEPLAY::GET_HASH_KEY((char*)"player_one")) stat = GAMEPLAY::GET_HASH_KEY((char*)"SP1_TOTAL_CASH");
        else if (m == GAMEPLAY::GET_HASH_KEY((char*)"player_two")) stat = GAMEPLAY::GET_HASH_KEY((char*)"SP2_TOTAL_CASH");
        int cash = 0;
        STATS::STAT_GET_INT(stat, &cash, -1);
        int next = cash + delta;
        if (next < 0) next = 0;
        STATS::STAT_SET_INT(stat, next, TRUE);
    }

    inline bool IsTunerModel(Hash model) {
        for (int i = 0; i < 17; i++) {
            if (model == GAMEPLAY::GET_HASH_KEY((char*)kTunerCarNames[i])) return true;
        }
        return false;
    }

    inline const char* GetContractName(int cId) {
        switch (cId) {
            case CONTRACT_IMPOUNDED_CAR:    return "Setup: Impounded Car ($10,000)";
            case CONTRACT_UNION_DEPOSITORY: return "The Union Depository Contract ($300,000)";
            case CONTRACT_SUPERDOLLAR:      return "The Superdollar Deal ($185,000)";
            case CONTRACT_AGENCY_DEAL:      return "The Agency Deal ($182,000)";
            case CONTRACT_LOST_CONTRACT:    return "The Lost Contract ($180,000)";
            case CONTRACT_BANK_CONTRACT:    return "The Bank Contract ($178,000)";
            case CONTRACT_PRISON_CONTRACT:  return "The Prison Contract ($175,000)";
            case CONTRACT_ECU_JOB:          return "The ECU Job ($172,000)";
            case CONTRACT_DATA_CONTRACT:    return "The Data Contract ($170,000)";
            default:                        return "Unknown Contract";
        }
    }

    inline int GetContractFinalePay(int cId) {
        switch (cId) {
            case CONTRACT_UNION_DEPOSITORY: return 300000;
            case CONTRACT_SUPERDOLLAR:      return 185000;
            case CONTRACT_AGENCY_DEAL:      return 182000;
            case CONTRACT_LOST_CONTRACT:    return 180000;
            case CONTRACT_BANK_CONTRACT:    return 178000;
            case CONTRACT_PRISON_CONTRACT:  return 175000;
            case CONTRACT_ECU_JOB:          return 172000;
            case CONTRACT_DATA_CONTRACT:    return 170000;
            default:                        return 10000;
        }
    }

    inline void SaveProgress() {
        char path[256];
        const char* home = std::getenv("HOME");
        if (home) std::snprintf(path, sizeof(path), "%s/Documents/AutoShop_iOS_Save.txt", home);
        else std::snprintf(path, sizeof(path), "scripts/AutoShop_iOS_Save.txt");

        FILE* f = std::fopen(path, "w");
        if (!f) return;
        std::fprintf(f, "AUTOSHOP_V1 %d %d %d %d %d %d %d %d %d %d %d %d\n",
            ownedShopIndex, interiorStyle, interiorTint,
            hasBedroom ? 1 : 0, hasSecondLift ? 1 : 0,
            hasStaffA ? 1 : 0, hasStaffB ? 1 : 0,
            completedImpoundedCar ? 1 : 0, completedContractsMask,
            totalEarnings, prep1DoneMask, prep2DoneMask);

        for (int i = 0; i < 10; i++) {
            std::fprintf(f, "CAR %d %d %u %d %d %s\n",
                i, garageCars[i].occupied ? 1 : 0, garageCars[i].model,
                garageCars[i].primaryColor, garageCars[i].secondaryColor,
                garageCars[i].plate);
        }
        std::fclose(f);
    }

    inline void LoadProgress() {
        char path[256];
        const char* home = std::getenv("HOME");
        if (home) std::snprintf(path, sizeof(path), "%s/Documents/AutoShop_iOS_Save.txt", home);
        else std::snprintf(path, sizeof(path), "scripts/AutoShop_iOS_Save.txt");

        FILE* f = std::fopen(path, "r");
        if (!f) return;

        int bed = 0, lift = 0, stA = 0, stB = 0, imp = 0;
        if (std::fscanf(f, "AUTOSHOP_V1 %d %d %d %d %d %d %d %d %d %d %d %d\n",
            &ownedShopIndex, &interiorStyle, &interiorTint,
            &bed, &lift, &stA, &stB, &imp,
            &completedContractsMask, &totalEarnings, &prep1DoneMask, &prep2DoneMask) == 12) {
            hasBedroom = (bed == 1);
            hasSecondLift = (lift == 1);
            hasStaffA = (stA == 1);
            hasStaffB = (stB == 1);
            completedImpoundedCar = (imp == 1);
        }

        for (int i = 0; i < 10; i++) {
            int idx = 0, occ = 0, pCol = 0, sCol = 0;
            unsigned int mod = 0;
            char pl[16] = "TUNER01";
            if (std::fscanf(f, "CAR %d %d %u %d %d %15s\n", &idx, &occ, &mod, &pCol, &sCol, pl) == 6) {
                if (idx >= 0 && idx < 10) {
                    garageCars[idx].occupied = (occ == 1);
                    garageCars[idx].model = (Hash)mod;
                    garageCars[idx].primaryColor = pCol;
                    garageCars[idx].secondaryColor = sCol;
                    std::strncpy(garageCars[idx].plate, pl, 15);
                    garageCars[idx].plate[15] = '\0';
                }
            }
        }
        std::fclose(f);
    }

    inline void ApplyInteriorCustomization() {
        STREAMING::REQUEST_IPL((char*)"tr_int_placement_tr_interior_0_tuner_mod_garage_milo_");
        int interiorId = INTERIOR::GET_INTERIOR_AT_COORDS(-1350.0f, 160.0f, -100.0f);
        if (!INTERIOR::IS_VALID_INTERIOR(interiorId)) return;

        INTERIOR::PIN_INTERIOR_IN_MEMORY(interiorId);
        for (int s = 1; s <= 9; s++) {
            char setName[32];
            std::snprintf(setName, sizeof(setName), "entity_set_style_%d", s);
            if (s == interiorStyle) INTERIOR::_ENABLE_INTERIOR_PROP(interiorId, setName);
            else INTERIOR::_DISABLE_INTERIOR_PROP(interiorId, setName);
        }

        INTERIOR::_SET_INTERIOR_PROP_COLOR(interiorId, (char*)"entity_set_tints", interiorTint);

        if (hasBedroom) {
            INTERIOR::_ENABLE_INTERIOR_PROP(interiorId, (char*)"entity_set_bedroom");
            INTERIOR::_DISABLE_INTERIOR_PROP(interiorId, (char*)"entity_set_bedroom_empty");
        } else {
            INTERIOR::_DISABLE_INTERIOR_PROP(interiorId, (char*)"entity_set_bedroom");
            INTERIOR::_ENABLE_INTERIOR_PROP(interiorId, (char*)"entity_set_bedroom_empty");
        }

        if (hasSecondLift) INTERIOR::_ENABLE_INTERIOR_PROP(interiorId, (char*)"entity_set_car_lift_purchase");
        else INTERIOR::_DISABLE_INTERIOR_PROP(interiorId, (char*)"entity_set_car_lift_purchase");

        INTERIOR::_ENABLE_INTERIOR_PROP(interiorId, (char*)"entity_set_chalkboard");
        INTERIOR::_DISABLE_INTERIOR_PROP(interiorId, (char*)"entity_set_box_clutter");
        INTERIOR::REFRESH_INTERIOR(interiorId);
    }

    inline void DespawnShopEntities() {
        for (int i = 0; i < 10; i++) {
            if (spawnedShopCars[i] != 0 && ENTITY::DOES_ENTITY_EXIST(spawnedShopCars[i])) {
                ENTITY::SET_ENTITY_AS_MISSION_ENTITY(spawnedShopCars[i], TRUE, TRUE);
                VEHICLE::DELETE_VEHICLE(&spawnedShopCars[i]);
            }
            spawnedShopCars[i] = 0;
        }
        Ped* staffList[3] = { &pedSessanta, &pedStaffA, &pedStaffB };
        for (int i = 0; i < 3; i++) {
            if (*staffList[i] != 0 && ENTITY::DOES_ENTITY_EXIST(*staffList[i])) {
                ENTITY::SET_ENTITY_AS_MISSION_ENTITY(*staffList[i], TRUE, TRUE);
                PED::DELETE_PED(staffList[i]);
            }
            *staffList[i] = 0;
        }
        if (sessantaTailgater != 0 && ENTITY::DOES_ENTITY_EXIST(sessantaTailgater)) {
            ENTITY::SET_ENTITY_AS_MISSION_ENTITY(sessantaTailgater, TRUE, TRUE);
            VEHICLE::DELETE_VEHICLE(&sessantaTailgater);
        }
        sessantaTailgater = 0;
    }

    inline void SpawnShopEntities() {
        DespawnShopEntities();
        for (int i = 0; i < 10; i++) {
            if (garageCars[i].occupied && garageCars[i].model != 0) {
                STREAMING::REQUEST_MODEL(garageCars[i].model);
                int t = 0;
                while (!STREAMING::HAS_MODEL_LOADED(garageCars[i].model) && t < 30) { scriptWait(10); t++; }
                if (STREAMING::HAS_MODEL_LOADED(garageCars[i].model)) {
                    Vehicle v = VEHICLE::CREATE_VEHICLE(garageCars[i].model, kShopSlots[i].x, kShopSlots[i].y, kShopSlots[i].z, kShopSlotHeadings[i], FALSE, TRUE);
                    if (ENTITY::DOES_ENTITY_EXIST(v)) {
                        VEHICLE::SET_VEHICLE_COLOURS(v, garageCars[i].primaryColor, garageCars[i].secondaryColor);
                        VEHICLE::SET_VEHICLE_NUMBER_PLATE_TEXT(v, garageCars[i].plate);
                        VEHICLE::SET_VEHICLE_ON_GROUND_PROPERLY(v);
                        spawnedShopCars[i] = v;
                    }
                    STREAMING::SET_MODEL_AS_NO_LONGER_NEEDED(garageCars[i].model);
                }
            }
        }
        Hash hSess = GAMEPLAY::GET_HASH_KEY((char*)"csb_sessanta");
        STREAMING::REQUEST_MODEL(hSess);
        int t = 0;
        while (!STREAMING::HAS_MODEL_LOADED(hSess) && t < 25) { scriptWait(10); t++; }
        if (STREAMING::HAS_MODEL_LOADED(hSess)) {
            pedSessanta = PED::CREATE_PED(4, hSess, -1358.86f, 137.95f, -95.52f, 224.0f, FALSE, TRUE);
            if (pedSessanta) AI::TASK_START_SCENARIO_IN_PLACE(pedSessanta, (char*)"WORLD_HUMAN_STAND_MOBILE", 0, TRUE);
            STREAMING::SET_MODEL_AS_NO_LONGER_NEEDED(hSess);
        }
        if (hasStaffA) {
            Hash hStA = GAMEPLAY::GET_HASH_KEY((char*)"s_m_m_autoshop_03");
            STREAMING::REQUEST_MODEL(hStA);
            t = 0; while (!STREAMING::HAS_MODEL_LOADED(hStA) && t < 25) { scriptWait(10); t++; }
            if (STREAMING::HAS_MODEL_LOADED(hStA)) {
                pedStaffA = PED::CREATE_PED(4, hStA, -1355.34f, 162.94f, -100.19f, 180.0f, FALSE, TRUE);
                if (pedStaffA) AI::TASK_START_SCENARIO_IN_PLACE(pedStaffA, (char*)"WORLD_HUMAN_CLIPBOARD", 0, TRUE);
                STREAMING::SET_MODEL_AS_NO_LONGER_NEEDED(hStA);
            }
        }
        if (hasStaffB) {
            Hash hStB = GAMEPLAY::GET_HASH_KEY((char*)"s_f_m_autoshop_01");
            STREAMING::REQUEST_MODEL(hStB);
            t = 0; while (!STREAMING::HAS_MODEL_LOADED(hStB) && t < 25) { scriptWait(10); t++; }
            if (STREAMING::HAS_MODEL_LOADED(hStB)) {
                pedStaffB = PED::CREATE_PED(4, hStB, -1361.50f, 160.50f, -100.02f, 270.0f, FALSE, TRUE);
                if (pedStaffB) AI::TASK_START_SCENARIO_IN_PLACE(pedStaffB, (char*)"WORLD_HUMAN_STAND_MOBILE", 0, TRUE);
                STREAMING::SET_MODEL_AS_NO_LONGER_NEEDED(hStB);
            }
        }
        if (completedImpoundedCar) {
            Hash hTail = GAMEPLAY::GET_HASH_KEY((char*)"tailgater2");
            STREAMING::REQUEST_MODEL(hTail);
            t = 0; while (!STREAMING::HAS_MODEL_LOADED(hTail) && t < 25) { scriptWait(10); t++; }
            if (STREAMING::HAS_MODEL_LOADED(hTail)) {
                sessantaTailgater = VEHICLE::CREATE_VEHICLE(hTail, -1364.594f, 155.27f, -100.0f, -90.0f, FALSE, TRUE);
                if (sessantaTailgater) {
                    VEHICLE::SET_VEHICLE_COLOURS(sessantaTailgater, 135, 135);
                    VEHICLE::SET_VEHICLE_DOORS_LOCKED(sessantaTailgater, 2);
                }
                STREAMING::SET_MODEL_AS_NO_LONGER_NEEDED(hTail);
            }
        }
    }

    inline void RefreshBlips() {
        for (int i = 0; i < 5; i++) {
            if (shopBlips[i] != 0 && UI::DOES_BLIP_EXIST(shopBlips[i])) {
                UI::REMOVE_BLIP(&shopBlips[i]);
            }
            shopBlips[i] = UI::ADD_BLIP_FOR_COORD(kAutoShops[i].doorEnter.x, kAutoShops[i].doorEnter.y, kAutoShops[i].doorEnter.z);
            UI::SET_BLIP_SPRITE(shopBlips[i], 779);
            UI::SET_BLIP_COLOUR(shopBlips[i], (ownedShopIndex == i) ? 2 : 0);
            UI::SET_BLIP_AS_SHORT_RANGE(shopBlips[i], TRUE);
            UI::BEGIN_TEXT_COMMAND_SET_BLIP_NAME((char*)"STRING");
            UI::_ADD_TEXT_COMPONENT_STRING((char*)((ownedShopIndex == i) ? "My Auto Shop" : "Auto Shop For Sale"));
            UI::END_TEXT_COMMAND_SET_BLIP_NAME(shopBlips[i]);
        }
    }

    inline void EnterAutoShop(int shopIdx, Vehicle withVeh = 0) {
        Ped playerPed = PLAYER::PLAYER_PED_ID();
        CAM::DO_SCREEN_FADE_OUT(500);
        scriptWait(600);

        ApplyInteriorCustomization();
        inShop = true;
        SpawnShopEntities();

        if (withVeh != 0 && ENTITY::DOES_ENTITY_EXIST(withVeh)) {
            Hash vModel = ENTITY::GET_ENTITY_MODEL(withVeh);
            int pCol = 0, sCol = 0;
            VEHICLE::GET_VEHICLE_COLOURS(withVeh, &pCol, &sCol);
            const char* pl = VEHICLE::GET_VEHICLE_NUMBER_PLATE_TEXT(withVeh);

            int freeSlot = -1;
            for (int i = 0; i < 10; i++) {
                if (!garageCars[i].occupied) { freeSlot = i; break; }
            }
            if (freeSlot != -1) {
                garageCars[freeSlot].occupied = true;
                garageCars[freeSlot].model = vModel;
                garageCars[freeSlot].primaryColor = pCol;
                garageCars[freeSlot].secondaryColor = sCol;
                if (pl) std::strncpy(garageCars[freeSlot].plate, pl, 15);
                SaveProgress();
                ENTITY::SET_ENTITY_AS_MISSION_ENTITY(withVeh, TRUE, TRUE);
                VEHICLE::DELETE_VEHICLE(&withVeh);
                SpawnShopEntities();
                Notify("~g~Da cat xe Tuners vao Auto Shop!");
            }
        }

        ENTITY::SET_ENTITY_COORDS(playerPed, -1357.894f, 168.39f, -99.77f, FALSE, FALSE, FALSE, TRUE);
        ENTITY::SET_ENTITY_HEADING(playerPed, 180.0f);
        scriptWait(400);
        CAM::DO_SCREEN_FADE_IN(500);
    }

    inline void ExitAutoShop(Vehicle driveOutVeh = 0, int slotIdx = -1) {
        if (ownedShopIndex < 0 || ownedShopIndex >= 5) return;
        Ped playerPed = PLAYER::PLAYER_PED_ID();
        CAM::DO_SCREEN_FADE_OUT(500);
        scriptWait(600);

        inShop = false;
        const AutoShopLocation& shop = kAutoShops[ownedShopIndex];

        if (driveOutVeh != 0 && slotIdx >= 0 && slotIdx < 10) {
            ShopCar sc = garageCars[slotIdx];
            DespawnShopEntities();
            STREAMING::REQUEST_MODEL(sc.model);
            int t = 0; while (!STREAMING::HAS_MODEL_LOADED(sc.model) && t < 30) { scriptWait(10); t++; }
            if (STREAMING::HAS_MODEL_LOADED(sc.model)) {
                Vehicle outV = VEHICLE::CREATE_VEHICLE(sc.model, shop.vehOut.x, shop.vehOut.y, shop.vehOut.z, shop.vehOutHeading, TRUE, TRUE);
                if (ENTITY::DOES_ENTITY_EXIST(outV)) {
                    VEHICLE::SET_VEHICLE_COLOURS(outV, sc.primaryColor, sc.secondaryColor);
                    VEHICLE::SET_VEHICLE_NUMBER_PLATE_TEXT(outV, sc.plate);
                    VEHICLE::SET_VEHICLE_ON_GROUND_PROPERLY(outV);
                    PED::SET_PED_INTO_VEHICLE(playerPed, outV, -1);
                }
                STREAMING::SET_MODEL_AS_NO_LONGER_NEEDED(sc.model);
            }
        } else {
            DespawnShopEntities();
            ENTITY::SET_ENTITY_COORDS(playerPed, shop.doorEnter.x, shop.doorEnter.y, shop.doorEnter.z, FALSE, FALSE, FALSE, TRUE);
            ENTITY::SET_ENTITY_HEADING(playerPed, shop.doorHeading);
        }

        scriptWait(400);
        CAM::DO_SCREEN_FADE_IN(500);
    }

    inline void DrawMenuBox(const char* title, const std::vector<std::string>& items, int cursor) {
        float x = 0.16f, y = 0.18f, w = 0.28f, rowH = 0.036f;
        GRAPHICS::DRAW_RECT(x, y - rowH * 0.5f, w, rowH * 1.2f, 20, 20, 30, 230);
        UI::SET_TEXT_FONT(1);
        UI::SET_TEXT_SCALE(0.45f, 0.45f);
        UI::SET_TEXT_COLOUR(255, 200, 0, 255);
        UI::_SET_TEXT_ENTRY((char*)"STRING");
        UI::_ADD_TEXT_COMPONENT_STRING((char*)title);
        UI::_DRAW_TEXT(x - w * 0.46f, y - rowH * 0.85f);

        for (size_t i = 0; i < items.size(); i++) {
            float ry = y + rowH * (float)i + rowH * 0.5f;
            bool sel = ((int)i == cursor);
            if (sel) GRAPHICS::DRAW_RECT(x, ry, w, rowH, 255, 200, 0, 220);
            else GRAPHICS::DRAW_RECT(x, ry, w, rowH, 10, 10, 15, 200);

            UI::SET_TEXT_FONT(0);
            UI::SET_TEXT_SCALE(0.32f, 0.32f);
            if (sel) UI::SET_TEXT_COLOUR(0, 0, 0, 255);
            else UI::SET_TEXT_COLOUR(240, 240, 240, 255);
            UI::_SET_TEXT_ENTRY((char*)"STRING");
            UI::_ADD_TEXT_COMPONENT_STRING((char*)items[i].c_str());
            UI::_DRAW_TEXT(x - w * 0.46f, ry - rowH * 0.32f);
        }
    }

    inline void HandleShopMenus(Ped playerPed) {
        if (menuState == SMENU_NONE) return;

        bool up = CONTROLS::IS_CONTROL_JUST_PRESSED(2, 172) != FALSE;
        bool down = CONTROLS::IS_CONTROL_JUST_PRESSED(2, 173) != FALSE;
        bool accept = CONTROLS::IS_CONTROL_JUST_PRESSED(2, 176) != FALSE;
        bool back = CONTROLS::IS_CONTROL_JUST_PRESSED(2, 177) != FALSE;

        std::vector<std::string> rows;
        const char* title = "AUTO SHOP";

        if (menuState == SMENU_BUY_SHOP) {
            title = "MUA TIEM DO XE AUTO SHOP";
            for (int i = 0; i < 5; i++) {
                char buf[96];
                std::snprintf(buf, sizeof(buf), "%s - $%d%s", kAutoShops[i].name, kAutoShops[i].price, (ownedShopIndex == i) ? " [DA SO HUU]" : "");
                rows.push_back(buf);
            }
        } else if (menuState == SMENU_CUSTOMIZE) {
            title = "TUY CHINH NOI THAT XUONG";
            char b1[64], b2[64], b3[64], b4[64], b5[64], b6[64];
            std::snprintf(b1, sizeof(b1), "Phong cach tuong: Kieu %d/9 ($350,000)", interiorStyle);
            std::snprintf(b2, sizeof(b2), "Mau son chi tiet: Mau %d/9 ($187,500)", interiorTint + 1);
            std::snprintf(b3, sizeof(b3), "Phong ngu ca nhan: %s", hasBedroom ? "DA MUA" : "$340,000");
            std::snprintf(b4, sizeof(b4), "Cau nang thu 2: %s", hasSecondLift ? "DA MUA" : "$660,000");
            std::snprintf(b5, sizeof(b5), "Thue Tho may A: %s", hasStaffA ? "DA THUE" : "$385,000");
            std::snprintf(b6, sizeof(b6), "Thue Tho may B: %s", hasStaffB ? "DA THUE" : "$385,000");
            rows = {b1, b2, b3, b4, b5, b6};
        } else if (menuState == SMENU_BOARD_MAIN) {
            title = "BANG KE HOACH HOP DONG";
            if (!completedImpoundedCar) {
                rows.push_back("Setup: Impounded Car ($10,000) [BAT DAU]");
            } else {
                for (int c = CONTRACT_UNION_DEPOSITORY; c <= CONTRACT_DATA_CONTRACT; c++) {
                    bool done = (completedContractsMask & (1 << c)) != 0;
                    std::string line = GetContractName(c);
                    if (done) line += " [DA HOAN THANH]";
                    rows.push_back(line);
                }
            }
        } else if (menuState == SMENU_BOARD_CONTRACT_DETAIL) {
            title = GetContractName(selectedContractIdx);
            bool p1 = (prep1DoneMask & (1 << selectedContractIdx)) != 0;
            bool p2 = (prep2DoneMask & (1 << selectedContractIdx)) != 0;
            rows.push_back(p1 ? "1. Nhiem vu Chuan bi 1 [DA XONG]" : "1. Bat dau Chuan bi 1 ($10,000)");
            rows.push_back(p2 ? "2. Nhiem vu Chuan bi 2 [DA XONG]" : "2. Bat dau Chuan bi 2 ($10,000)");
            rows.push_back((p1 && p2) ? "3. BAT DAU PHI VU CHINH (FINALE)" : "3. Phi vu chinh [Can xong Prep 1 & 2]");
        } else if (menuState == SMENU_GARAGE_MGMT) {
            title = "QUAN LY GARA 10 XE TUNERS";
            for (int i = 0; i < 10; i++) {
                char buf[64];
                if (garageCars[i].occupied) std::snprintf(buf, sizeof(buf), "O %d: [%s] (Xoa xe)", i + 1, garageCars[i].plate);
                else std::snprintf(buf, sizeof(buf), "O %d: (Trong)", i + 1);
                rows.push_back(buf);
            }
        }

        if (rows.empty()) { menuState = SMENU_NONE; return; }
        if (up) menuCursor = (menuCursor - 1 + (int)rows.size()) % (int)rows.size();
        if (down) menuCursor = (menuCursor + 1) % (int)rows.size();

        DrawMenuBox(title, rows, menuCursor);

        if (back) {
            if (menuState == SMENU_BOARD_CONTRACT_DETAIL) {
                menuState = SMENU_BOARD_MAIN;
                menuCursor = 0;
            } else {
                menuState = SMENU_NONE;
            }
            return;
        }

        if (accept) {
            if (menuState == SMENU_BUY_SHOP) {
                int idx = menuCursor;
                if (ownedShopIndex == idx) {
                    Notify("~y~Ban da so huu tiem do xe nay!");
                } else if (GetCash(playerPed) >= kAutoShops[idx].price) {
                    AddCash(playerPed, -kAutoShops[idx].price);
                    ownedShopIndex = idx;
                    SaveProgress();
                    RefreshBlips();
                    menuState = SMENU_NONE;
                    Notify("~g~Da mua thanh cong Auto Shop!");
                } else {
                    Notify("~r~Khong du tien mua Auto Shop!");
                }
            } else if (menuState == SMENU_CUSTOMIZE) {
                if (menuCursor == 0 && GetCash(playerPed) >= 350000) {
                    AddCash(playerPed, -350000);
                    interiorStyle = (interiorStyle % 9) + 1;
                    ApplyInteriorCustomization();
                    SaveProgress();
                } else if (menuCursor == 1 && GetCash(playerPed) >= 187500) {
                    AddCash(playerPed, -187500);
                    interiorTint = (interiorTint + 1) % 9;
                    ApplyInteriorCustomization();
                    SaveProgress();
                } else if (menuCursor == 2 && !hasBedroom && GetCash(playerPed) >= 340000) {
                    AddCash(playerPed, -340000);
                    hasBedroom = true;
                    ApplyInteriorCustomization();
                    SaveProgress();
                } else if (menuCursor == 3 && !hasSecondLift && GetCash(playerPed) >= 660000) {
                    AddCash(playerPed, -660000);
                    hasSecondLift = true;
                    ApplyInteriorCustomization();
                    SaveProgress();
                } else if (menuCursor == 4 && !hasStaffA && GetCash(playerPed) >= 385000) {
                    AddCash(playerPed, -385000);
                    hasStaffA = true;
                    SpawnShopEntities();
                    SaveProgress();
                } else if (menuCursor == 5 && !hasStaffB && GetCash(playerPed) >= 385000) {
                    AddCash(playerPed, -385000);
                    hasStaffB = true;
                    SpawnShopEntities();
                    SaveProgress();
                } else {
                    Notify("~r~Khong du tien hoac da mua nang cap nay!");
                }
            } else if (menuState == SMENU_BOARD_MAIN) {
                if (!completedImpoundedCar) {
                    activeContract = CONTRACT_IMPOUNDED_CAR;
                    activeStageType = 1;
                    missionSubStage = 1.0f;
                    isMissionRunning = true;
                    menuState = SMENU_NONE;
                    ExitAutoShop();
                    Subtitle("Di toi ~y~Don canh sat Vespucci~w~ cuop lai xe cua Sessanta.", 4000);
                } else {
                    selectedContractIdx = CONTRACT_UNION_DEPOSITORY + menuCursor;
                    menuState = SMENU_BOARD_CONTRACT_DETAIL;
                    menuCursor = 0;
                }
            } else if (menuState == SMENU_BOARD_CONTRACT_DETAIL) {
                bool p1 = (prep1DoneMask & (1 << selectedContractIdx)) != 0;
                bool p2 = (prep2DoneMask & (1 << selectedContractIdx)) != 0;
                if (menuCursor == 0 && !p1) {
                    activeContract = (ContractType)selectedContractIdx;
                    activeStageType = 1;
                    missionSubStage = 0.0f;
                    isMissionRunning = true;
                    menuState = SMENU_NONE;
                    ExitAutoShop();
                } else if (menuCursor == 1 && !p2) {
                    activeContract = (ContractType)selectedContractIdx;
                    activeStageType = 2;
                    missionSubStage = 0.0f;
                    isMissionRunning = true;
                    menuState = SMENU_NONE;
                    ExitAutoShop();
                } else if (menuCursor == 2 && p1 && p2) {
                    activeContract = (ContractType)selectedContractIdx;
                    activeStageType = 3;
                    missionSubStage = 0.0f;
                    isMissionRunning = true;
                    menuState = SMENU_NONE;
                    ExitAutoShop();
                } else {
                    Notify("~y~Hay hoan thanh Prep 1 va Prep 2 truoc!");
                }
            } else if (menuState == SMENU_GARAGE_MGMT) {
                if (garageCars[menuCursor].occupied) {
                    garageCars[menuCursor].occupied = false;
                    SaveProgress();
                    SpawnShopEntities();
                    Notify("~r~Da xoa xe khoi o do!");
                }
            }
        }
    }

    static Vehicle impoundedCar = 0;
    static Blip impoundedBlip = 0;

    inline void TickImpoundedCarMission(Ped playerPed) {
        if (activeContract != CONTRACT_IMPOUNDED_CAR || !isMissionRunning) return;
        Player player = PLAYER::PLAYER_ID();
        Vector3 pos = ENTITY::GET_ENTITY_COORDS(playerPed, TRUE);

        if (missionSubStage == 1.0f) {
            Subtitle("Den ~y~Don canh sat Vespucci~w~ (-1088, -856) lay xe Tailgater S.", 2500);
            if (impoundedBlip == 0) {
                impoundedBlip = UI::ADD_BLIP_FOR_COORD(-1088.5f, -856.2f, 4.8f);
                UI::SET_BLIP_ROUTE(impoundedBlip, TRUE);
            }
            float d = GAMEPLAY::GET_DISTANCE_BETWEEN_COORDS(pos.x, pos.y, pos.z, -1088.5f, -856.2f, 4.8f, TRUE);
            if (d < 85.0f && impoundedCar == 0) {
                Hash h = GAMEPLAY::GET_HASH_KEY((char*)"tailgater2");
                STREAMING::REQUEST_MODEL(h);
                int t = 0; while (!STREAMING::HAS_MODEL_LOADED(h) && t < 30) { scriptWait(10); t++; }
                if (STREAMING::HAS_MODEL_LOADED(h)) {
                    impoundedCar = VEHICLE::CREATE_VEHICLE(h, -1088.5f, -856.2f, 4.8f, 38.0f, TRUE, TRUE);
                    VEHICLE::SET_VEHICLE_COLOURS(impoundedCar, 135, 135);
                    VEHICLE::SET_VEHICLE_DOORS_LOCKED(impoundedCar, 1);
                    if (impoundedBlip != 0) UI::REMOVE_BLIP(&impoundedBlip);
                    impoundedBlip = UI::ADD_BLIP_FOR_ENTITY(impoundedCar);
                    UI::SET_BLIP_SPRITE(impoundedBlip, 326);
                    UI::SET_BLIP_COLOUR(impoundedBlip, 3);
                    STREAMING::SET_MODEL_AS_NO_LONGER_NEEDED(h);
                    missionSubStage = 2.0f;
                }
            }
        } else if (missionSubStage == 2.0f) {
            Subtitle("Cuop lai chiec ~b~Tailgater S~w~ cua Sessanta.", 2500);
            if (impoundedCar != 0 && PED::GET_VEHICLE_PED_IS_IN(playerPed, FALSE) == impoundedCar) {
                PLAYER::SET_PLAYER_WANTED_LEVEL(player, 3, FALSE);
                PLAYER::SET_PLAYER_WANTED_LEVEL_NOW(player, FALSE);
                if (impoundedBlip != 0) UI::REMOVE_BLIP(&impoundedBlip);
                const AutoShopLocation& shop = kAutoShops[ownedShopIndex];
                impoundedBlip = UI::ADD_BLIP_FOR_COORD(shop.vehEnter.x, shop.vehEnter.y, shop.vehEnter.z);
                UI::SET_BLIP_ROUTE(impoundedBlip, TRUE);
                missionSubStage = 3.0f;
            }
        } else if (missionSubStage == 3.0f) {
            if (PLAYER::GET_PLAYER_WANTED_LEVEL(player) > 0) {
                Subtitle("Cat duoi ~r~canh sat~w~!", 2500);
            } else {
                Subtitle("Dua xe cua Sessanta ve ~y~Auto Shop~w~.", 2500);
                const AutoShopLocation& shop = kAutoShops[ownedShopIndex];
                Vector3 cPos = ENTITY::GET_ENTITY_COORDS(impoundedCar, TRUE);
                if (GAMEPLAY::GET_DISTANCE_BETWEEN_COORDS(cPos.x, cPos.y, cPos.z, shop.vehEnter.x, shop.vehEnter.y, shop.vehEnter.z, TRUE) < 6.0f) {
                    if (impoundedBlip != 0) { UI::REMOVE_BLIP(&impoundedBlip); impoundedBlip = 0; }
                    AutoShopCutscenes::StartCutscene(AutoShopCutscenes::CS_IMPOUNDED_OUTRO, impoundedCar);
                    ENTITY::SET_ENTITY_AS_MISSION_ENTITY(impoundedCar, TRUE, TRUE);
                    VEHICLE::DELETE_VEHICLE(&impoundedCar);
                    impoundedCar = 0;
                    completedImpoundedCar = true;
                    isMissionRunning = false;
                    activeContract = CONTRACT_NONE;
                    AddCash(playerPed, 10000);
                    SaveProgress();
                    EnterAutoShop(ownedShopIndex);
                    Notify("~g~Hoan thanh Setup: Impounded Car (+$10,000)! Da mo khoa 8 Hop dong!");
                }
            }
        }
    }

    inline void Init() {
        if (initialized) return;
        LoadProgress();
        RefreshBlips();
        initialized = true;
    }

    inline void Tick() {
        Init();
        AutoShopCutscenes::Tick();

        Ped playerPed = PLAYER::PLAYER_PED_ID();
        if (!ENTITY::DOES_ENTITY_EXIST(playerPed) || ENTITY::IS_ENTITY_DEAD(playerPed)) return;

        TickImpoundedCarMission(playerPed);

        if (menuState != SMENU_NONE) {
            HandleShopMenus(playerPed);
            return;
        }

        Vector3 pos = ENTITY::GET_ENTITY_COORDS(playerPed, TRUE);

        if (!inShop) {
            for (int i = 0; i < 5; i++) {
                float dDoor = GAMEPLAY::GET_DISTANCE_BETWEEN_COORDS(pos.x, pos.y, pos.z, kAutoShops[i].doorEnter.x, kAutoShops[i].doorEnter.y, kAutoShops[i].doorEnter.z, TRUE);
                float dVeh = GAMEPLAY::GET_DISTANCE_BETWEEN_COORDS(pos.x, pos.y, pos.z, kAutoShops[i].vehEnter.x, kAutoShops[i].vehEnter.y, kAutoShops[i].vehEnter.z, TRUE);

                if (dDoor < 20.0f) {
                    GRAPHICS::DRAW_MARKER(1, kAutoShops[i].doorEnter.x, kAutoShops[i].doorEnter.y, kAutoShops[i].doorEnter.z - 1.0f, 0,0,0, 0,0,0, 1.0f,1.0f,0.8f, 0,150,255,160, FALSE,FALSE,2,FALSE,NULL,NULL,FALSE);
                }
                if (dDoor < 1.6f && !PED::IS_PED_IN_ANY_VEHICLE(playerPed, FALSE)) {
                    if (ownedShopIndex == i) {
                        ShowHelp("Bam ~INPUT_CONTEXT~ de vao Auto Shop");
                        if (CONTROLS::IS_CONTROL_JUST_PRESSED(0, 51)) EnterAutoShop(i);
                    } else {
                        ShowHelp("Bam ~INPUT_CONTEXT~ de mua Auto Shop");
                        if (CONTROLS::IS_CONTROL_JUST_PRESSED(0, 51)) {
                            menuState = SMENU_BUY_SHOP;
                            menuCursor = i;
                        }
                    }
                }

                if (ownedShopIndex == i && dVeh < 3.5f && PED::IS_PED_IN_ANY_VEHICLE(playerPed, FALSE) && !isMissionRunning) {
                    Vehicle veh = PED::GET_VEHICLE_PED_IS_IN(playerPed, FALSE);
                    if (IsTunerModel(ENTITY::GET_ENTITY_MODEL(veh))) {
                        ShowHelp("Bam ~INPUT_CONTEXT~ de cat xe vao Auto Shop");
                        if (CONTROLS::IS_CONTROL_JUST_PRESSED(0, 51)) EnterAutoShop(i, veh);
                    } else {
                        ShowHelp("~r~Chi xe thuoc dong Tuners moi duoc cat vao Auto Shop!");
                    }
                }
            }
        } else {
            float dExit = GAMEPLAY::GET_DISTANCE_BETWEEN_COORDS(pos.x, pos.y, pos.z, -1357.894f, 168.39f, -99.77f, TRUE);
            if (dExit < 12.0f) {
                GRAPHICS::DRAW_MARKER(1, -1357.894f, 168.39f, -100.75f, 0,0,0, 0,0,0, 1.2f,1.2f,0.8f, 255,200,0,160, FALSE,FALSE,2,FALSE,NULL,NULL,FALSE);
            }
            if (dExit < 1.8f && !PED::IS_PED_IN_ANY_VEHICLE(playerPed, FALSE)) {
                ShowHelp("Bam ~INPUT_CONTEXT~ de ra khoi Auto Shop");
                if (CONTROLS::IS_CONTROL_JUST_PRESSED(0, 51)) ExitAutoShop();
            }

            if (PED::IS_PED_IN_ANY_VEHICLE(playerPed, FALSE)) {
                Vehicle curV = PED::GET_VEHICLE_PED_IS_IN(playerPed, FALSE);
                for (int i = 0; i < 10; i++) {
                    if (spawnedShopCars[i] == curV) {
                        ShowHelp("Dap ga hoac bam ~INPUT_CONTEXT~ de lai xe ra duong");
                        if (ENTITY::GET_ENTITY_SPEED(curV) > 0.6f || CONTROLS::IS_CONTROL_JUST_PRESSED(0, 51)) {
                            ExitAutoShop(curV, i);
                        }
                        break;
                    }
                }
            }

            float dMgmt = GAMEPLAY::GET_DISTANCE_BETWEEN_COORDS(pos.x, pos.y, pos.z, -1344.73f, 152.57f, -100.19f, TRUE);
            if (dMgmt < 10.0f) {
                GRAPHICS::DRAW_MARKER(1, -1344.73f, 152.57f, -101.15f, 0,0,0, 0,0,0, 1.0f,1.0f,0.8f, 0,150,255,160, FALSE,FALSE,2,FALSE,NULL,NULL,FALSE);
            }
            if (dMgmt < 1.6f && !PED::IS_PED_IN_ANY_VEHICLE(playerPed, FALSE)) {
                ShowHelp("Bam ~INPUT_CONTEXT~ de quan ly 10 o xe Tuners");
                if (CONTROLS::IS_CONTROL_JUST_PRESSED(0, 51)) {
                    menuState = SMENU_GARAGE_MGMT;
                    menuCursor = 0;
                }
            }

            float dBoard = GAMEPLAY::GET_DISTANCE_BETWEEN_COORDS(pos.x, pos.y, pos.z, -1348.811f, 137.73f, -96.12f, TRUE);
            if (dBoard < 10.0f) {
                GRAPHICS::DRAW_MARKER(1, -1348.811f, 137.73f, -97.10f, 0,0,0, 0,0,0, 1.0f,1.0f,0.8f, 0,255,120,160, FALSE,FALSE,2,FALSE,NULL,NULL,FALSE);
            }
            if (dBoard < 1.8f && !PED::IS_PED_IN_ANY_VEHICLE(playerPed, FALSE)) {
                ShowHelp("Bam ~INPUT_CONTEXT~ de mo Bang Ke Hoach Hop Dong");
                if (CONTROLS::IS_CONTROL_JUST_PRESSED(0, 51)) {
                    menuState = SMENU_BOARD_MAIN;
                    menuCursor = 0;
                }
            }

            float dCust = GAMEPLAY::GET_DISTANCE_BETWEEN_COORDS(pos.x, pos.y, pos.z, -1349.902f, 146.08f, -96.12f, TRUE);
            if (dCust < 10.0f) {
                GRAPHICS::DRAW_MARKER(1, -1349.902f, 146.08f, -97.10f, 0,0,0, 0,0,0, 1.0f,1.0f,0.8f, 255,140,0,160, FALSE,FALSE,2,FALSE,NULL,NULL,FALSE);
            }
            if (dCust < 1.6f && !PED::IS_PED_IN_ANY_VEHICLE(playerPed, FALSE)) {
                ShowHelp("Bam ~INPUT_CONTEXT~ de tuy chinh & nang cap Auto Shop");
                if (CONTROLS::IS_CONTROL_JUST_PRESSED(0, 51)) {
                    menuState = SMENU_CUSTOMIZE;
                    menuCursor = 0;
                }
            }
        }
    }

    inline void Shutdown() {
        DespawnShopEntities();
        AutoShopCutscenes::StopAndCleanup();
    }
}
