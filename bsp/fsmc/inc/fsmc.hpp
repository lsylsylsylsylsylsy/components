#ifndef BSP_FSMC_HPP_
#define BSP_FSMC_HPP_

#include "bsp_status.hpp"

#if __has_include("fsmc.h") || __has_include("fmc.h")
#define BSP_HAS_FSMC 1
#if __has_include("fsmc.h")
#include "fsmc.h"
#else
#include "fmc.h"
#endif

#include <cstddef>
#include <cstdint>

namespace bsp::stm32 {

/**
 * @brief FSMC/FMC 内存映射访问封装。
 */
class MemoryMappedBus {
public:
    struct Config {
        std::uintptr_t base_address = 0U; /**< 外部设备映射起始地址。*/
        std::size_t size = 0U;            /**< 可访问字节数，0 表示不检查上界。*/
    };

    MemoryMappedBus();
    explicit MemoryMappedBus(const Config& config);

    Status init(const Config& config);
    Status write8(std::size_t offset, std::uint8_t value);
    Status write16(std::size_t offset, std::uint16_t value);
    Status write32(std::size_t offset, std::uint32_t value);
    Status read8(std::size_t offset, std::uint8_t& value) const;
    Status read16(std::size_t offset, std::uint16_t& value) const;
    Status read32(std::size_t offset, std::uint32_t& value) const;
    Status write_buffer16(std::size_t offset, const std::uint16_t* data, std::size_t length);

    Error last_error() const;

private:
    Status validate_range(std::size_t offset, std::size_t width) const;
    Status set_error(Status status, const char* message, std::uint32_t hal_error = 0U) const;

    Config config_;
    mutable Error last_error_;
    bool initialized_;
};

}  // namespace bsp::stm32

namespace bsp {
using MemoryMappedBus = stm32::MemoryMappedBus;
}

#else
#define BSP_HAS_FSMC 0
#endif

#endif  // BSP_FSMC_HPP_
