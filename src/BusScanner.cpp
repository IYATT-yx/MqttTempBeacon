/**
 * @file        BusScanner.cpp
 * @brief       1-Wire DS18B20 总线扫描、温度转换与传感器槽位管理类
 * @author      IYATT-yx
 * @copyright   Copyright (c) 2027 IYATT-yx.
 *              Licensed under the MIT License. See LICENSE file in the project root for full license information.
 */
#include "BusScanner.hpp"

BusScanner::BusScanner() : oneWireBus(BusConfig::oneWirePin), tempSensors(&this->oneWireBus), sensorCount(0), busInitialized(false)
{
}

void BusScanner::formatRomHex(const DeviceAddress addr, char *outBuf, size_t outSize)
{
    snprintf(outBuf, outSize, "%02X%02X%02X%02X%02X%02X%02X%02X", addr[0], addr[1], addr[2], addr[3], addr[4], addr[5], addr[6], addr[7]);
}

bool BusScanner::sameAddress(const DeviceAddress a, const DeviceAddress b)
{
    for (int i = 0; i < 8; ++i)
    {
        if (a[i] != b[i])
        {
            return false;
        }
    }
    return true;
}

void BusScanner::scanBus()
{
    if (!this->busInitialized)
    {
        this->tempSensors.begin();
        this->tempSensors.setWaitForConversion(false);
        this->busInitialized = true;
    }

    int foundCount = this->tempSensors.getDeviceCount();
    if (foundCount > BusConfig::maxSensors)
    {
        foundCount = BusConfig::maxSensors;
    }

    for (int i = 0; i < BusConfig::maxSensors; ++i)
    {
        this->sensorList[i].active = false;
    }

    this->sensorCount = 0;
    for (int i = 0; i < foundCount; ++i)
    {
        DeviceAddress addr;
        if (!this->tempSensors.getAddress(addr, i))
        {
            continue;
        }

        char romHex[BufferConfig::romHexLen];
        formatRomHex(addr, romHex, sizeof(romHex));

        int targetIdx = -1;
        for (int j = 0; j < BusConfig::maxSensors; ++j)
        {
            if (this->sensorList[j].romHex[0] != '\0' && sameAddress(this->sensorList[j].addr, addr))
            {
                targetIdx = j;
                break;
            }
        }
        if (targetIdx < 0)
        {
            targetIdx = this->sensorCount;
            memcpy(this->sensorList[targetIdx].addr, addr, sizeof(DeviceAddress));
            strncpy(this->sensorList[targetIdx].romHex, romHex, sizeof(this->sensorList[targetIdx].romHex));
            this->sensorList[targetIdx].romHex[16] = '\0';
            this->sensorList[targetIdx].discoveryPublished = false;
            this->sensorList[targetIdx].lastStatus[0] = '\0';
        }

        this->sensorList[targetIdx].active = true;
        this->tempSensors.setResolution(addr, BusConfig::resolutionBits);
        if (targetIdx >= this->sensorCount)
        {
            this->sensorCount = targetIdx + 1;
        }
    }

    Serial.print("DS18B20 扫描完成, 数量: ");
    Serial.println(this->sensorCount);
}

void BusScanner::requestConversion()
{
    if (this->sensorCount > 0)
    {
        this->tempSensors.requestTemperatures();
    }
}

float BusScanner::readTempC(const DeviceAddress addr)
{
    return this->tempSensors.getTempC(addr);
}

void BusScanner::resetDiscoveryFlags()
{
    for (int i = 0; i < BusConfig::maxSensors; ++i)
    {
        this->sensorList[i].discoveryPublished = false;
        this->sensorList[i].lastStatus[0] = '\0';
    }
}

int BusScanner::getSensorCount() const
{
    return this->sensorCount;
}

SensorSlot *BusScanner::getSensorList()
{
    return this->sensorList;
}

const SensorSlot *BusScanner::getSensorList() const
{
    return this->sensorList;
}