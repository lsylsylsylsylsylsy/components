#include "hdmi_cec.hpp"

#if BSP_HAS_HDMI_CEC

#include <limits>

namespace bsp::stm32 {

HdmiCecBus* HdmiCecBus::instances_[HdmiCecBus::kMaxInstances] = {nullptr};

HdmiCecBus::HdmiCecBus(CEC_HandleTypeDef& handle)
    : handle_(&handle),
      config_{},
      last_error_{Status::ok, 0U, "ok"},
      rx_length_(0U)
{
    (void)register_instance();
}

Status HdmiCecBus::init(const Config& config)
{
    config_ = config;
    rx_length_ = 0U;
    if (config_.own_address != 0U) {
        return set_own_address(config_.own_address);
    }
    return set_error(Status::ok, "ok");
}

Status HdmiCecBus::set_own_address(std::uint8_t own_address)
{
    if (handle_ == nullptr) {
        return set_error(Status::invalid_argument, "CEC handle is null");
    }
    config_.own_address = own_address;
    return map_hal_status(HAL_CEC_SetDeviceAddress(handle_, own_address),
                          "HAL_CEC_SetDeviceAddress failed");
}

Status HdmiCecBus::transmit(std::uint8_t initiator_address,
                            std::uint8_t destination_address,
                            const std::uint8_t* data,
                            std::size_t length,
                            bool interrupt)
{
    Status status = validate_buffer(data, length);
    if (status != Status::ok) {
        return status;
    }

    if (interrupt) {
        return map_hal_status(HAL_CEC_Transmit_IT(handle_,
                                                  initiator_address,
                                                  destination_address,
                                                  const_cast<std::uint8_t*>(data),
                                                  static_cast<std::uint32_t>(length)),
                              "HAL_CEC_Transmit_IT failed");
    }

    return map_hal_status(HAL_CEC_Transmit(handle_,
                                           initiator_address,
                                           destination_address,
                                           const_cast<std::uint8_t*>(data),
                                           static_cast<std::uint32_t>(length),
                                           config_.timeout_ms),
                          "HAL_CEC_Transmit failed");
}

Status HdmiCecBus::read_received_frame(std::uint8_t* data, std::size_t capacity, std::size_t& length)
{
    if ((data == nullptr) || (capacity == 0U)) {
        return set_error(Status::invalid_argument, "CEC RX buffer is invalid");
    }
    const std::size_t frame_size = static_cast<std::size_t>(HAL_CEC_GetReceivedFrameSize(handle_));
    if (frame_size > capacity) {
        return set_error(Status::overflow, "CEC RX frame exceeds buffer capacity");
    }
    HAL_CEC_GetReceivedFrame(handle_, data);
    length = frame_size;
    return set_error(Status::ok, "ok");
}

std::uint8_t* HdmiCecBus::get_rx_data()
{
    return config_.rx_buffer;
}

const std::uint8_t* HdmiCecBus::get_rx_data() const
{
    return config_.rx_buffer;
}

std::size_t HdmiCecBus::get_rx_length() const
{
    return rx_length_;
}

Error HdmiCecBus::last_error() const
{
    return last_error_;
}

CEC_HandleTypeDef* HdmiCecBus::native_handle() const
{
    return handle_;
}

HdmiCecBus* HdmiCecBus::from_handle(CEC_HandleTypeDef* handle)
{
    if (handle == nullptr) {
        return nullptr;
    }
    for (HdmiCecBus* instance : instances_) {
        if ((instance != nullptr) && (instance->handle_ == handle)) {
            return instance;
        }
    }
    return nullptr;
}

void HdmiCecBus::handle_tx_complete()
{
    set_error(Status::ok, "ok");
    if (config_.tx_callback != nullptr) {
        config_.tx_callback(*this, config_.tx_context);
    }
}

void HdmiCecBus::handle_rx_complete(std::size_t length)
{
    if ((config_.rx_buffer != nullptr) && (length <= config_.rx_capacity)) {
        std::size_t actual_length = 0U;
        const Status status = read_received_frame(config_.rx_buffer, config_.rx_capacity, actual_length);
        rx_length_ = (status == Status::ok) ? actual_length : 0U;
    } else {
        rx_length_ = length;
    }
    set_error(Status::ok, "ok");
    if (config_.rx_callback != nullptr) {
        config_.rx_callback(*this, config_.rx_buffer, rx_length_, config_.rx_context);
    }
}

void HdmiCecBus::handle_error()
{
    set_error(Status::hal_error, "CEC HAL error", HAL_CEC_GetError(handle_));
    if (config_.error_callback != nullptr) {
        config_.error_callback(*this, last_error_, config_.error_context);
    }
}

Status HdmiCecBus::register_instance()
{
    if (handle_ == nullptr) {
        return set_error(Status::invalid_argument, "CEC handle is null");
    }
    for (HdmiCecBus*& instance : instances_) {
        if (instance == nullptr) {
            instance = this;
            return set_error(Status::ok, "ok");
        }
        if ((instance == this) || (instance->handle_ == handle_)) {
            return set_error(Status::ok, "ok");
        }
    }
    return set_error(Status::overflow, "CEC instance registry is full");
}

Status HdmiCecBus::validate_buffer(const void* buffer, std::size_t length)
{
    if (handle_ == nullptr) {
        return set_error(Status::invalid_argument, "CEC handle is null");
    }
    if ((buffer == nullptr) || (length == 0U) || !length_fits_hal(length)) {
        return set_error(Status::invalid_argument, "CEC buffer or length is invalid");
    }
    return set_error(Status::ok, "ok");
}

bool HdmiCecBus::length_fits_hal(std::size_t length) const
{
    return length <= static_cast<std::size_t>(std::numeric_limits<std::uint8_t>::max());
}

Status HdmiCecBus::set_error(Status status, const char* message, std::uint32_t hal_error)
{
    last_error_ = Error{status, hal_error, message};
    return status;
}

Status HdmiCecBus::map_hal_status(HAL_StatusTypeDef status, const char* message)
{
    switch (status) {
    case HAL_OK:
        return set_error(Status::ok, "ok");
    case HAL_BUSY:
        return set_error(Status::busy, message, HAL_CEC_GetError(handle_));
    case HAL_TIMEOUT:
        return set_error(Status::timeout, message, HAL_CEC_GetError(handle_));
    case HAL_ERROR:
    default:
        return set_error(Status::hal_error, message, HAL_CEC_GetError(handle_));
    }
}

}  // namespace bsp::stm32

extern "C" void HAL_CEC_TxCpltCallback(CEC_HandleTypeDef* hcec)
{
    if (bsp::HdmiCecBus* bus = bsp::HdmiCecBus::from_handle(hcec)) {
        bus->handle_tx_complete();
    }
}

extern "C" void HAL_CEC_RxCpltCallback(CEC_HandleTypeDef* hcec, std::uint32_t rx_frame_size)
{
    if (bsp::HdmiCecBus* bus = bsp::HdmiCecBus::from_handle(hcec)) {
        bus->handle_rx_complete(static_cast<std::size_t>(rx_frame_size));
    }
}

extern "C" void HAL_CEC_ErrorCallback(CEC_HandleTypeDef* hcec)
{
    if (bsp::HdmiCecBus* bus = bsp::HdmiCecBus::from_handle(hcec)) {
        bus->handle_error();
    }
}

#endif  // BSP_HAS_HDMI_CEC
