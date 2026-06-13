#include "pid_error.hpp"

#include "pid_math.hpp"

#include <cmath>

namespace algorithm {

/**
 * @brief 构造默认误差计算组件。
 */
PidErrorCalculator::PidErrorCalculator()
    : config_{}
{
}

/**
 * @brief 配置误差计算方式。
 */
PidStatus PidErrorCalculator::configure(const Config& config)
{
    if (!pid_valid_float(config.period) || (config.use_period && (config.period <= 0.0F))) {
        return PidStatus::invalid_argument;
    }
    config_ = config;
    return PidStatus::ok;
}

/**
 * @brief 计算参考值和反馈值之间的误差。
 */
float PidErrorCalculator::compute(float reference, float feedback) const
{
    float error = reference - feedback;
    if (!config_.use_period) {
        return error;
    }

    error = std::fmod(error, config_.period);
    const float half_period = 0.5F * config_.period;
    if (error > half_period) {
        error -= config_.period;
    } else if (error < -half_period) {
        error += config_.period;
    }
    return error;
}

}  // namespace algorithm
