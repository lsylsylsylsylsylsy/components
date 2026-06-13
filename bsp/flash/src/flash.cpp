#include "flash.hpp"

#if BSP_HAS_FLASH

#include <cstring>

namespace bsp::stm32 {

namespace {

constexpr std::uint32_t default_program_type()
{
#if defined(FLASH_TYPEPROGRAM_WORD)
    return FLASH_TYPEPROGRAM_WORD;
#elif defined(FLASH_TYPEPROGRAM_DOUBLEWORD)
    return FLASH_TYPEPROGRAM_DOUBLEWORD;
#elif defined(FLASH_TYPEPROGRAM_HALFWORD)
    return FLASH_TYPEPROGRAM_HALFWORD;
#else
    return 0U;
#endif
}

}  // namespace

FlashMemory::FlashMemory()
    : config_{},
      last_error_{Status::not_ready, 0U, "Flash memory is not initialized"},
      initialized_(false)
{
}

Status FlashMemory::init(const Config& config)
{
    config_ = config;
    initialized_ = true;
    return set_error(Status::ok, "ok");
}

Status FlashMemory::unlock()
{
    return map_hal_status(HAL_FLASH_Unlock(), "HAL_FLASH_Unlock failed");
}

Status FlashMemory::lock()
{
    return map_hal_status(HAL_FLASH_Lock(), "HAL_FLASH_Lock failed");
}

Status FlashMemory::erase(std::uint32_t address, std::size_t length)
{
    if (!initialized_) {
        return set_error(Status::not_ready, "Flash memory is not initialized");
    }
    if ((config_.erase_callback == nullptr) || (length == 0U)) {
        return set_error(Status::invalid_argument, "Flash erase callback or range is invalid");
    }

    Status status = unlock();
    if (status != Status::ok) {
        return status;
    }
    status = config_.erase_callback(address, length, config_.erase_context);
    if (config_.auto_lock) {
        (void)lock();
    }
    return set_error(status, (status == Status::ok) ? "ok" : "Flash erase callback failed");
}

Status FlashMemory::program_word(std::uint32_t address, std::uint32_t value)
{
    if (!initialized_) {
        return set_error(Status::not_ready, "Flash memory is not initialized");
    }
    if ((address & 0x03U) != 0U) {
        return set_error(Status::invalid_argument, "Flash program address must be word aligned");
    }

    Status status = unlock();
    if (status != Status::ok) {
        return status;
    }
    const HAL_StatusTypeDef hal_status = HAL_FLASH_Program(default_program_type(), address, value);
    if (config_.auto_lock) {
        (void)lock();
    }
    return map_hal_status(hal_status, "HAL_FLASH_Program failed");
}

Status FlashMemory::program_words(std::uint32_t address, const std::uint32_t* data, std::size_t word_count)
{
    if ((data == nullptr) || (word_count == 0U)) {
        return set_error(Status::invalid_argument, "Flash program buffer is invalid");
    }
    for (std::size_t i = 0U; i < word_count; ++i) {
        const Status status = program_word(address + static_cast<std::uint32_t>(i * sizeof(std::uint32_t)), data[i]);
        if (status != Status::ok) {
            return status;
        }
    }
    return set_error(Status::ok, "ok");
}

std::uint32_t FlashMemory::read_word(std::uint32_t address) const
{
    return *reinterpret_cast<const volatile std::uint32_t*>(address);
}

Error FlashMemory::last_error() const
{
    return last_error_;
}

Status FlashMemory::set_error(Status status, const char* message, std::uint32_t hal_error)
{
    last_error_ = Error{status, hal_error, message};
    return status;
}

Status FlashMemory::map_hal_status(HAL_StatusTypeDef status, const char* message)
{
    switch (status) {
    case HAL_OK:
        return set_error(Status::ok, "ok");
    case HAL_BUSY:
        return set_error(Status::busy, message);
    case HAL_TIMEOUT:
        return set_error(Status::timeout, message);
    case HAL_ERROR:
    default:
        return set_error(Status::hal_error, message);
    }
}

EepromEmulator::EepromEmulator()
    : config_{},
      last_error_{Status::not_ready, 0U, "EEPROM emulator is not initialized"},
      initialized_(false)
{
}

Status EepromEmulator::init(const Config& config)
{
    if ((config.flash == nullptr) || (config.base_address == 0U) || (config.size == 0U)) {
        initialized_ = false;
        return set_error(Status::invalid_argument, "EEPROM emulator config is invalid");
    }
    config_ = config;
    initialized_ = true;
    return set_error(Status::ok, "ok");
}

Status EepromEmulator::format()
{
    if (!initialized_) {
        return set_error(Status::not_ready, "EEPROM emulator is not initialized");
    }
    const Status status = config_.flash->erase(config_.base_address, config_.size);
    return set_error(status, (status == Status::ok) ? "ok" : "EEPROM format failed",
                     config_.flash->last_error().hal_error);
}

Status EepromEmulator::write_bytes(std::size_t offset, const void* data, std::size_t length)
{
    if (!initialized_) {
        return set_error(Status::not_ready, "EEPROM emulator is not initialized");
    }
    if (data == nullptr) {
        return set_error(Status::invalid_argument, "EEPROM write data is null");
    }
    Status status = validate_range(offset, length);
    if (status != Status::ok) {
        return status;
    }
    if (config_.erase_before_write) {
        status = format();
        if (status != Status::ok) {
            return status;
        }
    }

    const std::uint8_t* bytes = static_cast<const std::uint8_t*>(data);
    std::uint32_t word = 0xFFFFFFFFU;
    for (std::size_t i = 0U; i < length; i += sizeof(std::uint32_t)) {
        word = 0xFFFFFFFFU;
        const std::size_t copy_count = ((length - i) < sizeof(std::uint32_t)) ? (length - i) : sizeof(std::uint32_t);
        std::memcpy(&word, &bytes[i], copy_count);
        status = config_.flash->program_word(config_.base_address + static_cast<std::uint32_t>(offset + i), word);
        if (status != Status::ok) {
            return set_error(status, "EEPROM program failed", config_.flash->last_error().hal_error);
        }
    }
    return set_error(Status::ok, "ok");
}

Status EepromEmulator::read_bytes(std::size_t offset, void* data, std::size_t length) const
{
    if (!initialized_) {
        return set_error(Status::not_ready, "EEPROM emulator is not initialized");
    }
    if (data == nullptr) {
        return set_error(Status::invalid_argument, "EEPROM read data is null");
    }
    Status status = validate_range(offset, length);
    if (status != Status::ok) {
        return status;
    }
    const void* source = reinterpret_cast<const void*>(config_.base_address + offset);
    std::memcpy(data, source, length);
    return set_error(Status::ok, "ok");
}

Error EepromEmulator::last_error() const
{
    return last_error_;
}

Status EepromEmulator::validate_range(std::size_t offset, std::size_t length) const
{
    if ((length == 0U) || (offset >= config_.size) || (length > (config_.size - offset))) {
        return set_error(Status::invalid_argument, "EEPROM range is invalid");
    }
    if ((offset & 0x03U) != 0U) {
        return set_error(Status::invalid_argument, "EEPROM offset must be word aligned");
    }
    return set_error(Status::ok, "ok");
}

Status EepromEmulator::set_error(Status status, const char* message, std::uint32_t hal_error) const
{
    last_error_ = Error{status, hal_error, message};
    return status;
}

}  // namespace bsp::stm32

#endif  // BSP_HAS_FLASH
