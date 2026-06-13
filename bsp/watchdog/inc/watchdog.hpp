#ifndef BSP_WATCHDOG_HPP_
#define BSP_WATCHDOG_HPP_

#include "bsp_status.hpp"

#if __has_include("iwdg.h") || __has_include("wwdg.h")
#define BSP_HAS_WATCHDOG 1
#if __has_include("iwdg.h")
#define BSP_HAS_IWDG 1
#include "iwdg.h"
#endif
#if __has_include("wwdg.h")
#define BSP_HAS_WWDG 1
#include "wwdg.h"
#endif

#include <cstdint>

namespace bsp::stm32 {

#if BSP_HAS_IWDG
class IndependentWatchdog {
public:
    explicit IndependentWatchdog(IWDG_HandleTypeDef& handle);
    Status start();
    Status feed();
    Error last_error() const;
    IWDG_HandleTypeDef* native_handle() const;

private:
    Status map_hal_status(HAL_StatusTypeDef status, const char* message);
    Status set_error(Status status, const char* message, std::uint32_t hal_error = 0U);

    IWDG_HandleTypeDef* handle_;
    Error last_error_;
};
#endif

#if BSP_HAS_WWDG
class WindowWatchdog {
public:
    explicit WindowWatchdog(WWDG_HandleTypeDef& handle);
    Status start();
    Status feed();
    Error last_error() const;
    WWDG_HandleTypeDef* native_handle() const;

private:
    Status map_hal_status(HAL_StatusTypeDef status, const char* message);
    Status set_error(Status status, const char* message, std::uint32_t hal_error = 0U);

    WWDG_HandleTypeDef* handle_;
    Error last_error_;
};
#endif

}  // namespace bsp::stm32

namespace bsp {
#if BSP_HAS_IWDG
using IndependentWatchdog = stm32::IndependentWatchdog;
#endif
#if BSP_HAS_WWDG
using WindowWatchdog = stm32::WindowWatchdog;
#endif
}

#else
#define BSP_HAS_WATCHDOG 0
#endif

#endif  // BSP_WATCHDOG_HPP_
