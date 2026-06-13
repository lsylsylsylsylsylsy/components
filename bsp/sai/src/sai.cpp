#include "sai.hpp"

#if BSP_HAS_SAI

#include <limits>

namespace bsp::stm32 {

SaiBus* SaiBus::instances_[SaiBus::kMaxInstances] = {nullptr};

SaiBus::SaiBus(SAI_HandleTypeDef& handle)
    : handle_(&handle),
      config_{},
      last_error_{Status::ok, 0U, "ok"}
{
    (void)register_instance();
}

Status SaiBus::init(const Config& config)
{
    config_ = config;
    return set_error(Status::ok, "ok");
}

Status SaiBus::transmit()
{
    Status status = validate_buffer(config_.tx_buffer, config_.tx_length);
    if (status != Status::ok) {
        return status;
    }
    switch (config_.tx_mode) {
    case TransferMode::blocking:
        return transmit(config_.tx_buffer, config_.tx_length, config_.timeout_ms);
    case TransferMode::interrupt:
        return map_hal_status(HAL_SAI_Transmit_IT(handle_,
                                                  config_.tx_buffer,
                                                  static_cast<std::uint16_t>(config_.tx_length)),
                              "HAL_SAI_Transmit_IT failed");
    case TransferMode::dma:
        return map_hal_status(HAL_SAI_Transmit_DMA(handle_,
                                                   config_.tx_buffer,
                                                   static_cast<std::uint16_t>(config_.tx_length)),
                              "HAL_SAI_Transmit_DMA failed");
    default:
        return set_error(Status::unsupported, "SAI TX mode is unsupported");
    }
}

Status SaiBus::receive()
{
    Status status = validate_buffer(config_.rx_buffer, config_.rx_length);
    if (status != Status::ok) {
        return status;
    }
    switch (config_.rx_mode) {
    case TransferMode::blocking:
        return receive(config_.rx_buffer, config_.rx_length, config_.timeout_ms);
    case TransferMode::interrupt:
        return map_hal_status(HAL_SAI_Receive_IT(handle_,
                                                 config_.rx_buffer,
                                                 static_cast<std::uint16_t>(config_.rx_length)),
                              "HAL_SAI_Receive_IT failed");
    case TransferMode::dma:
        return map_hal_status(HAL_SAI_Receive_DMA(handle_,
                                                  config_.rx_buffer,
                                                  static_cast<std::uint16_t>(config_.rx_length)),
                              "HAL_SAI_Receive_DMA failed");
    default:
        return set_error(Status::unsupported, "SAI RX mode is unsupported");
    }
}

Status SaiBus::transmit(std::uint8_t* data, std::size_t length, std::uint32_t timeout_ms)
{
    Status status = validate_buffer(data, length);
    if (status != Status::ok) {
        return status;
    }
    return map_hal_status(HAL_SAI_Transmit(handle_,
                                           data,
                                           static_cast<std::uint16_t>(length),
                                           timeout_ms),
                          "HAL_SAI_Transmit failed");
}

Status SaiBus::receive(std::uint8_t* data, std::size_t length, std::uint32_t timeout_ms)
{
    Status status = validate_buffer(data, length);
    if (status != Status::ok) {
        return status;
    }
    return map_hal_status(HAL_SAI_Receive(handle_,
                                          data,
                                          static_cast<std::uint16_t>(length),
                                          timeout_ms),
                          "HAL_SAI_Receive failed");
}

Status SaiBus::stop_dma()
{
    if (handle_ == nullptr) {
        return set_error(Status::invalid_argument, "SAI handle is null");
    }
    return map_hal_status(HAL_SAI_DMAStop(handle_), "HAL_SAI_DMAStop failed");
}

std::uint8_t* SaiBus::get_rx_data() { return config_.rx_buffer; }
const std::uint8_t* SaiBus::get_rx_data() const { return config_.rx_buffer; }
std::uint8_t* SaiBus::get_tx_data() { return config_.tx_buffer; }
const std::uint8_t* SaiBus::get_tx_data() const { return config_.tx_buffer; }
Error SaiBus::last_error() const { return last_error_; }
SAI_HandleTypeDef* SaiBus::native_handle() const { return handle_; }

SaiBus* SaiBus::from_handle(SAI_HandleTypeDef* handle)
{
    if (handle == nullptr) {
        return nullptr;
    }
    for (SaiBus* instance : instances_) {
        if ((instance != nullptr) && (instance->handle_ == handle)) {
            return instance;
        }
    }
    return nullptr;
}

void SaiBus::handle_tx_complete()
{
    set_error(Status::ok, "ok");
    if (config_.tx_callback != nullptr) {
        config_.tx_callback(*this, config_.tx_context);
    }
}

void SaiBus::handle_rx_complete()
{
    set_error(Status::ok, "ok");
    if (config_.rx_callback != nullptr) {
        config_.rx_callback(*this, config_.rx_context);
    }
}

void SaiBus::handle_error()
{
    set_error(Status::hal_error, "SAI HAL error", HAL_SAI_GetError(handle_));
    if (config_.error_callback != nullptr) {
        config_.error_callback(*this, last_error_, config_.error_context);
    }
}

Status SaiBus::register_instance()
{
    if (handle_ == nullptr) {
        return set_error(Status::invalid_argument, "SAI handle is null");
    }
    for (SaiBus*& instance : instances_) {
        if (instance == nullptr) {
            instance = this;
            return set_error(Status::ok, "ok");
        }
        if ((instance == this) || (instance->handle_ == handle_)) {
            return set_error(Status::ok, "ok");
        }
    }
    return set_error(Status::overflow, "SAI instance registry is full");
}

Status SaiBus::validate_buffer(const void* buffer, std::size_t length)
{
    if (handle_ == nullptr) {
        return set_error(Status::invalid_argument, "SAI handle is null");
    }
    if ((buffer == nullptr) || (length == 0U) || !length_fits_hal(length)) {
        return set_error(Status::invalid_argument, "SAI buffer or length is invalid");
    }
    return set_error(Status::ok, "ok");
}

bool SaiBus::length_fits_hal(std::size_t length) const
{
    return length <= static_cast<std::size_t>(std::numeric_limits<std::uint16_t>::max());
}

Status SaiBus::set_error(Status status, const char* message, std::uint32_t hal_error)
{
    last_error_ = Error{status, hal_error, message};
    return status;
}

Status SaiBus::map_hal_status(HAL_StatusTypeDef status, const char* message)
{
    switch (status) {
    case HAL_OK:
        return set_error(Status::ok, "ok");
    case HAL_BUSY:
        return set_error(Status::busy, message, HAL_SAI_GetError(handle_));
    case HAL_TIMEOUT:
        return set_error(Status::timeout, message, HAL_SAI_GetError(handle_));
    case HAL_ERROR:
    default:
        return set_error(Status::hal_error, message, HAL_SAI_GetError(handle_));
    }
}

}  // namespace bsp::stm32

extern "C" void HAL_SAI_TxCpltCallback(SAI_HandleTypeDef* hsai)
{
    if (bsp::SaiBus* bus = bsp::SaiBus::from_handle(hsai)) {
        bus->handle_tx_complete();
    }
}

extern "C" void HAL_SAI_RxCpltCallback(SAI_HandleTypeDef* hsai)
{
    if (bsp::SaiBus* bus = bsp::SaiBus::from_handle(hsai)) {
        bus->handle_rx_complete();
    }
}

extern "C" void HAL_SAI_ErrorCallback(SAI_HandleTypeDef* hsai)
{
    if (bsp::SaiBus* bus = bsp::SaiBus::from_handle(hsai)) {
        bus->handle_error();
    }
}

#endif  // BSP_HAS_SAI
