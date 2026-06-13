#ifndef BSP_TIMER_INTERRUPT_HPP_
#define BSP_TIMER_INTERRUPT_HPP_

#include "bsp_status.hpp"

#if __has_include("tim.h")
#define BSP_HAS_TIMER_INTERRUPT 1
#include "tim.h"

#include <cstddef>
#include <cstdint>

namespace bsp::stm32 {

/**
 * @brief STM32 TIM 更新中断封装，用于周期任务或软件定时。
 */
class TimerInterrupt {
public:
    using Callback = void (*)(TimerInterrupt& timer, void* context);

    struct Config {
        Callback callback = nullptr; /**< HAL_TIM_PeriodElapsedCallback 触发后的用户回调。*/
        void* context = nullptr;     /**< 用户上下文。*/
        bool auto_start = true;      /**< init 后是否自动启动 TIM update interrupt。*/
    };

    explicit TimerInterrupt(TIM_HandleTypeDef& handle);

    Status init(const Config& config);
    Status start();
    Status stop();
    Error last_error() const;
    TIM_HandleTypeDef* native_handle() const;

    static TimerInterrupt* from_handle(TIM_HandleTypeDef* handle);
    void handle_elapsed();

private:
    static constexpr std::size_t kMaxInstances = 8U;

    Status register_instance();
    Status set_error(Status status, const char* message, std::uint32_t hal_error = 0U);

    TIM_HandleTypeDef* handle_;
    Config config_;
    Error last_error_;
    bool initialized_;
    bool running_;

    static TimerInterrupt* instances_[kMaxInstances];
};

}  // namespace bsp::stm32

namespace bsp {
using TimerInterrupt = stm32::TimerInterrupt;
}

#else
#define BSP_HAS_TIMER_INTERRUPT 0
#endif

#endif  // BSP_TIMER_INTERRUPT_HPP_
