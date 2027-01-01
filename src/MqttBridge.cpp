/**
 * @file        MqttBridge.cpp
 * @brief       ESP-IDF 原生 esp-mqtt 客户端封装与事件桥接类
 * @author      IYATT-yx
 * @copyright   Copyright (c) 2027 IYATT-yx.
 *              Licensed under the MIT License. See LICENSE file in the project root for full license information.
 */
#include "MqttBridge.hpp"

MqttBridge::MqttBridge() : client(nullptr), identityRef(nullptr), connected(false), haOnlineResetPending(false)
{
}

void MqttBridge::init(const NodeIdentity &identity)
{
    this->identityRef = &identity;

    esp_mqtt_client_config_t mqttCfg = {};
    mqttCfg.broker.address.uri = MqttConfig::brokerUri;
    mqttCfg.credentials.client_id = this->identityRef->deviceId;
    mqttCfg.credentials.username = MqttConfig::user;
    mqttCfg.credentials.authentication.password = MqttConfig::pass;

    // 显式使用 MQTT 3.1.1
    mqttCfg.session.protocol_ver = MQTT_PROTOCOL_V_3_1_1;
    mqttCfg.session.keepalive = MqttConfig::keepaliveSec;
    mqttCfg.session.disable_clean_session = false;

    // 遗嘱消息 (LWT)
    mqttCfg.session.last_will.topic = this->identityRef->availabilityTopic;
    mqttCfg.session.last_will.msg = DeviceConfig::payloadNotAvailable;
    mqttCfg.session.last_will.msg_len = static_cast<int>(strlen(DeviceConfig::payloadNotAvailable));
    mqttCfg.session.last_will.qos = 1;
    mqttCfg.session.last_will.retain = 1;

    // 自动重连与缓冲
    mqttCfg.network.disable_auto_reconnect = false;
    mqttCfg.network.reconnect_timeout_ms = MqttConfig::reconnectTimeoutMs;
    mqttCfg.buffer.size = MqttConfig::bufferSize;
    mqttCfg.buffer.out_size = MqttConfig::outBufferSize;

    this->client = esp_mqtt_client_init(&mqttCfg);
    esp_mqtt_client_register_event(this->client, MQTT_EVENT_ANY, &MqttBridge::eventHandler, this);
    esp_mqtt_client_start(this->client);
}

bool MqttBridge::publish(const char *topic, const char *payload, int qos, int retain)
{
    if (this->client == nullptr || !this->connected || topic == nullptr || payload == nullptr)
    {
        return false;
    }
    int msgId = esp_mqtt_client_publish(this->client, topic, payload, 0, qos, retain);
    return (msgId >= 0);
}

bool MqttBridge::isInitialized() const
{
    return (this->client != nullptr);
}

bool MqttBridge::isConnected() const
{
    return this->connected;
}

void MqttBridge::setConnected(bool connected)
{
    this->connected = connected;
}

bool MqttBridge::consumeHaOnlineReset()
{
    if (!this->haOnlineResetPending)
    {
        return false;
    }
    this->haOnlineResetPending = false;
    return true;
}

void MqttBridge::clearHaOnlineReset()
{
    this->haOnlineResetPending = false;
}

void MqttBridge::eventHandler(void *handlerArgs, esp_event_base_t base, int32_t eventId, void *eventData)
{
    auto *self = static_cast<MqttBridge *>(handlerArgs);
    auto *event = static_cast<esp_mqtt_event_handle_t>(eventData);
    if (self != nullptr)
    {
        self->handleEvent(eventId, event);
    }
}

void MqttBridge::handleEvent(int32_t eventId, esp_mqtt_event_handle_t event)
{
    switch (static_cast<esp_mqtt_event_id_t>(eventId))
    {
        case MQTT_EVENT_CONNECTED:
        {
            Serial.println("esp-mqtt (3.1.1) connected.");
            this->connected = true;
            this->haOnlineResetPending = true;
            if (this->identityRef != nullptr && event != nullptr)
            {
                esp_mqtt_client_subscribe(event->client, DeviceConfig::haStatusTopic, 1);
                esp_mqtt_client_publish(event->client, this->identityRef->availabilityTopic, DeviceConfig::payloadAvailable, 0, 1, 1);
            }
            break;
        }
        case MQTT_EVENT_DISCONNECTED:
        {
            Serial.println("esp-mqtt (3.1.1) disconnected.");
            this->connected = false;
            break;
        }
        case MQTT_EVENT_DATA:
        {
            if (event != nullptr &&
                event->topic_len == static_cast<int>(strlen(DeviceConfig::haStatusTopic)) &&
                strncmp(event->topic, DeviceConfig::haStatusTopic, event->topic_len) == 0 &&
                event->data_len == static_cast<int>(strlen(DeviceConfig::payloadAvailable)) &&
                strncmp(event->data, DeviceConfig::payloadAvailable, event->data_len) == 0)
            {
                this->haOnlineResetPending = true;
            }
            break;
        }
        case MQTT_EVENT_ERROR:
        {
            if (event != nullptr && event->error_handle != nullptr)
            {
                Serial.printf("esp-mqtt error type=%d, sockErrno=%d\n", event->error_handle->error_type, event->error_handle->esp_transport_sock_errno);
            }
            break;
        }
        default:
        {
            break;
        }
    }
}