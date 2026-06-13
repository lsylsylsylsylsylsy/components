#ifndef BSP_CLOCK_HPP_
#define BSP_CLOCK_HPP_

#include "bsp_status.hpp"

#if __has_include("main.h")
#define BSP_HAS_CLOCK 1
#include "main.h"

#include <cstdint>

namespace bsp::stm32 {

/**
 * @brief STM32 系统时钟/延时封装，设备层通过它获取 tick 和阻塞延时。
 */
class Clock {
public:
    std::uint32_t millis() const;
    void delay_ms(std::uint32_t delay_ms) const;
};

}  // namespace bsp::stm32

namespace bsp {
using Clock = stm32::Clock;
}

#else
#define BSP_HAS_CLOCK 0
#endif

#endif  // BSP_CLOCK_HPP_
