#include "watchdog.hpp"

#if BSP_HAS_WATCHDOG

namespace bsp::stm32 {

#if BSP_HAS_IWDG
IndependentWatchdog::IndependentWatchdog(IWDG_HandleTypeDef& handle)
    : handle_(&handle),
      last_error_{Status::ok, 0U, "ok"}
{
}

Status IndependentWatchdog::start()
{
    return map_hal_status(HAL_IWDG_Init(handle_), "HAL_IWDG_Init failed");
}

Status IndependentWatchdog::feed()
{
    return map_hal_status(HAL_IWDG_Refresh(handle_), "HAL_IWDG_Refresh failed");
}

Error IndependentWatchdog::last_error() const
{
    return last_error_;
}

IWDG_HandleTypeDef* IndependentWatchdog::native_handle() const
{
    return handle_;
}

Status IndependentWatchdog::map_hal_status(HAL_StatusTypeDef status, const char* message)
{
    switch (status) {
    case HAL_OK: return set_error(Status::ok, "ok");
    case HAL_BUSY: return set_error(Status::busy, message);
    case HAL_TIMEOUT: return set_error(Status::timeout, message);
    case HAL_ERROR:
    default: return set_error(Status::hal_error, message);
    }
}

Status IndependentWatchdog::set_error(Status status, const char* message, std::uint32_t hal_error)
{
    last_error_ = Error{status, hal_error, message};
    return status;
}
#endif

#if BSP_HAS_WWDG
WindowWatchdog::WindowWatchdog(WWDG_HandleTypeDef& handle)
    : handle_(&handle),
      last_error_{Status::ok, 0U, "ok"}
{
}

Status WindowWatchdog::start()
{
    return map_hal_status(HAL_WWDG_Init(handle_), "HAL_WWDG_Init failed");
}

Status WindowWatchdog::feed()
{
    return map_hal_status(HAL_WWDG_Refresh(handle_), "HAL_WWDG_Refresh failed");
}

Error WindowWatchdog::last_error() const
{
    return last_error_;
}

WWDG_HandleTypeDef* WindowWatchdog::native_handle() const
{
    return handle_;
}

Status WindowWatchdog::map_hal_status(HAL_StatusTypeDef status, const char* message)
{
    switch (status) {
    case HAL_OK: return set_error(Status::ok, "ok");
    case HAL_BUSY: return set_error(Status::busy, message);
    case HAL_TIMEOUT: return set_error(Status::timeout, message);
    case HAL_ERROR:
    default: return set_error(Status::hal_error, message);
    }
}

Status WindowWatchdog::set_error(Status status, const char* message, std::uint32_t hal_error)
{
    last_error_ = Error{status, hal_error, message};
    return status;
}
#endif

}  // namespace bsp::stm32

#endif  // BSP_HAS_WATCHDOG
