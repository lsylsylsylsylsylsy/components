#include "pwm_input_capture.hpp"

#if BSP_HAS_PWM_INPUT_CAPTURE

namespace bsp::stm32 {

PwmInputCapture* PwmInputCapture::instances_[PwmInputCapture::kMaxInstances] = {nullptr};

namespace {

/**
 * @brief 将 HAL 当前活动通道转换为 HAL 读写捕获通道。
 * @param active_channel HAL 回调中 htim->Channel 保存的活动通道枚举。
 * @return 可传给 HAL_TIM_ReadCapturedValue 和极性设置宏的 TIM_CHANNEL_x。
 */
std::uint32_t active_channel_to_hal_channel(HAL_TIM_ActiveChannel active_channel)
{
    switch (active_channel) {
    case HAL_TIM_ACTIVE_CHANNEL_1:
        return TIM_CHANNEL_1;
    case HAL_TIM_ACTIVE_CHANNEL_2:
        return TIM_CHANNEL_2;
    case HAL_TIM_ACTIVE_CHANNEL_3:
        return TIM_CHANNEL_3;
    case HAL_TIM_ACTIVE_CHANNEL_4:
        return TIM_CHANNEL_4;
    default:
        return TIM_CHANNEL_ALL;
    }
}

}  // namespace

/**
 * @brief 构造 PWM 输入捕获对象。
 */
PwmInputCapture::PwmInputCapture()
    : config_{},
      rising_count_{},
      pulse_us_{},
      waiting_falling_{},
      valid_{},
      last_channel_update_ms_{},
      last_update_ms_(0U),
      last_error_{Status::not_ready, 0U, "PWM input capture is not initialized"},
      initialized_(false)
{
    (void)register_instance();
}

/**
 * @brief 初始化对象并保存 TIM 通道配置。
 */
Status PwmInputCapture::init(const Config& config)
{
    Status status = validate_config(config);
    if (status != Status::ok) {
        initialized_ = false;
        return status;
    }
    config_ = config;
    for (std::size_t i = 0U; i < kMaxChannels; ++i) {
        rising_count_[i] = 0U;
        pulse_us_[i] = 0U;
        waiting_falling_[i] = false;
        valid_[i] = false;
        last_channel_update_ms_[i] = 0U;
    }
    last_update_ms_ = 0U;
    initialized_ = true;
    if (config_.auto_start) {
        return start();
    }
    return set_error(Status::ok, "ok");
}

/**
 * @brief 启动所有已启用通道的输入捕获中断。
 */
Status PwmInputCapture::start()
{
    if (!initialized_) {
        return set_error(Status::not_ready, "PWM input capture is not initialized");
    }
    for (std::size_t i = 0U; i < kMaxChannels; ++i) {
        const ChannelConfig& channel = config_.channels[i];
        if (!channel.enabled) {
            continue;
        }
        waiting_falling_[i] = false;
        set_polarity(channel.timer, channel.channel, true);
        const HAL_StatusTypeDef status = HAL_TIM_IC_Start_IT(channel.timer, channel.channel);
        if (status != HAL_OK) {
            return set_error(Status::hal_error, "HAL_TIM_IC_Start_IT failed");
        }
    }
    return set_error(Status::ok, "ok");
}

/**
 * @brief 停止所有已启用通道的输入捕获中断。
 */
Status PwmInputCapture::stop()
{
    if (!initialized_) {
        return set_error(Status::not_ready, "PWM input capture is not initialized");
    }
    for (std::size_t i = 0U; i < kMaxChannels; ++i) {
        const ChannelConfig& channel = config_.channels[i];
        if (!channel.enabled) {
            continue;
        }
        const HAL_StatusTypeDef status = HAL_TIM_IC_Stop_IT(channel.timer, channel.channel);
        if (status != HAL_OK) {
            return set_error(Status::hal_error, "HAL_TIM_IC_Stop_IT failed");
        }
    }
    return set_error(Status::ok, "ok");
}

/**
 * @brief 周期性检查所有通道是否超时。
 */
Status PwmInputCapture::update()
{
    if (!initialized_) {
        return set_error(Status::not_ready, "PWM input capture is not initialized");
    }
    const std::uint32_t now = HAL_GetTick();
    for (std::size_t i = 0U; i < kMaxChannels; ++i) {
        if (!config_.channels[i].enabled || !valid_[i]) {
            continue;
        }
        if ((now - last_channel_update_ms_[i]) > config_.timeout_ms) {
            valid_[i] = false;
            return set_error(Status::timeout, "PWM input capture channel timeout");
        }
    }
    return set_error(Status::ok, "ok");
}

/**
 * @brief 获取指定逻辑通道的 PWM 高电平宽度。
 */
std::uint16_t PwmInputCapture::pulse_us(std::size_t index) const
{
    if (index >= kMaxChannels) {
        return 0U;
    }
    return pulse_us_[index];
}

/**
 * @brief 判断指定逻辑通道是否已收到有效捕获。
 */
bool PwmInputCapture::channel_valid(std::size_t index) const
{
    if (index >= kMaxChannels) {
        return false;
    }
    return valid_[index];
}

/**
 * @brief 获取最近一次任意通道更新的时间。
 */
std::uint32_t PwmInputCapture::last_update_ms() const
{
    return last_update_ms_;
}

/**
 * @brief 获取最近一次错误信息。
 */
Error PwmInputCapture::last_error() const
{
    return last_error_;
}

/**
 * @brief HAL 输入捕获回调入口，应由 HAL_TIM_IC_CaptureCallback 调用。
 */
void PwmInputCapture::dispatch_capture(TIM_HandleTypeDef* timer)
{
    if (timer == nullptr) {
        return;
    }
    for (PwmInputCapture* instance : instances_) {
        if (instance != nullptr) {
            instance->handle_capture(timer);
        }
    }
}

/**
 * @brief 查找并处理一次输入捕获事件。
 */
void PwmInputCapture::handle_capture(TIM_HandleTypeDef* timer)
{
    if (!initialized_ || (timer == nullptr)) {
        return;
    }

    const std::uint32_t active_channel = active_channel_to_hal_channel(timer->Channel);
    if (active_channel == TIM_CHANNEL_ALL) {
        return;
    }
    for (std::size_t i = 0U; i < kMaxChannels; ++i) {
        const ChannelConfig& channel = config_.channels[i];
        if (!channel.enabled || (channel.timer != timer) || (channel.channel != active_channel)) {
            continue;
        }

        const std::uint32_t captured = read_capture(timer, channel.channel);
        if (!waiting_falling_[i]) {
            rising_count_[i] = captured;
            waiting_falling_[i] = true;
            set_polarity(timer, channel.channel, false);
        } else {
            const std::uint32_t ticks = counter_delta(rising_count_[i], captured, __HAL_TIM_GET_AUTORELOAD(timer));
            const std::uint32_t pulse = (ticks * 1000000U) / config_.timer_tick_hz;
            pulse_us_[i] = (pulse > 0xFFFFU) ? 0xFFFFU : static_cast<std::uint16_t>(pulse);
            valid_[i] = true;
            last_channel_update_ms_[i] = HAL_GetTick();
            last_update_ms_ = last_channel_update_ms_[i];
            waiting_falling_[i] = false;
            set_polarity(timer, channel.channel, true);
        }
        return;
    }
}

/**
 * @brief 校验配置。
 */
Status PwmInputCapture::validate_config(const Config& config)
{
    if ((config.timer_tick_hz == 0U) || (config.timeout_ms == 0U)) {
        return set_error(Status::invalid_argument, "PWM input capture global config is invalid");
    }

    bool any_enabled = false;
    for (std::size_t i = 0U; i < kMaxChannels; ++i) {
        const ChannelConfig& channel = config.channels[i];
        if (!channel.enabled) {
            continue;
        }
        any_enabled = true;
        if ((channel.timer == nullptr) ||
            ((channel.channel != TIM_CHANNEL_1) &&
             (channel.channel != TIM_CHANNEL_2) &&
             (channel.channel != TIM_CHANNEL_3) &&
             (channel.channel != TIM_CHANNEL_4))) {
            return set_error(Status::invalid_argument, "PWM input capture channel config is invalid");
        }
    }
    if (!any_enabled) {
        return set_error(Status::invalid_argument, "PWM input capture has no enabled channel");
    }
    return set_error(Status::ok, "ok");
}

/**
 * @brief 将 HAL 通道映射到 CCR 寄存器值。
 */
std::uint32_t PwmInputCapture::read_capture(TIM_HandleTypeDef* timer, std::uint32_t channel) const
{
    return HAL_TIM_ReadCapturedValue(timer, channel);
}

/**
 * @brief 设置下一次捕获极性。
 */
void PwmInputCapture::set_polarity(TIM_HandleTypeDef* timer, std::uint32_t channel, bool rising)
{
    const std::uint32_t polarity = rising ? TIM_INPUTCHANNELPOLARITY_RISING : TIM_INPUTCHANNELPOLARITY_FALLING;
    __HAL_TIM_SET_CAPTUREPOLARITY(timer, channel, polarity);
}

/**
 * @brief 根据 TIM 自动重装值计算计数差。
 */
std::uint32_t PwmInputCapture::counter_delta(std::uint32_t start, std::uint32_t end, std::uint32_t period) const
{
    if (end >= start) {
        return end - start;
    }
    return (period - start) + end + 1U;
}

/**
 * @brief 保存错误并返回同一个状态。
 */
Status PwmInputCapture::set_error(Status status, const char* message, std::uint32_t hal_error)
{
    last_error_ = Error{status, hal_error, message};
    return status;
}

/**
 * @brief 注册当前对象到静态分发表。
 */
Status PwmInputCapture::register_instance()
{
    for (PwmInputCapture*& instance : instances_) {
        if (instance == this) {
            return Status::ok;
        }
        if (instance == nullptr) {
            instance = this;
            return Status::ok;
        }
    }
    return set_error(Status::overflow, "PWM input capture instance table is full");
}

}  // namespace bsp::stm32

/**
 * @brief TIM 输入捕获事件的 HAL 回调桥接函数。
 * @param htim 触发输入捕获中断的定时器句柄。
 */
extern "C" void HAL_TIM_IC_CaptureCallback(TIM_HandleTypeDef* htim)
{
    bsp::PwmInputCapture::dispatch_capture(htim);
}

#endif  // BSP_HAS_PWM_INPUT_CAPTURE
