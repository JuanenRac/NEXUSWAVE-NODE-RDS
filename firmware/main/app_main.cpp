// NEXUSWAVE-NODE-RDS - firmware entry point: the common base and the RDS settings that come from the server.
// The subcarrier is not generated on the chip yet.
// Copyright (C) 2026 JuanenRac (Electro Hobby 3D) <electrohobby3d@gmail.com>. GPL-3.0-or-later.

#include "nexuswave_platform.hpp"
#include "rds_link.hpp"

extern "C" void app_main(void) {
    nexuswave::esp::start_node("nexuswave-node-rds", nexuswave::Settings{}, nexuswave::esp::rds_app());
    nexuswave::esp::start_rds_inputs();
}
