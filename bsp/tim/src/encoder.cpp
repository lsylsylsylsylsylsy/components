#include "encoder.hpp"

#if BSP_HAS_ENCODER

namespace bsp::stm32 {

namespace {
constexpr float kTwoPi = 6.28318530717958647692F;
}

Encoder::Encoder()
    : config_{},
      last_count_(0),
      last_error_{Status::not_ready, 0U, "Encoder is not initialized"},
      initialized_(false)
{
}

Status Encoder::init(const Config& config)
{
    const Status status = validate_config(config);
    if (status != Status::ok) {
        initialized_ = false;
        return status;
    }

    config_ = config;
    last_count_ = static_cast<std::int32_t>(__HAL_TIM_GET_COUNTER(config_.timer));
    initialized_ = true;

    if (config_.auto_start) {
        return start();
    }
    return set_error(Status::ok, "ok");
}

Status Encoder::start()
{
    if (!initialized_) {
        return set_error(Status::not_ready, "Encoder is not initialized");
    }
    const HAL_StatusTypeDef status = HAL_TIM_Encoder_Start(config_.timer, TIM_CHANNEL_ALL);
    return (status == HAL_OK) ? set_error(Status::ok, "ok")
                              : set_error(Status::hal_error, "HAL_TIM_Encoder_Start failed", config_.timer->ErrorCode);
}

Status Encoder::stop()
{
    if (!initialized_) {
        return set_error(Status::not_ready, "Encoder is not initialized");
    }
    const HAL_StatusTypeDef status = HAL_TIM_Encoder_Stop(config_.timer, TIM_CHANNEL_ALL);
    return (status == HAL_OK) ? set_error(Status::ok, "ok")
                              : set_error(Status::hal_error, "HAL_TIM_Encoder_Stop failed", config_.timer->ErrorCode);
}

Status Encoder::reset(std::int32_t value)
{
    if (!initialized_) {
        return set_error(Status::not_ready, "Encoder is not initialized");
    }
    __HAL_TIM_SET_COUNTER(config_.timer, static_cast<std::uint32_t>(value));
    last_count_ = value;
    return set_error(Status::ok, "ok");
}

std::int32_t Encoder::count() const
{
    if (config_.timer == nullptr) {
        return 0;
    }
    return static_cast<std::int32_t>(__HAL_TIM_GET_COUNTER(config_.timer));
}

std::int32_t Encoder::delta_count()
{
    const std::int32_t now = count();
    const std::int32_t period = static_cast<std::int32_t>(__HAL_TIM_GET_AUTORELOAD(config_.timer)) + 1;
    std::int32_t delta = now - last_count_;

    if (period > 0) {
        const std::int32_t half_period = period / 2;
        if (delta > half_period) {
            delta -= period;
        } else if (delta < -half_period) {
            delta += period;
        }
    }

    last_count_ = now;
    return delta;
}

float Encoder::position_rad() const
{
    if (config_.counts_per_revolution == 0) {
        return 0.0F;
    }
    return (static_cast<float>(count()) * kTwoPi) / static_cast<float>(config_.counts_per_revolution);
}

Error Encoder::last_error() const
{
    return last_error_;
}

TIM_HandleTypeDef* Encoder::native_handle() const
{
    return config_.timer;
}

Status Encoder::validate_config(const Config& config)
{
    if (config.timer == nullptr) {
        return set_error(Status::invalid_argument, "Encoder timer is null");
    }
    return set_error(Status::ok, "ok");
}

Status Encoder::set_error(Status status, const char* message, std::uint32_t hal_error)
{
    last_error_ = Error{status, hal_error, message};
    return status;
}

}  // namespace bsp::stm32

#endif  // BSP_HAS_ENCODER
