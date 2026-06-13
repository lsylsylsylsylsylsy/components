#include "HT6A.hpp"

namespace device {

namespace {

/**
 * @brief 返回浮点数绝对值。
 */
float abs_float(float value)
{
    return (value >= 0.0F) ? value : -value;
}

/**
 * @brief 将浮点数限制到指定范围。
 */
float clamp_float(float value, float min_value, float max_value)
{
    if (value < min_value) {
        return min_value;
    }
    if (value > max_value) {
        return max_value;
    }
    return value;
}

}  // namespace

/**
 * @brief 构造未初始化的 HT6A 接收器对象。
 */
HT6A::HT6A()
    : config_{},
      data_{},
      rising_timestamp_us_{},
      has_rising_edge_{},
      last_error_{bsp::Status::not_ready, 0U, "HT6A is not initialized"},
      initialized_(false)
{
}

/**
 * @brief 使用配置构造 HT6A 接收器对象。
 */
HT6A::HT6A(const Config& config)
    : HT6A()
{
    (void)init(config);
}

/**
 * @brief 初始化接收器对象。
 */
bsp::Status HT6A::init(const Config& config)
{
    const bsp::Status status = validate_config(config);
    if (status != bsp::Status::ok) {
        initialized_ = false;
        return status;
    }
    config_ = config;
    reset();
    initialized_ = true;
    return set_error(bsp::Status::ok, "ok");
}

/**
 * @brief 清空全部通道状态。
 */
void HT6A::reset()
{
    data_ = Data{};
    for (std::size_t i = 0U; i < kChannelCount; ++i) {
        data_.pulse_us[i] = config_.channel[i].neutral_us;
        data_.value[i] = 0.0F;
        data_.channel_valid[i] = false;
        rising_timestamp_us_[i] = 0U;
        has_rising_edge_[i] = false;
    }
}

/**
 * @brief 直接写入某个通道的 PWM 脉宽。
 */
bsp::Status HT6A::update_channel_us(std::size_t channel_index, std::uint16_t pulse_us)
{
    if (!initialized_) {
        return set_error(bsp::Status::not_ready, "HT6A has not been initialized");
    }
    if (channel_index >= kChannelCount) {
        return set_error(bsp::Status::invalid_argument, "HT6A channel index is invalid");
    }
    if ((pulse_us < config_.valid_min_us) || (pulse_us > config_.valid_max_us)) {
        data_.channel_valid[channel_index] = false;
        return set_error(bsp::Status::invalid_argument, "HT6A PWM pulse width is out of valid range");
    }

    data_.pulse_us[channel_index] = pulse_us;
    data_.value[channel_index] = normalize_channel(channel_index, pulse_us);
    data_.channel_valid[channel_index] = true;
    data_.last_update_ms = HAL_GetTick();
    data_.online = channels_ready();
    return set_error(bsp::Status::ok, "ok");
}

/**
 * @brief 在 GPIO 双边沿中断中喂入边沿时间，用于自动计算 PWM 高电平宽度。
 */
bsp::Status HT6A::handle_edge_us(std::size_t channel_index, bool high_level, std::uint32_t timestamp_us)
{
    if (!initialized_) {
        return set_error(bsp::Status::not_ready, "HT6A has not been initialized");
    }
    if (channel_index >= kChannelCount) {
        return set_error(bsp::Status::invalid_argument, "HT6A channel index is invalid");
    }

    if (high_level) {
        rising_timestamp_us_[channel_index] = timestamp_us;
        has_rising_edge_[channel_index] = true;
        return set_error(bsp::Status::ok, "ok");
    }

    if (!has_rising_edge_[channel_index]) {
        return set_error(bsp::Status::not_ready, "HT6A falling edge arrived before rising edge");
    }
    has_rising_edge_[channel_index] = false;
    const std::uint32_t width_us = timestamp_us - rising_timestamp_us_[channel_index];
    if (width_us > 0xFFFFU) {
        data_.channel_valid[channel_index] = false;
        return set_error(bsp::Status::invalid_argument, "HT6A PWM pulse width overflow");
    }
    return update_channel_us(channel_index, static_cast<std::uint16_t>(width_us));
}

/**
 * @brief 周期性离线检查，使用 HAL_GetTick() 作为当前时间。
 */
bsp::Status HT6A::update()
{
    if (!initialized_) {
        return set_error(bsp::Status::not_ready, "HT6A has not been initialized");
    }

    if (config_.capture != nullptr) {
        const bsp::Status capture_status = config_.capture->update();
        for (std::size_t i = 0U; i < kChannelCount; ++i) {
            if (config_.capture->channel_valid(i)) {
                (void)update_channel_us(i, config_.capture->pulse_us(i));
            }
        }
        if ((capture_status != bsp::Status::ok) && !data_.online) {
            return set_error(capture_status, "HT6A capture source timeout");
        }
    }

    return update(HAL_GetTick());
}

/**
 * @brief 周期性离线检查。
 */
bsp::Status HT6A::update(std::uint32_t now_ms)
{
    if (!initialized_) {
        return set_error(bsp::Status::not_ready, "HT6A has not been initialized");
    }
    if (!data_.online) {
        if (config_.zero_when_offline) {
            zero_values();
        }
        return set_error(bsp::Status::timeout, "HT6A receiver is not online");
    }
    if ((now_ms - data_.last_update_ms) > config_.offline_timeout_ms) {
        data_.online = false;
        if (config_.zero_when_offline) {
            zero_values();
        }
        return set_error(bsp::Status::timeout, "HT6A receiver timeout");
    }
    return set_error(bsp::Status::ok, "ok");
}

/**
 * @brief 获取指定通道归一化值。
 */
float HT6A::channel(std::size_t channel_index) const
{
    if (channel_index >= kChannelCount) {
        return 0.0F;
    }
    return data_.value[channel_index];
}

/**
 * @brief 获取指定通道原始 PWM 脉宽。
 */
std::uint16_t HT6A::pulse_us(std::size_t channel_index) const
{
    if (channel_index >= kChannelCount) {
        return 0U;
    }
    return data_.pulse_us[channel_index];
}

/**
 * @brief 查询接收器是否在线。
 */
bool HT6A::is_online() const
{
    return data_.online;
}

/**
 * @brief 获取最近一次解析数据。
 */
const HT6A::Data& HT6A::data() const
{
    return data_;
}

/**
 * @brief 兼容已有命名习惯，获取最近一次解析数据。
 */
const HT6A::Data& HT6A::getrxdata() const
{
    return data_;
}

/**
 * @brief 获取最近一次错误。
 */
bsp::Error HT6A::last_error() const
{
    return last_error_;
}

/**
 * @brief 校验整体配置。
 */
bsp::Status HT6A::validate_config(const Config& config)
{
    if ((config.valid_min_us == 0U) ||
        (config.valid_max_us <= config.valid_min_us) ||
        (config.offline_timeout_ms == 0U)) {
        return set_error(bsp::Status::invalid_argument, "HT6A global config is invalid");
    }

    for (std::size_t i = 0U; i < kChannelCount; ++i) {
        const ChannelConfig& channel = config.channel[i];
        if ((channel.min_us < config.valid_min_us) ||
            (channel.max_us > config.valid_max_us) ||
            (channel.min_us >= channel.neutral_us) ||
            (channel.neutral_us >= channel.max_us) ||
            (channel.deadband < 0.0F) ||
            (channel.deadband >= 1.0F)) {
            return set_error(bsp::Status::invalid_argument, "HT6A channel config is invalid");
        }
    }
    return set_error(bsp::Status::ok, "ok");
}

/**
 * @brief 将 PWM 脉宽转换为归一化值。
 */
float HT6A::normalize_channel(std::size_t channel_index, std::uint16_t pulse_us) const
{
    const ChannelConfig& channel = config_.channel[channel_index];
    float value = 0.0F;
    if (pulse_us >= channel.neutral_us) {
        value = static_cast<float>(pulse_us - channel.neutral_us) /
                static_cast<float>(channel.max_us - channel.neutral_us);
    } else {
        value = -static_cast<float>(channel.neutral_us - pulse_us) /
                static_cast<float>(channel.neutral_us - channel.min_us);
    }

    value = clamp_float(value, -1.0F, 1.0F);
    if (abs_float(value) <= channel.deadband) {
        value = 0.0F;
    }
    return channel.reversed ? -value : value;
}

/**
 * @brief 判断当前是否满足在线条件。
 */
bool HT6A::channels_ready() const
{
    if (!config_.require_all_channels) {
        for (bool valid : data_.channel_valid) {
            if (valid) {
                return true;
            }
        }
        return false;
    }

    for (bool valid : data_.channel_valid) {
        if (!valid) {
            return false;
        }
    }
    return true;
}

/**
 * @brief 离线时把归一化输出清零。
 */
void HT6A::zero_values()
{
    for (float& value : data_.value) {
        value = 0.0F;
    }
}

/**
 * @brief 保存错误并返回同一个状态。
 */
bsp::Status HT6A::set_error(bsp::Status status, const char* message)
{
    last_error_ = bsp::Error{status, 0U, message};
    return status;
}

}  // namespace device
