// NEXUSWAVE-NODE-RDS - what this node adds to the common base: the order "rds.apply" and the settings its panel shows.
// Copyright (C) 2026 JuanenRac (Electro Hobby 3D) <electrohobby3d@gmail.com>. GPL-3.0-or-later.

#pragma once

#include <cstdio>
#include <mutex>
#include <string>
#include <vector>

#include "base/node_link.hpp"
#include "rds_engine.hpp"

namespace nexuswave {

class RdsLinkApp : public NodeApp {
public:
    // scheduler: the one the orders write to; without it the panel shows nothing of this node.
    explicit RdsLinkApp(RdsOrders& orders, const RdsScheduler* scheduler = nullptr) : orders_(orders), scheduler_(scheduler) {}

    // Held while the settings are read or changed; the task of the TCP inputs takes it too.
    std::mutex& guard() { return mutex_; }

    std::vector<std::string> capabilities() override { return {"rds.apply"}; }
    std::vector<std::string> health_messages() override { return {"subcarrier_not_generated"}; }

    bool handle(const NodeOrder& order, std::vector<NodeAnswer>& answers) override {
        if (order.name != "rds.apply") return false;
        const std::string* settings = order.arguments != nullptr ? order.arguments->string_of("settings") : nullptr;
        // The panel reads the settings from another thread.
        const std::lock_guard<std::mutex> lock(mutex_);
        // The link has already judged the time limit.
        for (const RdsAnswer& answer : orders_.handle({order.name, settings != nullptr ? *settings : "", order.expires_ms})) {
            answers.push_back({answer.result, answer.reason});
        }
        return true;
    }

    // The settings in use. They are what the node holds, not a measurement: the subcarrier is not generated.
    bool panel_view(PanelView& out) override {
        if (scheduler_ == nullptr) return false;
        const std::lock_guard<std::mutex> lock(mutex_);
        if (!scheduler_->has_settings()) {
            out.readings = {{"rds_settings", "none", "unknown"}};
            return true;
        }
        const RdsConfig& config = scheduler_->config();
        char pi[8];
        std::snprintf(pi, sizeof pi, "%04X", static_cast<unsigned>(config.pi));
        const auto flag = [](bool on) { return std::string(on ? "yes" : "no"); };
        out.readings = {{"rds_settings", "in_use", "ok"},
                        {"pi", pi, ""},
                        {"ps", config.ps, ""},
                        {"radiotext", config.radio_text, ""},
                        {"pty", std::to_string(config.pty), ""},
                        {"ptyn", config.ptyn, ""},
                        {"tp", flag(config.tp), ""},
                        {"ta", flag(config.ta), ""},
                        {"stereo", flag(config.stereo), ""},
                        {"rds_output", flag(!scheduler_->muted()), ""},
                        {"uecp", flag(config.inputs.uecp), ""},
                        {"now_playing", flag(config.inputs.now_playing), ""},
                        {"schedule", flag(config.schedule), ""}};
        if (!config.long_ps.empty()) out.readings.push_back({"long_ps", config.long_ps, ""});
        // The list of names that was received, in its order: each one with the times it is sent before the next.
        out.readings.push_back({"ps_list", flag(config.framed), ""});
        for (std::size_t i = 0; i < config.ps_frames.size(); ++i) {
            out.readings.push_back({"ps_frame_" + std::to_string(i + 1),
                                    config.ps_frames[i].text + "  x" + std::to_string(config.ps_frames[i].repeat), ""});
        }
        return true;
    }

private:
    RdsOrders& orders_;
    const RdsScheduler* scheduler_;
    std::mutex mutex_;
};

}  // namespace nexuswave
