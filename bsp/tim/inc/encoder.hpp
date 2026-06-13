#ifndef BSP_ENCODER_HPP_
#define BSP_ENCODER_HPP_

#include "bsp_status.hpp"

#if __has_include("tim.h")
#define BSP_HAS_ENCODER 1
#include "tim.h"

#include <cstdint>

namespace bsp::stm32 {

/**
 * @brief STM32 TIM 编码器模式封装，提供计数、清零和增量读取能力。
 */
class Encoder {
public:
    struct Config {
        TIM_HandleTypeDef* timer = nullptr;       /**< CubeMX 生成的编码器 TIM 句柄。*/
        std::int32_t counts_per_revolution = 0;   /**< 一圈对应的计数值，用于 position_rad()。*/
        bool auto_start = true;                   /**< init 后是否自动启动编码器计数。*/
    };

    Encoder();

    Status init(const Config& config);
    Status start();
    Status stop();
    Status reset(std::int32_t value = 0);

    std::int32_t count() const;
    std::int32_t delta_count();
    float position_rad() const;

    Error last_error() const;
    TIM_HandleTypeDef* native_handle() const;

private:
    Status validate_config(const Config& config);
    Status set_error(Status status, const char* message, std::uint32_t hal_error = 0U);

    Config config_;
    std::int32_t last_count_;
    Error last_error_;
    bool initialized_;
};

}  // namespace bsp::stm32

namespace bsp {
using Encoder = stm32::Encoder;
}

#else
#define BSP_HAS_ENCODER 0
#endif

#endif  // BSP_ENCODER_HPP_
