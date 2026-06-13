#ifndef BSP_RTC_HPP_
#define BSP_RTC_HPP_

#include "bsp_status.hpp"

#if __has_include("rtc.h")
#define BSP_HAS_RTC 1
#include "rtc.h"

#include <cstdint>

namespace bsp::stm32 {

/**
 * @brief STM32 RTC 时钟封装。
 */
class RtcClock {
public:
    struct DateTime {
        std::uint16_t year = 2000U;   /**< 完整年份，例如 2026。*/
        std::uint8_t month = 1U;      /**< 1 到 12。*/
        std::uint8_t day = 1U;        /**< 1 到 31。*/
        std::uint8_t weekday = 1U;    /**< RTC_WEEKDAY_x，或 1 到 7。*/
        std::uint8_t hour = 0U;       /**< 0 到 23。*/
        std::uint8_t minute = 0U;     /**< 0 到 59。*/
        std::uint8_t second = 0U;     /**< 0 到 59。*/
    };

    explicit RtcClock(RTC_HandleTypeDef& handle);

    Status set_datetime(const DateTime& datetime);
    Status get_datetime(DateTime& datetime);
    Error last_error() const;
    RTC_HandleTypeDef* native_handle() const;

private:
    Status validate_datetime(const DateTime& datetime);
    Status set_error(Status status, const char* message, std::uint32_t hal_error = 0U);
    Status map_hal_status(HAL_StatusTypeDef status, const char* message);

    RTC_HandleTypeDef* handle_;
    Error last_error_;
};

}  // namespace bsp::stm32

namespace bsp {
using RtcClock = stm32::RtcClock;
}

#else
#define BSP_HAS_RTC 0
#endif

#endif  // BSP_RTC_HPP_
