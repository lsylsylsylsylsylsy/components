#include "uart.hpp"

#if BSP_HAS_UART

#include <limits>

namespace bsp::stm32 {

UartPort* UartPort::instances_[UartPort::kMaxInstances] = {nullptr};

/**
 * @brief 构造 UART 封装对象，并注册到 HAL 回调分发表。
 */
UartPort::UartPort(UART_HandleTypeDef& handle)
    : handle_(&handle),
      config_{},
      tx_capacity_(0U),
      rx_capacity_(0U),
      last_error_{Status::ok, 0U, "ok"}
{
    register_instance();
}

/**
 * @brief 初始化 UART 对象内部保存的缓冲区、收发方式和回调。
 */
Status UartPort::init(const Config& config)
{
    const Status status = validate_config(config);
    if (status != Status::ok) {
        return status;
    }

    config_ = config;
    tx_capacity_ = config.tx_length;
    rx_capacity_ = config.rx_length;
    return set_error(Status::ok, "ok");
}

/**
 * @brief 使用对象内部发送缓冲区执行 UART 发送。
 */
Status UartPort::transmit()
{
    Status status = validate_buffer(config_.tx_buffer, config_.tx_length);
    if (status != Status::ok) {
        return status;
    }

    switch (config_.tx_mode) {
    case TransferMode::blocking:
        return map_hal_status(HAL_UART_Transmit(handle_,
                                                config_.tx_buffer,
                                                static_cast<std::uint16_t>(config_.tx_length),
                                                config_.timeout_ms),
                              "HAL_UART_Transmit failed");
    case TransferMode::dma:
        return map_hal_status(HAL_UART_Transmit_DMA(handle_,
                                                    config_.tx_buffer,
                                                    static_cast<std::uint16_t>(config_.tx_length)),
                              "HAL_UART_Transmit_DMA failed");
    case TransferMode::interrupt:
    default:
        return set_error(Status::unsupported, "UART interrupt transmit is not enabled in this BSP");
    }
}

/**
 * @brief 使用对象内部接收缓冲区执行 UART 接收。
 */
Status UartPort::receive()
{
    Status status = validate_buffer(config_.rx_buffer, config_.rx_length);
    if (status != Status::ok) {
        return status;
    }

    switch (config_.rx_mode) {
    case TransferMode::blocking:
        return map_hal_status(HAL_UART_Receive(handle_,
                                               config_.rx_buffer,
                                               static_cast<std::uint16_t>(config_.rx_length),
                                               config_.timeout_ms),
                              "HAL_UART_Receive failed");
    case TransferMode::dma:
        return map_hal_status(HAL_UART_Receive_DMA(handle_,
                                                   config_.rx_buffer,
                                                   static_cast<std::uint16_t>(config_.rx_length)),
                              "HAL_UART_Receive_DMA failed");
    case TransferMode::interrupt:
    default:
        return set_error(Status::unsupported, "UART interrupt receive is not enabled in this BSP");
    }
}

/**
 * @brief 获取内部接收缓冲区。
 */
std::uint8_t* UartPort::get_rx_data()
{
    return config_.rx_buffer;
}

/**
 * @brief 获取内部接收缓冲区只读指针。
 */
const std::uint8_t* UartPort::get_rx_data() const
{
    return config_.rx_buffer;
}

/**
 * @brief 获取内部接收缓冲区，兼容 getrxdata 命名。
 */
std::uint8_t* UartPort::getrxdata()
{
    return get_rx_data();
}

/**
 * @brief 获取内部接收缓冲区只读指针，兼容 getrxdata 命名。
 */
const std::uint8_t* UartPort::getrxdata() const
{
    return get_rx_data();
}

/**
 * @brief 获取内部发送缓冲区。
 */
std::uint8_t* UartPort::get_tx_data()
{
    return config_.tx_buffer;
}

/**
 * @brief 获取内部发送缓冲区只读指针。
 */
const std::uint8_t* UartPort::get_tx_data() const
{
    return config_.tx_buffer;
}

/**
 * @brief 获取内部发送缓冲区，兼容 gettxdata 命名。
 */
std::uint8_t* UartPort::gettxdata()
{
    return get_tx_data();
}

/**
 * @brief 获取内部发送缓冲区只读指针，兼容 gettxdata 命名。
 */
const std::uint8_t* UartPort::gettxdata() const
{
    return get_tx_data();
}

/**
 * @brief 返回当前接收长度。
 */
std::size_t UartPort::rx_length() const
{
    return config_.rx_length;
}

/**
 * @brief 返回当前发送长度。
 */
std::size_t UartPort::tx_length() const
{
    return config_.tx_length;
}

/**
 * @brief 修改当前发送长度。
 */
Status UartPort::set_tx_length(std::size_t length)
{
    if ((length == 0U) || (length > tx_capacity_) || (!length_fits_hal(length))) {
        return set_error(Status::invalid_argument, "UART TX length is invalid");
    }
    config_.tx_length = length;
    return set_error(Status::ok, "ok");
}

/**
 * @brief 修改当前接收长度。
 */
Status UartPort::set_rx_length(std::size_t length)
{
    if ((length == 0U) || (length > rx_capacity_) || (!length_fits_hal(length))) {
        return set_error(Status::invalid_argument, "UART RX length is invalid");
    }
    config_.rx_length = length;
    return set_error(Status::ok, "ok");
}

/**
 * @brief 返回当前 UART 对象最近一次错误快照。
 */
Error UartPort::last_error() const
{
    return last_error_;
}

/**
 * @brief 返回底层 HAL UART 句柄。
 */
UART_HandleTypeDef* UartPort::native_handle() const
{
    return handle_;
}

/**
 * @brief 查找拥有指定 HAL UART 句柄的 BSP UART 对象。
 */
UartPort* UartPort::from_handle(UART_HandleTypeDef* handle)
{
    if (handle == nullptr) {
        return nullptr;
    }
    for (UartPort* instance : instances_) {
        if ((instance != nullptr) && (instance->handle_ == handle)) {
            return instance;
        }
    }
    return nullptr;
}

/**
 * @brief 将 HAL UART 发送完成事件分发给用户代码。
 */
void UartPort::handle_tx_complete()
{
    set_error(Status::ok, "ok");
    if (config_.tx_callback != nullptr) {
        config_.tx_callback(*this, config_.tx_context);
    }
}

/**
 * @brief 将 HAL UART 接收完成事件分发给用户代码。
 */
void UartPort::handle_rx_complete()
{
    set_error(Status::ok, "ok");
    if (config_.rx_callback != nullptr) {
        config_.rx_callback(*this, config_.rx_context);
    }
}

/**
 * @brief 捕获当前 UART HAL 错误并通知用户代码。
 */
void UartPort::handle_error()
{
    set_error(Status::hal_error, "UART HAL error", HAL_UART_GetError(handle_));
    if (config_.error_callback != nullptr) {
        config_.error_callback(*this, last_error_, config_.error_context);
    }
}

/**
 * @brief 将当前对象注册到静态 HAL 句柄查找表。
 */
Status UartPort::register_instance()
{
    if (handle_ == nullptr) {
        return set_error(Status::invalid_argument, "UART handle is null");
    }
    for (UartPort* instance : instances_) {
        if ((instance != nullptr) && (instance->handle_ == handle_)) {
            return set_error(Status::ok, "ok");
        }
    }
    for (UartPort*& instance : instances_) {
        if (instance == nullptr) {
            instance = this;
            return set_error(Status::ok, "ok");
        }
    }
    return set_error(Status::overflow, "UART instance registry is full");
}

/**
 * @brief 检查 UART 初始化配置。
 */
Status UartPort::validate_config(const Config& config)
{
    Status status = validate_buffer(config.tx_buffer, config.tx_length);
    if (status != Status::ok) {
        return status;
    }

    status = validate_buffer(config.rx_buffer, config.rx_length);
    if (status != Status::ok) {
        return status;
    }

    if (config.tx_mode == TransferMode::interrupt || config.rx_mode == TransferMode::interrupt) {
        return set_error(Status::unsupported, "UART interrupt mode is not enabled in this BSP");
    }

    return set_error(Status::ok, "ok");
}

/**
 * @brief 调用 HAL 前检查缓冲区指针和传输长度。
 */
Status UartPort::validate_buffer(const void* buffer, std::size_t length)
{
    if (handle_ == nullptr) {
        return set_error(Status::invalid_argument, "UART handle is null");
    }
    if (buffer == nullptr) {
        return set_error(Status::invalid_argument, "UART buffer is null");
    }
    if (length == 0U) {
        return set_error(Status::invalid_argument, "UART length is zero");
    }
    if (!length_fits_hal(length)) {
        return set_error(Status::invalid_argument, "UART length exceeds uint16_t");
    }
    return set_error(Status::ok, "ok");
}

/**
 * @brief 检查传输字节数是否能放入 STM32 HAL 的 uint16_t Size 参数。
 */
bool UartPort::length_fits_hal(std::size_t length) const
{
    return length <= static_cast<std::size_t>(std::numeric_limits<std::uint16_t>::max());
}

/**
 * @brief 保存对象最近一次错误信息，并返回相同状态码。
 */
Status UartPort::set_error(Status status, const char* message, std::uint32_t hal_error)
{
    last_error_ = Error{status, hal_error, message};
    return status;
}

/**
 * @brief 将 HAL 状态码转换为 BSP 状态码。
 */
Status UartPort::map_hal_status(HAL_StatusTypeDef status, const char* message)
{
    switch (status) {
    case HAL_OK:
        return set_error(Status::ok, "ok");
    case HAL_BUSY:
        return set_error(Status::busy, message, HAL_UART_GetError(handle_));
    case HAL_TIMEOUT:
        return set_error(Status::timeout, message, HAL_UART_GetError(handle_));
    case HAL_ERROR:
    default:
        return set_error(Status::hal_error, message, HAL_UART_GetError(handle_));
    }
}

}  // namespace bsp::stm32

/**
 * @brief UART 发送完成事件的 HAL 回调桥接函数，DMA 发送完成也会走到这里。
 */
extern "C" void HAL_UART_TxCpltCallback(UART_HandleTypeDef* huart)
{
    if (bsp::UartPort* port = bsp::UartPort::from_handle(huart)) {
        port->handle_tx_complete();
    }
}

/**
 * @brief UART 接收完成事件的 HAL 回调桥接函数，DMA 接收完成也会走到这里。
 */
extern "C" void HAL_UART_RxCpltCallback(UART_HandleTypeDef* huart)
{
    if (bsp::UartPort* port = bsp::UartPort::from_handle(huart)) {
        port->handle_rx_complete();
    }
}

/**
 * @brief UART 错误事件的 HAL 回调桥接函数。
 */
extern "C" void HAL_UART_ErrorCallback(UART_HandleTypeDef* huart)
{
    if (bsp::UartPort* port = bsp::UartPort::from_handle(huart)) {
        port->handle_error();
    }
}

#endif  // BSP_HAS_UART
