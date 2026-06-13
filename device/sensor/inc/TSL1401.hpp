#ifndef DEVICE_TSL1401_HPP_
#define DEVICE_TSL1401_HPP_

#include "adc_dma.hpp"
#include "bsp_status.hpp"
#include "gpio.hpp"

#if BSP_HAS_ADC_DMA && BSP_HAS_GPIO
#define DEVICE_HAS_TSL1401 1

#include <cstddef>
#include <cstdint>

namespace device {

/**
 * @brief TSL1401 128 像素线性 CCD 设备封装。
 *
 * 设备层只依赖 BSP ADC DMA 和 GPIO 抽象。ADC 触发 TIM 仍由 AdcDma 的
 * BSP 配置承接，迁移平台时重写 AdcDma 即可。
 */
class TSL1401 {
public:
    static constexpr std::size_t kPixelCount = 128U;

    struct Config {
        bsp::AdcDma* adc = nullptr;
        std::uint32_t* adc_buffer = nullptr;
        std::size_t adc_length = kPixelCount;
        TIM_HandleTypeDef* trigger_timer = nullptr;
        bsp::GpioPin* si = nullptr;
        bsp::GpioPin* clk = nullptr;
        bool manual_clock = false;
        bool start_adc_timer = true;
        std::uint16_t black_level = 0U;
        std::uint16_t white_level = 4095U;
    };

    struct Frame {
        std::uint16_t pixel[kPixelCount]{};
        bool ready = false;
        std::uint32_t sequence = 0U;
    };

    TSL1401();
    explicit TSL1401(const Config& config);

    bsp::Status init(const Config& config);
    bsp::Status start_capture();
    bsp::Status update_from_adc(const std::uint32_t* samples, std::size_t length);

    const Frame& frame() const;
    const std::uint16_t* pixels() const;
    bool frame_ready() const;
    void clear_ready();
    bsp::Error last_error() const;

private:
    static void on_adc_complete(bsp::AdcDma& adc, const std::uint32_t* data, std::size_t length, void* context);

    bsp::Status validate_config(const Config& config);
    void pulse_si();
    void pulse_clk();
    std::uint16_t normalize_sample(std::uint32_t sample) const;
    bsp::Status set_error(bsp::Status status, const char* message, std::uint32_t hal_error = 0U);

    Config config_;
    Frame frame_;
    bsp::Error last_error_;
    bool initialized_;
};

}  // namespace device

#else
#define DEVICE_HAS_TSL1401 0
#endif

#endif  // DEVICE_TSL1401_HPP_
