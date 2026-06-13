#include "i2c.hpp"

#if BSP_HAS_I2C

#include <limits>

namespace bsp::stm32 {

I2cBus* I2cBus::instances_[I2cBus::kMaxInstances] = {nullptr};

/**
 * @brief 构造 I2C 总线对象并注册 HAL 句柄。
 */
I2cBus::I2cBus(I2C_HandleTypeDef& handle)
    : handle_(&handle),
      config_{},
      last_error_{Status::ok, 0U, "ok"}
{
    (void)register_instance();
}

/**
 * @brief 保存 I2C 设备地址、缓冲区、传输模式和回调。
 */
Status I2cBus::init(const Config& config)
{
    config_ = config;
    return set_error(Status::ok, "ok");
}

/**
 * @brief 按配置执行 I2C 主机发送。
 */
Status I2cBus::transmit()
{
    Status status = validate_buffer(config_.tx_buffer, config_.tx_length);
    if (status != Status::ok) {
        return status;
    }

    switch (config_.tx_mode) {
    case TransferMode::blocking:
        return map_hal_status(HAL_I2C_Master_Transmit(handle_,
                                                      config_.device_address,
                                                      config_.tx_buffer,
                                                      static_cast<std::uint16_t>(config_.tx_length),
                                                      config_.timeout_ms),
                              "HAL_I2C_Master_Transmit failed");
    case TransferMode::interrupt:
        return map_hal_status(HAL_I2C_Master_Transmit_IT(handle_,
                                                         config_.device_address,
                                                         config_.tx_buffer,
                                                         static_cast<std::uint16_t>(config_.tx_length)),
                              "HAL_I2C_Master_Transmit_IT failed");
    case TransferMode::dma:
        return map_hal_status(HAL_I2C_Master_Transmit_DMA(handle_,
                                                          config_.device_address,
                                                          config_.tx_buffer,
                                                          static_cast<std::uint16_t>(config_.tx_length)),
                              "HAL_I2C_Master_Transmit_DMA failed");
    default:
        return set_error(Status::unsupported, "I2C TX mode is unsupported");
    }
}

/**
 * @brief 按配置执行 I2C 主机接收。
 */
Status I2cBus::receive()
{
    Status status = validate_buffer(config_.rx_buffer, config_.rx_length);
    if (status != Status::ok) {
        return status;
    }

    switch (config_.rx_mode) {
    case TransferMode::blocking:
        return map_hal_status(HAL_I2C_Master_Receive(handle_,
                                                     config_.device_address,
                                                     config_.rx_buffer,
                                                     static_cast<std::uint16_t>(config_.rx_length),
                                                     config_.timeout_ms),
                              "HAL_I2C_Master_Receive failed");
    case TransferMode::interrupt:
        return map_hal_status(HAL_I2C_Master_Receive_IT(handle_,
                                                        config_.device_address,
                                                        config_.rx_buffer,
                                                        static_cast<std::uint16_t>(config_.rx_length)),
                              "HAL_I2C_Master_Receive_IT failed");
    case TransferMode::dma:
        return map_hal_status(HAL_I2C_Master_Receive_DMA(handle_,
                                                         config_.device_address,
                                                         config_.rx_buffer,
                                                         static_cast<std::uint16_t>(config_.rx_length)),
                              "HAL_I2C_Master_Receive_DMA failed");
    default:
        return set_error(Status::unsupported, "I2C RX mode is unsupported");
    }
}

/**
 * @brief 阻塞方式写从设备寄存器。
 */
Status I2cBus::master_transmit(std::uint16_t device_address,
                               const std::uint8_t* data,
                               std::size_t length,
                               std::uint32_t timeout_ms)
{
    Status status = validate_buffer(data, length);
    if (status != Status::ok) {
        return status;
    }
    return map_hal_status(HAL_I2C_Master_Transmit(handle_,
                                                  device_address,
                                                  const_cast<std::uint8_t*>(data),
                                                  static_cast<std::uint16_t>(length),
                                                  timeout_ms),
                          "HAL_I2C_Master_Transmit failed");
}

Status I2cBus::master_receive(std::uint16_t device_address,
                              std::uint8_t* data,
                              std::size_t length,
                              std::uint32_t timeout_ms)
{
    Status status = validate_buffer(data, length);
    if (status != Status::ok) {
        return status;
    }
    return map_hal_status(HAL_I2C_Master_Receive(handle_,
                                                 device_address,
                                                 data,
                                                 static_cast<std::uint16_t>(length),
                                                 timeout_ms),
                          "HAL_I2C_Master_Receive failed");
}

Status I2cBus::mem_write(std::uint16_t memory_address,
                         std::uint16_t memory_address_size,
                         const std::uint8_t* data,
                         std::size_t length)
{
    Status status = validate_buffer(data, length);
    if (status != Status::ok) {
        return status;
    }
    return map_hal_status(HAL_I2C_Mem_Write(handle_,
                                            config_.device_address,
                                            memory_address,
                                            memory_address_size,
                                            const_cast<std::uint8_t*>(data),
                                            static_cast<std::uint16_t>(length),
                                            config_.timeout_ms),
                          "HAL_I2C_Mem_Write failed");
}

/**
 * @brief 阻塞方式读从设备寄存器。
 */
Status I2cBus::mem_read(std::uint16_t memory_address,
                        std::uint16_t memory_address_size,
                        std::uint8_t* data,
                        std::size_t length)
{
    Status status = validate_buffer(data, length);
    if (status != Status::ok) {
        return status;
    }
    return map_hal_status(HAL_I2C_Mem_Read(handle_,
                                           config_.device_address,
                                           memory_address,
                                           memory_address_size,
                                           data,
                                           static_cast<std::uint16_t>(length),
                                           config_.timeout_ms),
                          "HAL_I2C_Mem_Read failed");
}

/**
 * @brief 调用 HAL 检测设备是否应答。
 */
Status I2cBus::is_device_ready(std::uint32_t trials)
{
    if (handle_ == nullptr) {
        return set_error(Status::invalid_argument, "I2C handle is null");
    }
    return map_hal_status(HAL_I2C_IsDeviceReady(handle_,
                                                config_.device_address,
                                                trials,
                                                config_.timeout_ms),
                          "HAL_I2C_IsDeviceReady failed");
}

std::uint8_t* I2cBus::get_rx_data() { return config_.rx_buffer; }
const std::uint8_t* I2cBus::get_rx_data() const { return config_.rx_buffer; }
std::uint8_t* I2cBus::getrxdata() { return get_rx_data(); }
const std::uint8_t* I2cBus::getrxdata() const { return get_rx_data(); }
std::uint8_t* I2cBus::get_tx_data() { return config_.tx_buffer; }
const std::uint8_t* I2cBus::get_tx_data() const { return config_.tx_buffer; }
std::uint8_t* I2cBus::gettxdata() { return get_tx_data(); }
const std::uint8_t* I2cBus::gettxdata() const { return get_tx_data(); }
Error I2cBus::last_error() const { return last_error_; }
I2C_HandleTypeDef* I2cBus::native_handle() const { return handle_; }

I2cBus* I2cBus::from_handle(I2C_HandleTypeDef* handle)
{
    if (handle == nullptr) {
        return nullptr;
    }
    for (I2cBus* instance : instances_) {
        if ((instance != nullptr) && (instance->handle_ == handle)) {
            return instance;
        }
    }
    return nullptr;
}

/**
 * @brief I2C 异步发送完成事件分发。
 */
void I2cBus::handle_tx_complete()
{
    set_error(Status::ok, "ok");
    if (config_.tx_callback != nullptr) {
        config_.tx_callback(*this, config_.tx_context);
    }
}

/**
 * @brief I2C 异步接收完成事件分发。
 */
void I2cBus::handle_rx_complete()
{
    set_error(Status::ok, "ok");
    if (config_.rx_callback != nullptr) {
        config_.rx_callback(*this, config_.rx_context);
    }
}

/**
 * @brief I2C HAL 错误事件分发。
 */
void I2cBus::handle_error()
{
    set_error(Status::hal_error, "I2C HAL error", HAL_I2C_GetError(handle_));
    if (config_.error_callback != nullptr) {
        config_.error_callback(*this, last_error_, config_.error_context);
    }
}

/**
 * @brief 注册当前对象，供 HAL 回调通过句柄查找。
 */
Status I2cBus::register_instance()
{
    if (handle_ == nullptr) {
        return set_error(Status::invalid_argument, "I2C handle is null");
    }
    for (I2cBus* instance : instances_) {
        if ((instance != nullptr) && (instance->handle_ == handle_)) {
            return set_error(Status::ok, "ok");
        }
    }
    for (I2cBus*& instance : instances_) {
        if (instance == nullptr) {
            instance = this;
            return set_error(Status::ok, "ok");
        }
    }
    return set_error(Status::overflow, "I2C instance registry is full");
}

Status I2cBus::validate_buffer(const void* buffer, std::size_t length)
{
    if (handle_ == nullptr) {
        return set_error(Status::invalid_argument, "I2C handle is null");
    }
    if ((buffer == nullptr) || (length == 0U) || !length_fits_hal(length)) {
        return set_error(Status::invalid_argument, "I2C buffer or length is invalid");
    }
    return set_error(Status::ok, "ok");
}

bool I2cBus::length_fits_hal(std::size_t length) const
{
    return length <= static_cast<std::size_t>(std::numeric_limits<std::uint16_t>::max());
}

Status I2cBus::set_error(Status status, const char* message, std::uint32_t hal_error)
{
    last_error_ = Error{status, hal_error, message};
    return status;
}

Status I2cBus::map_hal_status(HAL_StatusTypeDef status, const char* message)
{
    switch (status) {
    case HAL_OK:
        return set_error(Status::ok, "ok");
    case HAL_BUSY:
        return set_error(Status::busy, message, HAL_I2C_GetError(handle_));
    case HAL_TIMEOUT:
        return set_error(Status::timeout, message, HAL_I2C_GetError(handle_));
    case HAL_ERROR:
    default:
        return set_error(Status::hal_error, message, HAL_I2C_GetError(handle_));
    }
}

}  // namespace bsp::stm32

extern "C" void HAL_I2C_MasterTxCpltCallback(I2C_HandleTypeDef* hi2c)
{
    if (bsp::I2cBus* bus = bsp::I2cBus::from_handle(hi2c)) {
        bus->handle_tx_complete();
    }
}

extern "C" void HAL_I2C_MasterRxCpltCallback(I2C_HandleTypeDef* hi2c)
{
    if (bsp::I2cBus* bus = bsp::I2cBus::from_handle(hi2c)) {
        bus->handle_rx_complete();
    }
}

extern "C" void HAL_I2C_ErrorCallback(I2C_HandleTypeDef* hi2c)
{
    if (bsp::I2cBus* bus = bsp::I2cBus::from_handle(hi2c)) {
        bus->handle_error();
    }
}

#endif  // BSP_HAS_I2C
