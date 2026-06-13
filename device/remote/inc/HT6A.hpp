#ifndef DEVICE_HT6A_HPP_
#define DEVICE_HT6A_HPP_

#include "bsp_status.hpp"
#include "main.h"
#include "pwm_input_capture.hpp"

#include <cstddef>
#include <cstdint>

namespace device {

/**
 * @brief HOTRC HT-6A 遥控器搭配 F-06A 六通道 PWM 接收器封装。
 */
class HT6A {
public:
    static constexpr std::size_t kChannelCount = 6U; /**< F-06A 接收器通道数量。 */

    /**
     * @brief 单通道 PWM 标定配置。
     */
    struct ChannelConfig {
        std::uint16_t min_us = 1000U;      /**< 通道最小脉宽，单位 us。 */
        std::uint16_t neutral_us = 1500U;  /**< 通道中位脉宽，单位 us。 */
        std::uint16_t max_us = 2000U;      /**< 通道最大脉宽，单位 us。 */
        float deadband = 0.02F;            /**< 归一化死区，范围 0~1。 */
        bool reversed = false;             /**< 是否反向该通道。 */
    };

    /**
     * @brief HT-6A/F-06A 接收器配置。
     */
    struct Config {
        bsp::PwmInputCapture* capture = nullptr;    /**< 可选 BSP PWM 输入捕获对象；不为空时 update() 自动读取脉宽。 */
        ChannelConfig channel[kChannelCount]{}; /**< 六个 PWM 通道标定参数。 */
        std::uint16_t valid_min_us = 800U;      /**< 接受的最小有效脉宽，单位 us。 */
        std::uint16_t valid_max_us = 2200U;     /**< 接受的最大有效脉宽，单位 us。 */
        std::uint32_t offline_timeout_ms = 100U;/**< 超过该时间未收到有效 PWM 则判定离线。 */
        bool require_all_channels = false;      /**< 是否要求 6 个通道都收到过有效脉宽才算在线。 */
        bool zero_when_offline = true;          /**< 离线时是否把归一化输出清零。 */
    };

    /**
     * @brief 遥控器解析后的数据。
     */
    struct Data {
        std::uint16_t pulse_us[kChannelCount]{}; /**< 最近一次通道脉宽，单位 us。 */
        float value[kChannelCount]{};            /**< 归一化通道值，范围 -1~1。 */
        bool channel_valid[kChannelCount]{};     /**< 每个通道是否收到过有效脉宽。 */
        bool online = false;                     /**< 接收器是否在线。 */
        std::uint32_t last_update_ms = 0U;       /**< 最近一次有效 PWM 更新时间，单位 ms。 */
    };

    /**
     * @brief 构造未初始化的 HT6A 接收器对象。
     */
    HT6A();

    /**
     * @brief 使用配置构造 HT6A 接收器对象。
     *
     * @param config 接收器配置。
     */
    explicit HT6A(const Config& config);

    /**
     * @brief 初始化接收器对象。
     *
     * @param config 接收器配置。
     * @return 配置合法返回 Status::ok。
     */
    bsp::Status init(const Config& config);

    /**
     * @brief 清空全部通道状态。
     */
    void reset();

    /**
     * @brief 直接写入某个通道的 PWM 脉宽。
     *
     * @param channel_index 通道索引，范围 0~5，对应 CH1~CH6。
     * @param pulse_us PWM 高电平宽度，单位 us。
     * @return 成功解析返回 Status::ok。
     */
    bsp::Status update_channel_us(std::size_t channel_index, std::uint16_t pulse_us);

    /**
     * @brief 在 GPIO 双边沿中断中喂入边沿时间，用于自动计算 PWM 高电平宽度。
     *
     * @param channel_index 通道索引，范围 0~5，对应 CH1~CH6。
     * @param high_level 当前边沿后的电平，true 表示上升沿后为高电平，false 表示下降沿后为低电平。
     * @param timestamp_us 单调递增的微秒时间戳，建议来自 1MHz 定时器。
     * @return 成功处理返回 Status::ok。
     */
    bsp::Status handle_edge_us(std::size_t channel_index, bool high_level, std::uint32_t timestamp_us);

    /**
     * @brief 周期性离线检查，使用 HAL_GetTick() 作为当前时间。
     *
     * @return 在线返回 Status::ok，离线返回 Status::timeout。
     */
    bsp::Status update();

    /**
     * @brief 周期性离线检查。
     *
     * @param now_ms 当前时间，单位 ms。
     * @return 在线返回 Status::ok，离线返回 Status::timeout。
     */
    bsp::Status update(std::uint32_t now_ms);

    /**
     * @brief 获取指定通道归一化值。
     *
     * @param channel_index 通道索引，范围 0~5。
     * @return 通道值，范围 -1~1；索引非法时返回 0。
     */
    float channel(std::size_t channel_index) const;

    /**
     * @brief 获取指定通道原始 PWM 脉宽。
     *
     * @param channel_index 通道索引，范围 0~5。
     * @return PWM 脉宽，单位 us；索引非法时返回 0。
     */
    std::uint16_t pulse_us(std::size_t channel_index) const;

    /**
     * @brief 查询接收器是否在线。
     *
     * @return 在线返回 true。
     */
    bool is_online() const;

    /**
     * @brief 获取最近一次解析数据。
     *
     * @return 数据只读引用。
     */
    const Data& data() const;

    /**
     * @brief 兼容已有命名习惯，获取最近一次解析数据。
     *
     * @return 数据只读引用。
     */
    const Data& getrxdata() const;

    /**
     * @brief 获取最近一次错误。
     *
     * @return 错误快照。
     */
    bsp::Error last_error() const;

private:
    /**
     * @brief 校验整体配置。
     *
     * @param config 待校验配置。
     * @return 合法返回 Status::ok。
     */
    bsp::Status validate_config(const Config& config);

    /**
     * @brief 将 PWM 脉宽转换为归一化值。
     *
     * @param channel_index 通道索引。
     * @param pulse_us PWM 脉宽，单位 us。
     * @return 归一化通道值，范围 -1~1。
     */
    float normalize_channel(std::size_t channel_index, std::uint16_t pulse_us) const;

    /**
     * @brief 判断当前是否满足在线条件。
     *
     * @return 满足在线条件返回 true。
     */
    bool channels_ready() const;

    /**
     * @brief 离线时把归一化输出清零。
     */
    void zero_values();

    /**
     * @brief 保存错误并返回同一个状态。
     *
     * @param status 状态码。
     * @param message 错误说明。
     * @return 输入的 status。
     */
    bsp::Status set_error(bsp::Status status, const char* message);

    Config config_;
    Data data_;
    std::uint32_t rising_timestamp_us_[kChannelCount];
    bool has_rising_edge_[kChannelCount];
    bsp::Error last_error_;
    bool initialized_;
};

}  // namespace device

#endif  // DEVICE_HT6A_HPP_
