#include "bsp_status.hpp"

namespace bsp {

/**
 * @brief 返回 BSP 状态码对应的可读字符串。
 */
const char* to_string(Status status)
{
    switch (status) {
    case Status::ok:
        return "ok";
    case Status::invalid_argument:
        return "invalid argument";
    case Status::not_ready:
        return "not ready";
    case Status::busy:
        return "busy";
    case Status::timeout:
        return "timeout";
    case Status::hal_error:
        return "hal error";
    case Status::no_message:
        return "no message";
    case Status::overflow:
        return "overflow";
    case Status::unsupported:
        return "unsupported";
    default:
        return "unknown";
    }
}

}  // namespace bsp
