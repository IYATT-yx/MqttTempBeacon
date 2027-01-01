/**
 * @file        BusScanner.hpp
 * @brief       1-Wire DS18B20 总线扫描、温度转换与传感器槽位管理类
 * @author      IYATT-yx
 * @copyright   Copyright (c) 2027 IYATT-yx.
 *              Licensed under the MIT License. See LICENSE file in the project root for full license information.
 */
#pragma once
#include <DallasTemperature.h>
#include <OneWire.h>
#include "AppTypes.hpp"
#include "AppConfig.hpp"

/**
 * @brief 管理 1-Wire 总线上的 DS18B20 传感器扫描、测温与槽位状态
 *
 * 负责初始化总线的分辨率与寄生供电等参数、维护已发现传感器的 ROM 地址映射，
 * 并提供 ROM 十六进制格式化与 Home Assistant Discovery 标志重置接口。
 */
class BusScanner
{
public:
    /**
     * @brief 构造总线扫描器并初始化内部槽位与总线句柄
     */
    BusScanner();

    /**
     * @brief 扫描 1-Wire 总线并同步传感器槽位列表
     *
     * 首次调用时会初始化总线；后续调用会重新枚举设备，保留仍在线探头的槽位与状态，
     * 并清理已离线探头的占用标记。
     */
    void scanBus();

    /**
     * @brief 向总线上所有已连接的传感器广播启动温度转换
     */
    void requestConversion();

    /**
     * @brief 读取指定 ROM 地址传感器的摄氏温度
     *
     * @param addr 目标传感器的 64 位 ROM 地址
     * @return 读取到的温度值（摄氏度）；读取失败或无效时返回库约定的错误值（如 DEVICE_DISCONNECTED_C）
     */
    float readTempC(const DeviceAddress addr);

    /**
     * @brief 重置所有传感器槽位的 Home Assistant Discovery 发布标记
     *
     * 通常在 MQTT 重连或需要重新下发配置主题时调用。
     */
    void resetDiscoveryFlags();

    /**
     * @brief 获取当前在线并已登记的传感器数量
     *
     * @return 有效传感器槽位计数
     */
    int getSensorCount() const;

    /**
     * @brief 获取可写的传感器槽位数组首地址
     *
     * @return 指向内部 @c SensorSlot 数组的指针，容量为 @c BusConfig::maxSensors
     */
    SensorSlot *getSensorList();

    /**
     * @brief 获取只读的传感器槽位数组首地址
     *
     * @return 指向内部常量 @c SensorSlot 数组的指针，容量为 @c BusConfig::maxSensors
     */
    const SensorSlot *getSensorList() const;

    /**
     * @brief 将 64 位 ROM 地址格式化为大写十六进制字符串
     *
     * @param addr    输入的传感器 ROM 地址
     * @param outBuf  输出字符缓冲区
     * @param outSize 输出缓冲区字节大小（含结尾空字符）
     */
    static void formatRomHex(const DeviceAddress addr, char *outBuf, size_t outSize);

private:
    /**
     * @brief 判断两个 64 位 ROM 地址是否完全相同
     *
     * @param a 第一个 ROM 地址
     * @param b 第二个 ROM 地址
     * @return true 表示地址一致，false 表示不同
     */
    static bool sameAddress(const DeviceAddress a, const DeviceAddress b);

    OneWire oneWireBus;                               ///< 1-Wire 底层通信总线实例
    DallasTemperature tempSensors;                    ///< DS18B20 温度协议封装实例
    SensorSlot sensorList[BusConfig::maxSensors];     ///< 固定容量的传感器槽位表
    int sensorCount;                                  ///< 当前有效传感器数量
    bool busInitialized;                              ///< 总线是否已完成首次初始化
};