// NEXUSWAVE-NODE-RDS - what this node adds to the common base: the order "rds.apply" and the settings its panel shows.
// Copyright (C) 2026 JuanenRac (Electro Hobby 3D) <electrohobby3d@gmail.com>. GPL-3.0-or-later.

#pragma once

#include <cstdint>
#include <cstdio>
#include <cstring>
#include <mutex>
#include <optional>
#include <string>
#include <vector>

#include "base/node_link.hpp"
#include "rds_engine.hpp"

namespace nexuswave {

// The settings text with the line "key=value" in place of the one that had that key, or added at the end. The keys of a
// station are whole words at the start of a line: those of the timetable and of other networks begin "slot." and "eon.".
inline std::string rds_with_key(const std::string& text, const std::string& key, const std::string& value) {
    std::string out;
    bool found = false;
    for (std::size_t at = 0; at < text.size();) {
        const std::size_t end = text.find('\n', at);
        std::string line = text.substr(at, end == std::string::npos ? std::string::npos : end - at);
        at = end == std::string::npos ? text.size() : end + 1;
        if (!line.empty() && line.back() == '\r') line.pop_back();
        if (line.compare(0, key.size() + 1, key + "=") == 0) {
            line = key + "=" + value;
            found = true;
        }
        out += line + "\n";
    }
    if (!found) out += key + "=" + value + "\n";
    return out;
}

// The words of the settings text for a warning.
inline const char* rds_alarm_word(RdsAlarm alarm) {
    return alarm == RdsAlarm::kAlarm ? "alarm" : alarm == RdsAlarm::kTest ? "test" : "off";
}

// The made-up station of the simulation. It lives apart from the settings of the node and is never kept.
inline std::string rds_sim_settings(bool traffic) {
    return std::string("nexuswave-rds=1\npi=C000\nps=SIMULATE\nradiotext=Simulation: nothing is on air\ntp=1\nta=") +
           (traffic ? "1" : "0") + "\n";
}

constexpr int kRdsSimGroups = 4;  // groups the simulation makes each time the panel asks

class RdsLinkApp : public NodeApp {
public:
    // scheduler: the one the orders write to; without it the panel shows nothing of this node.
    // store: where the orders keep the settings; without it the panel switches nothing.
    explicit RdsLinkApp(RdsOrders& orders, const RdsScheduler* scheduler = nullptr, RdsStore* store = nullptr)
        : orders_(orders), scheduler_(scheduler), store_(store) {}

    // Held while the settings are read or changed; the task of the TCP inputs takes it too.
    std::mutex& guard() { return mutex_; }

    std::vector<std::string> capabilities() override { return {"rds.apply"}; }
    std::vector<std::string> health_messages() override {
        const std::lock_guard<std::mutex> lock(mutex_);
        std::vector<std::string> out = {"subcarrier_not_generated"};
        if (demo_) out.push_back("simulated_readings");
        return out;
    }

    // A made-up station on a scheduler of its own, to try the node with no settings and no server. Off at every start.
    std::vector<std::string> sim_modes() override { return {"off", "normal", "traffic"}; }

    std::string sim_mode() override {
        const std::lock_guard<std::mutex> lock(mutex_);
        return demo_ ? (demo_traffic_ ? "traffic" : "normal") : "off";
    }

    bool set_sim(const std::string& mode) override {
        if (mode != "off" && mode != "normal" && mode != "traffic") return false;
        const std::lock_guard<std::mutex> lock(mutex_);
        demo_.reset();
        demo_groups_ = 0;
        if (mode == "off") return true;
        demo_traffic_ = mode == "traffic";
        const RdsParseResult read = rds_parse(rds_sim_settings(demo_traffic_));
        demo_.emplace(RdsProfile::kFull);
        if (read.ok && demo_->set_config(read.config).empty()) return true;
        demo_.reset();
        return false;
    }

    // "sim", "sim off|normal|traffic" on the serial port.
    bool command(const std::string& line, std::string& answer) {
        if (line != "sim" && line.rfind("sim ", 0) != 0) return false;
        const std::string word = line.size() > 4 ? line.substr(4) : std::string();
        if (set_sim(word)) {
            answer = word == "off" ? "simulation off" : "SIMULATED station on the panel: nothing is on air";
        } else {
            answer = "sim off | normal | traffic (a made-up station, not kept after a restart)";
        }
        return true;
    }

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
        const std::lock_guard<std::mutex> lock(mutex_);
        if (demo_) {
            simulated(out);
            return true;
        }
        if (scheduler_ == nullptr) return false;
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
                        {"schedule", flag(config.schedule), ""},
                        {"tmc", flag(config.tmc.on), ""},
                        {"ews", flag(config.ews.on), ""},
                        {"ews_alarm", rds_alarm_word(config.ews.alarm), config.ews.warning() ? "alarm" : ""}};
        if (!config.long_ps.empty()) out.readings.push_back({"long_ps", config.long_ps, ""});
        // The list of names that was received, in its order: each one with the times it is sent before the next.
        out.readings.push_back({"ps_list", flag(config.framed), ""});
        for (std::size_t i = 0; i < config.ps_frames.size(); ++i) {
            out.readings.push_back({"ps_frame_" + std::to_string(i + 1),
                                    config.ps_frames[i].text + "  x" + std::to_string(config.ps_frames[i].repeat), ""});
        }
        return true;
    }

    // What the panel switches: the sources that change what is on air, the traffic flags, the clock time, the rotation of
    // the name and the two texts. They show the settings kept in the node, which the server's next order replaces. None
    // until the node has settings.
    std::vector<PanelControl> panel_controls() override {
        const std::lock_guard<std::mutex> lock(mutex_);
        RdsConfig config;
        std::string text;
        if (!kept(text, config)) return {};
        const auto toggle = [](const char* name, bool on) { return PanelControl{name, "switch", on ? "1" : "0", {}}; };
        return {toggle("schedule", config.schedule),
                toggle("now_playing", config.inputs.now_playing),
                toggle("uecp", config.inputs.uecp),
                toggle("tp", config.tp),
                toggle("ta", config.ta),
                toggle("clock", config.clock),
                toggle("tmc", config.tmc.on),
                toggle("ews", config.ews.on),
                // The warning in use, not the kept one: a restart never brings one back.
                {"ews_alarm", "choice", rds_alarm_word(alarm_in_use()), {"off", "test", "alarm"}},
                {"ps_mode", "choice", config.framed ? "frames" : config.scroll ? "scroll" : "static", {"static", "scroll", "frames"}},
                {"ps", "text", config.ps, {}},
                {"radiotext", "text", config.radio_text, {}}};
    }

    // One function at a time, with the rules of an order of the server: kept first, then in use.
    std::string set_control(const std::string& name, const std::string& value) override {
        static const char* const kNames[] = {"schedule", "now_playing", "uecp", "tp", "ta", "clock", "tmc", "ews", "ews_alarm",
                                             "ps_mode", "ps", "radiotext"};
        bool known = false;
        for (const char* one : kNames) known = known || std::strcmp(one, name.c_str()) == 0;
        if (!known) return "unknown_control";
        // A value is one line of the settings.
        if (value.find_first_of("\r\n") != std::string::npos) return "invalid_value";
        const std::lock_guard<std::mutex> lock(mutex_);
        RdsConfig config;
        std::string text;
        if (!kept(text, config)) return "no_settings";
        if (name == "ews_alarm") {
            if (value != "off" && value != "test" && value != "alarm") return "ews_invalid";
            if (value != "off" && !config.ews.on) return "ews_off";
        }
        std::string next = rds_with_key(text, name, value);
        // Changing something else neither starts nor ends a warning, and switching the warnings off ends it.
        if (name != "ews_alarm") {
            const bool stop = name == "ews" && value == "0";
            const RdsAlarm alarm = stop ? RdsAlarm::kOff : alarm_in_use();
            if (alarm != RdsAlarm::kOff || config.ews.alarm != RdsAlarm::kOff) next = rds_with_key(next, "ews_alarm", rds_alarm_word(alarm));
        }
        std::string refusal;
        for (const RdsAnswer& answer : orders_.handle({"rds.apply", next, UINT64_MAX})) {
            refusal = answer.result == "nack" || answer.result == "failed" ? answer.reason : std::string();
        }
        return refusal;
    }

private:
    // What the made-up station holds and the groups its scheduler makes of it.
    void simulated(PanelView& out) {
        char last[20] = "-";
        for (int i = 0; i < kRdsSimGroups; ++i) {
            const std::optional<RdsGroup> group = demo_->next();
            if (!group) break;
            ++demo_groups_;
            std::snprintf(last, sizeof last, "%04X %04X %04X %04X", static_cast<unsigned>(group->info[0]),
                          static_cast<unsigned>(group->info[1]), static_cast<unsigned>(group->info[2]),
                          static_cast<unsigned>(group->info[3]));
        }
        const RdsConfig& config = demo_->config();
        out.simulated = true;
        out.readings = {{"rds_settings", "simulated", "warn"},
                        {"pi", "C000", ""},
                        {"ps", config.ps, ""},
                        {"radiotext", config.radio_text, ""},
                        {"tp", config.tp ? "yes" : "no", ""},
                        {"ta", config.ta ? "yes" : "no", ""},
                        {"groups_made", std::to_string(demo_groups_), ""},
                        {"last_group", last, ""}};
    }

    RdsAlarm alarm_in_use() const {
        return scheduler_ != nullptr && scheduler_->has_settings() ? scheduler_->config().ews.alarm : RdsAlarm::kOff;
    }

    // The settings as they are kept, without what the timetable and the inputs put over them.
    bool kept(std::string& text, RdsConfig& config) {
        if (store_ == nullptr || !store_->load(text)) return false;
        const RdsParseResult read = rds_parse(text);
        config = read.config;
        return read.ok;
    }

    RdsOrders& orders_;
    const RdsScheduler* scheduler_;
    RdsStore* store_;
    std::mutex mutex_;
    std::optional<RdsScheduler> demo_;
    bool demo_traffic_ = false;
    std::uint64_t demo_groups_ = 0;
};

}  // namespace nexuswave
