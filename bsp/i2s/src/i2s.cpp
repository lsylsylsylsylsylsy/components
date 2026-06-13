#include "i2s.hpp"

#if BSP_HAS_I2S

#include <limits>

namespace bsp::stm32 {

I2sBus* I2sBus::instances_[I2sBus::kMaxInstances] = {nullptr};

/**
 * @brief 构造 I2S 总线对象并注册 HAL 句柄。
 */
I2sBus::I2sBus(I2S_HandleTypeDef& handle)
    : handle_(&handle),
      config_{},
      last_error_{Status::ok, 0U, "ok"}
{
    (void)register_instance();
}

/**
 * @brief 保存 I2S 缓冲区、传输模式和回调配置。
 */
Status I2sBus::init(const Config& config)
{
    config_ = config;
    return set_error(Status::ok, "ok");
}

/**
 * @brief 按配置发送 I2S 样本。
 */
Status I2sBus::transmit()
{
    Status status = validate_buffer(config_.tx_buffer, config_.tx_length);
    if (status != Status::ok) {
        return status;
    }
    switch (config_.tx_mode) {
    case TransferMode::blocking:
        return map_hal_status(HAL_I2S_Transmit(handle_,
                                               config_.tx_buffer,
                                               static_cast<std::uint16_t>(config_.tx_length),
                                               config_.timeout_ms),
                              "HAL_I2S_Transmit failed");
    case TransferMode::interrupt:
        return map_hal_status(HAL_I2S_Transmit_IT(handle_,
                                                  config_.tx_buffer,
                                                  static_cast<std::uint16_t>(config_.tx_length)),
                              "HAL_I2S_Transmit_IT failed");
    case TransferMode::dma:
        return map_hal_status(HAL_I2S_Transmit_DMA(handle_,
                                                   config_.tx_buffer,
                                                   static_cast<std::uint16_t>(config_.tx_length)),
                              "HAL_I2S_Transmit_DMA failed");
    default:
        return set_error(Status::unsupported, "I2S TX mode is unsupported");
    }
}

/**
 * @brief 按配置接收 I2S 样本。
 */
Status I2sBus::receive()
{
    Status status = validate_buffer(config_.rx_buffer, config_.rx_length);
    if (status != Status::ok) {
        return status;
    }
    switch (config_.rx_mode) {
    case TransferMode::blocking:
        return map_hal_status(HAL_I2S_Receive(handle_,
                                              config_.rx_buffer,
                                              static_cast<std::uint16_t>(config_.rx_length),
                                              config_.timeout_ms),
                              "HAL_I2S_Receive failed");
    case TransferMode::interrupt:
        return map_hal_status(HAL_I2S_Receive_IT(handle_,
                                                 config_.rx_buffer,
                                                 static_cast<std::uint16_t>(config_.rx_length)),
                              "HAL_I2S_Receive_IT failed");
    case TransferMode::dma:
        return map_hal_status(HAL_I2S_Receive_DMA(handle_,
                                                  config_.rx_buffer,
                                                  static_cast<std::uint16_t>(config_.rx_length)),
                              "HAL_I2S_Receive_DMA failed");
    default:
        return set_error(Status::unsupported, "I2S RX mode is unsupported");
    }
}

std::uint16_t* I2sBus::get_rx_data() { return config_.rx_buffer; }
const std::uint16_t* I2sBus::get_rx_data() const { return config_.rx_buffer; }
std::uint16_t* I2sBus::get_tx_data() { return config_.tx_buffer; }
const std::uint16_t* I2sBus::get_tx_data() const { return config_.tx_buffer; }
Error I2sBus::last_error() const { return last_error_; }
I2S_HandleTypeDef* I2sBus::native_handle() const { return handle_; }

I2sBus* I2sBus::from_handle(I2S_HandleTypeDef* handle)
{
    if (handle == nullptr) {
        return nullptr;
    }
    for (I2sBus* instance : instances_) {
        if ((instance != nullptr) && (instance->handle_ == handle)) {
            return instance;
        }
    }
    return nullptr;
}

/**
 * @brief I2S 发送完成事件分发。
 */
void I2sBus::handle_tx_complete()
{
    set_error(Status::ok, "ok");
    if (config_.tx_callback != nullptr) {
        config_.tx_callback(*this, config_.tx_context);
    }
}

/**
 * @brief I2S 接收完成事件分发。
 */
void I2sBus::handle_rx_complete()
{
    set_error(Status::ok, "ok");
    if (config_.rx_callback != nullptr) {
        config_.rx_callback(*this, config_.rx_context);
    }
}

/**
 * @brief I2S 错误事件分发。
 */
void I2sBus::handle_error()
{
    set_error(Status::hal_error, "I2S HAL error", HAL_I2S_GetError(handle_));
    if (config_.error_callback != nullptr) {
        config_.error_callback(*this, last_error_, config_.error_context);
    }
}

/**
 * @brief 注册当前对象，供 HAL 回调按句柄反查。
 */
Status I2sBus::register_instance()
{
    if (handle_ == nullptr) {
        return set_error(Status::invalid_argument, "I2S handle is null");
    }
    for (I2sBus*& instance : instances_) {
        if (instance == nullptr) {
            instance = this;
            return set_error(Status::ok, "ok");
        }
        if (instance == this || instance->handle_ == handle_) {
            return set_error(Status::ok, "ok");
        }
    }
    return set_error(Status::overflow, "I2S instance registry is full");
}

Status I2sBus::validate_buffer(const void* buffer, std::size_t length)
{
    if (handle_ == nullptr) {
        return set_error(Status::invalid_argument, "I2S handle is null");
    }
    if ((buffer == nullptr) || (length == 0U) || !length_fits_hal(length)) {
        return set_error(Status::invalid_argument, "I2S buffer or length is invalid");
    }
    return set_error(Status::ok, "ok");
}

bool I2sBus::length_fits_hal(std::size_t length) const
{
    return length <= static_cast<std::size_t>(std::numeric_limits<std::uint16_t>::max());
}

Status I2sBus::set_error(Status status, const char* message, std::uint32_t hal_error)
{
    last_error_ = Error{status, hal_error, message};
    return status;
}

Status I2sBus::map_hal_status(HAL_StatusTypeDef status, const char* message)
{
    switch (status) {
    case HAL_OK:
        return set_error(Status::ok, "ok");
    case HAL_BUSY:
        return set_error(Status::busy, message, HAL_I2S_GetError(handle_));
    case HAL_TIMEOUT:
        return set_error(Status::timeout, message, HAL_I2S_GetError(handle_));
    case HAL_ERROR:
    default:
        return set_error(Status::hal_error, message, HAL_I2S_GetError(handle_));
    }
}

}  // namespace bsp::stm32

extern "C" void HAL_I2S_TxCpltCallback(I2S_HandleTypeDef* hi2s)
{
    if (bsp::I2sBus* bus = bsp::I2sBus::from_handle(hi2s)) {
        bus->handle_tx_complete();
    }
}

extern "C" void HAL_I2S_RxCpltCallback(I2S_HandleTypeDef* hi2s)
{
    if (bsp::I2sBus* bus = bsp::I2sBus::from_handle(hi2s)) {
        bus->handle_rx_complete();
    }
}

extern "C" void HAL_I2S_ErrorCallback(I2S_HandleTypeDef* hi2s)
{
    if (bsp::I2sBus* bus = bsp::I2sBus::from_handle(hi2s)) {
        bus->handle_error();
    }
}

#endif  // BSP_HAS_I2S
