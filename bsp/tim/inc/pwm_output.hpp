#ifndef BSP_PWM_OUTPUT_HPP_
#define BSP_PWM_OUTPUT_HPP_

#include "bsp_status.hpp"

#if __has_include("tim.h")
#define BSP_HAS_PWM_OUTPUT 1
#include "tim.h"

#include <cstdint>

namespace bsp::stm32 {

/**
 * @brief STM32 TIM PWM 输出通道封装，供舵机、电机调速等设备层复用。
 */
class PwmOutput {
public:
    struct Config {
        TIM_HandleTypeDef* timer = nullptr;       /**< CubeMX 生成的 TIM 句柄。*/
        std::uint32_t channel = 0U;               /**< HAL TIM_CHANNEL_x。*/
        std::uint32_t timer_tick_hz = 1000000U;   /**< TIM 计数频率，默认 1MHz。*/
        std::uint32_t period_us = 20000U;         /**< PWM 周期，单位 us，舵机常用 20000us。*/
        std::uint32_t initial_pulse_us = 0U;      /**< init 后写入的初始高电平宽度。*/
        bool auto_start = true;                   /**< init 后是否自动启动 PWM 输出。*/
    };

    PwmOutput();

    Status init(const Config& config);
    Status start();
    Status stop();
    Status set_pulse_us(std::uint32_t pulse_us);
    Status set_duty(float duty);

    std::uint32_t pulse_us() const;
    Error last_error() const;
    TIM_HandleTypeDef* native_handle() const;

private:
    Status validate_config(const Config& config);
    std::uint32_t us_to_ticks(std::uint32_t value_us) const;
    Status set_error(Status status, const char* message, std::uint32_t hal_error = 0U);

    Config config_;
    std::uint32_t pulse_us_;
    Error last_error_;
    bool initialized_;
};

}  // namespace bsp::stm32

namespace bsp {
using PwmOutput = stm32::PwmOutput;
}

#else
#define BSP_HAS_PWM_OUTPUT 0
#endif

#endif  // BSP_PWM_OUTPUT_HPP_
