/**
 * @file        AppConfig.example.hpp
 * @brief       配置管理模块
 * @details     使用时需要将本文件改名为 AppConfig.hpp，并填写相关配置信息。
 * @author      IYATT-yx
 * @copyright   Copyright (c) 2027 IYATT-yx.
 *              Licensed under the MIT License. See LICENSE file in the project root for full license information.
 */
#pragma once

namespace WiFiConfig
{
    static constexpr const char *ssid = "<你的 WiFi 名称>";
    static constexpr const char *pass = "<你的 WiFi 密码>";
    static constexpr unsigned long retryIntervalMs = 5000;
    static constexpr unsigned long connectTimeoutMs = 15000;
    static constexpr unsigned long pollDelayMs = 200;
}

namespace MqttConfig
{
    static constexpr const char *brokerUri = "mqtt://<你的 MQTT 服务器地址>:<你的 MQTT 服务器端口>";
    static constexpr const char *user = "<你的 MQTT 用户名>";
    static constexpr const char *pass = "<你的 MQTT 密码>";
    static constexpr int keepaliveSec = 60;
    static constexpr int reconnectTimeoutMs = 3000;
    static constexpr int bufferSize = 2048;
    static constexpr int outBufferSize = 2048;
}

namespace BusConfig
{
    static constexpr uint8_t oneWirePin = 4;
    static constexpr unsigned long reportIntervalMs = 30000;
    static constexpr unsigned long conversionDelayMs = 800;
    static constexpr unsigned long rescanIntervalMs = 60000;
    static constexpr uint8_t maxSensors = 16;
    static constexpr uint8_t resolutionBits = 12;
    static constexpr float minValidTempC = -55.0f;
    static constexpr float maxValidTempC = 125.0f;
}

namespace DeviceConfig
{
    static constexpr uint32_t serialBaud = 115200;
    static constexpr const char *prefix = "esp32Ds18b20";
    static constexpr const char *model = "ESP32 + DS18B20";
    static constexpr const char *manufacturer = "IYATT-yx";
    static constexpr const char *swVersion = "2027.1.1.001";
    static constexpr const char *topicRoot = "iyatt";
    static constexpr const char *haDiscoveryPrefix = "homeassistant";
    static constexpr const char *haStatusTopic = "homeassistant/status";
    static constexpr const char *payloadAvailable = "online";
    static constexpr const char *payloadNotAvailable = "offline";
}

namespace BufferConfig
{
    static constexpr size_t macStrLen = 13;
    static constexpr size_t romHexLen = 17;
    static constexpr size_t statusLen = 48;
    static constexpr size_t deviceIdLen = 48;
    static constexpr size_t deviceNameLen = 48;
    static constexpr size_t availTopicLen = 128;
    static constexpr size_t topicLen = 160;
    static constexpr size_t configTopicLen = 192;
    static constexpr size_t uidLen = 96;
    static constexpr size_t objIdLen = 64;
    static constexpr size_t entityNameLen = 64;
    static constexpr size_t rawTempLen = 24;
    static constexpr size_t shortBufLen = 16;
    static constexpr size_t countBufLen = 8;
}