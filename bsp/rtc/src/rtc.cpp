#include "rtc.hpp"

#if BSP_HAS_RTC

namespace bsp::stm32 {

RtcClock::RtcClock(RTC_HandleTypeDef& handle)
    : handle_(&handle),
      last_error_{Status::ok, 0U, "ok"}
{
}

Status RtcClock::set_datetime(const DateTime& datetime)
{
    Status status = validate_datetime(datetime);
    if (status != Status::ok) {
        return status;
    }

    RTC_TimeTypeDef time{};
    RTC_DateTypeDef date{};
    time.Hours = datetime.hour;
    time.Minutes = datetime.minute;
    time.Seconds = datetime.second;
    date.Year = static_cast<std::uint8_t>(datetime.year >= 2000U ? (datetime.year - 2000U) : datetime.year);
    date.Month = datetime.month;
    date.Date = datetime.day;
    date.WeekDay = datetime.weekday;

    status = map_hal_status(HAL_RTC_SetTime(handle_, &time, RTC_FORMAT_BIN), "HAL_RTC_SetTime failed");
    if (status != Status::ok) {
        return status;
    }
    return map_hal_status(HAL_RTC_SetDate(handle_, &date, RTC_FORMAT_BIN), "HAL_RTC_SetDate failed");
}

Status RtcClock::get_datetime(DateTime& datetime)
{
    if (handle_ == nullptr) {
        return set_error(Status::invalid_argument, "RTC handle is null");
    }

    RTC_TimeTypeDef time{};
    RTC_DateTypeDef date{};
    Status status = map_hal_status(HAL_RTC_GetTime(handle_, &time, RTC_FORMAT_BIN), "HAL_RTC_GetTime failed");
    if (status != Status::ok) {
        return status;
    }
    status = map_hal_status(HAL_RTC_GetDate(handle_, &date, RTC_FORMAT_BIN), "HAL_RTC_GetDate failed");
    if (status != Status::ok) {
        return status;
    }

    datetime.year = static_cast<std::uint16_t>(2000U + date.Year);
    datetime.month = date.Month;
    datetime.day = date.Date;
    datetime.weekday = date.WeekDay;
    datetime.hour = time.Hours;
    datetime.minute = time.Minutes;
    datetime.second = time.Seconds;
    return set_error(Status::ok, "ok");
}

Error RtcClock::last_error() const
{
    return last_error_;
}

RTC_HandleTypeDef* RtcClock::native_handle() const
{
    return handle_;
}

Status RtcClock::validate_datetime(const DateTime& datetime)
{
    if ((handle_ == nullptr) ||
        (datetime.month < 1U) || (datetime.month > 12U) ||
        (datetime.day < 1U) || (datetime.day > 31U) ||
        (datetime.hour > 23U) ||
        (datetime.minute > 59U) ||
        (datetime.second > 59U)) {
        return set_error(Status::invalid_argument, "RTC datetime is invalid");
    }
    return set_error(Status::ok, "ok");
}

Status RtcClock::set_error(Status status, const char* message, std::uint32_t hal_error)
{
    last_error_ = Error{status, hal_error, message};
    return status;
}

Status RtcClock::map_hal_status(HAL_StatusTypeDef status, const char* message)
{
    switch (status) {
    case HAL_OK:
        return set_error(Status::ok, "ok");
    case HAL_BUSY:
        return set_error(Status::busy, message);
    case HAL_TIMEOUT:
        return set_error(Status::timeout, message);
    case HAL_ERROR:
    default:
        return set_error(Status::hal_error, message);
    }
}

}  // namespace bsp::stm32

#endif  // BSP_HAS_RTC
