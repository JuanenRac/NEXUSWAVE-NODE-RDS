// NEXUSWAVE-NODE-RDS - the order "rds.apply" on a simulated node: a store in memory and the real scheduler.
// Copyright (C) 2026 JuanenRac (Electro Hobby 3D) <electrohobby3d@gmail.com>. GPL-3.0-or-later.

#include <cstdio>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>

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

    std::printf("%s\n", failures == 0 ? "PASS" : "FAIL");
    return failures == 0 ? 0 : 1;
}
