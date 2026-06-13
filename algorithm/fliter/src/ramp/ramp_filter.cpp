#include "ramp/ramp_filter.hpp"

#include "filter_math.hpp"

namespace algorithm {

/**
 * @brief 构造未初始化 Ramp 滤波器。
 */
RampFilter::RampFilter()
    : config_{},
      output_(0.0F),
      last_status_(FilterStatus::not_ready),
      initialized_(false)
{
}

/**
 * @brief 使用配置构造 Ramp 滤波器。
 */
RampFilter::RampFilter(const Config& config)
    : RampFilter()
{
    (void)init(config);
}

/**
 * @brief 初始化 Ramp 滤波器。
 */
FilterStatus RampFilter::init(const Config& config)
{
    if (!filter_is_finite(config.rising_rate) ||
        !filter_is_finite(config.falling_rate) ||
        !filter_is_finite(config.default_dt_s) ||
        !filter_is_finite(config.initial_value) ||
        (config.rising_rate < 0.0F) ||
        (config.falling_rate < 0.0F) ||
        (config.default_dt_s <= 0.0F)) {
        initialized_ = false;
        last_status_ = FilterStatus::invalid_argument;
        return last_status_;
    }
    config_ = config;
    output_ = config_.initial_value;
    initialized_ = true;
    last_status_ = FilterStatus::ok;
    return last_status_;
}

/**
 * @brief 重置输出值。
 */
void RampFilter::reset(float value)
{
    if (!filter_is_finite(value)) {
        last_status_ = FilterStatus::invalid_argument;
        return;
    }
    output_ = value;
    last_status_ = initialized_ ? FilterStatus::ok : FilterStatus::not_ready;
}

/**
 * @brief 输入目标值并输出受斜率限制后的值。
 */
float RampFilter::update(float target, float dt_s)
{
    if (!initialized_) {
        last_status_ = FilterStatus::not_ready;
        return output_;
    }
    if (!filter_is_finite(target)) {
        last_status_ = FilterStatus::invalid_argument;
        return output_;
    }

    const float period_s = (dt_s > 0.0F) ? dt_s : config_.default_dt_s;
    if (!filter_is_finite(period_s) || (period_s <= 0.0F)) {
        last_status_ = FilterStatus::invalid_argument;
        return output_;
    }

    const float delta = target - output_;
    const float max_step = ((delta >= 0.0F) ? config_.rising_rate : config_.falling_rate) * period_s;
    if (filter_abs_float(delta) <= max_step) {
        output_ = target;
    } else if (delta > 0.0F) {
        output_ += max_step;
    } else {
        output_ -= max_step;
    }

    last_status_ = FilterStatus::ok;
    return output_;
}

/**
 * @brief 获取当前输出值。
 */
float RampFilter::value() const
{
    return output_;
}

/**
 * @brief 获取最近一次状态。
 */
FilterStatus RampFilter::last_status() const
{
    return last_status_;
}

}  // namespace algorithm
