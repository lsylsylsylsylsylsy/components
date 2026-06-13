#ifndef BSP_SDIO_HPP_
#define BSP_SDIO_HPP_

#include "bsp_status.hpp"

#if __has_include("sdio.h") || __has_include("sdmmc.h")
#define BSP_HAS_SDIO 1
#if __has_include("sdio.h")
#include "sdio.h"
#else
#include "sdmmc.h"
#endif

#include <cstdint>

namespace bsp::stm32 {

/**
 * @brief SDIO/SDMMC SD 卡块设备封装。
 */
class SdBlockDevice {
public:
    explicit SdBlockDevice(SD_HandleTypeDef& handle);

    Status read_blocks(std::uint8_t* data, std::uint32_t block_address, std::uint32_t block_count,
                       std::uint32_t timeout_ms = kDefaultTimeoutMs);
    Status write_blocks(const std::uint8_t* data, std::uint32_t block_address, std::uint32_t block_count,
                        std::uint32_t timeout_ms = kDefaultTimeoutMs);
    Status erase(std::uint32_t start_block, std::uint32_t end_block);
    Status get_card_info(HAL_SD_CardInfoTypeDef& info);
    Error last_error() const;
    SD_HandleTypeDef* native_handle() const;

private:
    Status validate_blocks(const void* data, std::uint32_t block_count) const;
    Status set_error(Status status, const char* message, std::uint32_t hal_error = 0U);
    Status map_hal_status(HAL_StatusTypeDef status, const char* message);

    SD_HandleTypeDef* handle_;
    Error last_error_;
};

}  // namespace bsp::stm32

namespace bsp {
using SdBlockDevice = stm32::SdBlockDevice;
}

#else
#define BSP_HAS_SDIO 0
#endif

#endif  // BSP_SDIO_HPP_
