#include "adc_dma.hpp"

#if BSP_HAS_ADC_DMA

namespace bsp::stm32 {

AdcDma* AdcDma::instances_[AdcDma::kMaxInstances] = {nullptr};

/**
 * @brief 构造 ADC DMA 对象并注册到 HAL 句柄查找表。
 */
AdcDma::AdcDma(ADC_HandleTypeDef& handle)
    : handle_(&handle),
      config_{},
      last_error_{Status::not_ready, 0U, "ADC DMA is not initialized"},
      initialized_(false),
      running_(false)
{
    (void)register_instance();
}

/**
 * @brief 保存 ADC DMA 配置，检查缓冲区和长度。
 */
Status AdcDma::init(const Config& config)
{
    const Status status = validate_config(config);
    if (status != Status::ok) {
        initialized_ = false;
        return status;
    }
    config_ = config;
    initialized_ = true;
    running_ = false;
    return set_error(Status::ok, "ok");
}

/**
 * @brief 启动触发定时器和 ADC DMA。
 */
Status AdcDma::start()
{
    if (!initialized_) {
        return set_error(Status::not_ready, "ADC DMA is not initialized");
    }

    if (config_.trigger_timer != nullptr && config_.start_timer) {
        const HAL_StatusTypeDef timer_status = HAL_TIM_Base_Start(config_.trigger_timer);
        if (timer_status != HAL_OK) {
            return set_error(Status::hal_error, "HAL_TIM_Base_Start failed");
        }
    }

    const HAL_StatusTypeDef status = HAL_ADC_Start_DMA(handle_,
                                                       config_.buffer,
                                                       static_cast<std::uint32_t>(config_.length));
    if (status != HAL_OK) {
        running_ = false;
        return map_hal_status(status, "HAL_ADC_Start_DMA failed");
    }
    running_ = true;
    return set_error(Status::ok, "ok");
}

/**
 * @brief 停止 ADC DMA，并按配置停止触发定时器。
 */
Status AdcDma::stop()
{
    if (!initialized_) {
        return set_error(Status::not_ready, "ADC DMA is not initialized");
    }

    const HAL_StatusTypeDef adc_status = HAL_ADC_Stop_DMA(handle_);
    if (config_.trigger_timer != nullptr && config_.start_timer) {
        (void)HAL_TIM_Base_Stop(config_.trigger_timer);
    }
    running_ = false;
    return map_hal_status(adc_status, "HAL_ADC_Stop_DMA failed");
}

/**
 * @brief 重新启动一轮 ADC DMA 采样。
 */
Status AdcDma::restart()
{
    Status status = stop();
    if (status != Status::ok) {
        return status;
    }
    return start();
}

std::uint32_t* AdcDma::data() { return config_.buffer; }
const std::uint32_t* AdcDma::data() const { return config_.buffer; }
std::size_t AdcDma::length() const { return config_.length; }
Error AdcDma::last_error() const { return last_error_; }
ADC_HandleTypeDef* AdcDma::native_handle() const { return handle_; }

AdcDma* AdcDma::from_handle(ADC_HandleTypeDef* handle)
{
    if (handle == nullptr) {
        return nullptr;
    }
    for (AdcDma* instance : instances_) {
        if ((instance != nullptr) && (instance->handle_ == handle)) {
            return instance;
        }
    }
    return nullptr;
}

/**
 * @brief DMA 半缓冲完成后分发给用户回调。
 */
void AdcDma::handle_half_complete()
{
    set_error(Status::ok, "ok");
    if (config_.half_callback != nullptr) {
        config_.half_callback(*this, config_.buffer, config_.length / 2U, config_.half_context);
    }
}

/**
 * @brief DMA 全缓冲完成后分发给用户回调。
 */
void AdcDma::handle_complete()
{
    set_error(Status::ok, "ok");
    if (config_.complete_callback != nullptr) {
        config_.complete_callback(*this, config_.buffer, config_.length, config_.complete_context);
    }
}

/**
 * @brief 捕获 ADC HAL 错误并通知用户回调。
 */
void AdcDma::handle_error()
{
    running_ = false;
    set_error(Status::hal_error, "ADC HAL error", HAL_ADC_GetError(handle_));
    if (config_.error_callback != nullptr) {
        config_.error_callback(*this, last_error_, config_.error_context);
    }
}

/**
 * @brief 将当前对象加入静态注册表，供 HAL 回调反查。
 */
Status AdcDma::register_instance()
{
    if (handle_ == nullptr) {
        return set_error(Status::invalid_argument, "ADC handle is null");
    }
    for (AdcDma*& instance : instances_) {
        if (instance == nullptr) {
            instance = this;
            return set_error(Status::ok, "ok");
        }
        if ((instance == this) || (instance->handle_ == handle_)) {
            return set_error(Status::ok, "ok");
        }
    }
    return set_error(Status::overflow, "ADC DMA instance registry is full");
}

/**
 * @brief 检查 ADC DMA 配置是否合法。
 */
Status AdcDma::validate_config(const Config& config)
{
    if ((handle_ == nullptr) || (config.buffer == nullptr) || (config.length == 0U)) {
        return set_error(Status::invalid_argument, "ADC DMA config is invalid");
    }
    return set_error(Status::ok, "ok");
}

Status AdcDma::set_error(Status status, const char* message, std::uint32_t hal_error)
{
    last_error_ = Error{status, hal_error, message};
    return status;
}

Status AdcDma::map_hal_status(HAL_StatusTypeDef status, const char* message)
{
    switch (status) {
    case HAL_OK:
        return set_error(Status::ok, "ok");
    case HAL_BUSY:
        return set_error(Status::busy, message, HAL_ADC_GetError(handle_));
    case HAL_TIMEOUT:
        return set_error(Status::timeout, message, HAL_ADC_GetError(handle_));
    case HAL_ERROR:
    default:
        return set_error(Status::hal_error, message, HAL_ADC_GetError(handle_));
    }
}

}  // namespace bsp::stm32

extern "C" void HAL_ADC_ConvHalfCpltCallback(ADC_HandleTypeDef* hadc)
{
    if (bsp::AdcDma* adc = bsp::AdcDma::from_handle(hadc)) {
        adc->handle_half_complete();
    }
}

extern "C" void HAL_ADC_ConvCpltCallback(ADC_HandleTypeDef* hadc)
{
    if (bsp::AdcDma* adc = bsp::AdcDma::from_handle(hadc)) {
        adc->handle_complete();
    }
}

extern "C" void HAL_ADC_ErrorCallback(ADC_HandleTypeDef* hadc)
{
    if (bsp::AdcDma* adc = bsp::AdcDma::from_handle(hadc)) {
        adc->handle_error();
    }
}

#endif  // BSP_HAS_ADC_DMA
