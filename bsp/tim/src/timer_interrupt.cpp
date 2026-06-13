#include "timer_interrupt.hpp"

#if BSP_HAS_TIMER_INTERRUPT

namespace bsp::stm32 {

TimerInterrupt* TimerInterrupt::instances_[TimerInterrupt::kMaxInstances] = {nullptr};

TimerInterrupt::TimerInterrupt(TIM_HandleTypeDef& handle)
    : handle_(&handle),
      config_{},
      last_error_{Status::not_ready, 0U, "Timer interrupt is not initialized"},
      initialized_(false),
      running_(false)
{
    (void)register_instance();
}

Status TimerInterrupt::init(const Config& config)
{
    if (handle_ == nullptr) {
        initialized_ = false;
        return set_error(Status::invalid_argument, "TIM handle is null");
    }
    config_ = config;
    initialized_ = true;
    running_ = false;
    if (config_.auto_start) {
        return start();
    }
    return set_error(Status::ok, "ok");
}

Status TimerInterrupt::start()
{
    if (!initialized_) {
        return set_error(Status::not_ready, "Timer interrupt is not initialized");
    }
    const HAL_StatusTypeDef status = HAL_TIM_Base_Start_IT(handle_);
    if (status != HAL_OK) {
        running_ = false;
        return set_error(Status::hal_error, "HAL_TIM_Base_Start_IT failed", handle_->ErrorCode);
    }
    running_ = true;
    return set_error(Status::ok, "ok");
}

Status TimerInterrupt::stop()
{
    if (!initialized_) {
        return set_error(Status::not_ready, "Timer interrupt is not initialized");
    }
    const HAL_StatusTypeDef status = HAL_TIM_Base_Stop_IT(handle_);
    if (status != HAL_OK) {
        return set_error(Status::hal_error, "HAL_TIM_Base_Stop_IT failed", handle_->ErrorCode);
    }
    running_ = false;
    return set_error(Status::ok, "ok");
}

Error TimerInterrupt::last_error() const
{
    return last_error_;
}

TIM_HandleTypeDef* TimerInterrupt::native_handle() const
{
    return handle_;
}

TimerInterrupt* TimerInterrupt::from_handle(TIM_HandleTypeDef* handle)
{
    if (handle == nullptr) {
        return nullptr;
    }
    for (TimerInterrupt* instance : instances_) {
        if ((instance != nullptr) && (instance->handle_ == handle)) {
            return instance;
        }
    }
    return nullptr;
}

void TimerInterrupt::handle_elapsed()
{
    if (config_.callback != nullptr) {
        config_.callback(*this, config_.context);
    }
}

Status TimerInterrupt::register_instance()
{
    if (handle_ == nullptr) {
        return set_error(Status::invalid_argument, "TIM handle is null");
    }
    for (TimerInterrupt*& instance : instances_) {
        if ((instance != nullptr) && ((instance == this) || (instance->handle_ == handle_))) {
            instance = this;
            return set_error(Status::ok, "ok");
        }
    }
    for (TimerInterrupt*& instance : instances_) {
        if (instance == nullptr) {
            instance = this;
            return set_error(Status::ok, "ok");
        }
    }
    return set_error(Status::overflow, "Timer interrupt instance registry is full");
}

Status TimerInterrupt::set_error(Status status, const char* message, std::uint32_t hal_error)
{
    last_error_ = Error{status, hal_error, message};
    return status;
}

}  // namespace bsp::stm32

extern "C" void HAL_TIM_PeriodElapsedCallback(TIM_HandleTypeDef* htim)
{
    if (bsp::TimerInterrupt* timer = bsp::TimerInterrupt::from_handle(htim)) {
        timer->handle_elapsed();
    }
}

#endif  // BSP_HAS_TIMER_INTERRUPT
