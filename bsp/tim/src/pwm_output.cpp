#include "pwm_output.hpp"

#if BSP_HAS_PWM_OUTPUT

namespace bsp::stm32 {

PwmOutput::PwmOutput()
    : config_{},
      pulse_us_(0U),
      last_error_{Status::not_ready, 0U, "PWM output is not initialized"},
      initialized_(false)
{
}

Status PwmOutput::init(const Config& config)
{
    const Status status = validate_config(config);
    if (status != Status::ok) {
        initialized_ = false;
        return status;
    }

    config_ = config;
    initialized_ = true;

    const std::uint32_t period_ticks = us_to_ticks(config_.period_us);
    __HAL_TIM_SET_AUTORELOAD(config_.timer, (period_ticks == 0U) ? 0U : (period_ticks - 1U));

    Status pulse_status = set_pulse_us(config_.initial_pulse_us);
    if (pulse_status != Status::ok) {
        return pulse_status;
    }

    if (config_.auto_start) {
        return start();
    }
    return set_error(Status::ok, "ok");
}

Status PwmOutput::start()
{
    if (!initialized_) {
        return set_error(Status::not_ready, "PWM output is not initialized");
    }
    const HAL_StatusTypeDef status = HAL_TIM_PWM_Start(config_.timer, config_.channel);
    return (status == HAL_OK) ? set_error(Status::ok, "ok")
                              : set_error(Status::hal_error, "HAL_TIM_PWM_Start failed", config_.timer->ErrorCode);
}

Status PwmOutput::stop()
{
    if (!initialized_) {
        return set_error(Status::not_ready, "PWM output is not initialized");
    }
    const HAL_StatusTypeDef status = HAL_TIM_PWM_Stop(config_.timer, config_.channel);
    return (status == HAL_OK) ? set_error(Status::ok, "ok")
                              : set_error(Status::hal_error, "HAL_TIM_PWM_Stop failed", config_.timer->ErrorCode);
}

Status PwmOutput::set_pulse_us(std::uint32_t pulse_us)
{
    if (!initialized_) {
        return set_error(Status::not_ready, "PWM output is not initialized");
    }
    if (pulse_us > config_.period_us) {
        return set_error(Status::invalid_argument, "PWM pulse must be <= period");
    }

    pulse_us_ = pulse_us;
    __HAL_TIM_SET_COMPARE(config_.timer, config_.channel, us_to_ticks(pulse_us));
    return set_error(Status::ok, "ok");
}

Status PwmOutput::set_duty(float duty)
{
    if ((duty < 0.0F) || (duty > 1.0F)) {
        return set_error(Status::invalid_argument, "PWM duty must be 0.0 to 1.0");
    }
    const std::uint32_t pulse = static_cast<std::uint32_t>(static_cast<float>(config_.period_us) * duty);
    return set_pulse_us(pulse);
}

std::uint32_t PwmOutput::pulse_us() const
{
    return pulse_us_;
}

Error PwmOutput::last_error() const
{
    return last_error_;
}

TIM_HandleTypeDef* PwmOutput::native_handle() const
{
    return config_.timer;
}

Status PwmOutput::validate_config(const Config& config)
{
    if ((config.timer == nullptr) || (config.timer_tick_hz == 0U) || (config.period_us == 0U)) {
        return set_error(Status::invalid_argument, "PWM output config is invalid");
    }
    if ((config.channel != TIM_CHANNEL_1) &&
        (config.channel != TIM_CHANNEL_2) &&
        (config.channel != TIM_CHANNEL_3) &&
        (config.channel != TIM_CHANNEL_4)) {
        return set_error(Status::invalid_argument, "PWM output channel is invalid");
    }
    if (config.initial_pulse_us > config.period_us) {
        return set_error(Status::invalid_argument, "PWM initial pulse must be <= period");
    }
    return set_error(Status::ok, "ok");
}

std::uint32_t PwmOutput::us_to_ticks(std::uint32_t value_us) const
{
    return static_cast<std::uint32_t>(
        (static_cast<std::uint64_t>(value_us) * config_.timer_tick_hz) / 1000000ULL);
}

Status PwmOutput::set_error(Status status, const char* message, std::uint32_t hal_error)
{
    last_error_ = Error{status, hal_error, message};
    return status;
}

}  // namespace bsp::stm32

#endif  // BSP_HAS_PWM_OUTPUT
