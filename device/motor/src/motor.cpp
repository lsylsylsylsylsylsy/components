#include "motor.hpp"

#include <cmath>

namespace device {

namespace {

constexpr float kPi = 3.14159265358979323846F;
constexpr float kTwoPi = 6.28318530717958647692F;

}  // namespace

/**
 * @brief 构造电机基类，并保存 CAN 指针与初始安全状态。
 */
Motor::Motor(bsp::CanBus* can)
    : can_(can),
      last_error_{bsp::Status::ok, 0U, "ok"},
      safety_state_(MotorSafetyState::disabled),
      last_rx_tick_ms_(0U),
      offline_timeout_ms_(50U),
      feedback_seen_(false),
      velocity_filter_(),
      use_position_derivative_velocity_(false),
      velocity_estimator_seen_(false),
      last_position_rad_(0.0F),
      last_velocity_tick_ms_(0U)
{
}

/**
 * @brief 获取最近一次电机层错误。
 */
bsp::Error Motor::last_error() const
{
    return last_error_;
}

/**
 * @brief 获取当前安全状态。
 */
MotorSafetyState Motor::safety_state() const
{
    return safety_state_;
}

/**
 * @brief 保存错误信息，并返回同一个状态码。
 */
bsp::Status Motor::set_error(bsp::Status status, const char* message, std::uint32_t hal_error)
{
    last_error_ = bsp::Error{status, hal_error, message};
    return status;
}

/**
 * @brief 检查 CAN 总线对象指针是否有效。
 */
bsp::Status Motor::validate_can()
{
    if (can_ == nullptr) {
        safety_state_ = MotorSafetyState::fault;
        return set_error(bsp::Status::invalid_argument, "motor CAN pointer is null");
    }
    return set_error(bsp::Status::ok, "ok");
}

/**
 * @brief 配置位置微分速度估计器。
 */
bsp::Status Motor::configure_velocity_estimator(bool enabled, const algorithm::TdFilter::Config& config)
{
    use_position_derivative_velocity_ = enabled;
    velocity_estimator_seen_ = false;
    const algorithm::FilterStatus status = velocity_filter_.init(config);
    if (status != algorithm::FilterStatus::ok) {
        use_position_derivative_velocity_ = false;
        safety_state_ = MotorSafetyState::fault;
        return set_error(bsp::Status::invalid_argument, "motor velocity derivative filter config is invalid");
    }
    return set_error(bsp::Status::ok, "ok");
}

/**
 * @brief 使用位置差分估计速度，并按配置决定是否替代反馈速度。
 */
float Motor::select_velocity_feedback(float position_rad, float feedback_velocity_rad_s, std::uint32_t tick_ms)
{
    if (!use_position_derivative_velocity_) {
        return feedback_velocity_rad_s;
    }

    if (!velocity_estimator_seen_) {
        velocity_estimator_seen_ = true;
        last_position_rad_ = position_rad;
        last_velocity_tick_ms_ = tick_ms;
        velocity_filter_.reset(feedback_velocity_rad_s, 0.0F);
        return feedback_velocity_rad_s;
    }

    const std::uint32_t dt_ms = tick_ms - last_velocity_tick_ms_;
    last_velocity_tick_ms_ = tick_ms;
    const float previous_position_rad = last_position_rad_;
    last_position_rad_ = position_rad;
    if (dt_ms == 0U) {
        return velocity_filter_.value();
    }

    const float dt_s = static_cast<float>(dt_ms) * 0.001F;
    const float delta_rad = normalize_angle_rad(position_rad - previous_position_rad);
    const float derivative_rad_s = delta_rad / dt_s;
    return velocity_filter_.update(derivative_rad_s, dt_s);
}

/**
 * @brief 将角度归一化到 (-pi, pi]。
 */
float Motor::normalize_angle_rad(float angle_rad)
{
    float normalized = std::fmod(angle_rad + kPi, kTwoPi);
    if (normalized <= 0.0F) {
        normalized += kTwoPi;
    }
    return normalized - kPi;
}

}  // namespace device
