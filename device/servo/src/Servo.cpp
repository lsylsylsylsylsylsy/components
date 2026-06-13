#include "Servo.hpp"

#if DEVICE_HAS_SERVO

namespace device {

Servo::Servo()
    : config_{},
      data_{},
      last_error_{bsp::Status::not_ready, 0U, "Servo is not initialized"}
{
}

Servo::Servo(const Config& config)
    : Servo()
{
    config_ = config;
}

bsp::Status Servo::init(const Config& config)
{
    const bsp::Status status = validate_config(config);
    if (status != bsp::Status::ok) {
        data_.initialized = false;
        return status;
    }

    config_ = config;
    data_ = Data{};
    data_.initialized = true;
    data_.target_angle_rad = config_.neutral_angle_rad;
    data_.pulse_us = config_.neutral_pulse_us;

    if (config_.start_at_neutral) {
        const bsp::Status pulse_status = transmit();
        if (pulse_status != bsp::Status::ok) {
            return pulse_status;
        }
    }
    if (config_.auto_start) {
        return enable();
    }
    return set_error(bsp::Status::ok, "ok");
}

bsp::Status Servo::enable()
{
    if (!data_.initialized) {
        return set_error(bsp::Status::not_ready, "Servo is not initialized");
    }
    const bsp::Status status = config_.pwm->start();
    if (status != bsp::Status::ok) {
        return set_error(status, "Servo PWM start failed", config_.pwm->last_error().hal_error);
    }
    data_.enabled = true;
    return set_error(bsp::Status::ok, "ok");
}

bsp::Status Servo::disable()
{
    if (!data_.initialized) {
        return set_error(bsp::Status::not_ready, "Servo is not initialized");
    }
    const bsp::Status status = config_.pwm->stop();
    if (status != bsp::Status::ok) {
        return set_error(status, "Servo PWM stop failed", config_.pwm->last_error().hal_error);
    }
    data_.enabled = false;
    return set_error(bsp::Status::ok, "ok");
}

bsp::Status Servo::set_angle_rad(float angle_rad)
{
    if (!data_.initialized) {
        return set_error(bsp::Status::not_ready, "Servo is not initialized");
    }

    float target = angle_rad;
    if ((target < config_.min_angle_rad) || (target > config_.max_angle_rad)) {
        if (!config_.clamp_angle) {
            return set_error(bsp::Status::invalid_argument, "Servo angle is out of range");
        }
        target = clamp_float(target, config_.min_angle_rad, config_.max_angle_rad);
    }

    data_.target_angle_rad = target;
    data_.pulse_us = angle_to_pulse_us(target);
    return transmit();
}

bsp::Status Servo::set_pulse_us(std::uint16_t pulse_us)
{
    if (!data_.initialized) {
        return set_error(bsp::Status::not_ready, "Servo is not initialized");
    }
    if ((pulse_us < config_.min_pulse_us) || (pulse_us > config_.max_pulse_us)) {
        return set_error(bsp::Status::invalid_argument, "Servo pulse is out of range");
    }

    data_.pulse_us = pulse_us;
    return transmit();
}

bsp::Status Servo::transmit()
{
    if (!data_.initialized) {
        return set_error(bsp::Status::not_ready, "Servo is not initialized");
    }
    const bsp::Status status = config_.pwm->set_pulse_us(data_.pulse_us);
    if (status != bsp::Status::ok) {
        return set_error(status, "Servo PWM pulse write failed", config_.pwm->last_error().hal_error);
    }
    return set_error(bsp::Status::ok, "ok");
}

const Servo::Data& Servo::data() const
{
    return data_;
}

const Servo::Data& Servo::gettxdata() const
{
    return data_;
}

bsp::Error Servo::last_error() const
{
    return last_error_;
}

bsp::Status Servo::validate_config(const Config& config)
{
    if (config.pwm == nullptr) {
        return set_error(bsp::Status::invalid_argument, "Servo PWM output is null");
    }
    if ((config.min_pulse_us > config.neutral_pulse_us) ||
        (config.neutral_pulse_us > config.max_pulse_us)) {
        return set_error(bsp::Status::invalid_argument, "Servo pulse range is invalid");
    }
    if ((config.min_angle_rad > config.neutral_angle_rad) ||
        (config.neutral_angle_rad > config.max_angle_rad) ||
        (config.min_angle_rad == config.max_angle_rad)) {
        return set_error(bsp::Status::invalid_argument, "Servo angle range is invalid");
    }
    return set_error(bsp::Status::ok, "ok");
}

std::uint16_t Servo::angle_to_pulse_us(float angle_rad) const
{
    const bool upper = angle_rad >= config_.neutral_angle_rad;
    const float angle_span = upper ? (config_.max_angle_rad - config_.neutral_angle_rad)
                                   : (config_.neutral_angle_rad - config_.min_angle_rad);
    const float pulse_span = static_cast<float>(upper ? (config_.max_pulse_us - config_.neutral_pulse_us)
                                                      : (config_.neutral_pulse_us - config_.min_pulse_us));
    const float ratio = (angle_span == 0.0F) ? 0.0F :
        ((upper ? (angle_rad - config_.neutral_angle_rad)
                : (config_.neutral_angle_rad - angle_rad)) / angle_span);
    const float pulse = upper ? (static_cast<float>(config_.neutral_pulse_us) + pulse_span * ratio)
                              : (static_cast<float>(config_.neutral_pulse_us) - pulse_span * ratio);
    return static_cast<std::uint16_t>(pulse + 0.5F);
}

float Servo::clamp_float(float value, float min_value, float max_value) const
{
    if (value < min_value) {
        return min_value;
    }
    if (value > max_value) {
        return max_value;
    }
    return value;
}

bsp::Status Servo::set_error(bsp::Status status, const char* message, std::uint32_t hal_error)
{
    last_error_ = bsp::Error{status, hal_error, message};
    return status;
}

}  // namespace device

#endif  // DEVICE_HAS_SERVO
