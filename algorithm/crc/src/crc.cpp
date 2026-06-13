#include "crc.hpp"

namespace algorithm {

SoftwareCrc::SoftwareCrc(const CrcConfig& config)
    : config_(config),
      current_(config.initial)
{
}

void SoftwareCrc::reset()
{
    current_ = config_.initial & mask();
}

void SoftwareCrc::update(const void* data, std::size_t length)
{
    if ((data == nullptr) || (length == 0U) || (config_.width == 0U) || (config_.width > 32U)) {
        return;
    }

    const std::uint8_t* bytes = static_cast<const std::uint8_t*>(data);
    const std::uint32_t crc_mask = mask();
    const std::uint32_t crc_top_bit = top_bit();

    for (std::size_t i = 0U; i < length; ++i) {
        std::uint8_t byte = bytes[i];
        if (config_.reflect_input) {
            byte = static_cast<std::uint8_t>(reflect(byte, 8U));
        }
        for (std::uint8_t bit = 0U; bit < 8U; ++bit) {
            if ((byte & (0x80U >> bit)) != 0U) {
                current_ ^= crc_top_bit;
            }
            if ((current_ & crc_top_bit) != 0U) {
                current_ = (current_ << 1U) ^ config_.polynomial;
            } else {
                current_ <<= 1U;
            }
            current_ &= crc_mask;
        }
    }
}

std::uint32_t SoftwareCrc::value() const
{
    std::uint32_t result = current_ & mask();
    if (config_.reflect_output) {
        result = reflect(result, config_.width);
    }
    return (result ^ config_.xor_out) & mask();
}

std::uint32_t SoftwareCrc::compute(const void* data, std::size_t length)
{
    reset();
    update(data, length);
    return value();
}

std::uint32_t SoftwareCrc::mask() const
{
    if (config_.width >= 32U) {
        return 0xFFFFFFFFU;
    }
    return (1UL << config_.width) - 1UL;
}

std::uint32_t SoftwareCrc::top_bit() const
{
    return 1UL << (config_.width - 1U);
}

std::uint32_t SoftwareCrc::reflect(std::uint32_t value, std::uint8_t width) const
{
    std::uint32_t reflected = 0U;
    for (std::uint8_t i = 0U; i < width; ++i) {
        if ((value & 0x01U) != 0U) {
            reflected |= 1UL << ((width - 1U) - i);
        }
        value >>= 1U;
    }
    return reflected;
}

std::uint32_t crc32(const void* data, std::size_t length)
{
    SoftwareCrc crc(CrcConfig{32U, 0x04C11DB7U, 0xFFFFFFFFU, 0xFFFFFFFFU, true, true});
    return crc.compute(data, length);
}

std::uint16_t crc16_ccitt_false(const void* data, std::size_t length)
{
    SoftwareCrc crc(CrcConfig{16U, 0x1021U, 0xFFFFU, 0x0000U, false, false});
    return static_cast<std::uint16_t>(crc.compute(data, length));
}

std::uint16_t crc16_modbus(const void* data, std::size_t length)
{
    SoftwareCrc crc(CrcConfig{16U, 0x8005U, 0xFFFFU, 0x0000U, true, true});
    return static_cast<std::uint16_t>(crc.compute(data, length));
}

}  // namespace algorithm
