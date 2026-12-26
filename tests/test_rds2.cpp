// NEXUSWAVE-NODE-RDS - the additional carriers in simulation: the plan, and bits generated and received again.
// Copyright (C) 2026 JuanenRac (Electro Hobby 3D) <electrohobby3d@gmail.com>. GPL-3.0-or-later.

#include <cstdio>
#include <string>
#include <vector>

#include "../core/rds2_sim.hpp"

static int failures = 0;
#define CHECK(condition) \
    do { \
        if (!(condition)) { \
            std::printf("FAIL line %d: %s\n", __LINE__, #condition); \
            ++failures; \
        } \
    } while (false)

using namespace nexuswave;

static void plan() {
    Rds2Plan plan;
    CHECK(!plan.on && plan.total_khz() == 2.0 && rds2_check(plan).empty());
    plan.on = true;
    CHECK(plan.total_khz() == 6.5 && rds2_check(plan).empty());
    plan.level_khz = {3.5, 3.5, 0.0};
    CHECK(rds2_check(plan) == "total_too_high");
    plan.level_khz = {4.0, 0.0, 0.0};
    CHECK(rds2_check(plan) == "level_invalid");

    Rds2Control control;
    std::string answer;
    CHECK(!control.command("rds", answer));
    CHECK(control.command("rds2", answer) && answer.find("rds2=off") == 0);
    CHECK(control.command("rds2 on", answer) && control.plan().on);
    CHECK(control.command("rds2 level 2 0", answer) && control.plan().level_khz[1] == 0.0);
    CHECK(control.command("rds2 level 1 3.5", answer) && control.plan().level_khz[0] == 3.5);
    CHECK(control.command("rds2 level 2 2.0", answer) && answer == "not accepted: total_too_high");
    CHECK(control.plan().level_khz[1] == 0.0);
    CHECK(control.command("rds2 level 3 x", answer) && answer == "not accepted: level_invalid");
    CHECK(control.command("rds2 level 4 1", answer) && answer.rfind("rds2 |", 0) == 0);
    CHECK(control.command("rds2 off", answer) && !control.plan().on);
}

// Four different streams at once, each one received again with no error.
static void carriers() {
    const std::array<double, 4> frequency = {kRds2MainCarrier, kRds2Carriers[0], kRds2Carriers[1], kRds2Carriers[2]};
    const std::array<double, 4> level = {2.0, 1.5, 1.5, 1.5};
    std::array<std::vector<std::uint8_t>, 4> sent;
    std::vector<double> signal;
    for (std::size_t s = 0; s < 4; ++s) {
        for (std::uint16_t g = 0; g < 3; ++g) {
            rds2_add_bits(sent[s], {static_cast<std::uint16_t>(0xE2C0 + s), g, static_cast<std::uint16_t>(0x1234 * (s + 1)), 0x55AA});
        }
        rds2_add_carrier(signal, frequency[s], level[s], sent[s]);
    }
    CHECK(rds2_peak_khz(signal) <= 6.5 + 1.0e-6 && rds2_peak_khz(signal) > 2.0);
    for (std::size_t s = 0; s < 4; ++s) {
        const std::vector<std::uint8_t> got = rds2_receive(signal, frequency[s], sent[s].size());
        CHECK(got == sent[s]);
        const auto groups = rds2_groups(got);
        CHECK(groups.size() == 3 && groups[0][0] == static_cast<std::uint16_t>(0xE2C0 + s));
    }
}

static void file() {
    std::string logo;
    for (int i = 0; i < 100; ++i) logo += static_cast<char>(i * 7);
    const std::vector<std::uint8_t> bits = rds2_file_bits(logo);
    CHECK(bits.size() == 18 * kRdsBitsPerGroup);  // the header and 17 groups of six bytes
    std::vector<double> signal;
    rds2_add_carrier(signal, kRds2Carriers[0], 1.5, bits);
    const auto groups = rds2_groups(rds2_receive(signal, kRds2Carriers[0], bits.size()));
    const std::optional<std::string> got = rds2_file(groups);
    CHECK(got.has_value() && *got == logo);

    auto missing = groups;
    missing.pop_back();
    CHECK(!rds2_file(missing).has_value());
    auto wrong = groups;
    wrong.back()[1] ^= 1U;
    CHECK(!rds2_file(wrong).has_value());
    CHECK(rds2_file_bits("").empty() && rds2_file_bits(std::string(kRds2FileMax + 1, 'x')).empty());
}

int main() {
    plan();
    carriers();
    file();
    if (failures == 0) std::printf("OK\n");
    return failures == 0 ? 0 : 1;
}
