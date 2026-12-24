// NEXUSWAVE-NODE-RDS - see rds_link.hpp. Not yet run on a board.
// Copyright (C) 2026 JuanenRac (Electro Hobby 3D) <electrohobby3d@gmail.com>. GPL-3.0-or-later.
//
// Receives the order rds.apply on nexuswave/<node_id>/node/command, keeps the settings in NVS and answers on
// .../node/command/result. The settings are held by the scheduler of the node; nothing here generates the subcarrier.

#include "rds_link.hpp"

#include <atomic>
#include <cstdint>
#include <cstdio>
#include <string>

#include "cJSON.h"
#include "console.hpp"
#include "esp_crt_bundle.h"
#include "esp_log.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "mqtt_client.h"
#include "mqtt_link.hpp"
#include "nvs.h"
#include "rds_order.hpp"

namespace nexuswave::esp {
namespace {

constexpr const char* kTag = "nexuswave-rds";
constexpr const char* kNamespace = "rds";
constexpr const char* kKey = "settings";
constexpr const char* kMqttNamespace = "rds-mqtt";
constexpr int kBufferBytes = 20 * 1024;  // a whole order: the settings, escaped, and the envelope
constexpr std::uint32_t kHeartbeatMs = 10000;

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

// NVS is not encrypted on this board: whoever holds it can read the password.
class NvsMqttLinkStore : public MqttLinkStore {
public:
    std::string load(const char* key) override {
        nvs_handle_t handle;
        if (nvs_open(kMqttNamespace, NVS_READONLY, &handle) != ESP_OK) return {};
        std::string out;
        std::size_t length = 0;
        if (nvs_get_blob(handle, key, nullptr, &length) == ESP_OK && length > 0 && length <= kMaxMqttCaBytes) {
            out.resize(length);
            if (nvs_get_blob(handle, key, &out[0], &length) != ESP_OK) out.clear();
        }
        nvs_close(handle);
        return out;
    }

    bool save(const char* key, const std::string& value) override {
        nvs_handle_t handle;
        if (nvs_open(kMqttNamespace, NVS_READWRITE, &handle) != ESP_OK) return false;
        bool ok = false;
        if (value.empty()) {
            const esp_err_t erased = nvs_erase_key(handle, key);
            ok = erased == ESP_OK || erased == ESP_ERR_NVS_NOT_FOUND;
        } else {
            ok = nvs_set_blob(handle, key, value.data(), value.size()) == ESP_OK;
        }
        ok = ok && nvs_commit(handle) == ESP_OK;
        nvs_close(handle);
        return ok;
    }
};

const char* text_of(const cJSON* object, const char* key) {
    const cJSON* item = cJSON_GetObjectItemCaseSensitive(object, key);
    return cJSON_IsString(item) ? item->valuestring : nullptr;
}

class Link {
public:
    explicit Link(const std::string& node_id) : node_id_(node_id), orders_(scheduler_, store_) {
        command_topic_ = "nexuswave/" + node_id_ + "/node/command";
    }

    void start(const std::string& uri, const MqttLinkSettings& security) {
        if (orders_.restore()) ESP_LOGI(kTag, "the kept RDS settings are in use");
        if (uri.empty()) {
            ESP_LOGI(kTag, "mqtt_uri is empty: no link with the server");
            return;
        }
        if (const char* refusal = mqtt_link_refusal(uri, security)) {
            ESP_LOGE(kTag, "no link with the server: %s", refusal);
            return;
        }
        if (uri.rfind("mqtt://", 0) == 0) ESP_LOGW(kTag, "the link with the broker is not encrypted");
        security_ = security;  // the client is handed pointers into it
        esp_mqtt_client_config_t config = {};
        config.broker.address.uri = uri.c_str();
        if (security_.ca.empty()) {
            config.broker.verification.crt_bundle_attach = esp_crt_bundle_attach;
        } else {
            config.broker.verification.certificate = security_.ca.c_str();
        }
        if (!security_.user.empty()) config.credentials.username = security_.user.c_str();
        if (!security_.password.empty()) config.credentials.authentication.password = security_.password.c_str();
        config.credentials.client_id = node_id_.c_str();
        config.buffer.size = kBufferBytes;
        config.task.stack_size = 12288;
        client_ = esp_mqtt_client_init(&config);
        if (client_ == nullptr) {
            ESP_LOGE(kTag, "the MQTT client could not be made");
            return;
        }
        esp_mqtt_client_register_event(client_, static_cast<esp_mqtt_event_id_t>(ESP_EVENT_ANY_ID), on_event, this);
        if (esp_mqtt_client_start(client_) != ESP_OK) {
            ESP_LOGE(kTag, "the MQTT client could not be started");
            return;
        }
        xTaskCreate([](void* self) { static_cast<Link*>(self)->heartbeat(); }, "rds-beat", 4096, this, 2, nullptr);
    }

private:
    static void on_event(void* self, esp_event_base_t, int32_t id, void* data) {
        auto* link = static_cast<Link*>(self);
        const auto* event = static_cast<esp_mqtt_event_handle_t>(data);
        if (id == MQTT_EVENT_CONNECTED) {
            link->connected_ = true;
            // A clean session: an order sent while the node was away is not delivered later.
            esp_mqtt_client_subscribe_single(event->client, link->command_topic_.c_str(), 1);
        } else if (id == MQTT_EVENT_DISCONNECTED) {
            link->connected_ = false;
        } else if (id == MQTT_EVENT_DATA) {
            // A retained or cut message is not an order.
            if (event->retain || event->data_len != event->total_data_len) return;
            if (std::string(event->topic, static_cast<std::size_t>(event->topic_len)) != link->command_topic_) return;
            link->receive(event->data, static_cast<std::size_t>(event->data_len));
        }
    }

    void receive(const char* data, std::size_t length) {
        cJSON* root = cJSON_ParseWithLength(data, length);
        if (root == nullptr) return;
        const char* version = text_of(root, "schema_version");
        const char* type = text_of(root, "msg_type");
        const char* destination = text_of(root, "destination");
        const cJSON* payload = cJSON_GetObjectItemCaseSensitive(root, "payload");
        const char* request = text_of(payload, "request_id");
        const char* name = text_of(payload, "name");
        if (version != nullptr && std::string(version) == "0.0.1" && type != nullptr && std::string(type) == "node.command" &&
            destination != nullptr && node_id_ == destination && request != nullptr && name != nullptr) {
            RdsOrder order;
            order.name = name;
            const char* settings = text_of(cJSON_GetObjectItemCaseSensitive(payload, "arguments"), "settings");
            if (settings != nullptr) order.settings = settings;
            // The node has no clock yet, so the time limit of the order is left to the server.
            for (const RdsAnswer& answer : orders_.handle(order)) {
                cJSON* content = cJSON_CreateObject();
                if (!answer.reason.empty()) cJSON_AddStringToObject(content, "reason", answer.reason.c_str());
                publish("node.command.result", "node/command/result", content, request, answer.result.c_str());
            }
        }
        cJSON_Delete(root);
    }

    // Takes ownership of the payload.
    void publish(const char* type, const char* channel, cJSON* payload, const char* correlation, const char* result) {
        const std::uint64_t uptime = static_cast<std::uint64_t>(esp_timer_get_time() / 1000);
        char id[96];
        std::snprintf(id, sizeof(id), "%s-%llu-%lu", node_id_.c_str(), static_cast<unsigned long long>(uptime),
                      static_cast<unsigned long>(++sent_));
        cJSON* message = cJSON_CreateObject();
        cJSON_AddStringToObject(message, "schema_version", "0.0.1");
        cJSON_AddStringToObject(message, "msg_type", type);
        cJSON_AddStringToObject(message, "msg_id", id);
        cJSON_AddNumberToObject(message, "timestamp_ms", static_cast<double>(uptime));
        cJSON_AddStringToObject(message, "source", node_id_.c_str());
        cJSON_AddItemToObject(message, "payload", payload);
        if (correlation != nullptr) cJSON_AddStringToObject(message, "correlation_id", correlation);
        if (result != nullptr) cJSON_AddStringToObject(message, "result", result);
        char* text = cJSON_PrintUnformatted(message);
        if (text != nullptr) {
            const std::string topic = "nexuswave/" + node_id_ + "/" + channel;
            esp_mqtt_client_enqueue(client_, topic.c_str(), text, 0, 1, 0, true);
            cJSON_free(text);
        }
        cJSON_Delete(message);
    }

    // So that the server lists the node and an order can be addressed to it.
    void heartbeat() {
        for (;;) {
            if (connected_) publish("state.heartbeat", "state/heartbeat", cJSON_CreateObject(), nullptr, nullptr);
            vTaskDelay(pdMS_TO_TICKS(kHeartbeatMs));
        }
    }

    const std::string node_id_;
    std::string command_topic_;
    RdsScheduler scheduler_{RdsProfile::kFull};  // declared before orders_, which holds a reference to it
    NvsRdsStore store_;
    RdsOrders orders_;
    MqttLinkSettings security_;
    esp_mqtt_client_handle_t client_ = nullptr;
    std::atomic<bool> connected_{false};
    std::atomic<std::uint32_t> sent_{0};
};

}  // namespace

namespace {

NvsMqttLinkStore& mqtt_store() {
    static NvsMqttLinkStore store;
    return store;
}

}  // namespace

void add_rds_commands() {
    static MqttLinkConsole console(mqtt_store());
    node_commands() = [](const std::string& line, std::string& answer) { return console.handle(line, answer); };
}

void start_rds_link(const Settings& settings) {
    static Link link(settings.node_id);
    link.start(settings.mqtt_uri, load_mqtt_link(mqtt_store()));
}

}  // namespace nexuswave::esp
