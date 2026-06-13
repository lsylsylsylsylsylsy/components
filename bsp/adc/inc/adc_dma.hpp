#ifndef BSP_ADC_DMA_HPP_
#define BSP_ADC_DMA_HPP_

#include "bsp_status.hpp"

#if __has_include("adc.h") && __has_include("tim.h")
#define BSP_HAS_ADC_DMA 1
#include "adc.h"
#include "tim.h"

#include <cstddef>
#include <cstdint>

namespace bsp::stm32 {

/**
 * @brief TIM 触发 ADC + DMA 采样管理类。
 *
 * CubeMX 负责配置 ADC 外部触发、DMA 通道和触发定时器；本类负责保存 DMA
 * 缓冲区、启动/停止采样，并在 HAL DMA 半满/满回调中分发采样数据。
 */
class AdcDma {
public:
    /**
     * @brief ADC DMA 采样回调。
     *
     * @param adc 触发回调的 ADC DMA 对象。
     * @param data DMA 缓冲区首地址。
     * @param length 当前可用采样点数。
     * @param context 用户上下文指针。
     */
    using SampleCallback = void (*)(AdcDma& adc, const std::uint32_t* data, std::size_t length, void* context);

    /**
     * @brief ADC 错误回调。
     */
    using ErrorCallback = void (*)(AdcDma& adc, const Error& error, void* context);

    /**
     * @brief ADC DMA 初始化配置。
     */
    struct Config {
        std::uint32_t* buffer = nullptr;       /**< DMA 写入的 ADC 采样缓冲区。 */
        std::size_t length = 0U;               /**< 缓冲区采样点数量。 */
        TIM_HandleTypeDef* trigger_timer = nullptr; /**< 触发 ADC 的 TIM，可为空。 */
        bool start_timer = true;               /**< start() 时是否同步启动触发 TIM。 */
        bool circular = true;                  /**< 记录期望模式，实际循环模式由 CubeMX DMA 配置决定。 */
        SampleCallback half_callback = nullptr;     /**< DMA 半缓冲完成回调。 */
        void* half_context = nullptr;               /**< 半缓冲回调上下文。 */
        SampleCallback complete_callback = nullptr; /**< DMA 全缓冲完成回调。 */
        void* complete_context = nullptr;           /**< 全缓冲回调上下文。 */
        ErrorCallback error_callback = nullptr;     /**< ADC 错误回调。 */
        void* error_context = nullptr;              /**< 错误回调上下文。 */
    };

    /**
     * @brief 绑定 CubeMX 生成的 ADC 句柄。
     */
    explicit AdcDma(ADC_HandleTypeDef& handle);

    /** @brief 保存配置并检查缓冲区合法性。 */
    Status init(const Config& config);

    /** @brief 启动触发 TIM 和 ADC DMA。 */
    Status start();

    /** @brief 停止 ADC DMA，并按配置停止触发 TIM。 */
    Status stop();

    /** @brief 先停止再重新启动一次采样。 */
    Status restart();

    /** @brief 获取 DMA 缓冲区可写指针。 */
    std::uint32_t* data();

    /** @brief 获取 DMA 缓冲区只读指针。 */
    const std::uint32_t* data() const;

    /** @brief 获取 DMA 缓冲区长度。 */
    std::size_t length() const;

    /** @brief 获取最近一次错误。 */
    Error last_error() const;

    /** @brief 获取底层 HAL ADC 句柄。 */
    ADC_HandleTypeDef* native_handle() const;

    /** @brief 根据 HAL ADC 句柄查找已注册对象。 */
    static AdcDma* from_handle(ADC_HandleTypeDef* handle);

    /** @brief HAL 半缓冲完成事件入口。 */
    void handle_half_complete();

    /** @brief HAL 全缓冲完成事件入口。 */
    void handle_complete();

    /** @brief HAL 错误事件入口。 */
    void handle_error();

private:
    static constexpr std::size_t kMaxInstances = 4U;

    Status register_instance();
    Status validate_config(const Config& config);
    Status set_error(Status status, const char* message, std::uint32_t hal_error = 0U);
    Status map_hal_status(HAL_StatusTypeDef status, const char* message);

    ADC_HandleTypeDef* handle_;
    Config config_;
    Error last_error_;
    bool initialized_;
    bool running_;

    static AdcDma* instances_[kMaxInstances];
};

}  // namespace bsp::stm32

namespace bsp {
using AdcDma = stm32::AdcDma;
}

#else
#define BSP_HAS_ADC_DMA 0
#endif

#endif  // BSP_ADC_DMA_HPP_
