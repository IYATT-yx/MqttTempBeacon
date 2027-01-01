/**
 * @file        MqttBridge.hpp
 * @brief       ESP-IDF 原生 esp-mqtt 客户端封装与事件桥接类
 * @author      IYATT-yx
 * @copyright   Copyright (c) 2027 IYATT-yx.
 *              Licensed under the MIT License. See LICENSE file in the project root for full license information.
 */
#pragma once
#include <mqtt_client.h>
#include "AppTypes.hpp"

/**
 * @brief 封装 ESP-IDF @c esp-mqtt 客户端的生命周期、发布接口与事件同步
 *
 * 负责按 @c NodeIdentity 配置遗嘱（LWT）、协议版本与重连参数，接收异步事件回调并维护
 * 连接状态与 Home Assistant 在线状态触发的重发标记，供上层模块安全调用发布接口。
 */
class MqttBridge
{
public:
    /**
     * @brief 构造桥接实例并将客户端句柄与状态标志置为初始值
     */
    MqttBridge();

    /**
     * @brief 初始化并启动底层 @c esp-mqtt 客户端
     *
     * @param identity 节点身份与可用性主题信息（生命周期须覆盖本类实例）
     */
    void init(const NodeIdentity &identity);

    /**
     * @brief 向指定主题发布 MQTT 消息
     *
     * @param topic   目标主题字符串
     * @param payload 消息载荷字符串
     * @param qos     服务质量等级（0、1 或 2）
     * @param retain  是否设置保留标志（非零表示保留）
     * @return true 表示已成功提交至发送队列；false 表示未初始化、未连接或参数无效
     */
    bool publish(const char *topic, const char *payload, int qos, int retain);

    /**
     * @brief 查询底层 MQTT 客户端是否已完成初始化
     *
     * @return true 表示句柄已创建，false 表示尚未初始化
     */
    bool isInitialized() const;

    /**
     * @brief 查询当前是否处于已连接状态
     *
     * @return true 表示已连接至 Broker，false 表示断开或尚未建立连接
     */
    bool isConnected() const;

    /**
     * @brief 更新内部连接状态标志
     *
     * @param connected 最新的连接状态
     */
    void setConnected(bool connected);

    /**
     * @brief 读取并清除“Home Assistant 上线需重发状态/Discovery”标志
     *
     * @return true 表示此前存在待处理的上线重置请求，false 表示无待处理请求
     */
    bool consumeHaOnlineReset();

    /**
     * @brief 清除待处理的 Home Assistant 上线重置标志
     */
    void clearHaOnlineReset();

private:
    /**
     * @brief 静态事件回调入口，将 @c esp-mqtt 事件转发至实例方法
     *
     * @param handlerArgs 指向 @c MqttBridge 实例的上下文指针
     * @param base        事件基类标识
     * @param eventId     MQTT 事件 ID
     * @param eventData   事件负载指针
     */
    static void eventHandler(void *handlerArgs, esp_event_base_t base, int32_t eventId, void *eventData);

    /**
     * @brief 处理具体的 MQTT 协议栈事件
     *
     * @param eventId MQTT 事件 ID
     * @param event   事件详情结构体指针
     */
    void handleEvent(int32_t eventId, esp_mqtt_event_handle_t event);

    esp_mqtt_client_handle_t client;   ///< 底层 ESP-IDF MQTT 客户端句柄
    const NodeIdentity *identityRef;   ///< 外部节点身份信息指针（不拥有生命周期）
    volatile bool connected;           ///< 当前连接状态标志（事件回调与主循环跨上下文访问）
    volatile bool haOnlineResetPending; ///< Home Assistant 上线后待触发 Discovery/状态重发的标志
};