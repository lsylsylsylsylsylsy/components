#ifndef ALGORITHM_CRC_HPP_
#define ALGORITHM_CRC_HPP_

#include <cstddef>
#include <cstdint>

namespace algorithm {

struct CrcConfig {
    std::uint8_t width = 32U;              /**< CRC 位宽，支持 1 到 32。*/
    std::uint32_t polynomial = 0x04C11DB7U;/**< 未反射形式多项式。*/
    std::uint32_t initial = 0xFFFFFFFFU;   /**< 初始值。*/
    std::uint32_t xor_out = 0xFFFFFFFFU;   /**< 输出异或值。*/
    bool reflect_input = true;             /**< 是否反射输入字节。*/
    bool reflect_output = true;            /**< 是否反射输出 CRC。*/
};

class SoftwareCrc {
public:
    explicit SoftwareCrc(const CrcConfig& config = CrcConfig{});

    void reset();
    void update(const void* data, std::size_t length);
    std::uint32_t value() const;
    std::uint32_t compute(const void* data, std::size_t length);

private:
    std::uint32_t mask() const;
    std::uint32_t top_bit() const;
    std::uint32_t reflect(std::uint32_t value, std::uint8_t width) const;

    CrcConfig config_;
    std::uint32_t current_;
};

std::uint32_t crc32(const void* data, std::size_t length);
std::uint16_t crc16_ccitt_false(const void* data, std::size_t length);
std::uint16_t crc16_modbus(const void* data, std::size_t length);

}  // namespace algorithm

#if __has_include("crc.h")
#define ALGORITHM_HAS_STM32_HARDWARE_CRC 1
#include "crc.h"

namespace algorithm::stm32 {

class HardwareCrc {
public:
    explicit HardwareCrc(CRC_HandleTypeDef& handle) : handle_(&handle) {}

    std::uint32_t calculate(const std::uint32_t* data, std::size_t word_count)
    {
        return HAL_CRC_Calculate(handle_, const_cast<std::uint32_t*>(data), static_cast<std::uint32_t>(word_count));
    }

    std::uint32_t accumulate(const std::uint32_t* data, std::size_t word_count)
    {
        return HAL_CRC_Accumulate(handle_, const_cast<std::uint32_t*>(data), static_cast<std::uint32_t>(word_count));
    }

    CRC_HandleTypeDef* native_handle() const { return handle_; }

private:
    CRC_HandleTypeDef* handle_;
};

}  // namespace algorithm::stm32
#else
#define ALGORITHM_HAS_STM32_HARDWARE_CRC 0
#endif

#endif  // ALGORITHM_CRC_HPP_
