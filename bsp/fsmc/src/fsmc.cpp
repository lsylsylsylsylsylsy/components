#include "fsmc.hpp"

#if BSP_HAS_FSMC

namespace bsp::stm32 {

MemoryMappedBus::MemoryMappedBus()
    : config_{},
      last_error_{Status::not_ready, 0U, "Memory mapped bus is not initialized"},
      initialized_(false)
{
}

MemoryMappedBus::MemoryMappedBus(const Config& config)
    : MemoryMappedBus()
{
    (void)init(config);
}

Status MemoryMappedBus::init(const Config& config)
{
    if (config.base_address == 0U) {
        initialized_ = false;
        return set_error(Status::invalid_argument, "Memory mapped base address is invalid");
    }
    config_ = config;
    initialized_ = true;
    return set_error(Status::ok, "ok");
}

Status MemoryMappedBus::write8(std::size_t offset, std::uint8_t value)
{
    Status status = validate_range(offset, sizeof(value));
    if (status != Status::ok) {
        return status;
    }
    *reinterpret_cast<volatile std::uint8_t*>(config_.base_address + offset) = value;
    return set_error(Status::ok, "ok");
}

Status MemoryMappedBus::write16(std::size_t offset, std::uint16_t value)
{
    Status status = validate_range(offset, sizeof(value));
    if (status != Status::ok) {
        return status;
    }
    *reinterpret_cast<volatile std::uint16_t*>(config_.base_address + offset) = value;
    return set_error(Status::ok, "ok");
}

Status MemoryMappedBus::write32(std::size_t offset, std::uint32_t value)
{
    Status status = validate_range(offset, sizeof(value));
    if (status != Status::ok) {
        return status;
    }
    *reinterpret_cast<volatile std::uint32_t*>(config_.base_address + offset) = value;
    return set_error(Status::ok, "ok");
}

Status MemoryMappedBus::read8(std::size_t offset, std::uint8_t& value) const
{
    Status status = validate_range(offset, sizeof(value));
    if (status != Status::ok) {
        return status;
    }
    value = *reinterpret_cast<volatile const std::uint8_t*>(config_.base_address + offset);
    return set_error(Status::ok, "ok");
}

Status MemoryMappedBus::read16(std::size_t offset, std::uint16_t& value) const
{
    Status status = validate_range(offset, sizeof(value));
    if (status != Status::ok) {
        return status;
    }
    value = *reinterpret_cast<volatile const std::uint16_t*>(config_.base_address + offset);
    return set_error(Status::ok, "ok");
}

Status MemoryMappedBus::read32(std::size_t offset, std::uint32_t& value) const
{
    Status status = validate_range(offset, sizeof(value));
    if (status != Status::ok) {
        return status;
    }
    value = *reinterpret_cast<volatile const std::uint32_t*>(config_.base_address + offset);
    return set_error(Status::ok, "ok");
}

Status MemoryMappedBus::write_buffer16(std::size_t offset, const std::uint16_t* data, std::size_t length)
{
    if ((data == nullptr) || (length == 0U)) {
        return set_error(Status::invalid_argument, "Memory mapped buffer is invalid");
    }
    Status status = validate_range(offset, length * sizeof(std::uint16_t));
    if (status != Status::ok) {
        return status;
    }
    volatile std::uint16_t* target = reinterpret_cast<volatile std::uint16_t*>(config_.base_address + offset);
    for (std::size_t i = 0U; i < length; ++i) {
        target[i] = data[i];
    }
    return set_error(Status::ok, "ok");
}

Error MemoryMappedBus::last_error() const
{
    return last_error_;
}

Status MemoryMappedBus::validate_range(std::size_t offset, std::size_t width) const
{
    if (!initialized_) {
        return set_error(Status::not_ready, "Memory mapped bus is not initialized");
    }
    if ((width == 0U) || ((config_.size != 0U) && ((offset >= config_.size) || (width > (config_.size - offset))))) {
        return set_error(Status::invalid_argument, "Memory mapped range is invalid");
    }
    return set_error(Status::ok, "ok");
}

Status MemoryMappedBus::set_error(Status status, const char* message, std::uint32_t hal_error) const
{
    last_error_ = Error{status, hal_error, message};
    return status;
}

}  // namespace bsp::stm32

#endif  // BSP_HAS_FSMC
