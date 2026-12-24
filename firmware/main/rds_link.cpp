// NEXUSWAVE-NODE-RDS - see rds_link.hpp. Not yet run on a board.
// Copyright (C) 2026 JuanenRac (Electro Hobby 3D) <electrohobby3d@gmail.com>. GPL-3.0-or-later.
//
// The order rds.apply arrives over the MQTT link of the common base; the settings are kept in NVS. They are held by the
// scheduler of the node; nothing here generates the subcarrier.

#include "rds_link.hpp"

#include <string>

#include "esp_log.h"
#include "nvs.h"
#include "rds_link_app.hpp"

namespace nexuswave::esp {
namespace {

constexpr const char* kTag = "nexuswave-rds";
constexpr const char* kNamespace = "rds";
constexpr const char* kKey = "settings";

class NvsRdsStore : public RdsStore {
public:
    bool load(std::string& out) override {
        nvs_handle_t handle;
        if (nvs_open(kNamespace, NVS_READONLY, &handle) != ESP_OK) return false;
        std::size_t length = 0;
        bool ok = nvs_get_blob(handle, kKey, nullptr, &length) == ESP_OK && length > 0 && length <= kRdsMaxFileBytes;
        if (ok) {
            out.resize(length);
            ok = nvs_get_blob(handle, kKey, &out[0], &length) == ESP_OK;
        }
        nvs_close(handle);
        return ok;
    }

    bool save(const std::string& text) override {
        nvs_handle_t handle;
        if (nvs_open(kNamespace, NVS_READWRITE, &handle) != ESP_OK) return false;
        const bool ok = nvs_set_blob(handle, kKey, text.data(), text.size()) == ESP_OK && nvs_commit(handle) == ESP_OK;
        nvs_close(handle);
        return ok;
    }
};

}  // namespace

NodeApp* rds_app() {
    static NvsRdsStore store;
    static RdsScheduler scheduler{RdsProfile::kFull};
    static RdsOrders orders(scheduler, store);
    static RdsLinkApp app(orders, &scheduler);
    if (orders.restore()) ESP_LOGI(kTag, "the kept RDS settings are in use");
    return &app;
}

}  // namespace nexuswave::esp
