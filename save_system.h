#pragma once

#include "core_state.h"

#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <map>
#include <sstream>
#include <string>

namespace Chuong2 {

class SaveSystem {
public:
    explicit SaveSystem(std::string filePath = kSaveFileName)
        : path_(std::move(filePath)) {}

    const std::string& Path() const { return path_; }

    // Doc file save neu co; neu chua co se tao ban mac dinh save_version=1
    bool Load(GameState& state) {
        std::ifstream in(path_);
        if (!in.is_open()) {
            state.saveVersion = kSaveVersion;
            return Save(state);
        }

        kv_.clear();
        std::string line;
        while (std::getline(in, line)) {
            if (!line.empty() && line.back() == '\r') {
                line.pop_back();
            }
            if (line.empty() || line[0] == '#' || line[0] == ';') {
                continue;
            }
            const size_t eq = line.find('=');
            if (eq == std::string::npos) {
                continue;
            }
            std::string key = Trim(line.substr(0, eq));
            std::string val = Trim(line.substr(eq + 1));
            if (!key.empty()) {
                kv_[key] = val;
            }
        }
        in.close();

        state.saveVersion = ReadInt("save_version", kSaveVersion);
        state.bonusCash = ReadInt64("bonus_cash", state.bonusCash);
        state.ownedApartmentsMask = ReadInt("owned_apartments_mask", state.ownedApartmentsMask);
        state.ownedGaragesMask = ReadInt("owned_garages_mask", state.ownedGaragesMask);
        state.weedLabUnlocked = ReadBool("weed_lab_unlocked", state.weedLabUnlocked);
        state.chapter2Unlocked = ReadBool("chapter2_unlocked", state.chapter2Unlocked);
        state.needs.hunger = ReadFloat("need_hunger", state.needs.hunger);
        state.needs.thirst = ReadFloat("need_thirst", state.needs.thirst);
        state.needs.stress = ReadFloat("need_stress", state.needs.stress);
        state.needs.fuel = ReadFloat("need_fuel", state.needs.fuel);
        state.debugOverlay = ReadBool("debug_overlay", state.debugOverlay);

        return true;
    }

    // Ghi kieu atomic (.tmp -> rename) de chong hong file khi tat app dot ngot.
    // Giu lai cac key chua biet (kv_) de tuong thich nguoc khi nang cap phase sau.
    bool Save(const GameState& state) {
        kv_["save_version"] = std::to_string(kSaveVersion);
        kv_["bonus_cash"] = std::to_string(state.bonusCash);
        kv_["owned_apartments_mask"] = std::to_string(state.ownedApartmentsMask);
        kv_["owned_garages_mask"] = std::to_string(state.ownedGaragesMask);
        kv_["weed_lab_unlocked"] = state.weedLabUnlocked ? "1" : "0";
        kv_["chapter2_unlocked"] = state.chapter2Unlocked ? "1" : "0";
        kv_["need_hunger"] = std::to_string(state.needs.hunger);
        kv_["need_thirst"] = std::to_string(state.needs.thirst);
        kv_["need_stress"] = std::to_string(state.needs.stress);
        kv_["need_fuel"] = std::to_string(state.needs.fuel);
        kv_["debug_overlay"] = state.debugOverlay ? "1" : "0";

        const std::string tmpPath = path_ + ".tmp";
        std::ofstream out(tmpPath, std::ios::trunc);
        if (!out.is_open()) {
            return false;
        }

        out << "# GTA5 iOS - Chuong 2 Life-Sim Save File\n";
        out << "# Khong doi ten key cu de giu tuong thich khi nang cap module.\n";
        for (const auto& entry : kv_) {
            out << entry.first << "=" << entry.second << "\n";
        }
        out.flush();
        if (!out.good()) {
            out.close();
            std::remove(tmpPath.c_str());
            return false;
        }
        out.close();

        // Thay the file goc sau khi ghi xong
        if (std::rename(tmpPath.c_str(), path_.c_str()) != 0) {
            std::remove(path_.c_str());
            return std::rename(tmpPath.c_str(), path_.c_str()) == 0;
        }
        return true;
    }

    // Cho phep module tuong lai luu them key rieng ma khong sua save_system.h
    void SetCustom(const std::string& key, const std::string& value) {
        kv_[key] = value;
    }

    std::string GetCustom(const std::string& key, const std::string& fallback = "") const {
        auto it = kv_.find(key);
        return (it != kv_.end()) ? it->second : fallback;
    }

private:
    std::string path_;
    std::map<std::string, std::string> kv_;

    static std::string Trim(const std::string& s) {
        const size_t start = s.find_first_not_of(" \t");
        if (start == std::string::npos) return "";
        const size_t end = s.find_last_not_of(" \t");
        return s.substr(start, end - start + 1);
    }

    int ReadInt(const std::string& key, int fallback) const {
        auto it = kv_.find(key);
        if (it == kv_.end()) return fallback;
        return std::atoi(it->second.c_str());
    }

    int64_t ReadInt64(const std::string& key, int64_t fallback) const {
        auto it = kv_.find(key);
        if (it == kv_.end()) return fallback;
        return std::strtoll(it->second.c_str(), nullptr, 10);
    }

    float ReadFloat(const std::string& key, float fallback) const {
        auto it = kv_.find(key);
        if (it == kv_.end()) return fallback;
        return std::strtof(it->second.c_str(), nullptr);
    }

    bool ReadBool(const std::string& key, bool fallback) const {
        auto it = kv_.find(key);
        if (it == kv_.end()) return fallback;
        return it->second == "1" || it->second == "true";
    }
};

} // namespace Chuong2
