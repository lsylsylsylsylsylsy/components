#include "pid_deadband.hpp"

#include "pid_math.hpp"

namespace algorithm {

/**
 * @brief 构造默认死区组件。
 */
PidDeadband::PidDeadband()
    : config_{}
{
}

/**
 * @brief 配置死区。
 */
PidStatus PidDeadband::configure(const Config& config)
{
    if (!pid_valid_float(config.threshold) || (config.threshold < 0.0F)) {
        return PidStatus::invalid_argument;
    }
    config_ = config;
    return PidStatus::ok;
}

/**
 * @brief 判断误差是否落入死区。
 */
bool PidDeadband::active(float error) const
{
    return config_.enabled && (pid_abs_float(error) <= config_.threshold);
}

}  // namespace algorithm
