/**
 * @file        MqttTempBeacon.cpp
 * @brief       MQTT 温度信标
 * @details     本程序用于在 ESP32 上运行，通过 MQTT 协议将 DS18B20 温度传感器数据发布到 MQTT 服务器，支持同时连接多个 DS18B20 传感器。
 * @author      IYATT-yx
 * @copyright   Copyright (c) 2027 IYATT-yx.
 *              Licensed under the MIT License. See LICENSE file in the project root for full license information.
 */
#include <WiFi.h>
#include "BusScanner.hpp"
#include "HaDiscovery.hpp"
#include "MqttBridge.hpp"
#include "TelemetryReporter.hpp"

namespace
{
    NodeIdentity nodeIdentity;
    RuntimeStats runtimeStats;

    BusScanner busScanner;
    MqttBridge mqttBridge;
    HaDiscovery haDiscovery(mqttBridge, nodeIdentity);
    TelemetryReporter telemetryReporter(mqttBridge, haDiscovery, busScanner, nodeIdentity);

    bool nodeDiscoveryPublished = false;
    bool initialCycleStarted = false;
    bool conversionInProgress = false;

    unsigned long conversionStartMs = 0;
    unsigned long lastReportMs = 0;
    unsigned long lastRescanMs = 0;
    unsigned long lastWifiRetryMs = 0;

    bool refreshMacAndTopics()
    {
        uint8_t mac[6] = {0};
        WiFi.macAddress(mac);

        bool allZero = true;
        for (int i = 0; i < 6; ++i)
        {
            if (mac[i] != 0)
            {
                allZero = false;
                break;
            }
        }
        if (allZero)
        {
            return false;
        }

        snprintf(nodeIdentity.macStr, sizeof(nodeIdentity.macStr), "%02X%02X%02X%02X%02X%02X",
                 mac[0], mac[1], mac[2], mac[3], mac[4], mac[5]);
        snprintf(nodeIdentity.deviceId, sizeof(nodeIdentity.deviceId),
                 "%s_%s", DeviceConfig::prefix, nodeIdentity.macStr);
        snprintf(nodeIdentity.deviceName, sizeof(nodeIdentity.deviceName),
                 "ESP32温度计 (%s)", nodeIdentity.macStr + 6);
        snprintf(nodeIdentity.availabilityTopic, sizeof(nodeIdentity.availabilityTopic),
                 "%s/%s/status", DeviceConfig::topicRoot, nodeIdentity.deviceId);

        nodeIdentity.macReady = true;
        Serial.printf("Device ID: %s | Name: %s\n", nodeIdentity.deviceId, nodeIdentity.deviceName);
        return true;
    }

    void connectWifi()
    {
        if (WiFi.status() == WL_CONNECTED)
        {
            if (!nodeIdentity.macReady)
            {
                refreshMacAndTopics();
            }
            return;
        }

        WiFi.mode(WIFI_STA);
        WiFi.setSleep(false);
        if (!nodeIdentity.macReady)
        {
            refreshMacAndTopics();
        }

        unsigned long nowMs = millis();
        if (lastWifiRetryMs == 0 || (nowMs - lastWifiRetryMs >= WiFiConfig::retryIntervalMs))
        {
            lastWifiRetryMs = nowMs;
            WiFi.begin(WiFiConfig::ssid, WiFiConfig::pass);
            Serial.println("WiFi connecting...");
        }
    }

    void startConversionCycle()
    {
        busScanner.requestConversion();
        conversionStartMs = millis();
        conversionInProgress = true;
    }
}

void setup()
{
    Serial.begin(DeviceConfig::serialBaud);

    // 初始化 Wi-Fi 并等待拿到 IP（最多等 15s）
    connectWifi();
    unsigned long wifiStartMs = millis();
    while (WiFi.status() != WL_CONNECTED && (millis() - wifiStartMs < WiFiConfig::connectTimeoutMs))
    {
        delay(WiFiConfig::pollDelayMs);
        connectWifi();
    }

    Serial.print("WiFi status: ");
    Serial.print(WiFi.status());
    Serial.print(" | IP: ");
    Serial.println(WiFi.localIP());

    // 扫描 DS18B20 总线
    busScanner.scanBus();

    // 启动框架内置 esp-mqtt 客户端
    if (nodeIdentity.macReady)
    {
        mqttBridge.init(nodeIdentity);
    }

    lastReportMs = millis();
    lastRescanMs = millis();
}

void loop()
{
    connectWifi();

    // 若开机时没拿到 MAC，等拿到后补启动 MQTT
    if (!mqttBridge.isInitialized() && nodeIdentity.macReady)
    {
        mqttBridge.init(nodeIdentity);
    }

    if (!mqttBridge.isConnected())
    {
        conversionInProgress = false;
        initialCycleStarted = false;
        nodeDiscoveryPublished = false;
        mqttBridge.clearHaOnlineReset();
        return;
    }

    // 处理 MQTT 重连或 HA 重启上线通知（从回调里挪到主循环执行，避免线程竞争）
    if (mqttBridge.consumeHaOnlineReset())
    {
        nodeDiscoveryPublished = false;
        initialCycleStarted = false;
        conversionInProgress = false;
        busScanner.resetDiscoveryFlags();
    }

    if (!nodeDiscoveryPublished)
    {
        nodeDiscoveryPublished = haDiscovery.publishNodeDiscovery();
    }

    unsigned long nowMs = millis();

    if (!conversionInProgress && (nowMs - lastRescanMs >= BusConfig::rescanIntervalMs))
    {
        lastRescanMs = nowMs;
        busScanner.scanBus();
    }

    if (!initialCycleStarted)
    {
        initialCycleStarted = true;
        lastReportMs = nowMs;
        startConversionCycle();
    }
    else if (!conversionInProgress && (nowMs - lastReportMs >= BusConfig::reportIntervalMs))
    {
        lastReportMs = nowMs;
        startConversionCycle();
    }
    else if (conversionInProgress && (nowMs - conversionStartMs >= BusConfig::conversionDelayMs))
    {
        conversionInProgress = false;
        telemetryReporter.reportCycle(runtimeStats);
    }
}