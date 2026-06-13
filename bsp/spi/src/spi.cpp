#include "spi.hpp"

#if BSP_HAS_SPI

#include <limits>

namespace bsp::stm32 {

SpiBus* SpiBus::instances_[SpiBus::kMaxInstances] = {nullptr};

/**
 * @brief 构造 SPI 封装对象，并注册到 HAL 回调分发表。
 */
SpiBus::SpiBus(SPI_HandleTypeDef& handle)
    : handle_(&handle),
      config_{},
      last_error_{Status::ok, 0U, "ok"}
{
    register_instance();
}

/**
 * @brief 初始化 SPI 对象内部保存的缓冲区、收发方式和回调。
 */
Status SpiBus::init(const Config& config)
{
    const Status status = validate_config(config);
    if (status != Status::ok) {
        return status;
    }
    config_ = config;
    return set_error(Status::ok, "ok");
}

/**
 * @brief 使用对象内部发送缓冲区执行 SPI 发送。
 */
Status SpiBus::transmit()
{
    Status status = validate_buffer(config_.tx_buffer, config_.tx_length);
    if (status != Status::ok) {
        return status;
    }

    switch (config_.tx_mode) {
    case TransferMode::blocking:
        return map_hal_status(HAL_SPI_Transmit(handle_,
                                               config_.tx_buffer,
                                               static_cast<std::uint16_t>(config_.tx_length),
                                               config_.timeout_ms),
                              "HAL_SPI_Transmit failed");
    case TransferMode::interrupt:
        return map_hal_status(HAL_SPI_Transmit_IT(handle_,
                                                  config_.tx_buffer,
                                                  static_cast<std::uint16_t>(config_.tx_length)),
                              "HAL_SPI_Transmit_IT failed");
    case TransferMode::dma:
    default:
        return set_error(Status::unsupported, "SPI DMA mode is not enabled in this BSP");
    }
}

/**
 * @brief 使用调用者传入的缓冲区执行一次阻塞 SPI 发送。
 */
Status SpiBus::transmit(const std::uint8_t* data,
                        std::size_t length,
                        std::uint32_t timeout_ms)
{
    Status status = validate_buffer(data, length);
    if (status != Status::ok) {
        return status;
    }

    return map_hal_status(HAL_SPI_Transmit(handle_,
                                           const_cast<std::uint8_t*>(data),
                                           static_cast<std::uint16_t>(length),
                                           timeout_ms),
                          "HAL_SPI_Transmit failed");
}

/**
 * @brief 使用对象内部接收缓冲区执行 SPI 接收。
 */
Status SpiBus::receive()
{
    Status status = validate_buffer(config_.rx_buffer, config_.rx_length);
    if (status != Status::ok) {
        return status;
    }

    switch (config_.rx_mode) {
    case TransferMode::blocking:
        return map_hal_status(HAL_SPI_Receive(handle_,
                                              config_.rx_buffer,
                                              static_cast<std::uint16_t>(config_.rx_length),
                                              config_.timeout_ms),
                              "HAL_SPI_Receive failed");
    case TransferMode::interrupt:
        return map_hal_status(HAL_SPI_Receive_IT(handle_,
                                                 config_.rx_buffer,
                                                 static_cast<std::uint16_t>(config_.rx_length)),
                              "HAL_SPI_Receive_IT failed");
    case TransferMode::dma:
    default:
        return set_error(Status::unsupported, "SPI DMA mode is not enabled in this BSP");
    }
}

/**
 * @brief 使用调用者传入的缓冲区执行一次阻塞 SPI 接收。
 */
Status SpiBus::receive(std::uint8_t* data,
                       std::size_t length,
                       std::uint32_t timeout_ms)
{
    Status status = validate_buffer(data, length);
    if (status != Status::ok) {
        return status;
    }

    return map_hal_status(HAL_SPI_Receive(handle_,
                                          data,
                                          static_cast<std::uint16_t>(length),
                                          timeout_ms),
                          "HAL_SPI_Receive failed");
}

/**
 * @brief 使用对象内部发送和接收缓冲区执行 SPI 全双工收发。
 */
Status SpiBus::transmit_receive()
{
    Status status = validate_buffer(config_.tx_buffer, config_.tx_rx_length);
    if (status != Status::ok) {
        return status;
    }
    status = validate_buffer(config_.rx_buffer, config_.tx_rx_length);
    if (status != Status::ok) {
        return status;
    }

    switch (config_.tx_rx_mode) {
    case TransferMode::blocking:
        return map_hal_status(HAL_SPI_TransmitReceive(handle_,
                                                      config_.tx_buffer,
                                                      config_.rx_buffer,
                                                      static_cast<std::uint16_t>(config_.tx_rx_length),
                                                      config_.timeout_ms),
                              "HAL_SPI_TransmitReceive failed");
    case TransferMode::interrupt:
        return map_hal_status(HAL_SPI_TransmitReceive_IT(handle_,
                                                         config_.tx_buffer,
                                                         config_.rx_buffer,
                                                         static_cast<std::uint16_t>(config_.tx_rx_length)),
                              "HAL_SPI_TransmitReceive_IT failed");
    case TransferMode::dma:
    default:
        return set_error(Status::unsupported, "SPI DMA mode is not enabled in this BSP");
    }
}

/**
 * @brief 使用调用者传入的缓冲区执行一次阻塞 SPI 全双工收发。
 */
Status SpiBus::transmit_receive(const std::uint8_t* tx_data,
                                std::uint8_t* rx_data,
                                std::size_t length,
                                std::uint32_t timeout_ms)
{
    Status status = validate_buffer(tx_data, length);
    if (status != Status::ok) {
        return status;
    }
    status = validate_buffer(rx_data, length);
    if (status != Status::ok) {
        return status;
    }

    return map_hal_status(HAL_SPI_TransmitReceive(handle_,
                                                  const_cast<std::uint8_t*>(tx_data),
                                                  rx_data,
                                                  static_cast<std::uint16_t>(length),
                                                  timeout_ms),
                          "HAL_SPI_TransmitReceive failed");
}

/**
 * @brief 获取内部接收缓冲区。
 */
std::uint8_t* SpiBus::get_rx_data()
{
    return config_.rx_buffer;
}

/**
 * @brief 获取内部接收缓冲区只读指针。
 */
const std::uint8_t* SpiBus::get_rx_data() const
{
    return config_.rx_buffer;
}

/**
 * @brief 获取内部接收缓冲区，兼容 getrxdata 命名。
 */
std::uint8_t* SpiBus::getrxdata()
{
    return get_rx_data();
}

/**
 * @brief 获取内部接收缓冲区只读指针，兼容 getrxdata 命名。
 */
const std::uint8_t* SpiBus::getrxdata() const
{
    return get_rx_data();
}

/**
 * @brief 获取内部发送缓冲区。
 */
std::uint8_t* SpiBus::get_tx_data()
{
    return config_.tx_buffer;
}

/**
 * @brief 获取内部发送缓冲区只读指针。
 */
const std::uint8_t* SpiBus::get_tx_data() const
{
    return config_.tx_buffer;
}

/**
 * @brief 获取内部发送缓冲区，兼容 gettxdata 命名。
 */
std::uint8_t* SpiBus::gettxdata()
{
    return get_tx_data();
}

/**
 * @brief 获取内部发送缓冲区只读指针，兼容 gettxdata 命名。
 */
const std::uint8_t* SpiBus::gettxdata() const
{
    return get_tx_data();
}

/**
 * @brief 返回当前 SPI 对象最近一次错误快照。
 */
Error SpiBus::last_error() const
{
    return last_error_;
}

/**
 * @brief 返回底层 HAL SPI 句柄。
 */
SPI_HandleTypeDef* SpiBus::native_handle() const
{
    return handle_;
}

/**
 * @brief 查找拥有指定 HAL SPI 句柄的 BSP SPI 对象。
 */
SpiBus* SpiBus::from_handle(SPI_HandleTypeDef* handle)
{
    if (handle == nullptr) {
        return nullptr;
    }
    for (SpiBus* instance : instances_) {
        if ((instance != nullptr) && (instance->handle_ == handle)) {
            return instance;
        }
    }
    return nullptr;
}

/**
 * @brief 将 HAL SPI 发送完成事件分发给用户代码。
 */
void SpiBus::handle_tx_complete()
{
    set_error(Status::ok, "ok");
    if (config_.tx_callback != nullptr) {
        config_.tx_callback(*this, config_.tx_context);
    }
}

/**
 * @brief 将 HAL SPI 接收完成事件分发给用户代码。
 */
void SpiBus::handle_rx_complete()
{
    set_error(Status::ok, "ok");
    if (config_.rx_callback != nullptr) {
        config_.rx_callback(*this, config_.rx_context);
    }
}

/**
 * @brief 将 HAL SPI 全双工完成事件分发给用户代码。
 */
void SpiBus::handle_tx_rx_complete()
{
    set_error(Status::ok, "ok");
    if (config_.tx_rx_callback != nullptr) {
        config_.tx_rx_callback(*this, config_.tx_rx_context);
    }
}

/**
 * @brief 捕获当前 SPI HAL 错误并通知用户代码。
 */
void SpiBus::handle_error()
{
    set_error(Status::hal_error, "SPI HAL error", HAL_SPI_GetError(handle_));
    if (config_.error_callback != nullptr) {
        config_.error_callback(*this, last_error_, config_.error_context);
    }
}

/**
 * @brief 将当前对象注册到静态 HAL 句柄查找表。
 */
Status SpiBus::register_instance()
{
    if (handle_ == nullptr) {
        return set_error(Status::invalid_argument, "SPI handle is null");
    }
    for (SpiBus* instance : instances_) {
        if ((instance != nullptr) && (instance->handle_ == handle_)) {
            return set_error(Status::ok, "ok");
        }
    }
    for (SpiBus*& instance : instances_) {
        if (instance == nullptr) {
            instance = this;
            return set_error(Status::ok, "ok");
        }
    }
    return set_error(Status::overflow, "SPI instance registry is full");
}

/**
 * @brief 检查 SPI 初始化配置。
 */
Status SpiBus::validate_config(const Config& config)
{
    Status status = validate_buffer(config.tx_buffer, config.tx_length);
    if (status != Status::ok) {
        return status;
    }

    status = validate_buffer(config.rx_buffer, config.rx_length);
    if (status != Status::ok) {
        return status;
    }

    if (config.tx_rx_length == 0U) {
        return set_error(Status::invalid_argument, "SPI TX/RX length is zero");
    }
    if ((config.tx_rx_length > config.tx_length) || (config.tx_rx_length > config.rx_length)) {
        return set_error(Status::invalid_argument, "SPI TX/RX length exceeds buffer length");
    }
    if (!length_fits_hal(config.tx_rx_length)) {
        return set_error(Status::invalid_argument, "SPI TX/RX length exceeds uint16_t");
    }
    if ((config.tx_mode == TransferMode::dma) ||
        (config.rx_mode == TransferMode::dma) ||
        (config.tx_rx_mode == TransferMode::dma)) {
        return set_error(Status::unsupported, "SPI DMA mode is not enabled in this BSP");
    }

    return set_error(Status::ok, "ok");
}

/**
 * @brief 调用 HAL 前检查缓冲区指针和传输长度。
 */
Status SpiBus::validate_buffer(const void* buffer, std::size_t length)
{
    if (handle_ == nullptr) {
        return set_error(Status::invalid_argument, "SPI handle is null");
    }
    if (buffer == nullptr) {
        return set_error(Status::invalid_argument, "SPI buffer is null");
    }
    if (length == 0U) {
        return set_error(Status::invalid_argument, "SPI length is zero");
    }
    if (!length_fits_hal(length)) {
        return set_error(Status::invalid_argument, "SPI length exceeds uint16_t");
    }
    return set_error(Status::ok, "ok");
}

/**
 * @brief 检查传输字节数是否能放入 STM32 HAL 的 uint16_t Size 参数。
 */
bool SpiBus::length_fits_hal(std::size_t length) const
{
    return length <= static_cast<std::size_t>(std::numeric_limits<std::uint16_t>::max());
}

/**
 * @brief 保存对象最近一次错误信息，并返回相同状态码。
 */
Status SpiBus::set_error(Status status, const char* message, std::uint32_t hal_error)
{
    last_error_ = Error{status, hal_error, message};
    return status;
}

/**
 * @brief 将 HAL 状态码转换为 BSP 状态码。
 */
Status SpiBus::map_hal_status(HAL_StatusTypeDef status, const char* message)
{
    switch (status) {
    case HAL_OK:
        return set_error(Status::ok, "ok");
    case HAL_BUSY:
        return set_error(Status::busy, message, HAL_SPI_GetError(handle_));
    case HAL_TIMEOUT:
        return set_error(Status::timeout, message, HAL_SPI_GetError(handle_));
    case HAL_ERROR:
    default:
        return set_error(Status::hal_error, message, HAL_SPI_GetError(handle_));
    }
}

}  // namespace bsp::stm32

/**
 * @brief SPI 发送完成事件的 HAL 回调桥接函数。
 */
extern "C" void HAL_SPI_TxCpltCallback(SPI_HandleTypeDef* hspi)
{
    if (bsp::SpiBus* bus = bsp::SpiBus::from_handle(hspi)) {
        bus->handle_tx_complete();
    }
}

/**
 * @brief SPI 接收完成事件的 HAL 回调桥接函数。
 */
extern "C" void HAL_SPI_RxCpltCallback(SPI_HandleTypeDef* hspi)
{
    if (bsp::SpiBus* bus = bsp::SpiBus::from_handle(hspi)) {
        bus->handle_rx_complete();
    }
}

/**
 * @brief SPI 全双工完成事件的 HAL 回调桥接函数。
 */
extern "C" void HAL_SPI_TxRxCpltCallback(SPI_HandleTypeDef* hspi)
{
    if (bsp::SpiBus* bus = bsp::SpiBus::from_handle(hspi)) {
        bus->handle_tx_rx_complete();
    }
}

/**
 * @brief SPI 错误事件的 HAL 回调桥接函数。
 */
extern "C" void HAL_SPI_ErrorCallback(SPI_HandleTypeDef* hspi)
{
    if (bsp::SpiBus* bus = bsp::SpiBus::from_handle(hspi)) {
        bus->handle_error();
    }
}

#endif  // BSP_HAS_SPI
