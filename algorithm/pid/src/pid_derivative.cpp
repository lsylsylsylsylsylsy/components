#include "pid_derivative.hpp"

#include "pid_math.hpp"

namespace algorithm {

/**
 * @brief 构造默认微分项组件。
 */
PidDerivativeTerm::PidDerivativeTerm()
    : config_{},
      derivative_(0.0F)
{
}

/**
 * @brief 配置微分项。
 */
PidStatus PidDerivativeTerm::configure(const Config& config)
{
    if (!pid_valid_float(config.kd) ||
        !pid_valid_float(config.measurement_weight) ||
        !pid_valid_float(config.filter_alpha) ||
        (config.measurement_weight < 0.0F) ||
        (config.measurement_weight > 1.0F) ||
        (config.filter_alpha < 0.0F) ||
        (config.filter_alpha > 1.0F)) {
        return PidStatus::invalid_argument;
    }
    config_ = config;
    return PidStatus::ok;
}

/**
 * @brief 清空微分项历史。
 */
void PidDerivativeTerm::reset()
{
    derivative_ = 0.0F;
}

/**
 * @brief 更新微分项。
 */
float PidDerivativeTerm::update(float error,
                                float last_error,
                                float feedback,
                                float last_feedback,
                                float dt_s,
                                bool has_history)
{
    if ((config_.kd == 0.0F) || !has_history) {
        derivative_ = 0.0F;
        return derivative_;
    }

    const float error_delta = error - last_error;
    const float feedback_delta = feedback - last_feedback;
    const float derivative_input =
        ((1.0F - config_.measurement_weight) * error_delta) -
        (config_.measurement_weight * feedback_delta);
    float derivative = config_.kd * derivative_input / dt_s;

    if (config_.use_filter) {
        derivative = ((1.0F - config_.filter_alpha) * derivative) +
                     (config_.filter_alpha * derivative_);
    }
    derivative_ = derivative;
    return derivative_;
}

/**
 * @brief 获取当前微分项。
 */
float PidDerivativeTerm::value() const
{
    return derivative_;
}

}  // namespace algorithm
