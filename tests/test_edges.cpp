// NEXUSWAVE-NODE-RDS - second round of edge tests: exhaustive fields, every byte, line breaks in the name,
// out-of-range values and sequencer boundaries.
// Copyright (C) 2026 JuanenRac (Electro Hobby 3D) <electrohobby3d@gmail.com>. GPL-3.0-or-later.

#include <climits>
#include <cstdint>
#include <cstdio>
#include <initializer_list>
#include <string>

#include "../core/rds_engine.hpp"

static int failures = 0;
#define CHECK(condition) \
    do { \
        if (!(condition)) { \
            std::printf("FAIL line %d: %s\n", __LINE__, #condition); \
            ++failures; \
        } \
    } while (false)

using nexuswave::PsSequencer;
using nexuswave::RdsGroup;
using nexuswave::RdsOffset;
using nexuswave::RdsProfile;
using nexuswave::RdsStation;

static std::uint16_t chars(char first, char second) {
    return static_cast<std::uint16_t>((static_cast<unsigned char>(first) << 8) | static_cast<unsigned char>(second));
}

static RdsStation make_station() {
    RdsStation station;
    station.pi = 0x1234;
    station.ps = "NEXUSWAV";
    station.stereo = false;  // these tests pin the coder with a fixed decoder identification of zero
    return station;
}

// Independent check of the checkword: a shift register fed one bit at a time, not the long division of the core.
static std::uint16_t lfsr_check(std::uint16_t info) {
    std::uint32_t reg = 0;
    for (int bit = 15; bit >= 0; --bit) {
        const std::uint32_t feedback = ((reg >> 9) & 1U) ^ ((info >> bit) & 1U);
        reg = (reg << 1) & 0x3FFU;
        if (feedback != 0) {
            reg ^= nexuswave::kRdsGenerator & 0x3FFU;
        }
    }
    return static_cast<std::uint16_t>(reg);
}

static void test_checkword_matches_an_independent_register_for_every_information_word() {
    const RdsOffset all[5] = {RdsOffset::kA, RdsOffset::kB, RdsOffset::kC, RdsOffset::kCPrime, RdsOffset::kD};
    for (std::uint32_t info = 0; info < 0x10000U; ++info) {
        const std::uint16_t check = lfsr_check(static_cast<std::uint16_t>(info));
        for (const RdsOffset offset : all) {
            const std::uint32_t block = nexuswave::rds_encode_block(static_cast<std::uint16_t>(info), offset);
            CHECK((block & 0x3FFU) == static_cast<std::uint32_t>(check ^ static_cast<std::uint16_t>(offset)));
        }
    }
}

static void test_remainder_ignores_bits_above_the_stated_width() {
    CHECK(nexuswave::rds_remainder(0xFFFFFFFFU, 10) == 0x3FF);
    CHECK(nexuswave::rds_remainder(0xFFFFFFFFU, 0) == 0x3FF);
    CHECK(nexuswave::rds_remainder(0xABCD, 0) == 0x3CD);
    CHECK(nexuswave::rds_remainder(0, 32) == 0);
}

static void test_block_a_and_d_cannot_be_taken_for_each_other_or_for_c_prime() {
    const std::uint32_t a = nexuswave::rds_encode_block(0xFFFF, RdsOffset::kA);
    CHECK(!nexuswave::rds_block_valid(a, RdsOffset::kD));
    CHECK(!nexuswave::rds_block_valid(a, RdsOffset::kCPrime));
    const std::uint32_t c = nexuswave::rds_encode_block(0xFFFF, RdsOffset::kC);
    CHECK(!nexuswave::rds_block_valid(c, RdsOffset::kCPrime));
    CHECK(!nexuswave::rds_block_valid(0, RdsOffset::kA));
}

// Block B of group 0A as the standard lays it out, for every programme type and every flag combination.
static void test_block_b_fields_for_every_type_and_flag_combination() {
    for (int pty = 0; pty < 32; ++pty) {
        for (int flags = 0; flags < 8; ++flags) {
            for (int segment = 0; segment < 4; ++segment) {
                RdsStation station = make_station();
                station.pty = static_cast<std::uint8_t>(pty);
                station.tp = (flags & 1) != 0;
                station.ta = (flags & 2) != 0;
                station.music = (flags & 4) != 0;
                const std::uint16_t b = nexuswave::rds_group_0a(station, segment).info[1];
                CHECK((b >> 12) == 0);
                CHECK(((b >> 11) & 1) == 0);
                CHECK(((b >> 10) & 1) == (station.tp ? 1 : 0));
                CHECK(((b >> 5) & 0x1F) == pty);
                CHECK(((b >> 4) & 1) == (station.ta ? 1 : 0));
                CHECK(((b >> 3) & 1) == (station.music ? 1 : 0));
                CHECK((b & 3) == segment);
            }
        }
    }
}

static void test_traffic_announcement_is_encoded_as_given_even_without_the_traffic_programme_flag() {
    RdsStation station = make_station();
    station.tp = false;
    station.ta = true;
    const std::uint16_t b = nexuswave::rds_group_0a(station, 0).info[1];
    CHECK(((b >> 10) & 1) == 0);
    CHECK(((b >> 4) & 1) == 1);
}

// The four groups of a cycle carry the four decoder identification bits, the first one being the most significant.
static void test_decoder_identification_is_rebuilt_from_the_four_groups_for_every_value() {
    for (int di = 0; di < 16; ++di) {
        RdsStation station = make_station();
        station.di = static_cast<std::uint8_t>(di);
        int rebuilt = 0;
        for (int segment = 0; segment < 4; ++segment) {
            rebuilt = (rebuilt << 1) | ((nexuswave::rds_group_0a(station, segment).info[1] >> 2) & 1);
        }
        CHECK(rebuilt == di);
    }
}

static void test_decoder_identification_bits_do_not_touch_the_other_fields() {
    RdsStation off = make_station();
    RdsStation on = make_station();
    off.di = 0;
    on.di = 0xF;
    for (int segment = 0; segment < 4; ++segment) {
        const std::uint16_t difference =
            nexuswave::rds_group_0a(off, segment).info[1] ^ nexuswave::rds_group_0a(on, segment).info[1];
        CHECK(difference == 0x0004);
    }
}

static void test_every_byte_value_goes_through_in_both_positions_of_every_segment() {
    for (int value = 0; value < 256; ++value) {
        for (int segment = 0; segment < 4; ++segment) {
            RdsStation station = make_station();
            std::string name(8, 'x');
            name[static_cast<std::size_t>(2 * segment)] = static_cast<char>(value);
            name[static_cast<std::size_t>(2 * segment + 1)] = static_cast<char>(255 - value);
            station.ps = name;
            CHECK(nexuswave::rds_group_0a(station, segment).info[3] ==
                  chars(static_cast<char>(value), static_cast<char>(255 - value)));
        }
    }
}

static void test_line_breaks_and_zero_bytes_in_the_name_are_not_special() {
    CHECK(nexuswave::programme_service("AB\n") == std::string("AB\n     "));
    CHECK(nexuswave::programme_service("ABCDEFG\n") == std::string("ABCDEFG\n"));
    CHECK(nexuswave::programme_service("ABCDEFGH\n") == "ABCDEFGH");  // a final line break beyond eight is cut
    CHECK(nexuswave::programme_service(std::string("A\0B", 3)) == std::string("A\0B     ", 8));
    RdsStation station = make_station();
    station.ps = "NEXUSWA\n";
    CHECK(nexuswave::rds_group_0a(station, 3).info[3] == chars('A', '\n'));
    station.ps = std::string("\0\0\0\0\0\0\0\0", 8);
    for (int segment = 0; segment < 4; ++segment) {
        CHECK(nexuswave::rds_group_0a(station, segment).info[3] == 0x0000);
    }
}

static void test_a_very_long_name_is_cut_without_reading_past_it() {
    RdsStation station = make_station();
    station.ps = std::string(100000, 'Z');
    for (int segment = 0; segment < 4; ++segment) {
        CHECK(nexuswave::rds_group_0a(station, segment).info[3] == chars('Z', 'Z'));
    }
    CHECK(nexuswave::programme_service(station.ps).size() == 8);
}

static void test_segment_numbers_far_outside_the_range_wrap() {
    for (int segment : {INT_MAX, INT_MIN, -4, -5, 1000, -1000}) {
        const RdsGroup group = nexuswave::rds_group_0a(make_station(), segment);
        CHECK(group.segment >= 0 && group.segment <= 3);
        CHECK(group.segment == (segment & 3));
        CHECK(group.info[3] == nexuswave::rds_group_0a(make_station(), group.segment).info[3]);
    }
}

static void test_the_bit_stream_of_every_segment_decodes_back_to_valid_blocks() {
    const RdsOffset offsets[4] = {RdsOffset::kA, RdsOffset::kB, RdsOffset::kC, RdsOffset::kD};
    for (int segment = 0; segment < 4; ++segment) {
        const auto bits = nexuswave::rds_group_bits(nexuswave::rds_group_0a(make_station(), segment));
        for (int block = 0; block < 4; ++block) {
            std::uint32_t value = 0;
            for (int bit = 0; bit < 26; ++bit) {
                CHECK(bits[static_cast<std::size_t>(block * 26 + bit)] <= 1);
                value = (value << 1) | bits[static_cast<std::size_t>(block * 26 + bit)];
            }
            CHECK(nexuswave::rds_block_valid(value, offsets[block]));
        }
    }
}

static void test_every_segment_has_a_different_bit_stream() {
    for (int first = 0; first < 4; ++first) {
        for (int second = first + 1; second < 4; ++second) {
            CHECK(nexuswave::rds_group_bits(nexuswave::rds_group_0a(make_station(), first)) !=
                  nexuswave::rds_group_bits(nexuswave::rds_group_0a(make_station(), second)));
        }
    }
}

static void test_profile_out_of_range_values() {
    using nexuswave::profile_sends;
    const RdsProfile invented = static_cast<RdsProfile>(7);
    CHECK(profile_sends(invented, 0));
    CHECK(!profile_sends(invented, 4));
    CHECK(!profile_sends(invented, 1));
    for (const int type : {INT_MIN, INT_MAX, 16, 32}) {
        CHECK(!profile_sends(RdsProfile::kFull, type));
        CHECK(!profile_sends(RdsProfile::kAdvanced, type));
        CHECK(!profile_sends(RdsProfile::kBasic, type));
    }
}

static void test_a_change_made_at_the_last_segment_applies_to_the_next_group() {
    PsSequencer sequencer(make_station());
    for (int i = 0; i < 3; ++i) {
        sequencer.next();
    }
    RdsStation changed = make_station();
    changed.ps = "OTHERNAM";
    sequencer.set_station(changed);
    CHECK(sequencer.next_segment() == 3);
    CHECK(sequencer.next().info[3] == chars('A', 'V'));  // the last segment still belongs to the old name
    CHECK(sequencer.next_segment() == 0);
    CHECK(sequencer.next().info[3] == chars('O', 'T'));
}

static void test_a_change_after_the_last_segment_applies_to_the_first_group() {
    PsSequencer sequencer(make_station());
    for (int i = 0; i < 4; ++i) {
        sequencer.next();
    }
    RdsStation changed = make_station();
    changed.ps = "OTHERNAM";
    sequencer.set_station(changed);
    const RdsGroup group = sequencer.next();
    CHECK(group.segment == 0);
    CHECK(group.info[3] == chars('O', 'T'));
}

static void test_a_cycle_never_mixes_flags_either() {
    PsSequencer sequencer(make_station());
    sequencer.next();
    RdsStation changed = make_station();
    changed.pty = 17;
    changed.tp = true;
    changed.music = false;
    sequencer.set_station(changed);
    for (int i = 0; i < 3; ++i) {
        const std::uint16_t b = sequencer.next().info[1];
        CHECK(((b >> 5) & 0x1F) == 0);
        CHECK(((b >> 10) & 1) == 0);
        CHECK(((b >> 3) & 1) == 1);
    }
    const std::uint16_t b = sequencer.next().info[1];
    CHECK(((b >> 5) & 0x1F) == 17);
    CHECK(((b >> 10) & 1) == 1);
    CHECK(((b >> 3) & 1) == 0);
}

static void test_two_sequencers_do_not_share_state() {
    PsSequencer first(make_station());
    PsSequencer second(make_station());
    first.next();
    first.next();
    CHECK(first.next_segment() == 2);
    CHECK(second.next_segment() == 0);
    PsSequencer copy = first;
    copy.next();
    CHECK(first.next_segment() == 2);
    CHECK(copy.next_segment() == 3);
}

static void test_the_sequencer_never_leaves_the_four_segments() {
    PsSequencer sequencer(make_station());
    for (int i = 0; i < 4096; ++i) {
        const int expected = sequencer.next_segment();
        CHECK(expected >= 0 && expected <= 3);
        CHECK(sequencer.next().segment == expected);
    }
    CHECK(sequencer.next_segment() == 0);
}

int main() {
    test_checkword_matches_an_independent_register_for_every_information_word();
    test_remainder_ignores_bits_above_the_stated_width();
    test_block_a_and_d_cannot_be_taken_for_each_other_or_for_c_prime();
    test_block_b_fields_for_every_type_and_flag_combination();
    test_traffic_announcement_is_encoded_as_given_even_without_the_traffic_programme_flag();
    test_decoder_identification_is_rebuilt_from_the_four_groups_for_every_value();
    test_decoder_identification_bits_do_not_touch_the_other_fields();
    test_every_byte_value_goes_through_in_both_positions_of_every_segment();
    test_line_breaks_and_zero_bytes_in_the_name_are_not_special();
    test_a_very_long_name_is_cut_without_reading_past_it();
    test_segment_numbers_far_outside_the_range_wrap();
    test_the_bit_stream_of_every_segment_decodes_back_to_valid_blocks();
    test_every_segment_has_a_different_bit_stream();
    test_profile_out_of_range_values();
    test_a_change_made_at_the_last_segment_applies_to_the_next_group();
    test_a_change_after_the_last_segment_applies_to_the_first_group();
    test_a_cycle_never_mixes_flags_either();
    test_two_sequencers_do_not_share_state();
    test_the_sequencer_never_leaves_the_four_segments();
    std::printf("%d failure(s)\n", failures);
    return failures == 0 ? 0 : 1;
}
