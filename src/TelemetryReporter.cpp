/**
 * @file        TelemetryReporter.cpp
 * @brief       温度节点遥测与诊断数据周期上报类
 * @author      IYATT-yx
 * @copyright   Copyright (c) 2027 IYATT-yx.
 *              Licensed under the MIT License. See LICENSE file in the project root for full license information.
 */
#include "TelemetryReporter.hpp"
#include <WiFi.h>
#include <ArduinoJson.h>

TelemetryReporter::TelemetryReporter(MqttBridge &mqttBridge, HaDiscovery &discovery, BusScanner &scanner, const NodeIdentity &identity) : mqttBridge(mqttBridge), discovery(discovery), scanner(scanner), identity(identity)
{
}

void TelemetryReporter::publishNodeTelemetry(uint32_t freeHeap, uint32_t maxAllocHeap, const RuntimeStats &stats)
{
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

    String ssid = WiFi.SSID();
    String ip = WiFi.localIP().toString();
    int rssi = WiFi.RSSI();
    int sensorCount = this->scanner.getSensorCount();

    uint32_t totalHeap = ESP.getHeapSize();
    float freeKb = static_cast<float>(freeHeap) / 1024.0f;
    float totalKb = static_cast<float>(totalHeap) / 1024.0f;
    float minFreeKb = static_cast<float>(stats.minFreeHeap) / 1024.0f;
    float maxAllocKb = static_cast<float>(maxAllocHeap) / 1024.0f;
    float minMaxAllocKb = static_cast<float>(stats.minMaxAllocHeap) / 1024.0f;

    char rssiBuf[BufferConfig::shortBufLen], countBuf[BufferConfig::countBufLen];
    char heapBuf[BufferConfig::shortBufLen], maxAllocBuf[BufferConfig::shortBufLen];
    char cycleBuf[BufferConfig::shortBufLen];

    snprintf(rssiBuf, sizeof(rssiBuf), "%d", rssi);
    snprintf(countBuf, sizeof(countBuf), "%d", sensorCount);
    snprintf(heapBuf, sizeof(heapBuf), "%.1f", freeKb);
    snprintf(maxAllocBuf, sizeof(maxAllocBuf), "%.1f", maxAllocKb);
    snprintf(cycleBuf, sizeof(cycleBuf), "%lu", stats.lastCycleMs);

    this->mqttBridge.publish(ssidTopic, ssid.c_str(), 0, 1);
    this->mqttBridge.publish(ipTopic, ip.c_str(), 0, 1);
    this->mqttBridge.publish(rssiTopic, rssiBuf, 0, 0);
    this->mqttBridge.publish(countTopic, countBuf, 0, 1);
    this->mqttBridge.publish(heapTopic, heapBuf, 0, 0);
    this->mqttBridge.publish(maxAllocTopic, maxAllocBuf, 0, 0);
    this->mqttBridge.publish(cycleTopic, cycleBuf, 0, 0);

    JsonDocument doc;
    doc["device_id"] = this->identity.deviceId;
    doc["mac"] = this->identity.macStr;
    doc["bssid"] = WiFi.BSSIDstr();
    doc["channel"] = WiFi.channel();
    doc["sensor_count"] = sensorCount;
    doc["uptime_s"] = millis() / 1000;
    doc["free_heap_kb"] = serialized(String(freeKb, 1));
    doc["total_heap_kb"] = serialized(String(totalKb, 1));
    doc["min_free_heap_kb"] = serialized(String(minFreeKb, 1));
    doc["max_alloc_heap_kb"] = serialized(String(maxAllocKb, 1));
    doc["min_max_alloc_heap_kb"] = serialized(String(minMaxAllocKb, 1));
    doc["last_cycle_ms"] = stats.lastCycleMs;
    doc["max_cycle_ms"] = stats.maxCycleMs;

    String payload;
    serializeJson(doc, payload);
    this->mqttBridge.publish(sysAttrTopic, payload.c_str(), 0, 1);
}

void TelemetryReporter::reportCycle(RuntimeStats &stats)
{
    unsigned long reportStartMs = millis();
    int sensorCount = this->scanner.getSensorCount();
    SensorSlot *sensorList = this->scanner.getSensorList();

    if (sensorCount > 0)
    {
        for (int i = 0; i < sensorCount; ++i)
        {
            SensorSlot &slot = sensorList[i];
            if (!slot.active)
            {
                continue;
            }

            if (!slot.discoveryPublished)
            {
                if (this->discovery.publishProbeDiscovery(i, slot))
                {
                    slot.discoveryPublished = true;
                }
            }

            float tempC = this->scanner.readTempC(slot.addr);

            char tempTopic[BufferConfig::topicLen], statusTopic[BufferConfig::topicLen], attrTopic[BufferConfig::topicLen];
            snprintf(tempTopic, sizeof(tempTopic), "%s/%s/probe/%s/temp",
                     DeviceConfig::topicRoot, this->identity.deviceId, slot.romHex);
            snprintf(statusTopic, sizeof(statusTopic), "%s/%s/probe/%s/status",
                     DeviceConfig::topicRoot, this->identity.deviceId, slot.romHex);
            snprintf(attrTopic, sizeof(attrTopic), "%s/%s/probe/%s/attr",
                     DeviceConfig::topicRoot, this->identity.deviceId, slot.romHex);

            bool isDisconnected = (tempC == DEVICE_DISCONNECTED_C);
            bool isNan = isnan(tempC);
            bool isLow = (!isDisconnected && !isNan && tempC < BusConfig::minValidTempC);
            bool isHigh = (!isDisconnected && !isNan && tempC > BusConfig::maxValidTempC);

            char statusBuf[BufferConfig::statusLen];
            char rawBuf[BufferConfig::rawTempLen];
            if (isNan)
            {
                snprintf(statusBuf, sizeof(statusBuf), "异常 (NAN)");
                snprintf(rawBuf, sizeof(rawBuf), "None");
            }
            else
            {
                snprintf(rawBuf, sizeof(rawBuf), "%.2f", tempC);
                if (isDisconnected)
                {
                    snprintf(statusBuf, sizeof(statusBuf), "异常 (断线 %.1f)", tempC);
                }
                else if (isLow)
                {
                    snprintf(statusBuf, sizeof(statusBuf), "异常 (低温 %.1f)", tempC);
                }
                else if (isHigh)
                {
                    snprintf(statusBuf, sizeof(statusBuf), "异常 (高温 %.1f)", tempC);
                }
                else
                {
                    snprintf(statusBuf, sizeof(statusBuf), "正常");
                    char tempBuf[BufferConfig::shortBufLen];
                    snprintf(tempBuf, sizeof(tempBuf), "%.1f", tempC);
                    this->mqttBridge.publish(tempTopic, tempBuf, 0, 0);
                }
            }

            if (strcmp(slot.lastStatus, statusBuf) != 0)
            {
                strncpy(slot.lastStatus, statusBuf, sizeof(slot.lastStatus) - 1);
                slot.lastStatus[sizeof(slot.lastStatus) - 1] = '\0';
                this->mqttBridge.publish(statusTopic, statusBuf, 1, 1);
            }

            JsonDocument attrDoc;
            attrDoc["rom_id"] = slot.romHex;
            attrDoc["raw_temp"] = rawBuf;
            attrDoc["status"] = statusBuf;
            attrDoc["uptime_s"] = millis() / 1000;

            String attrPayload;
            serializeJson(attrDoc, attrPayload);
            this->mqttBridge.publish(attrTopic, attrPayload.c_str(), 0, 1);

            Serial.printf("[%s] %s | raw=%s\n", slot.romHex, statusBuf, rawBuf);
        }
    }
    else
    {
        Serial.println("No DS18B20 sensors found on bus.");
    }

    stats.lastCycleMs = millis() - reportStartMs;
    if (stats.lastCycleMs > stats.maxCycleMs)
    {
        stats.maxCycleMs = stats.lastCycleMs;
    }

    uint32_t freeHeap = ESP.getFreeHeap();
    uint32_t maxAllocHeap = ESP.getMaxAllocHeap();
    if (freeHeap < stats.minFreeHeap)
    {
        stats.minFreeHeap = freeHeap;
    }
    if (maxAllocHeap < stats.minMaxAllocHeap)
    {
        stats.minMaxAllocHeap = maxAllocHeap;
    }

    this->publishNodeTelemetry(freeHeap, maxAllocHeap, stats);
    Serial.printf("ReportTime: %lu ms (max %lu ms) | Free: %.1f kB (min %.1f) | MaxAlloc: %.1f kB (min %.1f)\n",
                  stats.lastCycleMs, stats.maxCycleMs,
                  static_cast<float>(freeHeap) / 1024.0f,
                  static_cast<float>(stats.minFreeHeap) / 1024.0f,
                  static_cast<float>(maxAllocHeap) / 1024.0f,
                  static_cast<float>(stats.minMaxAllocHeap) / 1024.0f);
}