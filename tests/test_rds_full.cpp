// NEXUSWAVE-NODE-RDS - groups compared with the field layout of the public RDS standard, settings and scheduler.
// Copyright (C) 2026 JuanenRac (Electro Hobby 3D) <electrohobby3d@gmail.com>. GPL-3.0-or-later.
//
// The expected words are worked out by hand from IEC 62106 (EN 50067), not with the code under test.

#include <cstdint>
#include <cstdio>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>

#include "../core/rds_scheduler.hpp"

static int failures = 0;
#define CHECK(condition) \
    do { \
        if (!(condition)) { \
            std::printf("FAIL line %d: %s\n", __LINE__, #condition); \
            ++failures; \
        } \
    } while (false)

using namespace nexuswave;

static bool blocks_valid(const RdsGroup& group) {
    const bool b_version = ((group.info[1] >> 11) & 1U) != 0;
    return rds_block_valid(group.blocks[0], RdsOffset::kA) && rds_block_valid(group.blocks[1], RdsOffset::kB) &&
           rds_block_valid(group.blocks[2], b_version ? RdsOffset::kCPrime : RdsOffset::kC) &&
           rds_block_valid(group.blocks[3], RdsOffset::kD);
}

static bool is(const RdsGroup& group, std::uint16_t a, std::uint16_t b, std::uint16_t c, std::uint16_t d) {
    return group.info[0] == a && group.info[1] == b && group.info[2] == c && group.info[3] == d && blocks_valid(group);
}

static RdsConfig small_config() {
    RdsConfig config;
    config.pi = 0xC201;
    config.ps = "NEXUS";
    config.pty = 10;
    config.tp = true;
    return config;
}

static std::string vector_file() {
    std::ifstream file(RDS_VECTOR_FILE, std::ios::binary);
    std::ostringstream text;
    text << file.rdbuf();
    return text.str();
}

static void test_af_codes_and_method_a() {
    CHECK(rds_af_code(876) == 1);
    CHECK(rds_af_code(1079) == 204);
    CHECK(rds_af_pairs({}) == (std::vector<std::uint16_t>{0xE0CD}));
    CHECK(rds_af_pairs({876}) == (std::vector<std::uint16_t>{0xE101}));
    CHECK(rds_af_pairs({876, 987}) == (std::vector<std::uint16_t>{0xE201, 0x70CD}));
    CHECK(rds_af_pairs({876, 987, 1079}) == (std::vector<std::uint16_t>{0xE301, 0x70CC}));
    CHECK(rds_af_pairs(std::vector<int>(25, 876)).front() == 0xF901);
}

static void test_radiotext() {
    CHECK(rds_radiotext_data("").empty());
    CHECK(rds_radiotext_data("HELLO") == "HELLO\r  ");
    CHECK(rds_radiotext_data("ABC") == "ABC\r");
    CHECK(rds_radiotext_data(std::string(64, 'x')) == std::string(64, 'x'));
    // 0010 0 TP=1 PTY=10 AB=1 segment 1.
    CHECK(is(rds_group_2a(0xC201, true, 10, true, "HELLO\r  ", 1), 0xC201, 0x2551, 0x4F0D, 0x2020));
    CHECK(is(rds_group_2a(0xC201, false, 0, false, "HELLO\r  ", 0), 0xC201, 0x2000, 0x4845, 0x4C4C));
}

static void test_clock() {
    CHECK(rds_modified_julian_date(0) == 40587);                // 1970-01-01
    CHECK(rds_modified_julian_date(946684800ULL) == 51544);     // 2000-01-01
    // Day 51544 = 0xC958: its top two bits are 01, the other fifteen 0x4958. 23:59 UTC, offset +1 h (2 half hours).
    CHECK(is(rds_group_4a(0xC201, false, 0, 946684800ULL + 23 * 3600 + 59 * 60, 2), 0xC201, 0x4001, 0x92B1, 0x7EC2));
    // Midnight and a negative offset of three and a half hours.
    CHECK(is(rds_group_4a(0xC201, false, 0, 946684800ULL, -7), 0xC201, 0x4001, 0x92B0, 0x0027));
}

static void test_eon_groups() {
    const RdsConfig own = small_config();
    RdsOtherNetwork other;
    other.pi = 0xC202;
    other.ps = "TRAFICO";
    other.tp = true;
    other.pty = 3;
    other.af = {891};
    other.mapped = {{987, 991}};
    // 14A: 1110 0 TP=1 PTY=10 TP(ON)=1 variant.
    CHECK(is(rds_group_14a(own, other, 0, 0x5452), 0xC201, 0xE550, 0x5452, 0xC202));
    const auto variants = rds_eon_variants(other);
    CHECK(variants.size() == 7);
    CHECK(variants[0].first == 0 && variants[0].second == 0x5452);  // "TR"
    CHECK(variants[3].first == 3 && variants[3].second == 0x4F20);  // "O "
    CHECK(variants[4].first == 4 && variants[4].second == 0xE110);  // one frequency: 89.1
    CHECK(variants[5].first == 5 && variants[5].second == 0x7074);  // 98.7 here, 99.1 there
    CHECK(variants[6].first == 13 && variants[6].second == 0x1800);
    other.ta = true;
    CHECK(rds_eon_variants(other)[6].second == 0x1801);
    // 14B: version bit, TP(ON) and TA(ON), PI again in block C.
    CHECK(is(rds_group_14b(own, other), 0xC201, 0xED58, 0xC201, 0xC202));
}

static void test_scroll_frames() {
    CHECK(rds_scroll_frames("ABC", 1) == (std::vector<std::string>{"ABC     "}));
    CHECK(rds_scroll_frames("ABCDEFGHIJ", 1) == (std::vector<std::string>{"ABCDEFGH", "BCDEFGHI", "CDEFGHIJ"}));
    CHECK(rds_scroll_frames("ABCDEFGHIJKLMNOPQ", 8) == (std::vector<std::string>{"ABCDEFGH", "IJKLMNOP", "JKLMNOPQ"}));
}

static void test_vector_file() {
    const RdsParseResult parsed = rds_parse(vector_file());
    CHECK(parsed.ok);
    CHECK(rds_validate(parsed.config).empty());
    CHECK(parsed.config.pi == 0xC201);
    CHECK(parsed.config.ps == "NEXUS FM");
    CHECK(parsed.config.af == (std::vector<int>{876, 987, 1079}));
    CHECK(parsed.config.other_networks.size() == 1);
    CHECK(parsed.config.other_networks[0].mapped.size() == 1);
    std::string codes;
    CHECK(rds_encode_text(parsed.config.radio_text, codes));
    CHECK(codes.size() == 26);
    CHECK(static_cast<unsigned char>(codes[5]) == 0x86);  // o with acute accent in the RDS table
}

static void test_parser_refuses() {
    CHECK(!rds_parse("").ok);
    CHECK(!rds_parse("pi=C201\n").ok);
    CHECK(rds_parse("nexuswave-rds=1\r\npi=C201\r\n").ok);
    const char* bad[] = {"colour=red", "pi=c201", "pi=C20", "tp=2", "pty=-1", "pty=x", "af=98", "af=98.75",
                         "af=98.7,", "clock_offset=1.5", "eon.ps=X", "noequals", "ps_mode=fast"};
    for (const char* line : bad) {
        const RdsParseResult result = rds_parse(std::string("nexuswave-rds=1\n") + line + "\n");
        CHECK(!result.ok);
        CHECK(result.line == 2);
    }
    CHECK(rds_parse("nexuswave-rds=1\npi=C201\npi=C201\n").line == 3);
    CHECK(rds_parse("nexuswave-rds=1\neon.pi=C202\neon.tp=1\neon.tp=1\n").line == 4);
    CHECK(!rds_parse("nexuswave-rds=1\n" + std::string(kRdsMaxFileBytes, '\n')).ok);
}

static bool refuses(const RdsConfig& config, const char* code) {
    for (const std::string& error : rds_validate(config)) {
        if (error == code) return true;
    }
    return false;
}

static void test_validation() {
    CHECK(rds_validate(small_config()).empty());
    RdsConfig c = small_config();
    c.pi = 0;
    CHECK(refuses(c, "pi_invalid"));
    c.pi = 0x0201;
    CHECK(refuses(c, "pi_invalid"));
    c = small_config();
    c.ps = "NINECHARS";
    CHECK(refuses(c, "ps_invalid"));
    c.ps = "\xE2\x98\x83";  // not in the table
    CHECK(refuses(c, "ps_invalid"));
    c.ps = "";  // a programme identification alone is enough
    CHECK(rds_validate(c).empty());
    c = small_config();
    c.scroll = true;
    CHECK(refuses(c, "scroll_text_invalid"));
    c.scroll_text = std::string(65, 'a');
    CHECK(refuses(c, "scroll_text_invalid"));
    c.scroll_step = 9;
    c.scroll_repeat = 1;
    CHECK(refuses(c, "scroll_step_invalid") && refuses(c, "scroll_repeat_invalid"));
    c = small_config();
    c.radio_text = "a\rb";
    CHECK(refuses(c, "radiotext_invalid"));
    c = small_config();
    c.pty = 32;
    CHECK(refuses(c, "pty_invalid"));
    c = small_config();
    c.af = {875};
    CHECK(refuses(c, "af_invalid"));
    c.af = {900, 900};
    CHECK(refuses(c, "af_invalid"));
    c = small_config();
    c.clock_offset = 29;
    CHECK(refuses(c, "clock_offset_invalid"));
    c = small_config();
    c.tp = false;
    c.ta = true;
    CHECK(refuses(c, "ta_without_tp"));
    RdsOtherNetwork other;
    other.pi = 0xC202;
    other.tp = true;
    c.other_networks = {other};
    CHECK(rds_validate(c).empty());
    c.other_networks = {other, other};
    CHECK(refuses(c, "eon_pi_invalid"));
    other.pi = c.pi;
    other.tp = false;
    other.ta = true;
    other.pty = 40;
    other.ps = "NINECHARS";
    other.af = {1080};
    other.mapped = {{987, 2000}};
    c.other_networks = {other};
    for (const char* code : {"eon_pi_invalid", "eon_ta_without_tp", "eon_pty_invalid", "eon_ps_invalid",
                             "eon_af_invalid", "eon_map_invalid"}) {
        CHECK(refuses(c, code));
    }
    c.other_networks = std::vector<RdsOtherNetwork>(9, other);
    CHECK(refuses(c, "eon_too_many"));
}

static int type_of(const RdsGroup& group) { return group.info[1] >> 12; }

static void test_scheduler_profiles_and_mix() {
    const RdsConfig config = rds_parse(vector_file()).config;
    RdsScheduler basic(RdsProfile::kBasic);
    CHECK(!basic.next().has_value());  // nothing is sent without settings
    CHECK(basic.set_config(config).empty());
    for (int i = 0; i < 64; ++i) CHECK(type_of(*basic.next(60ULL * static_cast<unsigned>(i))) == 0);
    RdsScheduler advanced(RdsProfile::kAdvanced);
    advanced.set_config(config);
    for (int i = 0; i < 64; ++i) {
        const int type = type_of(*advanced.next());
        CHECK(type == 0 || type == 2);
    }
    RdsScheduler full(RdsProfile::kFull);
    full.set_config(config);
    int count[16] = {};
    for (int i = 0; i < 400; ++i) {
        const RdsGroup group = *full.next();
        CHECK(blocks_valid(group));
        ++count[type_of(group)];
    }
    CHECK(count[0] == 200 && count[2] == 100 && count[14] == 100 && count[4] == 0);
}

static void test_scheduler_keeps_the_last_valid_settings() {
    RdsScheduler scheduler;
    RdsConfig bad = small_config();
    bad.pi = 0;
    CHECK(!scheduler.set_config(bad).empty());
    CHECK(!scheduler.next().has_value());
    scheduler.set_config(small_config());
    CHECK(!scheduler.set_config(bad).empty());
    CHECK(scheduler.next()->info[0] == 0xC201);
}

static void test_scheduler_radiotext_flag_and_clock() {
    RdsScheduler scheduler(RdsProfile::kFull);
    RdsConfig config = small_config();
    config.radio_text = "ONE";
    config.clock = true;
    scheduler.set_config(config);
    CHECK(type_of(*scheduler.next(119)) == 0);
    const RdsGroup clock = *scheduler.next(120);  // the minute changes
    CHECK(type_of(clock) == 4);
    CHECK((clock.info[3] >> 6 & 0x3F) == 2);
    const RdsGroup first = *scheduler.next(121);
    CHECK(type_of(first) == 2 && ((first.info[1] >> 4) & 1) == 0);
    config.radio_text = "TWO";
    scheduler.set_config(config);
    for (int i = 0; i < 3; ++i) scheduler.next(122);
    const RdsGroup second = *scheduler.next(122);
    CHECK(type_of(second) == 2 && ((second.info[1] >> 4) & 1) == 1);
    CHECK(second.info[2] == 0x5457);  // "TW"
}

static std::string name_of_cycle(RdsScheduler& scheduler) {
    std::string name;
    for (int i = 0; i < 4; ++i) {
        const RdsGroup group = *scheduler.next();
        name += static_cast<char>(group.info[3] >> 8);
        name += static_cast<char>(group.info[3] & 0xFF);
    }
    return name;
}

static void test_scheduler_scrolls_and_repeats_each_frame() {
    RdsScheduler scheduler;
    RdsConfig config = small_config();
    config.scroll = true;
    config.scroll_text = "ABCDEFGHIJ";
    scheduler.set_config(config);
    for (const char* expected : {"ABCDEFGH", "ABCDEFGH", "BCDEFGHI", "BCDEFGHI", "CDEFGHIJ", "CDEFGHIJ", "ABCDEFGH"}) {
        CHECK(name_of_cycle(scheduler) == expected);
    }
}

static void test_scheduler_decoder_identification_and_urgent_14b() {
    RdsConfig config = rds_parse(vector_file()).config;
    RdsScheduler scheduler(RdsProfile::kBasic);
    config.dynamic_pty = true;
    scheduler.set_config(config);
    int bits = 0;
    for (int i = 0; i < 4; ++i) bits = (bits << 1) | ((scheduler.next()->info[1] >> 2) & 1);
    CHECK(bits == 0x9);  // dynamic programme type with segment 0, stereo with segment 3

    RdsScheduler full(RdsProfile::kFull);
    full.set_config(config);
    config.other_networks[0].ta = true;
    full.set_config(config);
    for (int i = 0; i < kRds14bRepeats; ++i) {
        const RdsGroup group = *full.next();
        CHECK(type_of(group) == 14 && ((group.info[1] >> 11) & 1) == 1 && ((group.info[1] >> 3) & 1) == 1);
    }
    CHECK(type_of(*full.next()) == 0);
}

int main() {
    test_af_codes_and_method_a();
    test_radiotext();
    test_clock();
    test_eon_groups();
    test_scroll_frames();
    test_vector_file();
    test_parser_refuses();
    test_validation();
    test_scheduler_profiles_and_mix();
    test_scheduler_keeps_the_last_valid_settings();
    test_scheduler_radiotext_flag_and_clock();
    test_scheduler_scrolls_and_repeats_each_frame();
    test_scheduler_decoder_identification_and_urgent_14b();
    std::printf("%d failure(s)\n", failures);
    return failures == 0 ? 0 : 1;
}
