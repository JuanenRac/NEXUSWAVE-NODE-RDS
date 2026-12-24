// NEXUSWAVE-NODE-RDS - the order "rds.apply" on a simulated node: a store in memory and the real scheduler.
// Copyright (C) 2026 JuanenRac (Electro Hobby 3D) <electrohobby3d@gmail.com>. GPL-3.0-or-later.

#include <cstdio>
#include <fstream>
#include <map>
#include <sstream>
#include <string>
#include <vector>

#include "../core/mqtt_link.hpp"
#include "../core/rds_order.hpp"

static int failures = 0;
#define CHECK(condition) \
    do { \
        if (!(condition)) { \
            std::printf("FAIL line %d: %s\n", __LINE__, #condition); \
            ++failures; \
        } \
    } while (false)

using namespace nexuswave;

struct MemoryLinkStore : MqttLinkStore {
    std::map<std::string, std::string> kept;

    std::string load(const char* key) override { return kept.count(key) != 0 ? kept[key] : std::string(); }
    bool save(const char* key, const std::string& value) override {
        if (value.empty()) {
            kept.erase(key);
        } else {
            kept[key] = value;
        }
        return true;
    }
};

// The user, password and authority of the broker: the console and the links that are refused.
static void broker_settings() {
    MemoryLinkStore store;
    MqttLinkConsole console(store);
    std::string answer;
    const auto run = [&](const std::string& line) {
        CHECK(console.handle(line, answer));
        return answer;
    };
    CHECK(!console.handle("something", answer) && !console.handle("mqttx", answer));

    // Nothing set: a link without a secret works as before, encrypted or not.
    CHECK(mqtt_link_refusal("mqtt://broker:1883", load_mqtt_link(store)) == nullptr);
    CHECK(mqtt_link_refusal("mqtts://broker:8883", load_mqtt_link(store)) == nullptr);

    run("mqtt password s3cret value");
    CHECK(mqtt_link_refusal("mqtts://broker", load_mqtt_link(store)) != nullptr);  // no user
    run("mqtt user node-1");
    CHECK(load_mqtt_link(store).password == "s3cret value");
    CHECK(run("mqtt show").find("s3cret") == std::string::npos && answer.find("password=set") != std::string::npos);
    CHECK(mqtt_link_refusal("mqtt://broker", load_mqtt_link(store)) != nullptr);
    CHECK(mqtt_link_refusal("mqtts://broker", load_mqtt_link(store)) == nullptr);
    run("mqtt plaintext 1");
    CHECK(mqtt_link_refusal("mqtt://broker", load_mqtt_link(store)) == nullptr);
    run("mqtt plaintext 0");
    CHECK(!load_mqtt_link(store).plaintext);
    CHECK(run("mqtt password " + std::string(kMaxMqttPasswordBytes + 1, 'a')) == "not accepted: too long");
    CHECK(run("mqtt user a\tb") == "not accepted: control character");
    CHECK(run("mqtt nonsense").rfind("mqtt show", 0) == 0);

    // A certificate pasted line by line; anything else leaves the settings as they were.
    run("mqtt ca");
    CHECK(run("-----BEGIN CERTIFICATE-----").empty() && run("QUJD+/9=").empty());
    CHECK(run("-----END CERTIFICATE-----").rfind("saved", 0) == 0);
    const std::string pem = "-----BEGIN CERTIFICATE-----\nQUJD+/9=\n-----END CERTIFICATE-----\n";
    CHECK(load_mqtt_link(store).ca == pem);
    CHECK(!console.handle("QUJD", answer));
    CHECK(mqtt_link_refusal("mqtt://broker", load_mqtt_link(store)) != nullptr);
    run("mqtt ca");
    CHECK(run("hello").rfind("not a certificate", 0) == 0);
    run("mqtt ca");
    run("-----BEGIN CERTIFICATE-----");
    CHECK(run("not base64!").rfind("not a certificate", 0) == 0);
    run("mqtt ca");
    run("-----BEGIN CERTIFICATE-----");
    for (int i = 0; i < 100 && answer.empty(); ++i) run(std::string(64, 'A'));
    CHECK(answer.rfind("not a certificate", 0) == 0);
    CHECK(load_mqtt_link(store).ca == pem);
    run("mqtt ca clear");
    CHECK(load_mqtt_link(store).ca.empty());

    run("mqtt password");
    run("mqtt user");
    CHECK(store.kept.empty());
}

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

int main() {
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

    broker_settings();

    std::printf("%s\n", failures == 0 ? "PASS" : "FAIL");
    return failures == 0 ? 0 : 1;
}
