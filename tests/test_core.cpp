// NEXUSWAVE-NODE-RDS - tests of the core.
// Copyright (C) 2026 JuanenRac (Electro Hobby 3D) <electrohobby3d@gmail.com>. GPL-3.0-or-later.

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

static void test_programme_service_lengths() {
    CHECK(nexuswave::programme_service("") == std::string(8, ' '));
    CHECK(nexuswave::programme_service("ABCDEFGH") == "ABCDEFGH");
    CHECK(nexuswave::programme_service("ABCDEFGHI") == "ABCDEFGH");
    CHECK(nexuswave::programme_service("A") == "A       ");
}

static void test_profile_group_matrix() {
    using nexuswave::profile_sends;
    using nexuswave::RdsProfile;
    CHECK(profile_sends(RdsProfile::kBasic, 0));
    CHECK(profile_sends(RdsProfile::kAdvanced, 0));
    CHECK(profile_sends(RdsProfile::kFull, 0));
    CHECK(!profile_sends(RdsProfile::kBasic, 2));
    CHECK(profile_sends(RdsProfile::kAdvanced, 2));
    CHECK(profile_sends(RdsProfile::kFull, 2));
    CHECK(!profile_sends(RdsProfile::kBasic, 4));
    CHECK(!profile_sends(RdsProfile::kAdvanced, 4));
    CHECK(profile_sends(RdsProfile::kFull, 4));
}

static void test_unknown_group_types_are_never_sent() {
    using nexuswave::profile_sends;
    using nexuswave::RdsProfile;
    const int types[] = {-1, 5, 6, 16, 31, 100};
    for (const int type : types) {
        CHECK(!profile_sends(RdsProfile::kBasic, type));
        CHECK(!profile_sends(RdsProfile::kAdvanced, type));
        CHECK(!profile_sends(RdsProfile::kFull, type));
    }
}

static void test_the_station_groups_are_of_the_full_profile() {
    using nexuswave::profile_sends;
    using nexuswave::RdsProfile;
    for (const int type : {1, 3, 8, 9, 10, 11, 15}) {
        CHECK(!profile_sends(RdsProfile::kBasic, type));
        CHECK(!profile_sends(RdsProfile::kAdvanced, type));
        CHECK(profile_sends(RdsProfile::kFull, type));
    }
}

int main() {
    test_programme_service_lengths();
    test_profile_group_matrix();
    test_unknown_group_types_are_never_sent();
    test_the_station_groups_are_of_the_full_profile();
    CHECK(nexuswave::programme_service("NEXUS") == "NEXUS   ");
    CHECK(nexuswave::programme_service("LONGSTATIONNAME") == "LONGSTAT");
    CHECK(nexuswave::profile_sends(nexuswave::RdsProfile::kBasic, 0));
    CHECK(!nexuswave::profile_sends(nexuswave::RdsProfile::kBasic, 2));
    CHECK(nexuswave::profile_sends(nexuswave::RdsProfile::kFull, 4));
    std::printf("%d failure(s)\n", failures);
    return failures == 0 ? 0 : 1;
}
