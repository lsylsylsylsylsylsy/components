#include "pid_setpoint_ramp.hpp"

#include "pid_math.hpp"

namespace algorithm {

/**
 * @brief 构造默认给定值斜坡组件。
 */
PidSetpointRamp::PidSetpointRamp()
    : config_{},
      value_(0.0F),
      has_history_(false)
{
}

/**
 * @brief 配置给定值斜坡。
 */
PidStatus PidSetpointRamp::configure(const Config& config)
{
    if (!pid_valid_float(config.rate) || (config.rate < 0.0F)) {
        return PidStatus::invalid_argument;
    }
    config_ = config;
    return PidStatus::ok;
}

/**
 * @brief 重置内部历史值。
 */
void PidSetpointRamp::reset()
{
    value_ = 0.0F;
    has_history_ = false;
}

/**
 * @brief 根据斜坡限制更新参考值。
 */
float PidSetpointRamp::update(float reference, float dt_s)
{
    if (!config_.enabled || !has_history_) {
        value_ = reference;
        has_history_ = true;
        return value_;
    }

    const float max_step = config_.rate * dt_s;
    const float delta = reference - value_;
    if (delta > max_step) {
        value_ += max_step;
    } else if (delta < -max_step) {
        value_ -= max_step;
    } else {
        value_ = reference;
    }
    return value_;
}

/**
 * @brief 查询是否已经有历史参考值。
 */
bool PidSetpointRamp::has_history() const
{
    return has_history_;
}

}  // namespace algorithm
