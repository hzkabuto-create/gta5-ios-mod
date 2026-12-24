#pragma once
#include "inc/natives.h"
#include "inc/types.h"
#include "inc/enums.h"
#include "inc/main.h"
#include <vector>
#include <string>
#include <unordered_map>
#include <cmath>
#include <cstdio>

namespace FuelMod {
    struct Vec3 { float x, y, z; };

    static const Vec3 kGasStations[23] = {
        {-724.0f, -935.0f, 30.0f}, {-71.0f, -1762.0f, 30.0f}, {265.0f, -1261.0f, 30.0f},
        {819.0f, -1027.0f, 30.0f}, {-2097.0f, -320.0f, 30.0f}, {1212.0f, 2657.0f, 30.0f},
        {2683.0f, 3264.0f, 30.0f}, {-2555.0f, 2334.0f, 30.0f}, {180.0f, 6603.0f, 30.0f},
        {2581.0f, 362.0f, 30.0f}, {1702.0f, 6418.0f, 30.0f}, {-1799.0f, 803.0f, 30.0f},
        {-90.0f, 6415.0f, 30.0f}, {264.0f, 2609.0f, 30.0f}, {50.0f, 2776.0f, 30.0f},
        {2537.0f, 2593.0f, 30.0f}, {1182.0f, -330.0f, 30.0f}, {-526.0f, -1212.0f, 30.0f},
        {1209.0f, -1402.0f, 30.0f}, {2005.0f, 3775.0f, 30.0f}, {621.0f, 269.0f, 30.0f},
        {-1434.0f, -274.0f, 30.0f}, {1687.0f, 4929.0f, 30.0f}
    };

    // Danh sach xe dap de loai tru chuan xac (khong can ham IS_THIS_MODEL_A_BICYCLE)
    static bool IsBicycleModel(Hash model) {
        return model == GAMEPLAY::GET_HASH_KEY((char*)"bmx") ||
               model == GAMEPLAY::GET_HASH_KEY((char*)"cruiser") ||
               model == GAMEPLAY::GET_HASH_KEY((char*)"fixter") ||
               model == GAMEPLAY::GET_HASH_KEY((char*)"scorcher") ||
               model == GAMEPLAY::GET_HASH_KEY((char*)"tribike") ||
               model == GAMEPLAY::GET_HASH_KEY((char*)"tribike2") ||
               model == GAMEPLAY::GET_HASH_KEY((char*)"tribike3");
    }

    static std::unordered_map<std::string, float> carsList;
    static std::vector<Blip> fuelBlips;
    static bool initialized = false;
    static bool refillCar = false;
    static bool inCar = false;
    static int fuelCost = 0;
    static Vehicle currentCar = 0;
    static float currentFuel = 100.0f;
    static float lastVehicleHealth = 1000.0f;
    static bool gastankisDamaged = false;
    static float consMulti = 1.0f;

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

    inline int GetPlayerMoney(Ped playerPed) {
        Hash model = ENTITY::GET_ENTITY_MODEL(playerPed);
        Hash stat = GAMEPLAY::GET_HASH_KEY((char*)"SP0_TOTAL_CASH");
        if (model == GAMEPLAY::GET_HASH_KEY((char*)"player_one")) stat = GAMEPLAY::GET_HASH_KEY((char*)"SP1_TOTAL_CASH");
        else if (model == GAMEPLAY::GET_HASH_KEY((char*)"player_two")) stat = GAMEPLAY::GET_HASH_KEY((char*)"SP2_TOTAL_CASH");
        int cash = 0;
        STATS::STAT_GET_INT(stat, &cash, -1);
        return cash;
    }

    inline void AddPlayerMoney(Ped playerPed, int amount) {
        Hash model = ENTITY::GET_ENTITY_MODEL(playerPed);
        Hash stat = GAMEPLAY::GET_HASH_KEY((char*)"SP0_TOTAL_CASH");
        if (model == GAMEPLAY::GET_HASH_KEY((char*)"player_one")) stat = GAMEPLAY::GET_HASH_KEY((char*)"SP1_TOTAL_CASH");
        else if (model == GAMEPLAY::GET_HASH_KEY((char*)"player_two")) stat = GAMEPLAY::GET_HASH_KEY((char*)"SP2_TOTAL_CASH");
        int cash = 0;
        STATS::STAT_GET_INT(stat, &cash, -1);
        int nextCash = cash + amount;
        if (nextCash < 0) nextCash = 0;
        STATS::STAT_SET_INT(stat, nextCash, TRUE);
    }

    inline void DisplayFuelBar() {
        float bgX = 0.085f;
        float bgY = 0.785f;
        float bgW = 0.140f;
        float bgH = 0.012f;

        GRAPHICS::DRAW_RECT(bgX, bgY, bgW, bgH, 0, 0, 0, 140);

        float ratio = currentFuel / 100.0f;
        if (ratio < 0.0f) ratio = 0.0f;
        if (ratio > 1.0f) ratio = 1.0f;

        float barW = (bgW - 0.004f) * ratio;
        float barX = (bgX - (bgW - 0.004f) * 0.5f) + (barW * 0.5f);

        if (currentFuel > 25.0f) {
            GRAPHICS::DRAW_RECT(barX, bgY, barW, bgH - 0.004f, 250, 150, 0, 220);
        } else {
            GRAPHICS::DRAW_RECT(barX, bgY, barW, bgH - 0.004f, 250, 0, 0, 220);
        }
    }

    inline void Init() {
        if (initialized) return;
        STREAMING::REQUEST_ANIM_DICT((char*)"weapon@w_sp_jerrycan");
        for (int i = 0; i < 23; i++) {
            Blip b = UI::ADD_BLIP_FOR_COORD(kGasStations[i].x, kGasStations[i].y, kGasStations[i].z);
            UI::SET_BLIP_SPRITE(b, 361);
            UI::SET_BLIP_SCALE(b, 0.8f);
            UI::SET_BLIP_AS_SHORT_RANGE(b, TRUE);
            UI::BEGIN_TEXT_COMMAND_SET_BLIP_NAME((char*)"STRING");
            UI::_ADD_TEXT_COMPONENT_STRING((char*)"Gas Station");
            UI::END_TEXT_COMMAND_SET_BLIP_NAME(b);
            fuelBlips.push_back(b);
        }
        initialized = true;
    }

    inline void Tick() {
        Init();
        Ped playerPed = PLAYER::PLAYER_PED_ID();
        if (!ENTITY::DOES_ENTITY_EXIST(playerPed) || ENTITY::IS_ENTITY_DEAD(playerPed)) return;

        Vector3 playerPos = ENTITY::GET_ENTITY_COORDS(playerPed, TRUE);

        if (PED::IS_PED_IN_ANY_VEHICLE(playerPed, FALSE)) {
            Vehicle veh = PED::GET_VEHICLE_PED_IS_IN(playerPed, FALSE);
            Hash model = ENTITY::GET_ENTITY_MODEL(veh);
            bool isValid = (VEHICLE::IS_THIS_MODEL_A_CAR(model) != FALSE) ||
                           (VEHICLE::IS_THIS_MODEL_A_QUADBIKE(model) != FALSE) ||
                           (VEHICLE::IS_THIS_MODEL_A_BIKE(model) != FALSE);
            if (!isValid || IsBicycleModel(model)) return;

            if (!inCar || currentCar != veh) {
                inCar = true;
                currentCar = veh;
                const char* platePtr = VEHICLE::GET_VEHICLE_NUMBER_PLATE_TEXT(currentCar);
                std::string plate = platePtr ? platePtr : "DEFAULT";

                if (carsList.find(plate) != carsList.end()) {
                    currentFuel = carsList[plate];
                } else {
                    if (carsList.size() > 32) carsList.clear();
                    float rndFuel = GAMEPLAY::GET_RANDOM_FLOAT_IN_RANGE(50.0f, 100.0f);
                    carsList[plate] = rndFuel;
                    currentFuel = rndFuel;
                }
                gastankisDamaged = false;
                lastVehicleHealth = VEHICLE::GET_VEHICLE_PETROL_TANK_HEALTH(currentCar);
            }

            DisplayFuelBar();

            if (ENTITY::DOES_ENTITY_EXIST(currentCar) && !ENTITY::IS_ENTITY_DEAD(currentCar)) {
                float speed = ENTITY::GET_ENTITY_SPEED(currentCar);
                if (speed < 1.0f && currentFuel > 5.0f && !refillCar) {
                    for (int i = 0; i < 23; i++) {
                        float dist2D = GAMEPLAY::GET_DISTANCE_BETWEEN_COORDS(playerPos.x, playerPos.y, 0.0f, kGasStations[i].x, kGasStations[i].y, 0.0f, FALSE);
                        if (dist2D <= 12.0f) {
                            if (VEHICLE::IS_THIS_MODEL_A_BIKE(model) || VEHICLE::IS_THIS_MODEL_A_QUADBIKE(model)) {
                                fuelCost = (int)std::floor(100.0f - currentFuel) / 2;
                            } else {
                                fuelCost = (int)std::floor(100.0f - currentFuel);
                            }
                            if (fuelCost > 0) {
                                char buf[160];
                                int money = GetPlayerMoney(playerPed);
                                std::snprintf(buf, sizeof(buf), "Bam ~INPUT_VEH_HORN~ de do xang~n~Tien: ~g~$%d~s~ | Gia: ~g~$%d", money, fuelCost);
                                ShowHelp(buf);
                                if (CONTROLS::IS_CONTROL_PRESSED(2, 86)) {
                                    refillCar = true;
                                }
                            }
                        }
                    }
                }

                if (refillCar) {
                    if (currentFuel < 100.0f) {
                        if (GetPlayerMoney(playerPed) >= fuelCost) {
                            currentFuel += 0.4f;
                            if (VEHICLE::GET_IS_VEHICLE_ENGINE_RUNNING(currentCar)) {
                                VEHICLE::SET_VEHICLE_ENGINE_ON(currentCar, FALSE, TRUE, TRUE);
                            }
                        } else {
                            Notify("~r~Khong du tien do xang!");
                            refillCar = false;
                            if (currentFuel > 0.0f) VEHICLE::SET_VEHICLE_ENGINE_ON(currentCar, TRUE, TRUE, FALSE);
                        }
                    } else {
                        currentFuel = 100.0f;
                        char buf[96];
                        std::snprintf(buf, sizeof(buf), "Da do day binh xang~n~Chi phi: ~g~$%d", fuelCost);
                        Notify(buf);
                        AddPlayerMoney(playerPed, -fuelCost);
                        refillCar = false;
                        VEHICLE::SET_VEHICLE_ENGINE_ON(currentCar, TRUE, TRUE, FALSE);
                    }
                }

                if (currentFuel > 0.0f) {
                    float tankHp = VEHICLE::GET_VEHICLE_PETROL_TANK_HEALTH(currentCar);
                    if (tankHp < 650.0f && !gastankisDamaged) {
                        gastankisDamaged = true;
                    }
                    if (gastankisDamaged) {
                        currentFuel -= 0.02f;
                    }
                    if (speed > 1.0f && !gastankisDamaged) {
                        currentFuel -= speed * consMulti / 8000.0f;
                    }
                } else {
                    currentFuel = 0.0f;
                    if (VEHICLE::GET_IS_VEHICLE_ENGINE_RUNNING(currentCar)) {
                        VEHICLE::SET_VEHICLE_ENGINE_ON(currentCar, FALSE, TRUE, TRUE);
                    }
                    UI::_SET_TEXT_ENTRY_2((char*)"STRING");
                    UI::_ADD_TEXT_COMPONENT_STRING((char*)"~r~HET XANG~s~");
                    UI::_DRAW_SUBTITLE_TIMED(1000, 1);
                }
            }
        } else {
            if (inCar && ENTITY::DOES_ENTITY_EXIST(currentCar)) {
                const char* platePtr = VEHICLE::GET_VEHICLE_NUMBER_PLATE_TEXT(currentCar);
                std::string plate = platePtr ? platePtr : "DEFAULT";
                carsList[plate] = currentFuel;
                inCar = false;
            } else if (ENTITY::DOES_ENTITY_EXIST(currentCar)) {
                Hash curWep = WEAPON::GET_SELECTED_PED_WEAPON(playerPed);
                int ammo = WEAPON::GET_AMMO_IN_PED_WEAPON(playerPed, (Hash)883325847); // WEAPON_PETROLCAN
                if (curWep == (Hash)883325847 && ammo > 0) {
                    int boneWheel = ENTITY::GET_ENTITY_BONE_INDEX_BY_NAME(currentCar, (char*)"wheel_lr");
                    int boneTank = ENTITY::GET_ENTITY_BONE_INDEX_BY_NAME(currentCar, (char*)"petroltank_l");
                    Vector3 posWheel = ENTITY::GET_WORLD_POSITION_OF_ENTITY_BONE(currentCar, boneWheel);
                    Vector3 posTank = ENTITY::GET_WORLD_POSITION_OF_ENTITY_BONE(currentCar, boneTank);

                    float d1 = GAMEPLAY::GET_DISTANCE_BETWEEN_COORDS(playerPos.x, playerPos.y, playerPos.z, posWheel.x, posWheel.y, posWheel.z, TRUE);
                    float d2 = GAMEPLAY::GET_DISTANCE_BETWEEN_COORDS(playerPos.x, playerPos.y, playerPos.z, posTank.x, posTank.y, posTank.z, TRUE);

                    if (d1 < 1.7f || d2 < 1.7f) {
                        ShowHelp("Giu ~INPUT_VEH_HORN~ de do xang bang can");
                        DisplayFuelBar();
                        const char* platePtr = VEHICLE::GET_VEHICLE_NUMBER_PLATE_TEXT(currentCar);
                        std::string plate = platePtr ? platePtr : "DEFAULT";
                        if (carsList.find(plate) != carsList.end()) currentFuel = carsList[plate];

                        if (CONTROLS::IS_CONTROL_PRESSED(2, 86) && currentFuel < 100.0f) {
                            currentFuel += 0.1f;
                            WEAPON::SET_PED_AMMO(playerPed, (Hash)883325847, ammo - 8);

                            Vector3 carPos = ENTITY::GET_ENTITY_COORDS(currentCar, TRUE);
                            float heading = GAMEPLAY::GET_HEADING_FROM_VECTOR_2D(carPos.x - playerPos.x, carPos.y - playerPos.y);
                            ENTITY::SET_ENTITY_HEADING(playerPed, heading);

                            if (!ENTITY::IS_ENTITY_PLAYING_ANIM(playerPed, (char*)"weapon@w_sp_jerrycan", (char*)"fire", 3)) {
                                STREAMING::REQUEST_ANIM_DICT((char*)"weapon@w_sp_jerrycan");
                                if (STREAMING::HAS_ANIM_DICT_LOADED((char*)"weapon@w_sp_jerrycan")) {
                                    AI::TASK_PLAY_ANIM(playerPed, (char*)"weapon@w_sp_jerrycan", (char*)"fire", 1.0f, -1.0f, 600, 16, 0.0f, FALSE, FALSE, FALSE);
                                }
                            }
                            carsList[plate] = currentFuel;
                        }
                    }
                }
            }
        }
    }
}
