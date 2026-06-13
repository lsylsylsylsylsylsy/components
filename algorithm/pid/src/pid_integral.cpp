#include "pid_integral.hpp"

#include "pid_math.hpp"

namespace algorithm {

/**
 * @brief 构造默认积分项组件。
 */
PidIntegralTerm::PidIntegralTerm()
    : config_{},
      integral_(0.0F)
{
}

/**
 * @brief 配置积分项。
 */
PidStatus PidIntegralTerm::configure(const Config& config)
{
    if (!pid_valid_float(config.ki) ||
        !pid_valid_float(config.separation_error) ||
        !pid_valid_float(config.changing_rate_lower_error) ||
        !pid_valid_float(config.changing_rate_upper_error) ||
        (config.separation_error < 0.0F) ||
        (config.changing_rate_lower_error < 0.0F) ||
        (config.changing_rate_upper_error < 0.0F) ||
        !config.integral_limit.valid()) {
        return PidStatus::invalid_argument;
    }
    if (config.use_changing_rate &&
        (config.changing_rate_upper_error <= config.changing_rate_lower_error)) {
        return PidStatus::invalid_argument;
    }
    config_ = config;
    integral_ = config_.integral_limit.apply(integral_);
    return PidStatus::ok;
}

/**
 * @brief 清空积分项。
 */
void PidIntegralTerm::reset()
{
    integral_ = 0.0F;
}

/**
 * @brief 更新积分项。
 */
float PidIntegralTerm::update(float error,
                              float last_error,
                              float dt_s,
                              bool has_history,
                              float last_output,
                              bool last_output_saturated)
{
    if (!should_integrate(error, last_output, last_output_saturated)) {
        return integral_;
    }

    float integral_error = error;
    if (config_.use_trapezoidal && has_history) {
        integral_error = 0.5F * (error + last_error);
    }
    integral_ += config_.ki * integral_error * dt_s * changing_rate_scale(error);
    integral_ = config_.integral_limit.apply(integral_);
    return integral_;
}

/**
 * @brief 获取当前积分项。
 */
float PidIntegralTerm::value() const
{
    return integral_;
}

/**
 * @brief 判断当前误差是否允许积分。
 */
bool PidIntegralTerm::should_integrate(float error, float last_output, bool last_output_saturated) const
{
    if (config_.ki == 0.0F) {
        return false;
    }
    if (config_.use_separation && (pid_abs_float(error) > config_.separation_error)) {
        return false;
    }
    if (config_.use_anti_windup &&
        config_.output_limit_enabled &&
        last_output_saturated &&
        ((last_output * error) > 0.0F)) {
        return false;
    }
    return true;
}

/**
 * @brief 计算变速积分系数。
 */
float PidIntegralTerm::changing_rate_scale(float error) const
{
    if (!config_.use_changing_rate) {
        return 1.0F;
    }

    const float abs_error = pid_abs_float(error);
    if (abs_error <= config_.changing_rate_lower_error) {
        return 1.0F;
    }
    if (abs_error >= config_.changing_rate_upper_error) {
        return 0.0F;
    }
    return (config_.changing_rate_upper_error - abs_error) /
           (config_.changing_rate_upper_error - config_.changing_rate_lower_error);
}

}  // namespace algorithm
