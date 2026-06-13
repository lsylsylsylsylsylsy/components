#ifndef BSP_STATUS_HPP_
#define BSP_STATUS_HPP_

#include <cstdint>

namespace bsp {

/**
 * @brief BSP 各驱动接口统一使用的返回状态。
 */
enum class Status : std::uint8_t {
    ok = 0,             /**< 操作成功。 */
    invalid_argument,   /**< 入参非法，例如空指针、长度为 0 或数值越界。 */
    not_ready,          /**< 外设或驱动尚未准备好执行当前操作。 */
    busy,               /**< HAL 返回忙状态，外设正在执行其他操作。 */
    timeout,            /**< 操作在指定超时时间内未完成。 */
    hal_error,          /**< HAL 返回错误，可进一步查看 Error::hal_error。 */
    no_message,         /**< 当前没有可读取的数据或 CAN 报文。 */
    overflow,           /**< BSP 内部对象注册表空间不足。 */
    unsupported,        /**< 当前外设或配置不支持请求的收发方式。 */
};

/**
 * @brief BSP 支持的收发方式。
 */
enum class TransferMode : std::uint8_t {
    blocking = 0,       /**< 阻塞式收发。 */
    interrupt,          /**< 中断式收发。 */
    dma,                /**< DMA 收发，当前主要用于 UART。 */
};

/**
 * @brief BSP 对象保存的最近一次错误信息。
 */
struct Error {
    Status status;           /**< BSP 层状态码。 */
    std::uint32_t hal_error; /**< HAL 层错误位，来自 HAL_*_GetError。 */
    const char* message;     /**< 静态诊断文本，便于日志打印或断点查看。 */
};

/**
 * @brief 阻塞式发送和接收接口默认使用的超时时间，单位为毫秒。
 */
constexpr std::uint32_t kDefaultTimeoutMs = 100U;

/**
 * @brief 将 BSP 状态码转换为稳定的可读字符串。
 *
 * @param status BSP 接口返回的状态码。
 * @return 指向静态字符串的指针，调用者无需也不能释放。
 */
const char* to_string(Status status);

}  // namespace bsp

#endif  // BSP_STATUS_HPP_
