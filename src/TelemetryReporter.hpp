/**
 * @file        TelemetryReporter.hpp
 * @brief       温度节点遥测与诊断数据周期上报类
 * @author      IYATT-yx
 * @copyright   Copyright (c) 2027 IYATT-yx.
 *              Licensed under the MIT License. See LICENSE file in the project root for full license information.
 */
#pragma once

#include "BusScanner.hpp"
#include "HaDiscovery.hpp"
#include "MqttBridge.hpp"

/**
 * @brief 协调 DS18B20 温度采集、Home Assistant Discovery 补发与 MQTT 遥测上报
 *
 * 在每个上报周期内负责按需刷新 Discovery 配置、读取各路探头温度与状态，
 * 并汇总节点级运行诊断信息（堆内存、循环耗时、Wi-Fi 状态等）发布至 Broker。
 */
class TelemetryReporter
{
public:
    /**
     * @brief 构造遥测上报器
     *
     * @param mqttBridge 已初始化的 MQTT 桥接实例，用于发布状态与属性主题
     * @param discovery  Home Assistant Discovery 发布器，用于在重连或新探头接入时补发配置
     * @param scanner    1-Wire 总线扫描器，提供传感器槽位表与温度读取接口
     * @param identity   只读的节点身份与可用性主题信息（生命周期须覆盖本类实例）
     */
    TelemetryReporter(MqttBridge &mqttBridge, HaDiscovery &discovery, BusScanner &scanner, const NodeIdentity &identity);

    /**
     * @brief 执行一轮完整的遥测上报周期
     *
     * 触发 Discovery 同步（若需要）、遍历在线传感器槽位上报温度与状态，
     * 并更新与发布节点级运行统计。
     *
     * @param stats 可写的运行期统计结构体，用于记录本轮耗时与历史最低堆水位
     */
    void reportCycle(RuntimeStats &stats);

private:
    /**
     * @brief 发布节点级诊断与网络遥测数据
     *
     * @param freeHeap     当前空闲堆内存字节数
     * @param maxAllocHeap 当前可分配的最大连续堆内存块字节数
     * @param stats        只读的运行期统计快照
     */
    void publishNodeTelemetry(uint32_t freeHeap, uint32_t maxAllocHeap, const RuntimeStats &stats);

    MqttBridge &mqttBridge;   ///< MQTT 发布桥接引用
    HaDiscovery &discovery;     ///< Home Assistant Discovery 发布器引用
    BusScanner &scanner;        ///< 传感器总线扫描器引用
    const NodeIdentity &identity; ///< 节点身份与主题配置引用
};