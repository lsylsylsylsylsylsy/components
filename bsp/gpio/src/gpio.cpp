#include "gpio.hpp"

#if BSP_HAS_GPIO

namespace bsp::stm32 {

GpioPin* GpioPin::interrupt_pins_[GpioPin::kMaxInterruptPins] = {nullptr};

GpioPin::GpioPin()
    : port_(nullptr),
      pin_(0U),
      interrupt_callback_(nullptr),
      interrupt_context_(nullptr)
{
}

GpioPin::GpioPin(GPIO_TypeDef* port, std::uint16_t pin)
    : port_(port),
      pin_(pin),
      interrupt_callback_(nullptr),
      interrupt_context_(nullptr)
{
}

void GpioPin::bind(GPIO_TypeDef* port, std::uint16_t pin)
{
    port_ = port;
    pin_ = pin;
}

Status GpioPin::write(bool level)
{
    if (!is_valid()) {
        return Status::invalid_argument;
    }
    HAL_GPIO_WritePin(port_, pin_, level ? GPIO_PIN_SET : GPIO_PIN_RESET);
    return Status::ok;
}

Status GpioPin::set()
{
    return write(true);
}

Status GpioPin::reset()
{
    return write(false);
}

Status GpioPin::toggle()
{
    if (!is_valid()) {
        return Status::invalid_argument;
    }
    HAL_GPIO_TogglePin(port_, pin_);
    return Status::ok;
}

Status GpioPin::attach_interrupt(InterruptCallback callback, void* context)
{
    if (!is_valid() || (callback == nullptr)) {
        return Status::invalid_argument;
    }

    interrupt_callback_ = callback;
    interrupt_context_ = context;

    for (GpioPin*& instance : interrupt_pins_) {
        if ((instance != nullptr) && (instance->pin_ == pin_)) {
            instance = this;
            return Status::ok;
        }
    }
    for (GpioPin*& instance : interrupt_pins_) {
        if (instance == nullptr) {
            instance = this;
            return Status::ok;
        }
    }
    interrupt_callback_ = nullptr;
    interrupt_context_ = nullptr;
    return Status::overflow;
}

Status GpioPin::detach_interrupt()
{
    for (GpioPin*& instance : interrupt_pins_) {
        if (instance == this) {
            instance = nullptr;
        }
    }
    interrupt_callback_ = nullptr;
    interrupt_context_ = nullptr;
    return Status::ok;
}

bool GpioPin::read() const
{
    if (!is_valid()) {
        return false;
    }
    return HAL_GPIO_ReadPin(port_, pin_) == GPIO_PIN_SET;
}

bool GpioPin::is_valid() const
{
    return (port_ != nullptr) && (pin_ != 0U);
}

GPIO_TypeDef* GpioPin::native_port() const
{
    return port_;
}

std::uint16_t GpioPin::native_pin() const
{
    return pin_;
}

void GpioPin::dispatch_exti(std::uint16_t pin)
{
    for (GpioPin* instance : interrupt_pins_) {
        if ((instance != nullptr) &&
            (instance->pin_ == pin) &&
            (instance->interrupt_callback_ != nullptr)) {
            instance->interrupt_callback_(*instance, instance->interrupt_context_);
            return;
        }
    }
}

}  // namespace bsp::stm32

extern "C" void HAL_GPIO_EXTI_Callback(std::uint16_t GPIO_Pin)
{
    bsp::GpioPin::dispatch_exti(GPIO_Pin);
}

#endif  // BSP_HAS_GPIO
