#include "TSL1401.hpp"

#if DEVICE_HAS_TSL1401

namespace device {

TSL1401::TSL1401()
    : config_{},
      frame_{},
      last_error_{bsp::Status::not_ready, 0U, "TSL1401 is not initialized"},
      initialized_(false)
{
}

/**
 * @brief 构造 TSL1401 对象并保存配置，实际初始化由 init() 完成。
 */
TSL1401::TSL1401(const Config& config)
    : TSL1401()
{
    config_ = config;
}

/**
 * @brief 检查 CCD 配置，并把 ADC DMA 完成回调绑定到当前对象。
 */
bsp::Status TSL1401::init(const Config& config)
{
    const bsp::Status status = validate_config(config);
    if (status != bsp::Status::ok) {
        initialized_ = false;
        return status;
    }
    config_ = config;

    bsp::AdcDma::Config adc_config{};
    adc_config.buffer = config_.adc_buffer;
    adc_config.length = config_.adc_length;
    adc_config.trigger_timer = config_.trigger_timer;
    adc_config.start_timer = config_.start_adc_timer;
    adc_config.complete_callback = on_adc_complete;
    adc_config.complete_context = this;

    const bsp::Status adc_status = config_.adc->init(adc_config);
    if (adc_status != bsp::Status::ok) {
        initialized_ = false;
        return set_error(adc_status, "TSL1401 ADC DMA init failed", config_.adc->last_error().hal_error);
    }

    frame_ = Frame{};
    initialized_ = true;
    return set_error(bsp::Status::ok, "ok");
}

/**
 * @brief 输出 SI 脉冲，必要时手动输出 CLK，并启动 ADC DMA。
 */
bsp::Status TSL1401::start_capture()
{
    if (!initialized_) {
        return set_error(bsp::Status::not_ready, "TSL1401 is not initialized");
    }
    frame_.ready = false;
    pulse_si();
    if (config_.manual_clock) {
        for (std::size_t i = 0U; i < config_.adc_length; ++i) {
            pulse_clk();
        }
    }
    return config_.adc->start();
}

/**
 * @brief 将 ADC DMA 原始采样归一化为 128 个像素。
 */
bsp::Status TSL1401::update_from_adc(const std::uint32_t* samples, std::size_t length)
{
    if ((samples == nullptr) || (length < kPixelCount)) {
        return set_error(bsp::Status::invalid_argument, "TSL1401 ADC frame is invalid");
    }
    for (std::size_t i = 0U; i < kPixelCount; ++i) {
        frame_.pixel[i] = normalize_sample(samples[i]);
    }
    frame_.ready = true;
    frame_.sequence = frame_.sequence + 1U;
    return set_error(bsp::Status::ok, "ok");
}

const TSL1401::Frame& TSL1401::frame() const
{
    return frame_;
}

const std::uint16_t* TSL1401::pixels() const
{
    return frame_.pixel;
}

bool TSL1401::frame_ready() const
{
    return frame_.ready;
}

void TSL1401::clear_ready()
{
    frame_.ready = false;
}

bsp::Error TSL1401::last_error() const
{
    return last_error_;
}

/**
 * @brief ADC DMA 全缓冲完成回调入口。
 */
void TSL1401::on_adc_complete(bsp::AdcDma& adc, const std::uint32_t* data, std::size_t length, void* context)
{
    (void)adc;
    if (context == nullptr) {
        return;
    }
    static_cast<TSL1401*>(context)->update_from_adc(data, length);
}

/**
 * @brief 校验 ADC、缓冲区、SI/CLK 引脚和灰度标定范围。
 */
bsp::Status TSL1401::validate_config(const Config& config)
{
    if ((config.adc == nullptr) || (config.adc_buffer == nullptr) ||
        (config.adc_length < kPixelCount) ||
        (config.si == nullptr) || !config.si->is_valid()) {
        return set_error(bsp::Status::invalid_argument, "TSL1401 config is invalid");
    }
    if (config.manual_clock &&
        ((config.clk == nullptr) || !config.clk->is_valid())) {
        return set_error(bsp::Status::invalid_argument, "TSL1401 manual clock GPIO is invalid");
    }
    if (config.white_level <= config.black_level) {
        return set_error(bsp::Status::invalid_argument, "TSL1401 level range is invalid");
    }
    return set_error(bsp::Status::ok, "ok");
}

/**
 * @brief 产生一帧采样开始所需的 SI 脉冲。
 */
void TSL1401::pulse_si()
{
    (void)config_.si->set();
    if (config_.manual_clock) {
        pulse_clk();
    }
    (void)config_.si->reset();
}

/**
 * @brief 软件手动模式下翻转一次 CLK。
 */
void TSL1401::pulse_clk()
{
    if (!config_.manual_clock) {
        return;
    }
    (void)config_.clk->set();
    (void)config_.clk->reset();
}

/**
 * @brief 根据黑白电平把 ADC 采样归一化到 0~4095。
 */
std::uint16_t TSL1401::normalize_sample(std::uint32_t sample) const
{
    if (sample <= config_.black_level) {
        return 0U;
    }
    if (sample >= config_.white_level) {
        return 4095U;
    }
    const std::uint32_t span = static_cast<std::uint32_t>(config_.white_level - config_.black_level);
    return static_cast<std::uint16_t>(((sample - config_.black_level) * 4095U) / span);
}

bsp::Status TSL1401::set_error(bsp::Status status, const char* message, std::uint32_t hal_error)
{
    last_error_ = bsp::Error{status, hal_error, message};
    return status;
}

}  // namespace device

#endif  // DEVICE_HAS_TSL1401
