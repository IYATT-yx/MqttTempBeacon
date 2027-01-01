/**
 * @file        HaDiscovery.hpp
 * @brief       Home Assistant MQTT Discovery 配置发布器类声明
 * @author      IYATT-yx
 * @copyright   Copyright (c) 2027 IYATT-yx.
 *              Licensed under the MIT License. See LICENSE file in the project root for full license information.
 */
#pragma once
#include <ArduinoJson.h>
#include "AppTypes.hpp"
#include "MqttBridge.hpp"

/**
 * @brief 负责向 MQTT Broker 发布 Home Assistant MQTT Discovery 自动发现载荷
 *
 * 封装节点级诊断/网络实体与单路 DS18B20 温度探头实体的配置构造、JSON 序列化及保留发布，
 * 统一填充设备元信息（@c dev 对象）并复用 @c MqttBridge 完成实际发送。
 */
class HaDiscovery
{
public:
    /**
     * @brief 构造 Discovery 发布器
     *
     * @param mqttBridge 已初始化的 MQTT 桥接实例，用于发布 Discovery 配置主题
     * @param identity   只读的节点身份与可用性主题信息（生命周期须覆盖本类实例）
     */
    HaDiscovery(MqttBridge &mqttBridge, const NodeIdentity &identity);

    /**
     * @brief 发布节点级 Discovery 配置
     *
     * 涵盖可用性/在线状态相关实体以及运行期诊断传感器（如堆内存、刷新耗时、Wi-Fi 信息等）。
     *
     * @return true 表示全部节点级配置均成功提交发布；false 表示任一实体序列化或发布失败
     */
    bool publishNodeDiscovery();

    /**
     * @brief 发布指定槽位 DS18B20 温度探头的 Discovery 配置
     *
     * @param slotIndex 传感器槽位索引，用于生成对象标识与主题路径
     * @param slot      对应槽位的 ROM 地址、状态与发布记录
     * @return true 表示探头配置发布成功；false 表示序列化或发布失败
     */
    bool publishProbeDiscovery(int slotIndex, const SensorSlot &slot);

private:
    /**
     * @brief 向 Discovery JSON 文档中填充统一的设备描述对象（@c dev ）
     *
     * @param dev 目标 JSON 对象节点
     */
    void fillDeviceObject(JsonObject dev) const;

    /**
     * @brief 构造并发布单个 MQTT 传感器 Discovery 配置载荷
     *
     * @param objectId       HA Discovery 主题中的对象 ID
     * @param name           实体显示名称
     * @param uniqueId       实体全局唯一 ID
     * @param stateTopic     状态上报主题
     * @param unit           计量单位（可为空指针表示无单位）
     * @param deviceClass    HA 设备类别（可为空指针）
     * @param stateClass     HA 状态类别（可为空指针）
     * @param valueTemplate  Jinja2 值提取模板（可为空指针）
     * @param entityCategory 实体类别（如 @c diagnostic ，可为空指针）
     * @param icon           Material Design 图标标识（可为空指针）
     * @param attrTopic      扩展属性 JSON 主题（可为空指针）
     * @return true 表示序列化并通过 @c MqttBridge 发布成功；false 表示失败
     */
    bool publishSingleSensorDiscovery(const char *objectId, const char *name, const char *uniqueId, const char *stateTopic, const char *unit, const char *deviceClass,
                                      const char *stateClass, const char *valueTemplate, const char *entityCategory, const char *icon, const char *attrTopic);

    MqttBridge &mqttBridge;        ///< MQTT 发布桥接引用
    const NodeIdentity &identity;  ///< 节点身份与遗嘱/可用性主题引用
};