#ifndef BSP_UART_HPP_
#define BSP_UART_HPP_

#include "bsp_status.hpp"

#if __has_include("usart.h")
#define BSP_HAS_UART 1
#include "usart.h"

#include <cstddef>
#include <cstdint>

namespace bsp::stm32 {

/**
 * @brief 对一个 STM32 HAL UART 句柄进行面向对象封装。
 */
class UartPort {
public:
    /**
     * @brief UART 传输完成后调用的用户回调类型，阻塞模式不会自动触发该回调。
     *
     * @param port 完成传输的 UART 对象。
     * @param context 用户在配置结构中传入的上下文指针。
     */
    using TransferCallback = void (*)(UartPort& port, void* context);

    /**
     * @brief UART 错误事件触发后调用的用户回调类型。
     *
     * @param port 发生错误的 UART 对象。
     * @param error 对象保存的最近一次错误信息。
     * @param context 用户在配置结构中传入的上下文指针。
     */
    using ErrorCallback = void (*)(UartPort& port, const Error& error, void* context);

    /**
     * @brief UART 对象初始化配置，通常在系统启动时设置一次即可。
     */
    struct Config {
        std::uint8_t* tx_buffer = nullptr;       /**< 对象持有的发送缓冲区。 */
        std::size_t tx_length = 0U;              /**< transmit() 默认发送的字节数。 */
        std::uint8_t* rx_buffer = nullptr;       /**< 对象持有的接收缓冲区。 */
        std::size_t rx_length = 0U;              /**< receive() 默认接收的字节数。 */
        TransferMode tx_mode = TransferMode::blocking; /**< 发送方式：blocking 或 dma。 */
        TransferMode rx_mode = TransferMode::blocking; /**< 接收方式：blocking 或 dma。 */
        std::uint32_t timeout_ms = kDefaultTimeoutMs;  /**< 阻塞收发使用的超时时间。 */
        TransferCallback tx_callback = nullptr;  /**< DMA 发送完成回调。 */
        void* tx_context = nullptr;              /**< 发送完成回调上下文。 */
        TransferCallback rx_callback = nullptr;  /**< DMA 接收完成回调。 */
        void* rx_context = nullptr;              /**< 接收完成回调上下文。 */
        ErrorCallback error_callback = nullptr;  /**< UART 错误回调。 */
        void* error_context = nullptr;           /**< 错误回调上下文。 */
    };

    /**
     * @brief 将 BSP UART 对象绑定到 CubeMX 生成的 UART 句柄。
     *
     * @param handle huart1、huart6 或其他已经初始化的 UART 句柄。
     */
    explicit UartPort(UART_HandleTypeDef& handle);

    /**
     * @brief 使用初始化配置绑定收发缓冲区、收发方式和回调信息。
     *
     * @param config 初始化配置，内部会保存配置内容。
     * @return 配置合法返回 Status::ok，否则返回具体错误状态。
     */
    Status init(const Config& config);

    /**
     * @brief 使用对象内部保存的发送缓冲区和发送方式进行发送。
     *
     * @return 成功返回 Status::ok，否则返回参数、忙、超时、不支持或 HAL 错误。
     */
    Status transmit();

    /**
     * @brief 使用对象内部保存的接收缓冲区和接收方式进行接收。
     *
     * @return 成功返回 Status::ok，否则返回参数、忙、超时、不支持或 HAL 错误。
     */
    Status receive();

    /**
     * @brief 获取对象内部接收缓冲区指针，业务层可读取最近一次接收结果。
     *
     * @return 接收缓冲区指针，未初始化时可能为 nullptr。
     */
    std::uint8_t* get_rx_data();

    /**
     * @brief 获取对象内部接收缓冲区只读指针。
     *
     * @return 接收缓冲区只读指针，未初始化时可能为 nullptr。
     */
    const std::uint8_t* get_rx_data() const;

    /**
     * @brief 兼容用户命名习惯的接收缓冲区获取函数。
     *
     * @return 接收缓冲区指针，未初始化时可能为 nullptr。
     */
    std::uint8_t* getrxdata();

    /**
     * @brief 兼容用户命名习惯的接收缓冲区只读获取函数。
     *
     * @return 接收缓冲区只读指针，未初始化时可能为 nullptr。
     */
    const std::uint8_t* getrxdata() const;

    /**
     * @brief 获取对象内部发送缓冲区指针，业务层可在 transmit() 前写入待发内容。
     *
     * @return 发送缓冲区指针，未初始化时可能为 nullptr。
     */
    std::uint8_t* get_tx_data();

    /**
     * @brief 获取对象内部发送缓冲区只读指针。
     *
     * @return 发送缓冲区只读指针，未初始化时可能为 nullptr。
     */
    const std::uint8_t* get_tx_data() const;

    /**
     * @brief 兼容用户命名习惯的发送缓冲区获取函数。
     *
     * @return 发送缓冲区指针，未初始化时可能为 nullptr。
     */
    std::uint8_t* gettxdata();

    /**
     * @brief 兼容用户命名习惯的发送缓冲区只读获取函数。
     *
     * @return 发送缓冲区只读指针，未初始化时可能为 nullptr。
     */
    const std::uint8_t* gettxdata() const;

    /**
     * @brief 获取当前配置的接收长度。
     *
     * @return receive() 默认接收的字节数。
     */
    std::size_t rx_length() const;

    /**
     * @brief 获取当前配置的发送长度。
     *
     * @return transmit() 默认发送的字节数。
     */
    std::size_t tx_length() const;

    /**
     * @brief 修改后续 transmit() 使用的发送长度。
     *
     * @param length 新发送长度，不能超过初始化配置中的缓冲区长度。
     * @return 成功返回 Status::ok，否则返回 Status::invalid_argument。
     */
    Status set_tx_length(std::size_t length);

    /**
     * @brief 修改后续 receive() 使用的接收长度。
     *
     * @param length 新接收长度，不能超过初始化配置中的缓冲区长度。
     * @return 成功返回 Status::ok，否则返回 Status::invalid_argument。
     */
    Status set_rx_length(std::size_t length);

    /**
     * @brief 获取该对象最近一次保存的错误信息。
     *
     * @return 包含 BSP 状态、HAL 错误位和诊断文本的错误快照。
     */
    Error last_error() const;

    /**
     * @brief 获取底层 HAL UART 句柄，供高级集成场景使用。
     *
     * @return 当前对象封装的 HAL UART 句柄指针。
     */
    UART_HandleTypeDef* native_handle() const;

    /**
     * @brief 根据 HAL UART 句柄查找对应的 BSP UART 对象。
     *
     * @param handle HAL 回调传入的 UART 句柄。
     * @return 找到则返回匹配的 UartPort 对象，否则返回 nullptr。
     */
    static UartPort* from_handle(UART_HandleTypeDef* handle);

    /**
     * @brief 将 HAL UART 发送完成事件分发给用户回调。
     */
    void handle_tx_complete();

    /**
     * @brief 将 HAL UART 接收完成事件分发给用户回调。
     */
    void handle_rx_complete();

    /**
     * @brief 捕获当前 HAL UART 错误并通知用户错误回调。
     */
    void handle_error();

private:
    static constexpr std::size_t kMaxInstances = 6U;

    /**
     * @brief 将当前对象加入静态句柄到对象的注册表。
     *
     * @return 注册成功或已存在返回 Status::ok；注册表满返回 Status::overflow。
     */
    Status register_instance();

    /**
     * @brief 检查初始化配置中的缓冲区、长度和收发方式是否合法。
     *
     * @param config 待检查的初始化配置。
     * @return 合法返回 Status::ok，否则返回具体错误状态。
     */
    Status validate_config(const Config& config);

    /**
     * @brief 检查缓冲区指针和传输长度。
     *
     * @param buffer 要检查的缓冲区指针。
     * @param length 要检查的字节数。
     * @return 合法返回 Status::ok，否则返回 Status::invalid_argument。
     */
    Status validate_buffer(const void* buffer, std::size_t length);

    /**
     * @brief 检查传输长度是否能放入 STM32 HAL 的 uint16_t Size 参数。
     *
     * @param length 请求传输的字节数。
     * @return 能放入 HAL API 的 Size 参数则返回 true。
     */
    bool length_fits_hal(std::size_t length) const;

    /**
     * @brief 保存最近一次错误信息，并返回同一个状态码。
     *
     * @param status 要保存的 BSP 状态。
     * @param message 静态诊断文本。
     * @param hal_error 可选 HAL 错误位。
     * @return 输入的 status。
     */
    Status set_error(Status status, const char* message, std::uint32_t hal_error = 0U);

    /**
     * @brief 将 HAL_StatusTypeDef 转换为 BSP 状态，并保存 HAL 错误位。
     *
     * @param status HAL_UART_* 函数返回的状态。
     * @param message 非成功状态使用的诊断文本。
     * @return 映射后的 BSP 状态。
     */
    Status map_hal_status(HAL_StatusTypeDef status, const char* message);

    UART_HandleTypeDef* handle_;
    Config config_;
    std::size_t tx_capacity_;
    std::size_t rx_capacity_;
    Error last_error_;

    static UartPort* instances_[kMaxInstances];
};

}  // namespace bsp::stm32

namespace bsp {
using UartPort = stm32::UartPort;
}

#else
#define BSP_HAS_UART 0
#endif

#endif  // BSP_UART_HPP_
