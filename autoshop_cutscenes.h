#pragma once
#include "inc/natives.h"
#include "inc/types.h"
#include "inc/enums.h"
#include "inc/main.h"
#include <vector>
#include <string>

namespace AutoShopCutscenes {
    enum CutsceneID {
        CS_NONE = -1,
        CS_IMPOUNDED_INTRO = 0,     // TUN_SHOP_INT
        CS_IMPOUNDED_OUTRO,         // TUN_SHOP_EXT
        CS_DELIVER_CUSTOMER_CAR,    // TUN_ASD_EXT
        CS_IAA_CUTSCENE,            // TUNF_IAA_MCS1
        CS_UD_VAULT,                // TUNF_UNI_VLT
        CS_UD_SWAT_ARRIVE,          // TUNF_UNI_SWAT
        CS_END_BAG,                 // TUNF_DRP_BAG
        CS_END_AVI,                 // TUNF_DRP_AVI
        CS_END_CLIENT_HAND          // TUNF_DRP_HAND
    };

    static bool isPlaying = false;
    static CutsceneID currentId = CS_NONE;
    static Vector3 startPos = {};
    static bool teleportBack = false;
    static DWORD invincibilityUntil = 0;
    static Ped dummyPed1 = 0;
    static Ped dummyPed2 = 0;
    static Ped dummyPed3 = 0;
    static Ped dummyClient = 0;

    inline const char* GetCutsceneName(CutsceneID id) {
        switch (id) {
            case CS_IMPOUNDED_INTRO:      return "TUN_SHOP_INT";
            case CS_IMPOUNDED_OUTRO:      return "TUN_SHOP_EXT";
            case CS_DELIVER_CUSTOMER_CAR: return "TUN_ASD_EXT";
            case CS_IAA_CUTSCENE:         return "TUNF_IAA_MCS1";
            case CS_UD_VAULT:             return "TUNF_UNI_VLT";
            case CS_UD_SWAT_ARRIVE:       return "TUNF_UNI_SWAT";
            case CS_END_BAG:              return "TUNF_DRP_BAG";
            case CS_END_AVI:              return "TUNF_DRP_AVI";
            case CS_END_CLIENT_HAND:      return "TUNF_DRP_HAND";
            default:                      return "";
        }
    }

    inline int GetClipEndTime(int clip, CutsceneID id) {
        int total = invoke<int>(0xEE53B14A19E480D4); // GET_CUTSCENE_TOTAL_TIME
        if (id == CS_END_BAG) {
            if (clip == 0) return 0;
            if (clip == 1) return 7500;
            if (clip == 2) return 16000;
            if (clip == 3) return 20000;
            if (clip == 4) return 25000;
        } else if (id == CS_END_CLIENT_HAND) {
            if (clip == 0) return 0;
            if (clip == 1) return 8800;
            if (clip == 2) return 16000;
            if (clip == 3) return 20000;
            if (clip == 4) return 25000;
        }
        return total;
    }

    inline void CleanupDummies() {
        Ped* list[4] = { &dummyPed1, &dummyPed2, &dummyPed3, &dummyClient };
        for (int i = 0; i < 4; i++) {
            if (*list[i] != 0 && ENTITY::DOES_ENTITY_EXIST(*list[i])) {
                ENTITY::SET_ENTITY_AS_MISSION_ENTITY(*list[i], TRUE, TRUE);
                PED::DELETE_PED(list[i]);
            }
            *list[i] = 0;
        }
    }

    inline Ped CreateHiddenDummy(Vector3 pos) {
        Hash mpHash = GAMEPLAY::GET_HASH_KEY((char*)"mp_m_freemode_01");
        STREAMING::REQUEST_MODEL(mpHash);
        int tries = 0;
        while (!STREAMING::HAS_MODEL_LOADED(mpHash) && tries < 30) {
            scriptWait(10);
            tries++;
        }
        Ped p = 0;
        if (STREAMING::HAS_MODEL_LOADED(mpHash)) {
            p = PED::CREATE_PED(4, mpHash, pos.x, pos.y, pos.z, 0.0f, FALSE, TRUE);
            if (ENTITY::DOES_ENTITY_EXIST(p)) {
                ENTITY::SET_ENTITY_VISIBLE(p, FALSE, FALSE);
            }
            STREAMING::SET_MODEL_AS_NO_LONGER_NEEDED(mpHash);
        }
        return p;
    }

    inline void StartCutscene(CutsceneID id, Entity argEnt1 = 0, Ped clientPed = 0, Ped guard1 = 0, Ped guard2 = 0, Vector3 origin = {}, float originHeading = 0.0f, int playbackFlags = 0, int loadFlag = 0) {
        currentId = id;
        const char* name = GetCutsceneName(id);
        if (!name || name[0] == '\0') return;

        if (CUTSCENE::IS_CUTSCENE_PLAYING()) {
            CUTSCENE::STOP_CUTSCENE_IMMEDIATELY();
        }
        scriptWait(200);
        if (CUTSCENE::HAS_CUTSCENE_LOADED()) {
            CUTSCENE::REMOVE_CUTSCENE();
        }
        scriptWait(200);
        CleanupDummies();

        if (loadFlag == 0) {
            CUTSCENE::REQUEST_CUTSCENE((char*)name, 8);
        } else {
            invoke<Void>(0xC23DE0E91C30B58C, (char*)name, playbackFlags, loadFlag); // REQUEST_CUTSCENE_WITH_PLAYBACK_LIST
        }

        DWORD timeout = GAMEPLAY::GET_GAME_TIMER() + 8000;
        while (!CUTSCENE::HAS_CUTSCENE_LOADED() && GAMEPLAY::GET_GAME_TIMER() < timeout) {
            scriptWait(50);
        }

        if (!CUTSCENE::HAS_CUTSCENE_LOADED()) {
            isPlaying = false;
            return;
        }

        Ped playerPed = PLAYER::PLAYER_PED_ID();
        startPos = ENTITY::GET_ENTITY_COORDS(playerPed, TRUE);

        CUTSCENE::REGISTER_ENTITY_FOR_CUTSCENE(playerPed, (Any*)"MP_1", 0, 0, 64);

        Vehicle lastVeh = PED::GET_VEHICLE_PED_IS_IN(playerPed, TRUE);
        if (lastVeh != 0 && ENTITY::DOES_ENTITY_EXIST(lastVeh)) {
            CUTSCENE::REGISTER_ENTITY_FOR_CUTSCENE(lastVeh, (Any*)"MPH_Car", 0, 0, 64);
        }

        dummyPed1 = CreateHiddenDummy(startPos);
        dummyPed2 = CreateHiddenDummy(startPos);
        dummyPed3 = CreateHiddenDummy(startPos);
        if (dummyPed1) CUTSCENE::REGISTER_ENTITY_FOR_CUTSCENE(dummyPed1, (Any*)"MP_2", 0, 0, 64);
        if (dummyPed2) CUTSCENE::REGISTER_ENTITY_FOR_CUTSCENE(dummyPed2, (Any*)"MP_3", 0, 0, 64);
        if (dummyPed3) CUTSCENE::REGISTER_ENTITY_FOR_CUTSCENE(dummyPed3, (Any*)"MP_4", 0, 0, 64);

        if (id == CS_DELIVER_CUSTOMER_CAR && argEnt1 != 0 && ENTITY::DOES_ENTITY_EXIST(argEnt1)) {
            CUTSCENE::REGISTER_ENTITY_FOR_CUTSCENE(argEnt1, (Any*)"Delivery_vehicle", 0, 0, 64);
            Hash custHash = GAMEPLAY::GET_HASH_KEY((char*)"a_m_y_gencaspat_01");
            STREAMING::REQUEST_MODEL(custHash);
            int t = 0;
            while (!STREAMING::HAS_MODEL_LOADED(custHash) && t < 25) { scriptWait(10); t++; }
            if (STREAMING::HAS_MODEL_LOADED(custHash)) {
                dummyClient = PED::CREATE_PED(4, custHash, startPos.x, startPos.y, startPos.z, 0.0f, FALSE, TRUE);
                if (dummyClient) {
                    PED::SET_PED_RANDOM_COMPONENT_VARIATION(dummyClient, FALSE);
                    CUTSCENE::REGISTER_ENTITY_FOR_CUTSCENE(dummyClient, (Any*)"TUN_CUSTO1", 0, 0, 64);
                }
                STREAMING::SET_MODEL_AS_NO_LONGER_NEEDED(custHash);
            }
        } else if ((id == CS_END_BAG || id == CS_END_CLIENT_HAND) && clientPed != 0) {
            CUTSCENE::REGISTER_ENTITY_FOR_CUTSCENE(clientPed, (Any*)"CLIENT", 0, 0, 64);
            if (guard1 != 0) CUTSCENE::REGISTER_ENTITY_FOR_CUTSCENE(guard1, (Any*)"CLIENT_BACKUP_1", 0, 0, 64);
            if (guard2 != 0) CUTSCENE::REGISTER_ENTITY_FOR_CUTSCENE(guard2, (Any*)"CLIENT_BACKUP_2", 0, 0, 64);
        } else if (id == CS_IMPOUNDED_OUTRO && argEnt1 != 0 && ENTITY::DOES_ENTITY_EXIST(argEnt1)) {
            CUTSCENE::REGISTER_ENTITY_FOR_CUTSCENE(argEnt1, (Any*)"Moody_Car", 0, 0, 64);
            ENTITY::SET_ENTITY_VISIBLE(argEnt1, TRUE, FALSE);
        }

        if (origin.x != 0.0f || origin.y != 0.0f || origin.z != 0.0f) {
            CUTSCENE::SET_CUTSCENE_ORIGIN(origin.x, origin.y, origin.z, originHeading, 0);
        }

        scriptWait(100);
        CUTSCENE::START_CUTSCENE(0);

        DWORD startTimeout = GAMEPLAY::GET_GAME_TIMER() + 4000;
        while (!CUTSCENE::IS_CUTSCENE_PLAYING() && GAMEPLAY::GET_GAME_TIMER() < startTimeout) {
            scriptWait(20);
        }
        isPlaying = CUTSCENE::IS_CUTSCENE_PLAYING();
    }

    inline void StopAndCleanup() {
        if (CUTSCENE::IS_CUTSCENE_PLAYING()) {
            CUTSCENE::STOP_CUTSCENE_IMMEDIATELY();
        }
        if (CUTSCENE::HAS_CUTSCENE_LOADED()) {
            CUTSCENE::REMOVE_CUTSCENE();
        }
        CleanupDummies();
        Ped playerPed = PLAYER::PLAYER_PED_ID();
        if (teleportBack && ENTITY::DOES_ENTITY_EXIST(playerPed)) {
            ENTITY::SET_ENTITY_COORDS(playerPed, startPos.x, startPos.y, startPos.z, FALSE, FALSE, FALSE, TRUE);
        }
        ENTITY::SET_ENTITY_VISIBLE(playerPed, TRUE, FALSE);
        invincibilityUntil = GAMEPLAY::GET_GAME_TIMER() + 8000;
        isPlaying = false;
        currentId = CS_NONE;
    }

    inline void Tick() {
        Ped playerPed = PLAYER::PLAYER_PED_ID();
        if (ENTITY::DOES_ENTITY_EXIST(playerPed)) {
            if (invincibilityUntil > GAMEPLAY::GET_GAME_TIMER()) {
                ENTITY::SET_ENTITY_INVINCIBLE(playerPed, TRUE);
            } else if (!isPlaying) {
                ENTITY::SET_ENTITY_INVINCIBLE(playerPed, FALSE);
            }
        }

        if (!isPlaying) return;

        // Bam nut Nhay (INPUT_JUMP = 22) de bo qua cat canh ngay lap tuc
        if (!CUTSCENE::IS_CUTSCENE_PLAYING() || CONTROLS::IS_CONTROL_JUST_PRESSED(0, 22)) {
            StopAndCleanup();
        }
    }
}
