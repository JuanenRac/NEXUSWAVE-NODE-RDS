// NEXUSWAVE-NODE-RDS - the link of the node with the server over MQTT. Not yet run on a board.
// Copyright (C) 2026 JuanenRac (Electro Hobby 3D) <electrohobby3d@gmail.com>. GPL-3.0-or-later.

#pragma once

#include "node_config.hpp"

namespace nexuswave::esp {

// Adds the `mqtt ...` commands to the serial console: user, password and authority of the broker.
void add_rds_commands();

// Puts the kept RDS settings in use and, with mqtt_uri set, listens for new ones and says that the node is alive.
void start_rds_link(const Settings& settings);

}  // namespace nexuswave::esp
