#ifndef BSP_DAC_HPP_
#define BSP_DAC_HPP_

#include "bsp_status.hpp"

#if __has_include("dac.h")
#define BSP_HAS_DAC 1
#include "dac.h"

#include <cstddef>
#include <cstdint>

namespace bsp::stm32 {

/**
 * @brief STM32 DAC 输出封装，支持单点电压输出和 DMA 波形输出。
 */
class DacOutput {
public:
    struct Config {
        std::uint32_t channel = DAC_CHANNEL_1;       /**< DAC_CHANNEL_1 或 DAC_CHANNEL_2。*/
        std::uint32_t alignment = DAC_ALIGN_12B_R;   /**< DAC_ALIGN_8B_R、DAC_ALIGN_12B_R 或 DAC_ALIGN_12B_L。*/
        std::uint32_t initial_value = 0U;            /**< init 时写入的初始码值。*/
        bool auto_start = true;                      /**< init 后是否自动启动 DAC 通道。*/
    };

    explicit DacOutput(DAC_HandleTypeDef& handle);

    Status init(const Config& config);
    Status start();
    Status stop();
    Status set_value(std::uint32_t value);
    Status start_dma(const std::uint32_t* buffer, std::size_t length);
    Status stop_dma();

    std::uint32_t value() const;
    Error last_error() const;
    DAC_HandleTypeDef* native_handle() const;

private:
    Status validate_config(const Config& config);
    Status validate_value(std::uint32_t value, std::uint32_t alignment) const;
    bool is_valid_channel(std::uint32_t channel) const;
    bool is_valid_alignment(std::uint32_t alignment) const;
    Status set_error(Status status, const char* message, std::uint32_t hal_error = 0U);
    Status map_hal_status(HAL_StatusTypeDef status, const char* message);

    DAC_HandleTypeDef* handle_;
    Config config_;
    std::uint32_t value_;
    Error last_error_;
    bool initialized_;
    bool running_;
    bool dma_running_;
};

}  // namespace bsp::stm32

namespace bsp {
using DacOutput = stm32::DacOutput;
}

#else
#define BSP_HAS_DAC 0
#endif

#endif  // BSP_DAC_HPP_
