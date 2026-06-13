#include "clock.hpp"

#if BSP_HAS_CLOCK

namespace bsp::stm32 {

std::uint32_t Clock::millis() const
{
    return HAL_GetTick();
}

void Clock::delay_ms(std::uint32_t delay_ms) const
{
    HAL_Delay(delay_ms);
}

}  // namespace bsp::stm32

#endif  // BSP_HAS_CLOCK
