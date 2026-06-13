#ifndef BSP_PWM_INPUT_CAPTURE_HPP_
#define BSP_PWM_INPUT_CAPTURE_HPP_

#include "bsp_status.hpp"

#if __has_include("tim.h")
#define BSP_HAS_PWM_INPUT_CAPTURE 1
#include "tim.h"

#include <cstddef>
#include <cstdint>

namespace bsp::stm32 {

/**
 * @brief TIM 输入捕获 PWM 高电平测量对象。
 */
class PwmInputCapture {
public:
    static constexpr std::size_t kMaxChannels = 8U; /**< 单对象最多管理的输入捕获通道数。 */

    /**
     * @brief 单路输入捕获配置。
     */
    struct ChannelConfig {
        TIM_HandleTypeDef* timer = nullptr; /**< CubeMX 生成的 TIM 句柄。 */
        std::uint32_t channel = 0U;         /**< HAL TIM_CHANNEL_x。 */
        bool enabled = false;               /**< 是否启用该通道。 */
    };

    /**
     * @brief PWM 输入捕获配置。
     */
    struct Config {
        ChannelConfig channels[kMaxChannels]{}; /**< 通道绑定配置。 */
        std::uint32_t timer_tick_hz = 1000000U; /**< 定时器计数频率，默认 1MHz。 */
        std::uint32_t timeout_ms = 100U;        /**< 通道超时时间，单位 ms。 */
        bool auto_start = true;                 /**< init() 后是否自动启动输入捕获中断。 */
    };

    /**
     * @brief 构造 PWM 输入捕获对象。
     */
    PwmInputCapture();

    /**
     * @brief 初始化对象并保存 TIM 通道配置。
     *
     * @param config 输入捕获配置。
     * @return 配置合法返回 Status::ok。
     */
    Status init(const Config& config);

    /**
     * @brief 启动所有已启用通道的输入捕获中断。
     *
     * @return 成功返回 Status::ok。
     */
    Status start();

    /**
     * @brief 停止所有已启用通道的输入捕获中断。
     *
     * @return 成功返回 Status::ok。
     */
    Status stop();

    /**
     * @brief 周期性检查所有通道是否超时。
     *
     * @return 所有启用通道正常返回 Status::ok，否则返回 Status::timeout。
     */
    Status update();

    /**
     * @brief 获取指定逻辑通道的 PWM 高电平宽度。
     *
     * @param index 逻辑通道索引。
     * @return 脉宽，单位 us；索引非法返回 0。
     */
    std::uint16_t pulse_us(std::size_t index) const;

    /**
     * @brief 判断指定逻辑通道是否已收到有效捕获。
     *
     * @param index 逻辑通道索引。
     * @return 有效返回 true。
     */
    bool channel_valid(std::size_t index) const;

    /**
     * @brief 获取最近一次任意通道更新的时间。
     *
     * @return HAL tick，单位 ms。
     */
    std::uint32_t last_update_ms() const;

    /**
     * @brief 获取最近一次错误信息。
     *
     * @return 错误快照。
     */
    Error last_error() const;

    /**
     * @brief HAL 输入捕获回调入口，应由 HAL_TIM_IC_CaptureCallback 调用。
     *
     * @param timer 触发回调的 TIM 句柄。
     */
    static void dispatch_capture(TIM_HandleTypeDef* timer);

private:
    /**
     * @brief 查找并处理一次输入捕获事件。
     *
     * @param timer 触发回调的 TIM 句柄。
     */
    void handle_capture(TIM_HandleTypeDef* timer);

    /**
     * @brief 校验配置。
     *
     * @param config 待校验配置。
     * @return 合法返回 Status::ok。
     */
    Status validate_config(const Config& config);

    /**
     * @brief 将 HAL 通道映射到 CCR 寄存器值。
     *
     * @param timer TIM 句柄。
     * @param channel HAL TIM_CHANNEL_x。
     * @return 捕获计数值。
     */
    std::uint32_t read_capture(TIM_HandleTypeDef* timer, std::uint32_t channel) const;

    /**
     * @brief 设置下一次捕获极性。
     *
     * @param timer TIM 句柄。
     * @param channel HAL TIM_CHANNEL_x。
     * @param rising true 表示下一次捕获上升沿，false 表示下一次捕获下降沿。
     */
    void set_polarity(TIM_HandleTypeDef* timer, std::uint32_t channel, bool rising);

    /**
     * @brief 根据 TIM 自动重装值计算计数差。
     *
     * @param start 起始计数。
     * @param end 结束计数。
     * @param period TIM 自动重装值。
     * @return 计数差。
     */
    std::uint32_t counter_delta(std::uint32_t start, std::uint32_t end, std::uint32_t period) const;

    /**
     * @brief 保存错误并返回同一个状态。
     *
     * @param status BSP 状态。
     * @param message 错误说明。
     * @param hal_error HAL 错误位。
     * @return 输入状态。
     */
    Status set_error(Status status, const char* message, std::uint32_t hal_error = 0U);

    /**
     * @brief 注册当前对象到静态分发表。
     *
     * @return 成功返回 Status::ok。
     */
    Status register_instance();

    Config config_;
    std::uint32_t rising_count_[kMaxChannels];
    std::uint16_t pulse_us_[kMaxChannels];
    bool waiting_falling_[kMaxChannels];
    bool valid_[kMaxChannels];
    std::uint32_t last_channel_update_ms_[kMaxChannels];
    std::uint32_t last_update_ms_;
    Error last_error_;
    bool initialized_;

    static constexpr std::size_t kMaxInstances = 4U;
    static PwmInputCapture* instances_[kMaxInstances];
};

}  // namespace bsp::stm32

namespace bsp {
using PwmInputCapture = stm32::PwmInputCapture;
}

#else
#define BSP_HAS_PWM_INPUT_CAPTURE 0
#endif

#endif  // BSP_PWM_INPUT_CAPTURE_HPP_
