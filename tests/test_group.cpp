// NEXUSWAVE-NODE-RDS - tests of block checkwords and group 0A.
// Copyright (C) 2026 JuanenRac (Electro Hobby 3D) <electrohobby3d@gmail.com>. GPL-3.0-or-later.

#include <cstdint>
#include <cstdio>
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
using nexuswave::RdsStation;

static RdsStation make_station() {
    RdsStation station;
    station.pi = 0x1234;
    station.ps = "NEXUSWAV";
    station.stereo = false;  // these tests pin the coder with a fixed decoder identification of zero
    return station;
}

static void test_known_vectors() {
    // Values computed with an independent implementation of the same division, not taken from a receiver.
    CHECK(nexuswave::rds_encode_block(0x0000, RdsOffset::kA) == 0x0FCU);
    CHECK(nexuswave::rds_encode_block(0x1234, RdsOffset::kA) == 0x48D06AU);
    const RdsGroup group = nexuswave::rds_group_0a(make_station(), 0);
    CHECK(group.blocks[0] == 0x48D06AU);
    CHECK(group.blocks[1] == 0x229BU);
    CHECK(group.blocks[2] == 0x38335E9U);
    CHECK(group.blocks[3] == 0x1391411U);
    CHECK(nexuswave::rds_group_0a(make_station(), 3).blocks[3] == 0x1055828U);
}

static void test_blocks_are_valid_only_in_their_position() {
    const RdsOffset all[5] = {RdsOffset::kA, RdsOffset::kB, RdsOffset::kC, RdsOffset::kCPrime, RdsOffset::kD};
    for (std::uint32_t info = 0; info < 0x10000U; info += 0x0111U) {
        for (const RdsOffset offset : all) {
            const std::uint32_t block = nexuswave::rds_encode_block(static_cast<std::uint16_t>(info), offset);
            CHECK(block < (1U << 26));
            CHECK((block >> 10) == info);
            for (const RdsOffset other : all) {
                CHECK(nexuswave::rds_block_valid(block, other) == (other == offset));
            }
        }
    }
}

static void test_single_bit_errors_are_detected() {
    const std::uint32_t block = nexuswave::rds_encode_block(0xBEEF, RdsOffset::kB);
    CHECK(nexuswave::rds_block_valid(block, RdsOffset::kB));
    for (int bit = 0; bit < 26; ++bit) {
        CHECK(!nexuswave::rds_block_valid(block ^ (1U << bit), RdsOffset::kB));
    }
}

static void test_bursts_up_to_ten_bits_are_detected() {
    const std::uint32_t block = nexuswave::rds_encode_block(0x5A5A, RdsOffset::kD);
    for (int length = 1; length <= 10; ++length) {
        for (int start = 0; start + length <= 26; ++start) {
            const std::uint32_t burst = ((1U << length) - 1U) << start;
            CHECK(!nexuswave::rds_block_valid(block ^ burst, RdsOffset::kD));
        }
    }
}

static void test_group_fields() {
    RdsStation station = make_station();
    station.pty = 10;
    station.tp = true;
    station.ta = true;
    station.music = false;
    station.di = 0x4;  // bit 2, sent with segment 1
    const RdsGroup group = nexuswave::rds_group_0a(station, 1);
    const std::uint16_t b = group.info[1];
    CHECK((b >> 12) == 0);                 // group type 0
    CHECK(((b >> 11) & 1) == 0);           // version A
    CHECK(((b >> 10) & 1) == 1);           // TP
    CHECK(((b >> 5) & 0x1F) == 10);        // PTY
    CHECK(((b >> 4) & 1) == 1);            // TA
    CHECK(((b >> 3) & 1) == 0);            // speech
    CHECK(((b >> 2) & 1) == 1);            // decoder identification bit of this segment
    CHECK((b & 3) == 1);                   // segment address
    CHECK(group.info[3] == ((static_cast<std::uint16_t>('X') << 8) | 'U'));
    CHECK(nexuswave::rds_group_0a(station, 0).info[1] != b);
}

static void test_every_block_of_a_group_is_valid() {
    const RdsOffset offsets[4] = {RdsOffset::kA, RdsOffset::kB, RdsOffset::kC, RdsOffset::kD};
    for (int segment = 0; segment < 4; ++segment) {
        const RdsGroup group = nexuswave::rds_group_0a(make_station(), segment);
        for (int i = 0; i < 4; ++i) {
            CHECK(nexuswave::rds_block_valid(group.blocks[i], offsets[i]));
        }
    }
}

static void test_segment_wraps() {
    CHECK(nexuswave::rds_group_0a(make_station(), 4).segment == 0);
    CHECK(nexuswave::rds_group_0a(make_station(), 5).segment == 1);
}

static void test_short_name_is_padded() {
    RdsStation station = make_station();
    station.ps = "AB";
    const RdsGroup last = nexuswave::rds_group_0a(station, 3);
    CHECK(last.info[3] == ((static_cast<std::uint16_t>(' ') << 8) | ' '));
}

static void test_bits() {
    const RdsGroup group = nexuswave::rds_group_0a(make_station(), 0);
    const auto bits = nexuswave::rds_group_bits(group);
    CHECK(bits.size() == 104);
    for (int block = 0; block < 4; ++block) {
        std::uint32_t value = 0;
        for (int bit = 0; bit < 26; ++bit) {
            value = (value << 1) | bits[static_cast<std::size_t>(block * 26 + bit)];
        }
        CHECK(value == group.blocks[block]);
    }
    // PI 0x1234 is sent most significant bit first: 0001 0010 0011 0100.
    const std::uint8_t expected[16] = {0, 0, 0, 1, 0, 0, 1, 0, 0, 0, 1, 1, 0, 1, 0, 0};
    for (int i = 0; i < 16; ++i) {
        CHECK(bits[static_cast<std::size_t>(i)] == expected[i]);
    }
}

static void test_sequencer_cycles_and_rebuilds_the_name() {
    PsSequencer sequencer(make_station());
    std::string name(8, '?');
    for (int expected = 0; expected < 4; ++expected) {
        CHECK(sequencer.next_segment() == expected);
        const RdsGroup group = sequencer.next();
        CHECK(group.segment == expected);
        name[static_cast<std::size_t>(2 * group.segment)] = static_cast<char>(group.info[3] >> 8);
        name[static_cast<std::size_t>(2 * group.segment + 1)] = static_cast<char>(group.info[3] & 0xFF);
    }
    CHECK(name == "NEXUSWAV");
    CHECK(sequencer.next_segment() == 0);
}

static void test_name_change_waits_for_the_next_cycle() {
    PsSequencer sequencer(make_station());
    CHECK(sequencer.next().info[3] == ((static_cast<std::uint16_t>('N') << 8) | 'E'));
    RdsStation changed = make_station();
    changed.ps = "OTHERNAM";
    sequencer.set_station(changed);
    // The three remaining segments still belong to the old name.
    CHECK(sequencer.next().info[3] == ((static_cast<std::uint16_t>('X') << 8) | 'U'));
    CHECK(sequencer.next().info[3] == ((static_cast<std::uint16_t>('S') << 8) | 'W'));
    CHECK(sequencer.next().info[3] == ((static_cast<std::uint16_t>('A') << 8) | 'V'));
    // The next cycle starts with the new name.
    CHECK(sequencer.next().info[3] == ((static_cast<std::uint16_t>('O') << 8) | 'T'));
}

static std::uint16_t chars(char first, char second) {
    return static_cast<std::uint16_t>((static_cast<unsigned char>(first) << 8) | static_cast<unsigned char>(second));
}

static void test_remainder_edges() {
    CHECK(nexuswave::rds_remainder(0, 26) == 0);
    CHECK(nexuswave::rds_remainder(0x2AB, 10) == 0x2AB);  // fewer than eleven bits: nothing to divide
    CHECK(nexuswave::rds_remainder(0x5B9, 11) == 0);      // the generator itself
    CHECK(nexuswave::rds_remainder(0x400, 11) == 0x1B9);  // 0x400 xor 0x5B9
    CHECK(nexuswave::rds_remainder(nexuswave::kRdsGenerator << 5, 16) == 0);
}

static void test_zero_information_gives_the_offset_word() {
    CHECK(nexuswave::rds_encode_block(0, RdsOffset::kB) == 0x198U);
    CHECK(nexuswave::rds_encode_block(0, RdsOffset::kC) == 0x168U);
    CHECK(nexuswave::rds_encode_block(0, RdsOffset::kCPrime) == 0x350U);
    CHECK(nexuswave::rds_encode_block(0, RdsOffset::kD) == 0x1B4U);
}

static void test_bits_above_the_block_are_ignored() {
    const std::uint32_t block = nexuswave::rds_encode_block(0x1234, RdsOffset::kA);
    CHECK(nexuswave::rds_block_valid(block | 0xFC000000U, RdsOffset::kA));
}

static void test_default_station_group() {
    const RdsGroup group = nexuswave::rds_group_0a(RdsStation{}, 0);
    CHECK(group.info[0] == 0x0000);
    CHECK(group.info[1] == 0x0008);  // the music flag; the stereo bit travels with segment 3
    CHECK(nexuswave::rds_group_0a(RdsStation{}, 3).info[1] == 0x000F);
    CHECK(group.info[2] == 0xE0CD);
    CHECK(group.info[3] == 0x2020);  // two spaces
}

static int decoder_bits(const RdsStation& station) {
    int bits = 0;
    for (int segment = 0; segment < 4; ++segment) {
        bits = (bits << 1) | ((nexuswave::rds_group_0a(station, segment).info[1] >> 2) & 1);
    }
    return bits;
}

static void test_decoder_identification_is_derived_from_the_stereo_signal() {
    RdsStation station;  // nothing configured: the signal is stereo
    CHECK(!station.di.has_value());
    CHECK(decoder_bits(station) == 0x1);
    CHECK(nexuswave::rds_decoder_identification(station) == 0x1);
    station.stereo = false;
    CHECK(decoder_bits(station) == 0x0);
    // A value fixed by the operator wins over the signal, both ways.
    station.stereo = true;
    station.di = 0;
    CHECK(decoder_bits(station) == 0x0);
    station.stereo = false;
    station.di = 0xF;
    CHECK(decoder_bits(station) == 0xF);
    station.di = 0x4;
    CHECK(decoder_bits(station) == 0x4);
}

static void test_traffic_announcement_is_not_blocked_by_the_traffic_programme_flag() {
    RdsStation station;
    station.tp = false;
    station.ta = true;
    nexuswave::PsSequencer sequencer(station);
    for (int i = 0; i < 4; ++i) {
        const std::uint16_t b = sequencer.next().info[1];
        CHECK(((b >> 10) & 1) == 0);
        CHECK(((b >> 4) & 1) == 1);
    }
}

static void test_all_flags_set_in_the_last_segment() {
    RdsStation station = make_station();
    station.pty = 31;
    station.tp = true;
    station.ta = true;
    station.music = true;
    station.di = 0xF;
    // TP 0x400, PTY 0x3E0, TA 0x10, music 0x8, decoder bit 0x4 and segment 3.
    CHECK(nexuswave::rds_group_0a(station, 3).info[1] == 0x07FF);
}

static void test_programme_type_is_masked_to_five_bits() {
    RdsStation station = make_station();
    station.pty = 0xFF;
    station.music = false;
    CHECK(nexuswave::rds_group_0a(station, 0).info[1] == 0x03E0);  // nothing spills into the TP bit
}

static void test_decoder_bit_follows_the_segment() {
    RdsStation station = make_station();
    station.di = 0xA;  // 1010: segments 0 and 2 carry a one
    CHECK(((nexuswave::rds_group_0a(station, 0).info[1] >> 2) & 1) == 1);
    CHECK(((nexuswave::rds_group_0a(station, 1).info[1] >> 2) & 1) == 0);
    CHECK(((nexuswave::rds_group_0a(station, 2).info[1] >> 2) & 1) == 1);
    CHECK(((nexuswave::rds_group_0a(station, 3).info[1] >> 2) & 1) == 0);
    station.di = 0xF0;  // only the low four bits are used
    for (int segment = 0; segment < 4; ++segment) {
        CHECK(((nexuswave::rds_group_0a(station, segment).info[1] >> 2) & 1) == 0);
    }
}

static void test_pi_and_filler_are_the_same_in_every_segment() {
    for (int segment = 0; segment < 4; ++segment) {
        const RdsGroup group = nexuswave::rds_group_0a(make_station(), segment);
        CHECK(group.info[0] == 0x1234);
        CHECK(group.info[2] == 0xE0CD);
    }
}

static void test_negative_segment_wraps() {
    CHECK(nexuswave::rds_group_0a(make_station(), -1).segment == 3);
    CHECK(nexuswave::rds_group_0a(make_station(), -1).blocks[3] == nexuswave::rds_group_0a(make_station(), 3).blocks[3]);
}

static void test_name_length_and_bytes() {
    RdsStation station = make_station();
    station.ps = "NEXUSWAVE";  // one too long
    CHECK(nexuswave::rds_group_0a(station, 3).info[3] == chars('A', 'V'));
    station.ps = "";
    CHECK(nexuswave::rds_group_0a(station, 2).info[3] == 0x2020);
    station.ps = std::string(1, static_cast<char>(0xE9)) + "BCDEFGH";  // a byte above 0x7F is sent as it is
    CHECK(nexuswave::rds_group_0a(station, 0).info[3] == 0xE942);
}

static void test_name_set_before_the_first_group_applies_at_once() {
    PsSequencer sequencer(make_station());
    RdsStation changed = make_station();
    changed.ps = "OTHERNAM";
    sequencer.set_station(changed);
    CHECK(sequencer.next().info[3] == chars('O', 'T'));
}

static void test_last_change_in_a_cycle_wins() {
    PsSequencer sequencer(make_station());
    CHECK(sequencer.next().info[3] == chars('N', 'E'));
    RdsStation first = make_station();
    first.ps = "AAAAAAAA";
    sequencer.set_station(first);
    RdsStation second = make_station();
    second.ps = "BBBBBBBB";
    sequencer.set_station(second);
    CHECK(sequencer.next().info[3] == chars('X', 'U'));
    CHECK(sequencer.next().info[3] == chars('S', 'W'));
    CHECK(sequencer.next().info[3] == chars('A', 'V'));
    CHECK(sequencer.next().info[3] == chars('B', 'B'));
}

static void test_identification_change_also_waits_for_the_next_cycle() {
    PsSequencer sequencer(make_station());
    CHECK(sequencer.next().info[0] == 0x1234);
    RdsStation changed = make_station();
    changed.pi = 0x4321;
    sequencer.set_station(changed);
    for (int i = 0; i < 3; ++i) {
        CHECK(sequencer.next().info[0] == 0x1234);
    }
    CHECK(sequencer.next().info[0] == 0x4321);
}

static void test_sequencer_keeps_cycling() {
    PsSequencer sequencer(make_station());
    for (int i = 0; i < 100; ++i) {
        CHECK(sequencer.next_segment() == i % 4);
        CHECK(sequencer.next().segment == i % 4);
    }
}
int main() {
    test_known_vectors();
    test_blocks_are_valid_only_in_their_position();
    test_single_bit_errors_are_detected();
    test_bursts_up_to_ten_bits_are_detected();
    test_group_fields();
    test_every_block_of_a_group_is_valid();
    test_segment_wraps();
    test_short_name_is_padded();
    test_bits();
    test_sequencer_cycles_and_rebuilds_the_name();
    test_name_change_waits_for_the_next_cycle();
    test_remainder_edges();
    test_zero_information_gives_the_offset_word();
    test_bits_above_the_block_are_ignored();
    test_default_station_group();
    test_decoder_identification_is_derived_from_the_stereo_signal();
    test_traffic_announcement_is_not_blocked_by_the_traffic_programme_flag();
    test_all_flags_set_in_the_last_segment();
    test_programme_type_is_masked_to_five_bits();
    test_decoder_bit_follows_the_segment();
    test_pi_and_filler_are_the_same_in_every_segment();
    test_negative_segment_wraps();
    test_name_length_and_bytes();
    test_name_set_before_the_first_group_applies_at_once();
    test_last_change_in_a_cycle_wins();
    test_identification_change_also_waits_for_the_next_cycle();
    test_sequencer_keeps_cycling();
    std::printf("%d failure(s)\n", failures);
    return failures == 0 ? 0 : 1;
}
