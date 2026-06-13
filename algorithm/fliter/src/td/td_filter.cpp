#include "td/td_filter.hpp"

#include "filter_math.hpp"

namespace algorithm {

/**
 * @brief 构造未初始化 TD 滤波器。
 */
TdFilter::TdFilter()
    : config_{},
      data_{},
      last_status_(FilterStatus::not_ready),
      initialized_(false)
{
}

/**
 * @brief 使用配置构造 TD 滤波器。
 */
TdFilter::TdFilter(const Config& config)
    : TdFilter()
{
    (void)init(config);
}

/**
 * @brief 初始化 TD 滤波器。
 */
FilterStatus TdFilter::init(const Config& config)
{
    if (!filter_is_finite(config.natural_frequency) ||
        !filter_is_finite(config.damping_ratio) ||
        !filter_is_finite(config.default_dt_s) ||
        !filter_is_finite(config.max_accel) ||
        !filter_is_finite(config.initial_value) ||
        (config.natural_frequency <= 0.0F) ||
        (config.damping_ratio <= 0.0F) ||
        (config.default_dt_s <= 0.0F) ||
        (config.max_accel < 0.0F)) {
        initialized_ = false;
        last_status_ = FilterStatus::invalid_argument;
        return last_status_;
    }
    config_ = config;
    reset(config_.initial_value, 0.0F);
    initialized_ = true;
    last_status_ = FilterStatus::ok;
    return last_status_;
}

/**
 * @brief 重置 TD 内部状态。
 */
void TdFilter::reset(float value)
{
    reset(value, 0.0F);
}

/**
 * @brief 重置 TD 内部状态。
 */
void TdFilter::reset(float value, float velocity)
{
    if (!filter_is_finite(value) || !filter_is_finite(velocity)) {
        last_status_ = FilterStatus::invalid_argument;
        return;
    }
    data_.value = value;
    data_.velocity = velocity;
    data_.acceleration = 0.0F;
    last_status_ = initialized_ ? FilterStatus::ok : FilterStatus::not_ready;
}

/**
 * @brief 输入目标值并更新 TD 输出。
 */
float TdFilter::update(float target, float dt_s)
{
    return update_data(target, dt_s).value;
}

/**
 * @brief 输入目标值并更新 TD 输出，返回完整数据。
 */
TdFilter::Data TdFilter::update_data(float target, float dt_s)
{
    if (!initialized_) {
        last_status_ = FilterStatus::not_ready;
        return data_;
    }
    if (!filter_is_finite(target)) {
        last_status_ = FilterStatus::invalid_argument;
        return data_;
    }

    const float period_s = (dt_s > 0.0F) ? dt_s : config_.default_dt_s;
    if (!filter_is_finite(period_s) || (period_s <= 0.0F)) {
        last_status_ = FilterStatus::invalid_argument;
        return data_;
    }

    const float position_error = data_.value - target;
    const float omega = config_.natural_frequency;
    const float damping = config_.damping_ratio;
    float acceleration = (-omega * omega * position_error) -
                         (2.0F * damping * omega * data_.velocity);

    if (config_.max_accel > 0.0F) {
        acceleration = filter_clamp_float(acceleration, -config_.max_accel, config_.max_accel);
    }

    data_.velocity += acceleration * period_s;
    data_.value += data_.velocity * period_s;
    data_.acceleration = acceleration;
    last_status_ = FilterStatus::ok;
    return data_;
}

/**
 * @brief 获取当前 TD 输出数据。
 */
const TdFilter::Data& TdFilter::data() const
{
    return data_;
}

/**
 * @brief 获取当前平滑值。
 */
float TdFilter::value() const
{
    return data_.value;
}

/**
 * @brief 获取当前速度估计。
 */
float TdFilter::velocity() const
{
    return data_.velocity;
}

/**
 * @brief 获取最近一次状态。
 */
FilterStatus TdFilter::last_status() const
{
    return last_status_;
}

}  // namespace algorithm
