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
constexpr int kRdsPreviewGroups = 16;  // groups ahead that the panel lists

// "0A", "2A", "14B": the type and version of a group, from its block B.
inline std::string rds_group_name(const RdsGroup& group) {
    const unsigned block = static_cast<unsigned>(group.info[1]);
    return std::to_string(block >> 12) + ((block & 0x800U) != 0 ? "B" : "A");
}

// The types of the groups that would go next, taken from a copy of the scheduler: the one of the node does not move.
// "-" when the output is off.
inline std::string rds_groups_ahead(RdsScheduler copy, int count = kRdsPreviewGroups) {
    std::string out;
    for (int i = 0; i < count; ++i) {
        const std::optional<RdsGroup> group = copy.next();
        if (!group) break;
        out += (out.empty() ? "" : " ") + rds_group_name(*group);
    }
    return out.empty() ? "-" : out;
}

// A key that the serial port changes one at a time: one of the station with one line in the settings. Those of the
// timetable and of other networks, and the lines that repeat, are changed from the server.
inline bool rds_serial_key(const std::string& key) {
    static const char* const kKeys[] = {
        "pi",        "ps",           "ps_mode",      "scroll_text",    "scroll_step",   "scroll_repeat", "radiotext",
        "rt_ab",     "pty",          "ptyn",         "tp",             "ta",            "music",         "stereo",
        "af",        "clock",        "clock_offset", "artificial_head", "compressed",    "dynamic_pty",   "ecc",
        "lic",       "long_ps",      "rtplus_title", "rtplus_artist",  "schedule",      "now_playing",   "uecp",
        "tmc",       "ews",          "ews_alarm"};
    for (const char* one : kKeys) {
        if (key == one) return true;
    }
    return false;
}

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

    // An emergency warning or its test held by the node is an alarm of the node, so that the server shows it.
    std::vector<NodeAlarm> alarms() override {
        const std::lock_guard<std::mutex> lock(mutex_);
        const RdsAlarm alarm = alarm_in_use();
        NodeAlarm out;
        out.code = "rds_emergency_warning";
        out.severity = alarm == RdsAlarm::kAlarm ? "critical" : "warning";
        out.message = std::string(alarm == RdsAlarm::kTest ? "Test of the emergency warning" : "Emergency warning") +
                      " in the RDS settings of the node; the subcarrier is not generated";
        out.active = alarm != RdsAlarm::kOff;
        return {out};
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

    // "sim", "sim off|normal|traffic", "rds" and "rds set <key> [value]" on the serial port.
    bool command(const std::string& line, std::string& answer) {
        if (line == "rds" || line.rfind("rds ", 0) == 0) {
            answer = serial_rds(line);
            return true;
        }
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
        const std::vector<RdsAnswer> given =
            orders_.handle({order.name, settings != nullptr ? *settings : "", order.expires_ms});
        for (const RdsAnswer& answer : given) answers.push_back({answer.result, answer.reason});
        note("server", given);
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
            if (!refused_.empty()) out.readings.push_back({"last_refused", refused_, "warn"});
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
                        {"ews_alarm", rds_alarm_word(config.ews.alarm), config.ews.warning() ? "alarm" : ""},
                        // Who changed the settings last; "kept" are those found at start.
                        {"last_change", changed_by_, ""},
                        {"next_groups", rds_groups_ahead(*scheduler_), ""}};
        if (!refused_.empty()) out.readings.push_back({"last_refused", refused_, "warn"});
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
                toggle("music", config.music),
                {"pty", "choice", std::to_string(config.pty), pty_choices()},
                {"ptyn", "text", config.ptyn, {}},
                {"af", "text", af_text(config.af), {}},
                // The warning in use, not the kept one: a restart never brings one back.
                {"ews_alarm", "choice", rds_alarm_word(alarm_in_use()), {"off", "test", "alarm"}},
                {"ps_mode", "choice", config.framed ? "frames" : config.scroll ? "scroll" : "static", {"static", "scroll", "frames"}},
                {"ps", "text", config.ps, {}},
                {"radiotext", "text", config.radio_text, {}}};
    }

    // One function at a time, with the rules of an order of the server: kept first, then in use.
    std::string set_control(const std::string& name, const std::string& value) override {
        static const char* const kNames[] = {"schedule", "now_playing", "uecp", "tp", "ta", "clock", "tmc", "ews", "ews_alarm",
                                             "ps_mode", "ps", "radiotext", "music", "pty", "ptyn", "af"};
        bool known = false;
        for (const char* one : kNames) known = known || std::strcmp(one, name.c_str()) == 0;
        if (!known) return "unknown_control";
        // A value is one line of the settings.
        if (value.find_first_of("\r\n") != std::string::npos) return "invalid_value";
        const std::lock_guard<std::mutex> lock(mutex_);
        RdsConfig config;
        std::string text;
        if (!kept(text, config)) return "no_settings";
        return change(text, config, name, value, "panel");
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

    // One key of the kept settings, with the lock held. Empty when the change was taken.
    std::string change(const std::string& text, const RdsConfig& config, const std::string& name, const std::string& value,
                       const char* by) {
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
        const std::vector<RdsAnswer> given = orders_.handle({"rds.apply", next, UINT64_MAX});
        note(by, given);
        std::string refusal;
        for (const RdsAnswer& answer : given) {
            refusal = answer.result == "nack" || answer.result == "failed" ? answer.reason : std::string();
        }
        return refusal;
    }

    // What the panel shows of the last change: who made it, or why it was refused.
    void note(const char* by, const std::vector<RdsAnswer>& given) {
        if (given.empty()) return;
        const RdsAnswer& last = given.back();
        if (last.result == "done") {
            changed_by_ = by;
            refused_.clear();
        } else if (last.result == "nack" || last.result == "failed") {
            refused_ = last.reason;
        }
    }

    // "rds" lists what the node holds; "rds set <key> [value]" changes one thing, without a server.
    std::string serial_rds(const std::string& line) {
        static const char* const kUsage = "rds | rds set <key> [value]";
        if (line == "rds") {
            PanelView view;
            {
                const std::lock_guard<std::mutex> lock(mutex_);
                if (demo_) return "a simulation is on: sim off";
            }
            if (!panel_view(view)) return "this node shows no RDS settings";
            std::string out;
            for (const PanelReading& reading : view.readings) out += reading.name + "=" + reading.value + "\n";
            return out;
        }
        if (line.rfind("rds set ", 0) != 0) return kUsage;
        const std::string rest = line.substr(8);
        const std::size_t space = rest.find(' ');
        const std::string key = rest.substr(0, space);
        const std::string value = space == std::string::npos ? std::string() : rest.substr(space + 1);
        if (!rds_serial_key(key)) return "unknown key; keys of the station in docs/RDS.md";
        // A warning is started only where somebody confirms it: on the panel or from the server.
        if (key == "ews_alarm" && value != "off") return "a warning is started on the panel or from the server";
        const std::lock_guard<std::mutex> lock(mutex_);
        if (store_ == nullptr) return "this node keeps no RDS settings";
        std::string text;
        RdsConfig config;
        // With nothing kept, the first line to give is the PI: the settings begin with it.
        if (!store_->load(text)) {
            if (key != "pi") return "no settings yet: begin with rds set pi XXXX";
            text = "nexuswave-rds=1\n";
        } else {
            config = rds_parse(text).config;
        }
        const std::string refusal = change(text, config, key, value, "serial");
        return refusal.empty() ? "kept and in use: " + key + "=" + value : "not accepted: " + refusal;
    }

    static std::vector<std::string> pty_choices() {
        std::vector<std::string> out;
        for (int i = 0; i < 32; ++i) out.push_back(std::to_string(i));
        return out;
    }

    // "98.7,101.2": the alternative frequencies as the settings write them.
    static std::string af_text(const std::vector<int>& list) {
        std::string out;
        for (const int tenths : list) {
            out += (out.empty() ? "" : ",") + std::to_string(tenths / 10) + "." + std::to_string(tenths % 10);
        }
        return out;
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
    std::string changed_by_ = "kept";
    std::string refused_;
};

}  // namespace nexuswave
