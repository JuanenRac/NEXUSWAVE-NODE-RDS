// NEXUSWAVE-NODE-RDS - what this node adds to the common MQTT link: the order "rds.apply".
// Copyright (C) 2026 JuanenRac (Electro Hobby 3D) <electrohobby3d@gmail.com>. GPL-3.0-or-later.

#pragma once

#include <string>
#include <vector>

#include "base/node_link.hpp"
#include "rds_engine.hpp"

namespace nexuswave {

class RdsLinkApp : public NodeApp {
public:
    explicit RdsLinkApp(RdsOrders& orders) : orders_(orders) {}

    std::vector<std::string> capabilities() override { return {"rds.apply"}; }
    std::vector<std::string> health_messages() override { return {"subcarrier_not_generated"}; }

    bool handle(const NodeOrder& order, std::vector<NodeAnswer>& answers) override {
        if (order.name != "rds.apply") return false;
        const std::string* settings = order.arguments != nullptr ? order.arguments->string_of("settings") : nullptr;
        // The link has already judged the time limit.
        for (const RdsAnswer& answer : orders_.handle({order.name, settings != nullptr ? *settings : "", order.expires_ms})) {
            answers.push_back({answer.result, answer.reason});
        }
        return true;
    }

private:
    RdsOrders& orders_;
};

}  // namespace nexuswave
