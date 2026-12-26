// NEXUSWAVE-NODE-RDS - the order "rds.apply" on a simulated node: a store in memory and the real scheduler.
// Copyright (C) 2026 JuanenRac (Electro Hobby 3D) <electrohobby3d@gmail.com>. GPL-3.0-or-later.

#include <cstdio>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>

#include "../core/rds_link_app.hpp"

static int failures = 0;
#define CHECK(condition) \
    do { \
        if (!(condition)) { \
            std::printf("FAIL line %d: %s\n", __LINE__, #condition); \
            ++failures; \
        } \
    } while (false)

using namespace nexuswave;

struct MemoryStore : RdsStore {
    std::string text;
    bool broken = false;

    bool load(std::string& out) override {
        out = text;
        return !text.empty();
    }
    bool save(const std::string& value) override {
        if (broken) return false;
        text = value;
        return true;
    }
};

static std::string vector_file() {
    std::ifstream file(RDS_VECTOR_FILE, std::ios::binary);
    std::ostringstream text;
    text << file.rdbuf();
    return text.str();
}

static RdsOrder apply(const std::string& settings, std::uint64_t expires_ms = 2000) {
    RdsOrder order;
    order.name = "rds.apply";
    order.settings = settings;
    order.expires_ms = expires_ms;
    return order;
}

static bool one(const std::vector<RdsAnswer>& answers, const char* result, const char* reason) {
    return answers.size() == 1 && answers[0].result == result && answers[0].reason == reason;
}

struct Recorder : LinkClient {
    std::vector<std::string> sent;
    bool publish(const std::string&, const std::string& payload, int, bool) override {
        sent.push_back(payload);
        return true;
    }
};

static bool one_done(const std::vector<RdsAnswer>& answers) {
    return answers.size() == 2 && answers[1].result == "done";
}

// The order as the server sends it, through the link of the node.
static void over_the_link() {
    MemoryStore store;
    RdsScheduler scheduler(RdsProfile::kFull);
    RdsOrders orders(scheduler, store);
    RdsLinkApp app(orders);
    Recorder client;
    NodeLink link("rds-1", client, app);
    const auto order = [](const std::string& id, const std::string& arguments) {
        return "{\"schema_version\":\"0.0.1\",\"msg_type\":\"node.command\",\"msg_id\":\"" + id +
               "\",\"timestamp_ms\":1,\"source\":\"nexuswave-server\",\"destination\":\"rds-1\",\"payload\":{\"request_id\":\"" +
               id + "\",\"name\":\"rds.apply\",\"expires_ms\":2000" + arguments + "}}";
    };
    const std::string where = "nexuswave/rds-1/node/command";
    link.on_message(where, order("a", ",\"arguments\":{\"settings\":\"nexuswave-rds=1\\npi=C999\\n\"}"), false, 1, 1000);
    CHECK(client.sent.size() == 2 && client.sent[1].find("\"result\":\"done\"") != std::string::npos);
    CHECK(store.text == "nexuswave-rds=1\npi=C999\n");
    client.sent.clear();
    link.on_message(where, order("b", ""), false, 1, 1000);
    CHECK(client.sent.size() == 1 && client.sent[0].find("settings_unreadable") != std::string::npos);
    client.sent.clear();
    link.on_message(where, order("c", ""), false, 1, 2000);
    CHECK(client.sent.size() == 1 && client.sent[0].find("expired") != std::string::npos);
    CHECK(app.capabilities() == std::vector<std::string>{"rds.apply"});
}

// The panel shows the settings the node holds, and says so when it has none.
static int panel_shows_the_settings() {
    struct Store : RdsStore {
        std::string text;
        bool load(std::string& out) override {
            out = text;
            return !text.empty();
        }
        bool save(const std::string& value) override {
            text = value;
            return true;
        }
    } store;
    RdsScheduler scheduler{RdsProfile::kFull};
    RdsOrders orders(scheduler, store);
    RdsLinkApp app(orders, &scheduler);
    PanelView view;
    if (!app.panel_view(view) || view.simulated || view.readings.size() != 1 || view.readings[0].value != "none") return 1;
    store.text = "nexuswave-rds=1\npi=E201\nps=NEXUS\n";
    if (!orders.restore() || !app.panel_view(view)) return 1;
    if (view.readings.size() != 19 || view.readings[1].value != "E201" || view.readings[2].value != "NEXUS") return 1;
    // The list of names that was received is shown in its order, with the RadioText as sent.
    Json arguments;
    if (!parse_json("{\"settings\":\"nexuswave-rds=1\\npi=C201\\nps=NEXUS\\nradiotext=yes\\nps_mode=frames\\nps_frame=2:NEXUS\\nps_frame=3:WAVE\"}", arguments)) return 1;
    std::vector<NodeAnswer> answers;
    if (!app.handle({"r1", "rds.apply", 0, &arguments}, answers) || !app.panel_view(view)) return 1;
    std::string shown;
    for (const PanelReading& reading : view.readings) shown += reading.name + "=" + reading.value + ";";
    if (shown.find("radiotext=yes;") == std::string::npos || shown.find("ps_list=yes;") == std::string::npos ||
        shown.find("ps_frame_1=NEXUS  x2;ps_frame_2=WAVE  x3;") == std::string::npos) {
        std::printf("FAIL panel: %s\n", shown.c_str());
        return 1;
    }
    RdsLinkApp blind(orders);
    return blind.panel_view(view) ? 1 : 0;
}

// The simulation is a made-up station apart from the settings: nothing is kept and nothing of the node changes.
static int panel_simulation() {
    MemoryStore store;
    RdsScheduler scheduler(RdsProfile::kFull);
    RdsOrders orders(scheduler, store);
    RdsLinkApp app(orders, &scheduler, &store);
    PanelView view;
    CHECK(app.sim_mode() == "off" && app.sim_modes().size() == 3);
    CHECK(!app.set_sim("other"));
    CHECK(app.set_sim("normal") && app.sim_mode() == "normal");
    CHECK(app.panel_view(view) && view.simulated && view.readings.size() == 8);
    CHECK(view.readings[2].value == "SIMULATE" && view.readings[5].value == "no" && view.readings[6].value == "4");
    CHECK(view.readings[7].value.rfind("C000 ", 0) == 0);
    CHECK(app.panel_view(view) && view.readings[6].value == "8");
    CHECK(app.health_messages().size() == 2);
    CHECK(!scheduler.has_settings() && store.text.empty());
    std::string answer;
    CHECK(app.command("sim traffic", answer) && app.sim_mode() == "traffic");
    CHECK(app.panel_view(view) && view.readings[5].value == "yes");
    CHECK(app.command("sim off", answer) && app.sim_mode() == "off");
    view = PanelView{};
    CHECK(app.panel_view(view) && !view.simulated && view.readings.size() == 1 && app.health_messages().size() == 1);
    CHECK(!app.command("identify", answer));
    return 0;
}

// The panel switches the functions of the node over the settings it keeps.
static int panel_switches() {
    MemoryStore store;
    RdsScheduler scheduler(RdsProfile::kFull);
    RdsOrders orders(scheduler, store);
    RdsLinkApp app(orders, &scheduler, &store);
    CHECK(app.panel_controls().empty());
    CHECK(app.set_control("ta", "1") == "no_settings");
    CHECK(one_done(orders.handle(apply("nexuswave-rds=1\npi=C999\nps=RADIO\n"))));
    const auto value = [&app](const std::string& name) {
        for (const PanelControl& control : app.panel_controls()) {
            if (control.name == name) return control.value;
        }
        return std::string("?");
    };
    CHECK(app.panel_controls().size() == 16 && value("ta") == "0" && value("ps") == "RADIO" && value("ps_mode") == "static");
    CHECK(app.set_control("ta", "1") == "ta_without_tp" && value("ta") == "0");
    CHECK(app.set_control("tp", "1").empty() && app.set_control("ta", "1").empty() && value("ta") == "1" && scheduler.config().ta);
    CHECK(app.set_control("ps", "NEWS").empty() && scheduler.config().ps == "NEWS");
    CHECK(app.set_control("radiotext", "Hello = world").empty() && value("radiotext") == "Hello = world");
    CHECK(app.set_control("uecp", "1").empty() && scheduler.config().inputs.uecp);
    CHECK(app.set_control("uecp", "0").empty() && !scheduler.config().inputs.uecp);
    // Refused values change nothing, kept or in use.
    const std::string before = store.text;
    CHECK(app.set_control("ta", "yes") == "settings_unreadable");
    CHECK(!app.set_control("ps", "A NAME THAT IS TOO LONG").empty());
    CHECK(!app.set_control("ps_mode", "frames").empty());
    CHECK(app.set_control("ps", "A\npi=1234") == "invalid_value");
    CHECK(app.set_control("pi", "1234") == "unknown_control");
    CHECK(store.text == before && value("ps") == "NEWS");
    // Traffic messages and warnings: off as delivered; traffic messages need their location table.
    CHECK(value("tmc") == "0" && value("ews") == "0" && value("ews_alarm") == "off");
    CHECK(app.set_control("tmc", "1") == "tmc_invalid");
    CHECK(app.set_control("ews_alarm", "alarm") == "ews_off");
    CHECK(app.set_control("ews", "1").empty() && app.set_control("ews_alarm", "maybe") == "ews_invalid");
    CHECK(app.set_control("ews_alarm", "test").empty() && value("ews_alarm") == "test" && scheduler.config().ews.warning());
    CHECK(app.set_control("clock", "1").empty() && value("ews_alarm") == "test");  // another change leaves it
    CHECK(app.set_control("ews", "0").empty() && value("ews_alarm") == "off" && !scheduler.config().ews.warning());
    CHECK(app.set_control("ews", "1").empty() && value("ews_alarm") == "off");
    // After a restart the warning is not on air, and changing something else does not bring it back.
    CHECK(app.set_control("ews_alarm", "alarm").empty());
    {
        RdsScheduler after(RdsProfile::kFull);
        RdsOrders again(after, store);
        RdsLinkApp fresh(again, &after, &store);
        CHECK(again.restore() && !after.config().ews.warning());
        CHECK(fresh.set_control("clock", "0").empty() && !after.config().ews.warning());
        CHECK(store.text.find("ews_alarm=off") != std::string::npos);
    }
    CHECK(app.set_control("ews_alarm", "off").empty());
    // The time limit of a warning is taken from the settings, and a change on the panel keeps it.
    CHECK(one_done(orders.handle(apply(store.text + "ews_max_min=15\n"))));
    CHECK(scheduler.config().ews.max_min == 15);
    CHECK(app.set_control("clock", "1").empty() && scheduler.config().ews.max_min == 15);
    store.broken = true;
    CHECK(app.set_control("ta", "0") == "not_saved" && scheduler.config().ta);
    CHECK(rds_with_key("nexuswave-rds=1\r\nslot.ps=A\nps=B\n", "ps", "C") == "nexuswave-rds=1\nslot.ps=A\nps=C\n");
    return 0;
}

static std::string reading(RdsLinkApp& app, const std::string& name) {
    PanelView view;
    if (app.panel_view(view)) {
        for (const PanelReading& one_reading : view.readings) {
            if (one_reading.name == name) return one_reading.value;
        }
    }
    return "?";
}

// The groups ahead and who changed the settings last.
static void panel_tells_more() {
    MemoryStore store;
    RdsScheduler scheduler(RdsProfile::kFull);
    RdsOrders orders(scheduler, store);
    RdsLinkApp app(orders, &scheduler, &store);
    NodeOrder order;
    order.name = "rds.apply";
    std::vector<NodeAnswer> answers;
    CHECK(app.handle(order, answers) && reading(app, "last_refused") == "settings_unreadable");
    Json arguments;
    CHECK(parse_json("{\"settings\":\"nexuswave-rds=1\\npi=C999\\nps=RADIO\\nradiotext=Hello\\n\"}", arguments));
    order.arguments = &arguments;
    order.expires_ms = 2000;
    CHECK(app.handle(order, answers) && answers.back().result == "done");
    CHECK(reading(app, "last_change") == "server" && reading(app, "last_refused") == "?");

    // The list is what the node sends next, and asking for it does not move the scheduler.
    const std::string ahead = reading(app, "next_groups");
    CHECK(ahead.size() > 8 && reading(app, "next_groups") == ahead);
    std::string sent;
    for (int i = 0; i < kRdsPreviewGroups; ++i) sent += (sent.empty() ? "" : " ") + rds_group_name(*scheduler.next());
    CHECK(sent == ahead && ahead.find("0A") != std::string::npos && ahead.find("2A") != std::string::npos);
    scheduler.set_muted(true);
    CHECK(reading(app, "next_groups") == "-");
    scheduler.set_muted(false);

    CHECK(app.set_control("pty", "40") == "pty_invalid");
    CHECK(reading(app, "last_refused") == "pty_invalid" && reading(app, "last_change") == "server");
    CHECK(app.set_control("pty", "10").empty() && scheduler.config().pty == 10);
    CHECK(reading(app, "last_change") == "panel" && reading(app, "last_refused") == "?");
    CHECK(app.set_control("ptyn", "Tangos").empty() && scheduler.config().ptyn == "Tangos");
    CHECK(app.set_control("music", "0").empty() && !scheduler.config().music);
    CHECK(app.set_control("af", "98.7,101.2").empty() && scheduler.config().af == std::vector<int>({987, 1012}));
    for (const PanelControl& control : app.panel_controls()) {
        if (control.name == "af") CHECK(control.value == "98.7,101.2");
        if (control.name == "pty") CHECK(control.choices.size() == 32 && control.value == "10");
    }
    CHECK(!app.set_control("af", "200.0").empty() && scheduler.config().af.size() == 2);
    CHECK(app.set_control("af", "").empty() && scheduler.config().af.empty());
}

// The node is set up and changed on the serial port, with no server.
static void serial_setup() {
    MemoryStore store;
    RdsScheduler scheduler(RdsProfile::kFull);
    RdsOrders orders(scheduler, store);
    RdsLinkApp app(orders, &scheduler, &store);
    const auto say = [&app](const std::string& line) {
        std::string answer;
        CHECK(app.command(line, answer));
        return answer;
    };
    std::string unused;
    CHECK(!app.command("rdsx", unused) && !app.command("status", unused));
    CHECK(say("rds") == "rds_settings=none\n");
    CHECK(say("rds set ps RADIO").find("begin with rds set pi") != std::string::npos && store.text.empty());
    CHECK(say("rds set pi 0001") == "not accepted: pi_invalid" && store.text.empty());
    CHECK(say("rds set pi C999") == "kept and in use: pi=C999");
    CHECK(say("rds set radiotext On air from the serial port") == "kept and in use: radiotext=On air from the serial port");
    CHECK(scheduler.config().pi == 0xC999 && scheduler.config().radio_text == "On air from the serial port");
    CHECK(say("rds set radiotext") == "kept and in use: radiotext=" && scheduler.config().radio_text.empty());
    CHECK(say("rds").find("pi=C999\n") != std::string::npos && say("rds").find("last_change=serial\n") != std::string::npos);
    CHECK(say("rds set slot.ps X").find("unknown key") == 0);
    CHECK(say("rds set ps_frame 2:A").find("unknown key") == 0);
    CHECK(say("rds erase") == "rds | rds set <key> [value]");
    CHECK(say("rds set ews_alarm alarm").find("a warning is started") == 0);
    CHECK(say("rds set ews_alarm off") == "kept and in use: ews_alarm=off");
    CHECK(say("sim normal").find("SIMULATED") == 0 && say("rds") == "a simulation is on: sim off");
    CHECK(say("sim off") == "simulation off");
    // What the serial port kept is in use after a restart.
    RdsScheduler again(RdsProfile::kFull);
    CHECK(RdsOrders(again, store).restore() && again.config().pi == 0xC999);
    RdsLinkApp fresh(orders, &again, &store);
    CHECK(reading(fresh, "last_change") == "kept");
}

// A warning held by the node is an alarm of the node.
static void warning_alarm() {
    MemoryStore store;
    RdsScheduler scheduler(RdsProfile::kFull);
    RdsOrders orders(scheduler, store);
    RdsLinkApp app(orders, &scheduler, &store);
    Recorder client;
    NodeLink link("rds-1", client, app);
    const auto alarm_events = [&client]() {
        std::vector<std::string> out;
        for (const std::string& payload : client.sent) {
            if (payload.find("rds_emergency_warning") != std::string::npos) out.push_back(payload);
        }
        client.sent.clear();
        return out;
    };
    link.tick(1000, 1000);
    CHECK(alarm_events().empty());

    CHECK(one_done(orders.handle(apply("nexuswave-rds=1\npi=C999\news=1\n"))));
    CHECK(app.set_control("ews_alarm", "test").empty());
    link.tick(2000, 2000);
    std::vector<std::string> events = alarm_events();
    CHECK(events.size() == 1 && events[0].find("\"severity\":\"warning\"") != std::string::npos &&
          events[0].find("\"active\":true") != std::string::npos);
    CHECK(app.set_control("ews_alarm", "alarm").empty());
    link.tick(3000, 3000);
    events = alarm_events();
    CHECK(events.size() == 1 && events[0].find("\"severity\":\"critical\"") != std::string::npos);
    link.tick(4000, 4000);
    CHECK(alarm_events().empty());  // said once
    CHECK(app.set_control("ews_alarm", "off").empty());
    link.tick(5000, 5000);
    events = alarm_events();
    CHECK(events.size() == 1 && events[0].find("\"active\":false") != std::string::npos);
}

int main() {
    panel_tells_more();
    serial_setup();
    warning_alarm();
    if (panel_simulation() || panel_switches()) return 1;
    if (panel_shows_the_settings()) {
        std::printf("FAIL panel view\n");
        return 1;
    }
    const std::string station = vector_file();
    CHECK(!station.empty());
    const std::uint16_t pi = rds_parse(station).config.pi;

    MemoryStore store;
    RdsScheduler scheduler(RdsProfile::kFull);
    RdsOrders orders(scheduler, store);
    CHECK(!orders.restore());
    CHECK(!scheduler.next().has_value());

    // Refused orders change nothing.
    RdsOrder other = apply(station);
    other.name = "identify";
    CHECK(one(orders.handle(other), "nack", "unsupported_order"));
    CHECK(one(orders.handle(apply(station), 2000), "nack", "expired"));
    CHECK(one(orders.handle(apply("")), "nack", "settings_unreadable"));
    CHECK(one(orders.handle(apply("nexuswave-rds=1\ncolour=red\n")), "nack", "settings_unreadable"));
    CHECK(one(orders.handle(apply("nexuswave-rds=1\npi=0001\npty=40\n")), "nack", "pi_invalid,pty_invalid"));
    CHECK(store.text.empty());
    CHECK(!scheduler.next().has_value());

    // Valid settings are kept and sent.
    const std::vector<RdsAnswer> done = orders.handle(apply(station), 1999);
    CHECK(done.size() == 2 && done[0].result == "ack" && done[1].result == "done" && done[1].reason.empty());
    CHECK(store.text == station);
    const auto group = scheduler.next();
    CHECK(group.has_value() && group->info[0] == pi);

    // The keys of the station groups travel in the same order, and what breaks their rules is refused.
    {
        MemoryStore kept;
        RdsScheduler engine(RdsProfile::kFull);
        RdsOrders takes(engine, kept);
        const std::string head = "nexuswave-rds=1\npi=E2C1\nradiotext=Volver\n";
        CHECK(one(takes.handle(apply(head + "rtplus_title=Sur\n")), "nack", "rtplus_title_invalid"));
        const auto taken = takes.handle(apply(head + "ptyn=Tangos\necc=E2\nrtplus_title=Volver\n"));
        CHECK(taken.size() == 2 && taken[1].result == "done");
        bool type_name = false;
        bool country = false;
        bool tags = false;
        for (int i = 0; i < 40; ++i) {
            const int kind = engine.next()->info[1] >> 12;
            type_name = type_name || kind == 10;
            country = country || kind == 1;
            tags = tags || kind == 11;
        }
        CHECK(type_name && country && tags);
    }

    // A store that fails keeps the settings in use.
    store.broken = true;
    const std::vector<RdsAnswer> failed = orders.handle(apply("nexuswave-rds=1\npi=C999\n"));
    CHECK(failed.size() == 2 && failed[0].result == "ack" && failed[1].result == "failed" && failed[1].reason == "not_saved");
    CHECK(store.text == station);
    CHECK(scheduler.next()->info[0] == pi);

    // After a restart the kept settings are in use again; a damaged text is not.
    RdsScheduler again(RdsProfile::kFull);
    CHECK(RdsOrders(again, store).restore());
    CHECK(again.next()->info[0] == pi);
    store.text = "nexuswave-rds=1\npi=0001\n";
    RdsScheduler empty;
    CHECK(!RdsOrders(empty, store).restore());
    CHECK(!empty.next().has_value());

    over_the_link();

    std::printf("%s\n", failures == 0 ? "PASS" : "FAIL");
    return failures == 0 ? 0 : 1;
}
