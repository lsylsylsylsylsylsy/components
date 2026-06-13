#include "dac.hpp"

#if BSP_HAS_DAC

#include <limits>

namespace bsp::stm32 {

DacOutput::DacOutput(DAC_HandleTypeDef& handle)
    : handle_(&handle),
      config_{},
      value_(0U),
      last_error_{Status::not_ready, 0U, "DAC output is not initialized"},
      initialized_(false),
      running_(false),
      dma_running_(false)
{
}

Status DacOutput::init(const Config& config)
{
    const Status status = validate_config(config);
    if (status != Status::ok) {
        initialized_ = false;
        return status;
    }

    config_ = config;
    initialized_ = true;
    running_ = false;
    dma_running_ = false;

    const Status value_status = set_value(config_.initial_value);
    if (value_status != Status::ok) {
        initialized_ = false;
        return value_status;
    }

    if (config_.auto_start) {
        return start();
    }
    return set_error(Status::ok, "ok");
}

Status DacOutput::start()
{
    if (!initialized_) {
        return set_error(Status::not_ready, "DAC output is not initialized");
    }
    const HAL_StatusTypeDef status = HAL_DAC_Start(handle_, config_.channel);
    if (status != HAL_OK) {
        running_ = false;
        return map_hal_status(status, "HAL_DAC_Start failed");
    }
    running_ = true;
    return set_error(Status::ok, "ok");
}

Status DacOutput::stop()
{
    if (!initialized_) {
        return set_error(Status::not_ready, "DAC output is not initialized");
    }
    const HAL_StatusTypeDef status = HAL_DAC_Stop(handle_, config_.channel);
    if (status != HAL_OK) {
        return map_hal_status(status, "HAL_DAC_Stop failed");
    }
    running_ = false;
    return set_error(Status::ok, "ok");
}

Status DacOutput::set_value(std::uint32_t value)
{
    if (!initialized_) {
        return set_error(Status::not_ready, "DAC output is not initialized");
    }
    const Status value_status = validate_value(value, config_.alignment);
    if (value_status != Status::ok) {
        return value_status;
    }

    const HAL_StatusTypeDef status = HAL_DAC_SetValue(handle_, config_.channel, config_.alignment, value);
    if (status != HAL_OK) {
        return map_hal_status(status, "HAL_DAC_SetValue failed");
    }
    value_ = value;
    return set_error(Status::ok, "ok");
}

Status DacOutput::start_dma(const std::uint32_t* buffer, std::size_t length)
{
    if (!initialized_) {
        return set_error(Status::not_ready, "DAC output is not initialized");
    }
    if ((buffer == nullptr) || (length == 0U) ||
        (length > static_cast<std::size_t>(std::numeric_limits<std::uint32_t>::max()))) {
        return set_error(Status::invalid_argument, "DAC DMA buffer is invalid");
    }

    const HAL_StatusTypeDef status = HAL_DAC_Start_DMA(handle_,
                                                       config_.channel,
                                                       const_cast<std::uint32_t*>(buffer),
                                                       static_cast<std::uint32_t>(length),
                                                       config_.alignment);
    if (status != HAL_OK) {
        dma_running_ = false;
        return map_hal_status(status, "HAL_DAC_Start_DMA failed");
    }
    running_ = true;
    dma_running_ = true;
    return set_error(Status::ok, "ok");
}

Status DacOutput::stop_dma()
{
    if (!initialized_) {
        return set_error(Status::not_ready, "DAC output is not initialized");
    }
    const HAL_StatusTypeDef status = HAL_DAC_Stop_DMA(handle_, config_.channel);
    if (status != HAL_OK) {
        return map_hal_status(status, "HAL_DAC_Stop_DMA failed");
    }
    dma_running_ = false;
    running_ = false;
    return set_error(Status::ok, "ok");
}

std::uint32_t DacOutput::value() const
{
    return value_;
}

Error DacOutput::last_error() const
{
    return last_error_;
}

DAC_HandleTypeDef* DacOutput::native_handle() const
{
    return handle_;
}

Status DacOutput::validate_config(const Config& config)
{
    if ((handle_ == nullptr) || !is_valid_channel(config.channel) || !is_valid_alignment(config.alignment)) {
        return set_error(Status::invalid_argument, "DAC config is invalid");
    }
    return validate_value(config.initial_value, config.alignment);
}

Status DacOutput::validate_value(std::uint32_t value, std::uint32_t alignment) const
{
    if (alignment == DAC_ALIGN_8B_R) {
        return (value <= 0xFFU) ? set_error(Status::ok, "ok")
                                : set_error(Status::invalid_argument, "DAC 8-bit value must be <= 255");
    }
    return (value <= 0x0FFFU) ? set_error(Status::ok, "ok")
                              : set_error(Status::invalid_argument, "DAC 12-bit value must be <= 4095");
}

bool DacOutput::is_valid_channel(std::uint32_t channel) const
{
    if (channel == DAC_CHANNEL_1) {
        return true;
    }
#if defined(DAC_CHANNEL_2)
    if (channel == DAC_CHANNEL_2) {
        return true;
    }
#endif
    return false;
}

bool DacOutput::is_valid_alignment(std::uint32_t alignment) const
{
    return (alignment == DAC_ALIGN_8B_R) ||
           (alignment == DAC_ALIGN_12B_R) ||
           (alignment == DAC_ALIGN_12B_L);
}

Status DacOutput::set_error(Status status, const char* message, std::uint32_t hal_error)
{
    last_error_ = Error{status, hal_error, message};
    return status;
}

Status DacOutput::map_hal_status(HAL_StatusTypeDef status, const char* message)
{
    const std::uint32_t hal_error = (handle_ == nullptr) ? 0U : HAL_DAC_GetError(handle_);
    switch (status) {
    case HAL_OK:
        return set_error(Status::ok, "ok");
    case HAL_BUSY:
        return set_error(Status::busy, message, hal_error);
    case HAL_TIMEOUT:
        return set_error(Status::timeout, message, hal_error);
    case HAL_ERROR:
    default:
        return set_error(Status::hal_error, message, hal_error);
    }
}

}  // namespace bsp::stm32

#endif  // BSP_HAS_DAC
