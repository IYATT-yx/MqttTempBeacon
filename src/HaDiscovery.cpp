/**
 * @file        HaDiscovery.cpp
 * @brief       Home Assistant MQTT Discovery 配置发布器类
 * @author      IYATT-yx
 * @copyright   Copyright (c) 2027 IYATT-yx.
 *              Licensed under the MIT License. See LICENSE file in the project root for full license information.
 */
#include "HaDiscovery.hpp"

HaDiscovery::HaDiscovery(MqttBridge &mqttBridge, const NodeIdentity &identity) : mqttBridge(mqttBridge), identity(identity)
{
}

void HaDiscovery::fillDeviceObject(JsonObject dev) const
{
    JsonArray identifiers = dev["identifiers"].to<JsonArray>();
    identifiers.add(this->identity.deviceId);

    dev["name"] = this->identity.deviceName;
    dev["model"] = DeviceConfig::model;
    dev["manufacturer"] = DeviceConfig::manufacturer;
    dev["sw_version"] = DeviceConfig::swVersion;
}

bool HaDiscovery::publishSingleSensorDiscovery(const char *objectId, const char *name, const char *uniqueId, const char *stateTopic, const char *unit, const char *deviceClass,
                                               const char *stateClass, const char *valueTemplate, const char *entityCategory, const char *icon, const char *attrTopic)
{
    char configTopic[BufferConfig::configTopicLen];
    snprintf(configTopic, sizeof(configTopic),
             "%s/sensor/%s/%s/config",
             DeviceConfig::haDiscoveryPrefix, this->identity.deviceId, objectId);

    JsonDocument doc;
    doc["name"] = name;
    doc["unique_id"] = uniqueId;
    doc["state_topic"] = stateTopic;
    doc["availability_topic"] = this->identity.availabilityTopic;
    doc["payload_available"] = DeviceConfig::payloadAvailable;
    doc["payload_not_available"] = DeviceConfig::payloadNotAvailable;

    if (unit != nullptr)
    {
        doc["unit_of_measurement"] = unit;
    }
    if (deviceClass != nullptr)
    {
        doc["device_class"] = deviceClass;
    }
    if (stateClass != nullptr)
    {
        doc["state_class"] = stateClass;
    }
    if (valueTemplate != nullptr)
    {
        doc["value_template"] = valueTemplate;
    }
    if (entityCategory != nullptr)
    {
        doc["entity_category"] = entityCategory;
    }
    if (icon != nullptr)
    {
        doc["icon"] = icon;
    }
    if (attrTopic != nullptr)
    {
        doc["json_attributes_topic"] = attrTopic;
    }

    this->fillDeviceObject(doc["device"].to<JsonObject>());

    String payload;
    serializeJson(doc, payload);
    return this->mqttBridge.publish(configTopic, payload.c_str(), 1, 1);
}

bool HaDiscovery::publishNodeDiscovery()
{
    bool ok = this->mqttBridge.publish(this->identity.availabilityTopic, DeviceConfig::payloadAvailable, 1, 1);

    char ssidTopic[BufferConfig::topicLen], ipTopic[BufferConfig::topicLen];
    char rssiTopic[BufferConfig::topicLen], countTopic[BufferConfig::topicLen];
    char heapTopic[BufferConfig::topicLen], maxAllocTopic[BufferConfig::topicLen];
    char cycleTopic[BufferConfig::topicLen], sysAttrTopic[BufferConfig::topicLen];

    snprintf(ssidTopic, sizeof(ssidTopic), "%s/%s/wifi/ssid", DeviceConfig::topicRoot, this->identity.deviceId);
    snprintf(ipTopic, sizeof(ipTopic), "%s/%s/wifi/ip", DeviceConfig::topicRoot, this->identity.deviceId);
    snprintf(rssiTopic, sizeof(rssiTopic), "%s/%s/wifi/rssi", DeviceConfig::topicRoot, this->identity.deviceId);
    snprintf(countTopic, sizeof(countTopic), "%s/%s/sensors/count", DeviceConfig::topicRoot, this->identity.deviceId);
    snprintf(heapTopic, sizeof(heapTopic), "%s/%s/system/freeHeapKb", DeviceConfig::topicRoot, this->identity.deviceId);
    snprintf(maxAllocTopic, sizeof(maxAllocTopic), "%s/%s/system/maxAllocKb", DeviceConfig::topicRoot, this->identity.deviceId);
    snprintf(cycleTopic, sizeof(cycleTopic), "%s/%s/system/cycleMs", DeviceConfig::topicRoot, this->identity.deviceId);
    snprintf(sysAttrTopic, sizeof(sysAttrTopic), "%s/%s/system/attr", DeviceConfig::topicRoot, this->identity.deviceId);

    char uidSsid[BufferConfig::uidLen], uidIp[BufferConfig::uidLen], uidRssi[BufferConfig::uidLen];
    char uidCount[BufferConfig::uidLen], uidHeap[BufferConfig::uidLen], uidMaxAlloc[BufferConfig::uidLen];
    char uidCycle[BufferConfig::uidLen];

    snprintf(uidSsid, sizeof(uidSsid), "%s_wifiSsid", this->identity.macStr);
    snprintf(uidIp, sizeof(uidIp), "%s_wifiIp", this->identity.macStr);
    snprintf(uidRssi, sizeof(uidRssi), "%s_wifiRssi", this->identity.macStr);
    snprintf(uidCount, sizeof(uidCount), "%s_sensorCount", this->identity.macStr);
    snprintf(uidHeap, sizeof(uidHeap), "%s_freeHeapKb", this->identity.macStr);
    snprintf(uidMaxAlloc, sizeof(uidMaxAlloc), "%s_maxAllocKb", this->identity.macStr);
    snprintf(uidCycle, sizeof(uidCycle), "%s_cycleMs", this->identity.macStr);

    ok &= this->publishSingleSensorDiscovery("diag_01_wifiSsid", "WiFi SSID", uidSsid, ssidTopic,
                                             nullptr, nullptr, nullptr, nullptr, "diagnostic", "mdi:wifi", sysAttrTopic);
    ok &= this->publishSingleSensorDiscovery("diag_02_wifiIp", "IP Address", uidIp, ipTopic,
                                             nullptr, nullptr, nullptr, nullptr, "diagnostic", "mdi:ip-network", nullptr);
    ok &= this->publishSingleSensorDiscovery("diag_03_wifiRssi", "WiFi Signal", uidRssi, rssiTopic,
                                             "dBm", "signal_strength", "measurement", nullptr, "diagnostic", nullptr, nullptr);
    ok &= this->publishSingleSensorDiscovery("diag_04_sensorCount", "DS18B20 Count", uidCount, countTopic,
                                             nullptr, nullptr, "measurement", nullptr, "diagnostic", "mdi:thermometer-lines", nullptr);
    ok &= this->publishSingleSensorDiscovery("diag_05_freeHeapKb", "Free Heap", uidHeap, heapTopic,
                                             "kB", nullptr, "measurement", nullptr, "diagnostic", "mdi:memory", nullptr);
    ok &= this->publishSingleSensorDiscovery("diag_06_maxAllocKb", "Max Alloc Block", uidMaxAlloc, maxAllocTopic,
                                             "kB", nullptr, "measurement", nullptr, "diagnostic", "mdi:memory", nullptr);
    ok &= this->publishSingleSensorDiscovery("diag_07_cycleMs", "Refresh Time", uidCycle, cycleTopic,
                                             "ms", nullptr, "measurement", nullptr, "diagnostic", "mdi:timer-outline", nullptr);

    return ok;
}

bool HaDiscovery::publishProbeDiscovery(int slotIndex, const SensorSlot &slot)
{
    const char *rom = slot.romHex;
    const char *shortId = rom + 10;
    int displayIndex = slotIndex + 1;

    char objTemp[BufferConfig::objIdLen], objStatus[BufferConfig::objIdLen];
    snprintf(objTemp, sizeof(objTemp), "probe_%02d_%s_1_temp", displayIndex, shortId);
    snprintf(objStatus, sizeof(objStatus), "probe_%02d_%s_2_status", displayIndex, shortId);

    char uidTemp[BufferConfig::uidLen], uidStatus[BufferConfig::uidLen];
    snprintf(uidTemp, sizeof(uidTemp), "%s_ds_%s_temp", this->identity.macStr, rom);
    snprintf(uidStatus, sizeof(uidStatus), "%s_ds_%s_status", this->identity.macStr, rom);

    char nameTemp[BufferConfig::entityNameLen], nameStatus[BufferConfig::entityNameLen];
    snprintf(nameTemp, sizeof(nameTemp), "温度传感器 %s 温度", shortId);
    snprintf(nameStatus, sizeof(nameStatus), "温度传感器 %s 状态", shortId);

    char tempTopic[BufferConfig::topicLen], statusTopic[BufferConfig::topicLen], attrTopic[BufferConfig::topicLen];
    snprintf(tempTopic, sizeof(tempTopic), "%s/%s/probe/%s/temp", DeviceConfig::topicRoot, this->identity.deviceId, rom);
    snprintf(statusTopic, sizeof(statusTopic), "%s/%s/probe/%s/status", DeviceConfig::topicRoot, this->identity.deviceId, rom);
    snprintf(attrTopic, sizeof(attrTopic), "%s/%s/probe/%s/attr", DeviceConfig::topicRoot, this->identity.deviceId, rom);

    bool okTemp = this->publishSingleSensorDiscovery(
        objTemp, nameTemp, uidTemp, tempTopic,
        "°C", "temperature", "measurement",
        "{% set v = value | float(none) %}{% if v is not none and -55 <= v <= 125 %}{{ v | round(1) }}{% endif %}",
        nullptr, nullptr, attrTopic);

    bool okStatus = this->publishSingleSensorDiscovery(
        objStatus, nameStatus, uidStatus, statusTopic,
        nullptr, nullptr, nullptr, nullptr,
        "diagnostic", "mdi:check-circle-outline", nullptr);

    return okTemp && okStatus;
}