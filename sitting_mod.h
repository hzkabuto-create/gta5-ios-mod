#pragma once
#include "inc/natives.h"
#include "inc/types.h"
#include "inc/enums.h"
#include "inc/main.h"

namespace SittingMod {
    static int status = -1;
    static int animIndex = 0;
    static Vector3 entryCoords;
    static float attachOffset = 0.5f;
    static Object seatObj = 0;
    static Object propDrink = 0;
    static Object propEat = 0;
    static DWORD stepTimer = 0;
    static DWORD healTimer = 0;

    static const Hash kSeatModels[8] = {
        (Hash)-1631057904, (Hash)-171943901, (Hash)1805980844, (Hash)-403891623,
        (Hash)437354449, (Hash)291348133, (Hash)146905321, (Hash)-741944541
    };

    inline void ShowHelp(const char* text) {
        UI::_SET_TEXT_COMPONENT_FORMAT((char*)"STRING");
        UI::_ADD_TEXT_COMPONENT_STRING((char*)text);
        UI::_DISPLAY_HELP_TEXT_FROM_STRING_LABEL(0, FALSE, TRUE, -1);
    }

    inline void PlayAnimSafe(Ped ped, const char* dict, const char* name, int duration, int flag) {
        STREAMING::REQUEST_ANIM_DICT((char*)dict);
        int tries = 0;
        while (!STREAMING::HAS_ANIM_DICT_LOADED((char*)dict) && tries < 30) {
            scriptWait(10);
            tries++;
        }
        if (STREAMING::HAS_ANIM_DICT_LOADED((char*)dict)) {
            AI::TASK_PLAY_ANIM(ped, (char*)dict, (char*)name, 8.0f, -4.0f, duration, flag, 0.0f, FALSE, FALSE, FALSE);
        }
    }

    inline void CleanupProps() {
        if (ENTITY::DOES_ENTITY_EXIST(propDrink)) {
            ENTITY::DELETE_ENTITY(&propDrink);
            propDrink = 0;
        }
        if (ENTITY::DOES_ENTITY_EXIST(propEat)) {
            ENTITY::DELETE_ENTITY(&propEat);
            propEat = 0;
        }
    }

    inline void Tick() {
        Player player = PLAYER::PLAYER_ID();
        Ped ped = PLAYER::PLAYER_PED_ID();
        if (!ENTITY::DOES_ENTITY_EXIST(ped) || ENTITY::IS_ENTITY_DEAD(ped)) return;

        Vector3 pPos = ENTITY::GET_ENTITY_COORDS(ped, TRUE);

        if (status == -1 && !PED::IS_PED_IN_ANY_VEHICLE(ped, FALSE) && PLAYER::GET_PLAYER_WANTED_LEVEL(player) == 0) {
            for (int i = 0; i < 8; i++) {
                Object obj = OBJECT::GET_CLOSEST_OBJECT_OF_TYPE(pPos.x, pPos.y, pPos.z, 2.0f, kSeatModels[i], FALSE, FALSE, FALSE);
                if (obj && ENTITY::DOES_ENTITY_EXIST(obj)) {
                    ShowHelp("Bam ~INPUT_CONTEXT~ de ngoi xuong.");
                    if (CONTROLS::IS_CONTROL_JUST_PRESSED(0, 51)) {
                        seatObj = obj;
                        status = 0;
                    }
                    break;
                }
            }
        }

        if (status == 0 && ENTITY::DOES_ENTITY_EXIST(seatObj)) {
            Vector3 sPos = ENTITY::GET_ENTITY_COORDS(seatObj, TRUE);
            Vector3 fwd = ENTITY::GET_ENTITY_FORWARD_VECTOR(seatObj);
            float sHead = ENTITY::GET_ENTITY_HEADING(seatObj);

            entryCoords.x = sPos.x + fwd.x * -0.9f;
            entryCoords.y = sPos.y + fwd.y * -0.9f;
            entryCoords.z = sPos.z + fwd.z * -0.9f;

            AI::TASK_GO_STRAIGHT_TO_COORD(ped, entryCoords.x, entryCoords.y, entryCoords.z, 1.0f, 5000, sHead - 180.0f, 0.1f);
            stepTimer = GAMEPLAY::GET_GAME_TIMER();
            status = 1;
        } else if (status == 1 && ENTITY::DOES_ENTITY_EXIST(seatObj)) {
            bool atCoord = (ENTITY::IS_ENTITY_AT_COORD(ped, entryCoords.x, entryCoords.y, entryCoords.z, 1.2f, 1.2f, 1.5f, FALSE, TRUE, 0) != FALSE);
            if (atCoord || (GAMEPLAY::GET_GAME_TIMER() - stepTimer > 2200)) {
                float sHead = ENTITY::GET_ENTITY_HEADING(seatObj);
                ENTITY::SET_ENTITY_HEADING(ped, sHead - 180.0f);
                PlayAnimSafe(ped, "amb@prop_human_seat_chair@male@generic@enter", "enter_forward", -1, 8);
                stepTimer = GAMEPLAY::GET_GAME_TIMER();
                status = 2;
            }
        } else if (status == 2 && ENTITY::DOES_ENTITY_EXIST(seatObj)) {
            if (GAMEPLAY::GET_GAME_TIMER() - stepTimer >= 1000) {
                Hash h = ENTITY::GET_ENTITY_MODEL(seatObj);
                if (h == (Hash)-1631057904) attachOffset = 0.48f;
                else if (h == (Hash)-171943901) attachOffset = 0.04f;
                else if (h == (Hash)291348133) attachOffset = 0.05f;
                else attachOffset = 0.50f;

                ENTITY::ATTACH_ENTITY_TO_ENTITY(ped, seatObj, 0, 0.0f, 0.0f, attachOffset, 0.0f, 0.0f, -180.0f, FALSE, FALSE, FALSE, FALSE, 2, TRUE);
                stepTimer = GAMEPLAY::GET_GAME_TIMER();
                status = 3;
            }
        } else if (status == 3) {
            if (GAMEPLAY::GET_GAME_TIMER() - stepTimer >= 500) {
                PlayAnimSafe(ped, "amb@prop_human_seat_chair@male@generic@base", "base", -1, 9);
                animIndex = 0;
                status = 4;
            }
        } else if (status == 4) {
            ShowHelp("Bam ~INPUT_COVER~ de doi tu the.~n~Bam ~INPUT_CONTEXT~ de dung day.");

            if (GAMEPLAY::GET_GAME_TIMER() > healTimer) {
                healTimer = GAMEPLAY::GET_GAME_TIMER() + 500;
                int hp = ENTITY::GET_ENTITY_HEALTH(ped);
                int maxHp = ENTITY::GET_ENTITY_MAX_HEALTH(ped);
                if (hp < maxHp) ENTITY::SET_ENTITY_HEALTH(ped, hp + 1);
            }

            if (CONTROLS::IS_CONTROL_JUST_PRESSED(0, 44)) {
                animIndex = (animIndex + 1) % 7;
                CleanupProps();
                if (animIndex == 0) PlayAnimSafe(ped, "amb@prop_human_seat_chair@male@generic@base", "base", -1, 9);
                else if (animIndex == 1) PlayAnimSafe(ped, "amb@prop_human_seat_chair@male@left_elbow_on_knee@base", "base", -1, 9);
                else if (animIndex == 2) PlayAnimSafe(ped, "amb@prop_human_seat_chair@male@right_foot_out@base", "base", -1, 9);
                else if (animIndex == 3) PlayAnimSafe(ped, "amb@prop_human_seat_chair@male@recline_b@base_b", "base_b", -1, 9);
                else if (animIndex == 4) PlayAnimSafe(ped, "amb@prop_human_seat_chair@male@elbows_on_knees@base", "base", -1, 9);
                else if (animIndex == 5) {
                    Hash canHash = GAMEPLAY::GET_HASH_KEY((char*)"prop_ld_can_01b");
                    STREAMING::REQUEST_MODEL(canHash);
                    int tries = 0;
                    while (!STREAMING::HAS_MODEL_LOADED(canHash) && tries < 25) { scriptWait(10); tries++; }
                    if (STREAMING::HAS_MODEL_LOADED(canHash)) {
                        propDrink = OBJECT::CREATE_OBJECT(canHash, pPos.x, pPos.y, pPos.z, TRUE, TRUE, FALSE);
                        ENTITY::ATTACH_ENTITY_TO_ENTITY(propDrink, ped, PED::GET_PED_BONE_INDEX(ped, 28422), 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, TRUE, TRUE, FALSE, FALSE, 2, TRUE);
                    }
                    PlayAnimSafe(ped, "amb@prop_human_seat_chair_drink@male@generic@idle_a", "idle_a", -1, 49);
                } else if (animIndex == 6) {
                    Hash foodHash = GAMEPLAY::GET_HASH_KEY((char*)"p_amb_bagel_01");
                    STREAMING::REQUEST_MODEL(foodHash);
                    int tries = 0;
                    while (!STREAMING::HAS_MODEL_LOADED(foodHash) && tries < 25) { scriptWait(10); tries++; }
                    if (STREAMING::HAS_MODEL_LOADED(foodHash)) {
                        propEat = OBJECT::CREATE_OBJECT(foodHash, pPos.x, pPos.y, pPos.z, TRUE, TRUE, FALSE);
                        ENTITY::ATTACH_ENTITY_TO_ENTITY(propEat, ped, PED::GET_PED_BONE_INDEX(ped, 28422), 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, TRUE, TRUE, FALSE, FALSE, 2, TRUE);
                    }
                    PlayAnimSafe(ped, "amb@prop_human_seat_chair_food@male@idle_a", "idle_a", -1, 49);
                }
            }

            if (CONTROLS::IS_CONTROL_JUST_PRESSED(0, 51)) {
                CleanupProps();
                PlayAnimSafe(ped, "amb@prop_human_seat_chair@male@generic@exit", "exit_forward", -1, 8);
                scriptWait(800);
                ENTITY::DETACH_ENTITY(ped, TRUE, TRUE);
                animIndex = 0;
                status = -1;
            }

            if (ENTITY::IS_ENTITY_DEAD(ped) || PED::IS_PED_RAGDOLL(ped)) {
                CleanupProps();
                ENTITY::DETACH_ENTITY(ped, TRUE, TRUE);
                animIndex = 0;
                status = -1;
            }
        }
    }
}
