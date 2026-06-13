#ifndef BSP_GPIO_HPP_
#define BSP_GPIO_HPP_

#include "bsp_status.hpp"

#if __has_include("gpio.h") || __has_include("main.h")
#define BSP_HAS_GPIO 1
#if __has_include("gpio.h")
#include "gpio.h"
#else
#include "main.h"
#endif

#include <cstddef>
#include <cstdint>

namespace bsp::stm32 {

/**
 * @brief STM32 GPIO 引脚封装，设备层通过它读写基础 IO。
 */
class GpioPin {
public:
    using InterruptCallback = void (*)(GpioPin& pin, void* context);

    GpioPin();
    GpioPin(GPIO_TypeDef* port, std::uint16_t pin);

    void bind(GPIO_TypeDef* port, std::uint16_t pin);
    Status write(bool level);
    Status set();
    Status reset();
    Status toggle();
    Status attach_interrupt(InterruptCallback callback, void* context = nullptr);
    Status detach_interrupt();
    bool read() const;
    bool is_valid() const;

    GPIO_TypeDef* native_port() const;
    std::uint16_t native_pin() const;

    static void dispatch_exti(std::uint16_t pin);

private:
    static constexpr std::size_t kMaxInterruptPins = 16U;

    GPIO_TypeDef* port_;
    std::uint16_t pin_;
    InterruptCallback interrupt_callback_;
    void* interrupt_context_;

    static GpioPin* interrupt_pins_[kMaxInterruptPins];
};

}  // namespace bsp::stm32

namespace bsp {
using GpioPin = stm32::GpioPin;
}

#else
#define BSP_HAS_GPIO 0
#endif

#endif  // BSP_GPIO_HPP_
