#include "iir/iir_filter.hpp"

#include "filter_math.hpp"

namespace algorithm {

/**
 * @brief 构造未初始化 IIR 滤波器。
 */
IirFilter::IirFilter()
    : config_{},
      output_(0.0F),
      last_status_(FilterStatus::not_ready),
      initialized_(false)
{
}

/**
 * @brief 使用配置构造 IIR 滤波器。
 */
IirFilter::IirFilter(const Config& config)
    : IirFilter()
{
    (void)init(config);
}

/**
 * @brief 初始化 IIR 滤波器。
 */
FilterStatus IirFilter::init(const Config& config)
{
    if (!filter_is_finite(config.alpha) ||
        !filter_is_finite(config.initial_value) ||
        (config.alpha < 0.0F) ||
        (config.alpha > 1.0F)) {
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
 * @brief 使用指定值重置滤波输出。
 */
void IirFilter::reset(float value)
{
    if (!filter_is_finite(value)) {
        last_status_ = FilterStatus::invalid_argument;
        return;
    }
    output_ = value;
    last_status_ = initialized_ ? FilterStatus::ok : FilterStatus::not_ready;
}

/**
 * @brief 输入一个新采样并计算一阶 IIR 输出。
 */
float IirFilter::update(float input, float dt_s)
{
    (void)dt_s;
    if (!initialized_) {
        last_status_ = FilterStatus::not_ready;
        return output_;
    }
    if (!filter_is_finite(input)) {
        last_status_ = FilterStatus::invalid_argument;
        return output_;
    }
    output_ = (config_.alpha * input) + ((1.0F - config_.alpha) * output_);
    last_status_ = FilterStatus::ok;
    return output_;
}

/**
 * @brief 获取当前滤波输出。
 */
float IirFilter::value() const
{
    return output_;
}

/**
 * @brief 获取最近一次状态。
 */
FilterStatus IirFilter::last_status() const
{
    return last_status_;
}

}  // namespace algorithm
