// NEXUSWAVE-NODE-RDS - see rds_link.hpp. Not yet run on a board.
// Copyright (C) 2026 JuanenRac (Electro Hobby 3D) <electrohobby3d@gmail.com>. GPL-3.0-or-later.
//
// The order rds.apply arrives over the MQTT link of the common base; the settings are kept in NVS. They are held by the
// scheduler of the node, with the timetable and the TCP inputs over them, and
// an optional RadioText source outside the node; nothing here generates the subcarrier.

#include "rds_link.hpp"

#include <ctime>
#include <string>

#include "console.hpp"
#include "esp_log.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "nvs.h"
#include "rds_link_app.hpp"
#include "dsp/rds_sockets.hpp"
#include "rds2_sim.hpp"
#include "rds_sources.hpp"
#include "rds_sources_net.hpp"

namespace nexuswave::esp {
namespace {

constexpr const char* kTag = "nexuswave-rds";
constexpr const char* kNamespace = "rds";
constexpr const char* kKey = "settings";
constexpr const char* kSourceKey = "source";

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

class NvsSourceStore : public RdsSourceStore {
public:
    bool load(std::string& out) override {
        nvs_handle_t handle;
        if (nvs_open(kNamespace, NVS_READONLY, &handle) != ESP_OK) return false;
        std::size_t length = 0;
        bool ok = nvs_get_blob(handle, kSourceKey, nullptr, &length) == ESP_OK && length > 0 && length <= 8192;
        if (ok) {
            out.resize(length);
            ok = nvs_get_blob(handle, kSourceKey, &out[0], &length) == ESP_OK;
        }
        nvs_close(handle);
        return ok;
    }

    bool save(const std::string& text) override {
        nvs_handle_t handle;
        if (nvs_open(kNamespace, NVS_READWRITE, &handle) != ESP_OK) return false;
        const bool ok = nvs_set_blob(handle, kSourceKey, text.data(), text.size()) == ESP_OK && nvs_commit(handle) == ESP_OK;
        nvs_close(handle);
        return ok;
    }
};

// The RDS of this node: what lives as long as it does.
struct Rds {
    NvsRdsStore store;
    RdsScheduler scheduler{RdsProfile::kFull};
    RdsLive live{scheduler};
    RdsOrders orders{live, store};
    RdsLinkApp app{orders, &scheduler, &store};
    NvsSourceStore source_store;
    RdsSocketFetcher fetcher;  // no folder: the node has no files to read
    RdsSources sources{live, app.guard(), source_store, fetcher};
    Rds2Control rds2;  // a plan in simulation, off at every start
};

Rds& rds() {
    static Rds instance;
    return instance;
}

void inputs_task(void*) {
    static RdsInputServer server;
    Rds& node = rds();
    while (true) {
        {
            const std::time_t now = std::time(nullptr);
            // Before 2024 the clock has not been set by a time server.
            const std::optional<std::uint64_t> utc =
                now > 1704067200 ? std::optional<std::uint64_t>(static_cast<std::uint64_t>(now)) : std::nullopt;
            const std::lock_guard<std::mutex> lock(node.app.guard());
            node.live.tick(utc, static_cast<std::uint64_t>(esp_timer_get_time() / 1000000));
        }
        server.poll(node.live, node.app.guard(), 200);
        vTaskDelay(pdMS_TO_TICKS(20));  // with no port open there is nothing to wait for
    }
}

// Reading from outside may take seconds, so it has a task of its own and never holds up the inputs.
void source_task(void*) {
    Rds& node = rds();
    while (true) {
        const std::time_t now = std::time(nullptr);
        const std::optional<std::uint64_t> utc =
            now > 1704067200 ? std::optional<std::uint64_t>(static_cast<std::uint64_t>(now)) : std::nullopt;
        node.sources.poll(static_cast<std::uint64_t>(esp_timer_get_time() / 1000000), utc);
        vTaskDelay(pdMS_TO_TICKS(500));
    }
}

}  // namespace

NodeApp* rds_app() {
    if (rds().orders.restore()) ESP_LOGI(kTag, "the kept RDS settings are in use");
    rds().sources.restore();
    node_commands() = [](const std::string& line, std::string& answer) {
        return rds().app.command(line, answer) || rds().sources.command(line, answer) || rds().rds2.command(line, answer);
    };
    return &rds().app;
}

void start_rds_inputs() {
    if (xTaskCreate(inputs_task, "rds-inputs", 12288, nullptr, 2, nullptr) != pdPASS) {
        ESP_LOGE(kTag, "the task of the RDS inputs could not be started");
    }
    if (xTaskCreate(source_task, "rds-source", 12288, nullptr, 1, nullptr) != pdPASS) {
        ESP_LOGE(kTag, "the task of the RadioText source could not be started");
    }
}

}  // namespace nexuswave::esp
