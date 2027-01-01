/**
 * @file        AppTypes.hpp
 * @brief       通用类型定义
 * @author      IYATT-yx
 * @copyright   Copyright (c) 2027 IYATT-yx.
 *              Licensed under the MIT License. See LICENSE file in the project root for full license information.
 */
#pragma once
#include <DallasTemperature.h>
#include "AppConfig.hpp"

struct SensorSlot
{
    bool active = false;
    DeviceAddress addr = {0};
    char romHex[BufferConfig::romHexLen] = {0};
    bool discoveryPublished = false;
    char lastStatus[BufferConfig::statusLen] = {0};
};

struct NodeIdentity
{
    bool macReady = false;
    char macStr[BufferConfig::macStrLen] = {0};
    char deviceId[BufferConfig::deviceIdLen] = {0};
    char deviceName[BufferConfig::deviceNameLen] = {0};
    char availabilityTopic[BufferConfig::availTopicLen] = {0};
};

struct RuntimeStats
{
    unsigned long lastCycleMs = 0;
    unsigned long maxCycleMs = 0;
    uint32_t minFreeHeap = UINT32_MAX;
    uint32_t minMaxAllocHeap = UINT32_MAX;
};