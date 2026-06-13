#include "pid_feedforward.hpp"

#include "pid_math.hpp"

namespace algorithm {

/**
 * @brief 构造默认前馈组件。
 */
PidFeedForward::PidFeedForward()
    : config_{}
{
}

/**
 * @brief 配置前馈增益。
 */
PidStatus PidFeedForward::configure(const Config& config)
{
    if (!pid_valid_float(config.gain)) {
        return PidStatus::invalid_argument;
    }
    config_ = config;
    return PidStatus::ok;
}

/**
 * @brief 计算前馈项。
 */
float PidFeedForward::compute(const float* feedforward) const
{
    if (!config_.enabled || (feedforward == nullptr)) {
        return 0.0F;
    }
    return (*feedforward) * config_.gain;
}

}  // namespace algorithm
