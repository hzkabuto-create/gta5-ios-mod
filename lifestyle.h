#pragma once

#include "core_state.h"
#include "save_system.h"
#include "ui_input.h"

#include "inc/main.h"
#include "inc/natives.h"
#include "inc/types.h"

#include <cmath>
#include <cstdio>
#include <cstring>

// Bat = 1 de dung khoi PTFX goc (scr_mp_house).
// Neu inc/natives.h ban cua ban bao thieu _SET_PTFX_ASSET_NEXT_CALL, doi thanh 0 la build qua ngay.
#ifndef TRUE
#define TRUE 1
#endif
#ifndef FALSE
#define FALSE 0
#endif

#ifndef CHUONG2_ENABLE_PTFX
#define CHUONG2_ENABLE_PTFX 1
#endif

namespace Chuong2 {

// ============================================================================
// CHUONG 2 - PHASE 1.3: HE THONG SINH HOAT (NGOI + UONG + HUT CO KHOI LAP)
// - SUA LOI: Khong tu dung day & khong tat chill cam khi chon do uong / hut thuoc.
// - Khi dang ngoi: dung upper-body anim (flag 49/50) de tay cam ly / dieu thuoc.
// - Khoi PTFX (scr_mp_house) tu dong nha lap moi 4.5 giay trong suot phien hut.
// - Luon don sach entity, PTFX, filter va scripted camera khi dung day / thoat.
// ============================================================================

enum class SitPose : int {
    Chair        = 0,
    Armchair     = 1,
    Bench        = 2,
    Bar          = 3,
    ChairDrink   = 4,
    ChairUpright = 5,
    SunbatheBack = 6,
    Count        = 7
};

enum class DrinkKind : int {
    None   = 0,
    Coffee = 1,
    Whisky = 2,
    Beer   = 3,
    Soda   = 4
};

enum class HighLevel : int {
    None   = 0, // Thuoc la thuong
    Chill  = 1, // DrugsDrivingIn (khuyen nghi voi quantv_ios.rpf)
    Medium = 2, // DrugsMichaelAliensFight
    Strong = 3  // DrugsTrevorClownsFight
};

static const char* const kSitPoseScenarios[static_cast<int>(SitPose::Count)] = {
    "PROP_HUMAN_SEAT_CHAIR",
    "PROP_HUMAN_SEAT_ARMCHAIR",
    "PROP_HUMAN_SEAT_BENCH",
    "PROP_HUMAN_SEAT_BAR",
    "PROP_HUMAN_SEAT_CHAIR_DRINK",
    "PROP_HUMAN_SEAT_CHAIR_UPRIGHT",
    "WORLD_HUMAN_SUNBATHE_BACK"
};

static const char* const kSitPoseLabels[static_cast<int>(SitPose::Count)] = {
    "Ngoi ghe thuong",
    "Ngoi sofa / ghe banh",
    "Ngoi ban cong / ghe dai",
    "Ngoi quay bar",
    "Ngoi cam ly (combo)",
    "Ngoi thang lam viec",
    "Nam thu gian"
};

// Control IDs chuan cam ung / tay cam iOS
constexpr int kCtrlContext = 51;   // E / D-Pad Phai
constexpr int kCtrlJump    = 22;   // Nhay -> dung day nhanh
constexpr int kCtrlSprint  = 21;   // Chay -> dung day nhanh
constexpr int kCtrlUp      = 172;  // Len
constexpr int kCtrlDown    = 173;  // Xuong
constexpr int kCtrlSelect  = 176;  // A / Xac nhan
constexpr int kCtrlCancel  = 177;  // B / Huy / Dong

constexpr int   kRightHandBone     = 28422; // PH_R_Hand
constexpr DWORD kCigDurationMs     = 30000; // 30 giay hut thuoc la thuong
constexpr DWORD kHighDurationMs    = 60000; // 60 giay hut can sa chuan RP
constexpr DWORD kHighFadeMs        = 55000; // bat dau ha hieu ung o giay 55
constexpr DWORD kSmokePuffInterval = 4500;  // moi 4.5s nha khoi 1 lan

class LifestyleSystem {
public:
    void ToggleMenu(GameState& state) {
        if (!menuOpen_) {
            if (!UiInput::CanOpenMenu(state)) return;
            menuOpen_ = true;
            cursor_ = 0;
            UiInput::SetMenuOpen(state, true);
            PlayUiSound("SELECT");
        } else {
            CloseMenu(state);
        }
    }

    void CloseMenu(GameState& state) {
        if (!menuOpen_) return;
        menuOpen_ = false;
        UiInput::SetMenuOpen(state, false);
        PlayUiSound("BACK");
    }

    bool IsMenuOpen() const { return menuOpen_; }
    bool IsSitting() const { return isSitting_; }
    bool IsBusy() const { return isSitting_ || activeDrink_ != DrinkKind::None || isSmoking_; }

    // Goi moi frame trong ScriptMain()
    void Tick(GameState& state, SaveSystem& save) {
        const Ped ped = PLAYER::PLAYER_PED_ID();
        if (!ENTITY::DOES_ENTITY_EXIST(ped)) return;

        const DWORD now = GAMEPLAY::GET_GAME_TIMER();

        // 1. Tu dong thoat tu the ngoi khi nguoi choi bam Nhay / Chay
        if (isSitting_ && !menuOpen_) {
            if (CONTROLS::IS_CONTROL_JUST_PRESSED(0, kCtrlJump) ||
                CONTROLS::IS_CONTROL_JUST_PRESSED(0, kCtrlSprint)) {
                EndSmokeAndHigh(ped, state, save, false);
                ClearHandProp(ped);
                StandUp(ped);
            }
        }

        // 2. Cap nhat khoi thuoc dinh ky & dem gio hieu ung hut (thuoc la 30s / can sa 60s)
        if (isSmoking_) {
            const DWORD elapsed = now - smokeStartMs_;
            if (now - lastPuffMs_ >= kSmokePuffInterval) {
                lastPuffMs_ = now;
                SpawnSmokePtfx(ped);
            }
            if (isHighActive_) {
                if (!highFadeStarted_ && elapsed >= kHighFadeMs) {
                    highFadeStarted_ = true;
                    StopHighScreenEffect(activeHighLevel_, true);
                }
                if (elapsed >= kHighDurationMs) {
                    EndSmokeAndHigh(ped, state, save, true);
                }
            } else if (elapsed >= kCigDurationMs) {
                EndSmokeAndHigh(ped, state, save, true);
            }
        }

        // 3. Xu ly nut bam trong menu Sinh hoat
        if (menuOpen_) {
            HandleMenuInput(ped, state, save);
            DrawMenu(state);
        } else if (activeDrink_ != DrinkKind::None) {
            // Khi dang cam ly ngoai menu (ke ca luc dang ngoi): E nhap ngum, B bo ly
            ShowHelp(isSitting_
                ? "Dang ngoi uong: ~INPUT_CONTEXT~ nhap ngum | ~INPUT_FRONTEND_CANCEL~ bo ly | Nhay de dung"
                : "Dang cam do uong: ~INPUT_CONTEXT~ nhap ngum | ~INPUT_FRONTEND_CANCEL~ bo ly");
            if (CONTROLS::IS_CONTROL_JUST_PRESSED(0, kCtrlContext)) {
                SipActiveDrink(ped, state, save);
            } else if (CONTROLS::IS_CONTROL_JUST_PRESSED(0, kCtrlCancel)) {
                ClearHandProp(ped);
                Notify("~b~Da dat ly xuong.");
            }
        } else if (isSitting_) {
            ShowHelp("Dang ngoi chill: ~INPUT_FRONTEND_CANCEL~ mo lai menu | Nhay/Chay de dung day");
            if (CONTROLS::IS_CONTROL_JUST_PRESSED(0, kCtrlCancel)) {
                menuOpen_ = true;
                cursor_ = 6; // tro thang ve nhom do uong/hut
                UiInput::SetMenuOpen(state, true);
                PlayUiSound("SELECT");
            }
        }
    }

    // Bat dau ngoi theo tu the chon (0 prop ton them)
    void StartSit(Ped ped, SitPose pose) {
        if (!isSitting_) {
            lastStandPos_ = ENTITY::GET_ENTITY_COORDS(ped, TRUE);
            lastStandValid_ = true;
        }
        const int idx = static_cast<int>(pose);
        if (idx < 0 || idx >= static_cast<int>(SitPose::Count)) return;

        ClearHandProp(ped);
        AI::CLEAR_PED_TASKS(ped);
        AI::TASK_START_SCENARIO_IN_PLACE(
            ped, const_cast<char*>(kSitPoseScenarios[idx]), 0, TRUE
        );
        isSitting_ = true;
        activePose_ = pose;

        char msg[96];
        std::snprintf(msg, sizeof(msg), "~g~%s~s~ (bam Nhay/Chay de dung day)", kSitPoseLabels[idx]);
        Notify(msg);
    }

    void StandUp(Ped ped) {
        DestroyChillCam();
        if (!isSitting_) return;
        AI::CLEAR_PED_TASKS(ped);
        isSitting_ = false;
        if (lastStandValid_) {
            ENTITY::SET_ENTITY_COORDS(
                ped, lastStandPos_.x, lastStandPos_.y, lastStandPos_.z,
                FALSE, FALSE, FALSE, FALSE
            );
            lastStandValid_ = false;
        }
        Notify("~b~Da dung day.");
    }

    // Cam ly ca phe / whisky / bia / nuoc ngot tren tay phai (bone 28422)
    // GIU NGUYEN TU THE NGOI VA CHILL CAM NEU DANG NGOI!
    void EquipDrink(Ped ped, DrinkKind kind) {
        ClearHandProp(ped);
        if (kind == DrinkKind::None) return;

        const char* propName = "p_amb_coffeecup_01";
        const char* animDict = "amb@world_human_aa_coffee@base";
        const char* animName = "base";
        float ox = 0.0f, oy = 0.0f, oz = 0.0f;

        switch (kind) {
            case DrinkKind::Coffee:
                propName = "p_amb_coffeecup_01";
                animDict = "amb@world_human_aa_coffee@base";
                animName = "base";
                break;
            case DrinkKind::Whisky:
                propName = "prop_drink_whisky";
                animDict = "amb@world_human_drinking@beer@male@idle_a";
                animName = "idle_a";
                ox = 0.01f; oy = -0.01f; oz = -0.06f;
                break;
            case DrinkKind::Beer:
                propName = "prop_amb_beer_bottle";
                animDict = "amb@world_human_drinking@beer@male@idle_a";
                animName = "idle_a";
                oy = 0.05f;
                break;
            case DrinkKind::Soda:
                propName = "ng_proc_sodacan_01b";
                animDict = "amb@world_human_drinking@coffee@male@idle_a";
                animName = "idle_c";
                ox = -0.01f; oy = -0.08f;
                break;
            default:
                return;
        }

        const bool attached = AttachHandProp(ped, propName, ox, oy, oz, 0.0f, 0.0f, 0.0f);
        if (!attached) return;

        // Flag 49 = upper body + allow secondary loop tren nen ngoi/dung
        LoadAndPlayUpperAnim(ped, animDict, animName, 49);
        activeDrink_ = kind;
        Notify(isSitting_
            ? "~g~Dang ngoi cam ly.~s~ E de nhap ngum, B de bo ly."
            : "~g~Da cam ly.~s~ Bam E de nhap ngum, B de bo ly.");
    }

    void SipActiveDrink(Ped ped, GameState& state, SaveSystem& save) {
        if (activeDrink_ == DrinkKind::None) return;

        switch (activeDrink_) {
            case DrinkKind::Coffee:
                LoadAndPlayUpperAnim(ped, "amb@world_human_drinking@coffee@male@idle_a", "idle_c", 49);
                AddNeeds(state, 0.0f, 18.0f, -6.0f);
                Notify("~b~Ca phe nong: +18 khat, -6 stress");
                break;
            case DrinkKind::Whisky:
                LoadAndPlayUpperAnim(ped, "amb@world_human_drinking@beer@male@idle_a", "idle_a", 49);
                AddNeeds(state, 0.0f, 12.0f, -15.0f);
                ++alcoholSips_;
                if (alcoholSips_ >= 3) {
                    CAM::SHAKE_GAMEPLAY_CAM(const_cast<char*>("DRUNK_SHAKE"), 0.20f);
                }
                Notify("~b~Whisky: +12 khat, -15 stress");
                break;
            case DrinkKind::Beer:
                LoadAndPlayUpperAnim(ped, "amb@world_human_drinking@beer@male@idle_a", "idle_a", 49);
                AddNeeds(state, 0.0f, 10.0f, -10.0f);
                ++alcoholSips_;
                Notify("~b~Bia chai: +10 khat, -10 stress");
                break;
            case DrinkKind::Soda:
                LoadAndPlayUpperAnim(ped, "amb@world_human_drinking@coffee@male@idle_a", "idle_c", 49);
                AddNeeds(state, 0.0f, 22.0f, -3.0f);
                Notify("~b~Nuoc ngot: +22 khat, -3 stress");
                break;
            default:
                break;
        }
        PlayUiSound("SELECT");
        save.Save(state);
    }

    // Bat dau hut thuoc la hoac can sa (GIU NGUYEN TU THE NGOI + CHILL CAM + KHOI LAP 4.5s)
    void StartSmoke(Ped ped, GameState& state, SaveSystem& save, HighLevel level) {
        const bool isWeed = (level != HighLevel::None);
        const DWORD now = GAMEPLAY::GET_GAME_TIMER();

        if (isSitting_) {
            // Giu nguyen scenario ngoi & chill cam, chi gan dieu thuoc vao tay phai + anim upper body
            ClearHandProp(ped);
            AttachHandProp(ped, isWeed ? "prop_sh_joint_01" : "ng_proc_cigarette01a",
                           0.01f, 0.02f, -0.01f, 0.0f, 0.0f, 0.0f);
            LoadAndPlayUpperAnim(ped,
                                 "amb@world_human_aa_smoke@male@idle_a",
                                 isWeed ? "idle_c" : "idle_a",
                                 49);
        } else {
            ClearHandProp(ped);
            char* scenario = const_cast<char*>(isWeed ? "WORLD_HUMAN_SMOKING_POT" : "WORLD_HUMAN_SMOKING");
            AI::CLEAR_PED_TASKS(ped);
            AI::TASK_START_SCENARIO_IN_PLACE(ped, scenario, 0, TRUE);
        }

        // Bat dau khoi PTFX ngay + hen gio nha khoi moi 4.5 giay
        SpawnSmokePtfx(ped);
        isSmoking_ = true;
        smokeStartMs_ = now;
        lastPuffMs_ = now;

        // Giam stress ngay
        AddNeeds(state, 0.0f, 0.0f, isWeed ? -25.0f : -8.0f);
        save.Save(state);

        if (isWeed) {
            StartHighScreenEffect(level);
            CAM::SHAKE_GAMEPLAY_CAM(const_cast<char*>("DRUNK_SHAKE"), 0.15f);
            activeHighLevel_ = level;
            isHighActive_ = true;
            highFadeStarted_ = false;
            Notify(isSitting_
                ? "~p~Dang ngoi chill hut can sa (60s) — -25 stress"
                : "~p~Dang hut can sa (60s) — -25 stress");
        } else {
            Notify(isSitting_
                ? "~b~Dang ngoi hut thuoc la (30s) — -8 stress"
                : "~b~Dang hut thuoc la (30s) — -8 stress");
        }
    }

    // Ngoi dung toa do ghe da chup + goc camera chill 3/4 + mo menu uong/hut
    void StartSeatSpot(GameState& state, float x, float y, float z, float zOffset, float heading, SitPose pose) {
        const Ped ped = PLAYER::PLAYER_PED_ID();
        if (!ENTITY::DOES_ENTITY_EXIST(ped)) return;
        lastStandPos_ = ENTITY::GET_ENTITY_COORDS(ped, TRUE);
        lastStandValid_ = true;

        AI::CLEAR_PED_TASKS_IMMEDIATELY(ped);
        const char* scen = kSitPoseScenarios[static_cast<int>(pose)];
        const float sitZ = z + zOffset;
        AI::TASK_START_SCENARIO_AT_POSITION(
            ped, const_cast<char*>(scen),
            x, y, sitZ, heading,
            0, TRUE, TRUE
        );
        isSitting_ = true;
        activePose_ = pose;
        CreateChillCam(ped, x, y, sitZ, heading);
        if (!menuOpen_) {
            menuOpen_ = true;
            cursor_ = 6; // Mo san o dong "Cam ca phe nong" cho tien chon combo ngoi + uong/hut
            UiInput::SetMenuOpen(state, true);
        }
        PlayUiSound("SELECT");
    }

    // Don sach 100% prop, PTFX, filter, rung camera va chill camera
    void Shutdown(GameState& state) {
        const Ped ped = PLAYER::PLAYER_PED_ID();
        if (ENTITY::DOES_ENTITY_EXIST(ped)) {
            ClearHandProp(ped);
            if (isSitting_) StandUp(ped);
            StopHighScreenEffect(activeHighLevel_, false);
            CAM::STOP_GAMEPLAY_CAM_SHAKING(TRUE);
        }
        DestroyChillCam();
        isSmoking_ = false;
        isHighActive_ = false;
        highFadeStarted_ = false;
        activeHighLevel_ = HighLevel::None;
        alcoholSips_ = 0;
        if (menuOpen_) {
            menuOpen_ = false;
            UiInput::SetMenuOpen(state, false);
        }
    }

private:
    Cam       chillCam_ = 0;

    void CreateChillCam(Ped ped, float x, float y, float z, float headingDeg) {
        DestroyChillCam();
        // Goc camera cheo 3/4 phia truoc-phai de nhin thay nhan vat + ly ca phe/khoi thuoc + view
        const float rad = (headingDeg + 145.0f) * 0.01745329f;
        const float camX = x + std::sin(rad) * 2.1f;
        const float camY = y + std::cos(rad) * 2.1f;
        const float camZ = z + 0.95f;
        Cam c = CAM::CREATE_CAM(const_cast<char*>("DEFAULT_SCRIPTED_CAMERA"), TRUE);
        if (c) {
            CAM::SET_CAM_COORD(c, camX, camY, camZ);
            CAM::POINT_CAM_AT_ENTITY(c, ped, 0.0f, 0.0f, 0.35f, TRUE);
            CAM::SET_CAM_FOV(c, 50.0f);
            CAM::SET_CAM_ACTIVE(c, TRUE);
            CAM::RENDER_SCRIPT_CAMS(TRUE, TRUE, 600, TRUE, FALSE);
            chillCam_ = c;
        }
    }

    void DestroyChillCam() {
        if (chillCam_) {
            CAM::RENDER_SCRIPT_CAMS(FALSE, TRUE, 450, TRUE, FALSE);
            CAM::SET_CAM_ACTIVE(chillCam_, FALSE);
            CAM::DESTROY_CAM(chillCam_, FALSE);
            chillCam_ = 0;
        }
    }

    bool AttachHandProp(Ped ped, const char* propName,
                        float ox, float oy, float oz,
                        float rx, float ry, float rz) {
        const Hash modelHash = GAMEPLAY::GET_HASH_KEY(const_cast<char*>(propName));
        if (!STREAMING::IS_MODEL_IN_CDIMAGE(modelHash)) {
            Notify("~r~Khong tim thay prop trong game.");
            return false;
        }

        STREAMING::REQUEST_MODEL(modelHash);
        int tries = 0;
        while (!STREAMING::HAS_MODEL_LOADED(modelHash) && tries < 50) {
            scriptWait(20);
            ++tries;
        }
        if (!STREAMING::HAS_MODEL_LOADED(modelHash)) {
            Notify("~r~Tai prop bi qua han.");
            return false;
        }

        const Vector3 pos = ENTITY::GET_ENTITY_COORDS(ped, TRUE);
        Object obj = OBJECT::CREATE_OBJECT(modelHash, pos.x, pos.y, pos.z + 0.2f, TRUE, TRUE, FALSE);
        if (obj && ENTITY::DOES_ENTITY_EXIST(obj)) {
            ENTITY::SET_ENTITY_AS_MISSION_ENTITY(obj, TRUE, TRUE);
            const int boneIdx = PED::GET_PED_BONE_INDEX(ped, kRightHandBone);
            ENTITY::ATTACH_ENTITY_TO_ENTITY(
                obj, ped, boneIdx,
                ox, oy, oz, rx, ry, rz,
                TRUE, TRUE, FALSE, TRUE, 1, TRUE
            );
            handProp_ = obj;
            handPropModel_ = modelHash;
        }
        STREAMING::SET_MODEL_AS_NO_LONGER_NEEDED(modelHash);
        return (handProp_ != 0);
    }

    bool      menuOpen_ = false;
    int       cursor_ = 0;

    bool      isSitting_ = false;
    SitPose   activePose_ = SitPose::Chair;
    Vector3   lastStandPos_{};
    bool      lastStandValid_ = false;

    DrinkKind activeDrink_ = DrinkKind::None;
    Object    handProp_ = 0;
    Hash      handPropModel_ = 0;
    int       alcoholSips_ = 0;

    bool      isSmoking_ = false;
    DWORD     smokeStartMs_ = 0;
    DWORD     lastPuffMs_ = 0;

    bool      isHighActive_ = false;
    bool      highFadeStarted_ = false;
    HighLevel activeHighLevel_ = HighLevel::None;

    static constexpr int kMenuItems = 13;

    void HandleMenuInput(Ped ped, GameState& state, SaveSystem& save) {
        if (CONTROLS::IS_CONTROL_JUST_PRESSED(0, kCtrlUp)) {
            cursor_ = (cursor_ - 1 + kMenuItems) % kMenuItems;
            PlayUiSound("NAV_UP_DOWN");
        } else if (CONTROLS::IS_CONTROL_JUST_PRESSED(0, kCtrlDown)) {
            cursor_ = (cursor_ + 1) % kMenuItems;
            PlayUiSound("NAV_UP_DOWN");
        } else if (CONTROLS::IS_CONTROL_JUST_PRESSED(0, kCtrlCancel)) {
            CloseMenu(state);
        } else if (CONTROLS::IS_CONTROL_JUST_PRESSED(0, kCtrlSelect)) {
            PlayUiSound("SELECT");
            ExecuteMenuItem(ped, state, save, cursor_);
            CloseMenu(state);
        }
    }

    void ExecuteMenuItem(Ped ped, GameState& state, SaveSystem& save, int idx) {
        switch (idx) {
            case 0:  StartSit(ped, SitPose::Chair); break;
            case 1:  StartSit(ped, SitPose::Armchair); break;
            case 2:  StartSit(ped, SitPose::Bench); break;
            case 3:  StartSit(ped, SitPose::Bar); break;
            case 4:  StartSit(ped, SitPose::ChairDrink); break;
            case 5:  StartSit(ped, SitPose::SunbatheBack); break;
            case 6:  EquipDrink(ped, DrinkKind::Coffee); break;
            case 7:  EquipDrink(ped, DrinkKind::Whisky); break;
            case 8:  EquipDrink(ped, DrinkKind::Beer); break;
            case 9:  EquipDrink(ped, DrinkKind::Soda); break;
            case 10: StartSmoke(ped, state, save, HighLevel::None); break;
            case 11: StartSmoke(ped, state, save, HighLevel::Chill); break;
            case 12: EndSmokeAndHigh(ped, state, save, false); ClearHandProp(ped); StandUp(ped); break;
            default: break;
        }
    }

    void DrawMenu(const GameState& state) const {
        static const char* const labels[kMenuItems] = {
            "Ngoi ghe thuong",
            "Ngoi sofa / ghe banh",
            "Ngoi ban cong / ghe dai",
            "Ngoi quay bar",
            "Ngoi cam ly (combo)",
            "Nam thu gian",
            "Cam ca phe nong (giu tu the)",
            "Cam whisky (giu tu the)",
            "Cam bia chai (giu tu the)",
            "Cam nuoc ngot (giu tu the)",
            "Hut thuoc la 30s (-8 stress)",
            "Hut can sa Chill 60s (-25 stress)",
            "Dung day & don sach"
        };

        const float cx = 0.16f;
        const float topY = 0.22f;
        const float rowH = 0.032f;
        const float panelW = 0.26f;
        const float headerH = 0.042f;
        const float totalH = headerH + (kMenuItems * rowH) + 0.036f;

        UiInput::DrawPanel(cx, topY + totalH * 0.5f - 0.01f, panelW, totalH, 12, 16, 22, 225);
        UiInput::DrawPanel(cx, topY + 0.012f, panelW, headerH, 28, 92, 148, 240);
        DrawText2D(cx - 0.12f, topY - 0.002f, 0.35f, "CHUONG 2 - SINH HOAT", 255, 255, 255, 255);

        for (int i = 0; i < kMenuItems; ++i) {
            const float ry = topY + headerH + 0.004f + i * rowH;
            if (i == cursor_) {
                UiInput::DrawPanel(cx, ry + rowH * 0.42f, panelW - 0.006f, rowH - 0.002f, 235, 240, 245, 235);
                DrawText2D(cx - 0.12f, ry, 0.28f, labels[i], 15, 18, 24, 255);
            } else {
                DrawText2D(cx - 0.12f, ry, 0.28f, labels[i], 235, 240, 245, 245);
            }
        }

        char status[96];
        std::snprintf(status, sizeof(status), "Khat: %.0f  |  Stress: %.0f", state.needs.thirst, state.needs.stress);
        DrawText2D(cx - 0.12f, topY + headerH + kMenuItems * rowH + 0.008f, 0.25f, status, 160, 220, 255, 240);
    }

    void ClearHandProp(Ped ped) {
        if (handProp_ && ENTITY::DOES_ENTITY_EXIST(handProp_)) {
            ENTITY::DETACH_ENTITY(handProp_, TRUE, TRUE);
            ENTITY::DELETE_ENTITY(&handProp_);
        }
        handProp_ = 0;
        if (handPropModel_) {
            STREAMING::SET_MODEL_AS_NO_LONGER_NEEDED(handPropModel_);
            handPropModel_ = 0;
        }
        if (activeDrink_ != DrinkKind::None) {
            AI::CLEAR_PED_SECONDARY_TASK(ped);
            activeDrink_ = DrinkKind::None;
        }
    }

    void EndSmokeAndHigh(Ped ped, GameState& state, SaveSystem& save, bool notify) {
        StopHighScreenEffect(activeHighLevel_, false);
        CAM::STOP_GAMEPLAY_CAM_SHAKING(TRUE);
        isSmoking_ = false;
        isHighActive_ = false;
        highFadeStarted_ = false;
        activeHighLevel_ = HighLevel::None;
        if (handProp_ && activeDrink_ == DrinkKind::None) {
            ClearHandProp(ped);
        }
#if CHUONG2_ENABLE_PTFX
        STREAMING::_REMOVE_NAMED_PTFX_ASSET(const_cast<char*>("scr_mp_house"));
#endif
        if (ENTITY::DOES_ENTITY_EXIST(ped)) {
            if (isSitting_) AI::CLEAR_PED_SECONDARY_TASK(ped);
            else            AI::CLEAR_PED_TASKS(ped);
        }
        save.Save(state);
        if (notify) {
            Notify("~b~Da hut xong.");
        }
    }

    static void SpawnSmokePtfx(Ped ped) {
#if CHUONG2_ENABLE_PTFX
        char* asset = const_cast<char*>("scr_mp_house");
        STREAMING::REQUEST_NAMED_PTFX_ASSET(asset);
        int tries = 0;
        while (!STREAMING::HAS_NAMED_PTFX_ASSET_LOADED(asset) && tries < 25) {
            scriptWait(10);
            ++tries;
        }
        if (STREAMING::HAS_NAMED_PTFX_ASSET_LOADED(asset)) {
            GRAPHICS::_SET_PTFX_ASSET_NEXT_CALL(asset);
            GRAPHICS::START_PARTICLE_FX_NON_LOOPED_ON_ENTITY(
                const_cast<char*>("scr_sh_cig_exhale_nose"),
                ped, 0.0f, 0.12f, 0.65f, 0.0f, 0.0f, 0.0f,
                1.1f, FALSE, FALSE, FALSE
            );
        }
#else
        (void)ped;
#endif
    }

    static void StartHighScreenEffect(HighLevel level) {
        switch (level) {
            case HighLevel::Chill:
                GRAPHICS::_START_SCREEN_EFFECT(const_cast<char*>("DrugsDrivingIn"), 0, TRUE);
                break;
            case HighLevel::Medium:
                GRAPHICS::_START_SCREEN_EFFECT(const_cast<char*>("DrugsMichaelAliensFight"), 0, TRUE);
                break;
            case HighLevel::Strong:
                GRAPHICS::_START_SCREEN_EFFECT(const_cast<char*>("DrugsTrevorClownsFight"), 0, TRUE);
                break;
            default:
                break;
        }
    }

    static void StopHighScreenEffect(HighLevel level, bool playOut) {
        switch (level) {
            case HighLevel::Chill:
                GRAPHICS::_STOP_SCREEN_EFFECT(const_cast<char*>("DrugsDrivingIn"));
                if (playOut) GRAPHICS::_START_SCREEN_EFFECT(const_cast<char*>("DrugsDrivingOut"), 1500, FALSE);
                break;
            case HighLevel::Medium:
                GRAPHICS::_STOP_SCREEN_EFFECT(const_cast<char*>("DrugsMichaelAliensFight"));
                if (playOut) GRAPHICS::_START_SCREEN_EFFECT(const_cast<char*>("DrugsMichaelAliensFightOut"), 1500, FALSE);
                break;
            case HighLevel::Strong:
                GRAPHICS::_STOP_SCREEN_EFFECT(const_cast<char*>("DrugsTrevorClownsFight"));
                if (playOut) GRAPHICS::_START_SCREEN_EFFECT(const_cast<char*>("DrugsTrevorClownsFightOut"), 1500, FALSE);
                break;
            default:
                break;
        }
    }

    static void LoadAndPlayUpperAnim(Ped ped, const char* dict, const char* anim, int flag) {
        char* d = const_cast<char*>(dict);
        STREAMING::REQUEST_ANIM_DICT(d);
        int tries = 0;
        while (!STREAMING::HAS_ANIM_DICT_LOADED(d) && tries < 40) {
            scriptWait(15);
            ++tries;
        }
        if (STREAMING::HAS_ANIM_DICT_LOADED(d)) {
            AI::TASK_PLAY_ANIM(ped, d, const_cast<char*>(anim), 4.0f, -4.0f, -1, flag, 0.0f, FALSE, FALSE, FALSE);
        }
    }

    static void AddNeeds(GameState& state, float dHunger, float dThirst, float dStress) {
        state.needs.hunger = Clamp0100(state.needs.hunger + dHunger);
        state.needs.thirst = Clamp0100(state.needs.thirst + dThirst);
        state.needs.stress = Clamp0100(state.needs.stress + dStress);
    }

    static float Clamp0100(float v) {
        if (v < 0.0f) return 0.0f;
        if (v > 100.0f) return 100.0f;
        return v;
    }

    static void Notify(const char* msg) {
        UI::_SET_NOTIFICATION_TEXT_ENTRY(const_cast<char*>("STRING"));
        UI::_ADD_TEXT_COMPONENT_STRING(const_cast<char*>(msg));
        UI::_DRAW_NOTIFICATION(FALSE, TRUE);
    }

    static void ShowHelp(const char* msg) {
        UI::_SET_TEXT_COMPONENT_FORMAT(const_cast<char*>("STRING"));
        UI::_ADD_TEXT_COMPONENT_STRING(const_cast<char*>(msg));
        UI::_DISPLAY_HELP_TEXT_FROM_STRING_LABEL(0, FALSE, TRUE, -1);
    }

    static void PlayUiSound(const char* name) {
        AUDIO::PLAY_SOUND_FRONTEND(-1, const_cast<char*>(name), const_cast<char*>("HUD_FRONTEND_DEFAULT_SOUNDSET"), TRUE);
    }

    static void DrawText2D(float x, float y, float scale, const char* text, int r, int g, int b, int a) {
        UI::SET_TEXT_FONT(0);
        UI::SET_TEXT_SCALE(scale, scale);
        UI::SET_TEXT_COLOUR(r, g, b, a);
        UI::SET_TEXT_CENTRE(FALSE);
        UI::_SET_TEXT_ENTRY(const_cast<char*>("STRING"));
        UI::_ADD_TEXT_COMPONENT_STRING(const_cast<char*>(text));
        UI::_DRAW_TEXT(x, y);
    }
};

} // namespace Chuong2
