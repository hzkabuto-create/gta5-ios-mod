#pragma once

#include "core_state.h"

// Yeu cau inc/ headers chuan cua ban port iOS (khong dung HouseMaps.h)
#include "inc/main.h"
#include "inc/natives.h"
#include "inc/types.h"

#include <chrono>
#include <cmath>
#include <functional>
#include <string>
#include <vector>

namespace Chuong2 {

struct ZoneDef {
    std::string id;
    float x = 0.0f;
    float y = 0.0f;
    float z = 0.0f;
    float loadDist = kDefaultLoadDistance;
    float unloadDist = kDefaultUnloadDistance;
    std::vector<std::string> ipls;

    // Callback tuy chon cho tung module (vd: apartments.h, weed_rp.h)
    std::function<void()> onLoad = nullptr;
    std::function<void()> onUnload = nullptr;

    // Trang thai runtime
    bool loaded = false;
    std::vector<Entity> ownedEntities;
};

class ZoneStreamer {
public:
    void RegisterZone(const ZoneDef& zone) {
        zones_.push_back(zone);
    }

    // Chi chay tick kiem tra khoang cach moi kLogicTickIntervalMs (mac dinh 300ms)
    void Tick(GameState& state, bool force = false) {
        using Clock = std::chrono::steady_clock;
        const auto now = Clock::now();
        if (!force && initialized_) {
            const auto elapsed =
                std::chrono::duration_cast<std::chrono::milliseconds>(now - lastTick_).count();
            if (elapsed < kLogicTickIntervalMs) {
                return;
            }
        }
        initialized_ = true;
        lastTick_ = now;

        const Ped player = PLAYER::PLAYER_PED_ID();
        if (!ENTITY::DOES_ENTITY_EXIST(player)) {
            return;
        }
        const Vector3 pos = ENTITY::GET_ENTITY_COORDS(player, true);

        int totalHandles = 0;
        int totalIpls = 0;
        state.activeZoneId.clear();

        for (auto& zone : zones_) {
            const float dist = Distance3D(pos.x, pos.y, pos.z, zone.x, zone.y, zone.z);

            if (!zone.loaded && dist <= zone.loadDist) {
                LoadZone(zone);
            } else if (zone.loaded && dist >= zone.unloadDist) {
                UnloadZone(zone);
            }
            // Vung dem (loadDist < dist < unloadDist): giu nguyen trang thai chong giat

            if (zone.loaded) {
                state.activeZoneId = zone.id;
                totalHandles += static_cast<int>(zone.ownedEntities.size());
                totalIpls += static_cast<int>(zone.ipls.size());
            }
        }

        state.managedHandleCount = totalHandles;
        state.managedIplCount = totalIpls;
    }

    // Gan entity vao zone de duoc don tu dong khi roi xa
    bool TrackEntity(const std::string& zoneId, Entity entity) {
        if (!ENTITY::DOES_ENTITY_EXIST(entity)) {
            return false;
        }
        for (auto& zone : zones_) {
            if (zone.id == zoneId) {
                zone.ownedEntities.push_back(entity);
                return true;
            }
        }
        return false;
    }

    // Thu don sach toan bo zone khi thoat/reset plugin
    void Shutdown(GameState& state) {
        for (auto& zone : zones_) {
            if (zone.loaded || !zone.ownedEntities.empty()) {
                UnloadZone(zone);
            }
        }
        state.activeZoneId.clear();
        state.managedHandleCount = 0;
        state.managedIplCount = 0;
    }

    size_t ZoneCount() const { return zones_.size(); }

private:
    std::vector<ZoneDef> zones_;
    std::chrono::steady_clock::time_point lastTick_{};
    bool initialized_ = false;

    static float Distance3D(float x1, float y1, float z1, float x2, float y2, float z2) {
        const float dx = x1 - x2;
        const float dy = y1 - y2;
        const float dz = z1 - z2;
        return std::sqrt(dx * dx + dy * dy + dz * dz);
    }

    static void LoadZone(ZoneDef& zone) {
        for (const auto& ipl : zone.ipls) {
            if (!ipl.empty() && !STREAMING::IS_IPL_ACTIVE(const_cast<char*>(ipl.c_str()))) {
                STREAMING::REQUEST_IPL(const_cast<char*>(ipl.c_str()));
            }
        }
        if (zone.onLoad) {
            zone.onLoad();
        }
        zone.loaded = true;
    }

    static void UnloadZone(ZoneDef& zone) {
        if (zone.onUnload) {
            zone.onUnload();
        }
        for (Entity& ent : zone.ownedEntities) {
            if (ENTITY::DOES_ENTITY_EXIST(ent)) {
                ENTITY::SET_ENTITY_AS_NO_LONGER_NEEDED(&ent);
                ENTITY::DELETE_ENTITY(&ent);
            }
        }
        zone.ownedEntities.clear();

        for (const auto& ipl : zone.ipls) {
            if (!ipl.empty() && STREAMING::IS_IPL_ACTIVE(const_cast<char*>(ipl.c_str()))) {
                STREAMING::REMOVE_IPL(const_cast<char*>(ipl.c_str()));
            }
        }
        zone.loaded = false;
    }
};

} // namespace Chuong2
