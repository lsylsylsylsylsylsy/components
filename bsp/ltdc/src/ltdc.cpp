#include "ltdc.hpp"

#if BSP_HAS_LTDC

namespace bsp::stm32 {

LtdcDisplay* LtdcDisplay::instances_[LtdcDisplay::kMaxInstances] = {nullptr};

LtdcDisplay::LtdcDisplay(LTDC_HandleTypeDef& handle)
    : handle_(&handle),
      config_{},
      last_error_{Status::ok, 0U, "ok"},
      initialized_(false)
{
    (void)register_instance();
}

Status LtdcDisplay::init(const Config& config)
{
    config_ = config;
    initialized_ = true;
    return set_error(Status::ok, "ok");
}

Status LtdcDisplay::configure_layer(const LayerConfig& config)
{
    if ((handle_ == nullptr) || (config.width == 0U) || (config.height == 0U)) {
        return set_error(Status::invalid_argument, "LTDC layer config is invalid");
    }

    LTDC_LayerCfgTypeDef layer_config{};
    layer_config.WindowX0 = config.x0;
    layer_config.WindowX1 = static_cast<std::uint16_t>(config.x0 + config.width);
    layer_config.WindowY0 = config.y0;
    layer_config.WindowY1 = static_cast<std::uint16_t>(config.y0 + config.height);
    layer_config.PixelFormat = config.pixel_format;
    layer_config.FBStartAdress = config.framebuffer_address;
    layer_config.Alpha = config.alpha;
    layer_config.Alpha0 = config.alpha0;
    layer_config.BlendingFactor1 = config.blending_factor1;
    layer_config.BlendingFactor2 = config.blending_factor2;
    layer_config.ImageWidth = config.width;
    layer_config.ImageHeight = config.height;
    layer_config.Backcolor.Red = static_cast<std::uint8_t>((config.default_color >> 16U) & 0xFFU);
    layer_config.Backcolor.Green = static_cast<std::uint8_t>((config.default_color >> 8U) & 0xFFU);
    layer_config.Backcolor.Blue = static_cast<std::uint8_t>(config.default_color & 0xFFU);

    return map_hal_status(HAL_LTDC_ConfigLayer(handle_, &layer_config, config.layer_index),
                          "HAL_LTDC_ConfigLayer failed");
}

Status LtdcDisplay::set_framebuffer(std::uint32_t layer_index, std::uint32_t framebuffer_address)
{
    if (handle_ == nullptr) {
        return set_error(Status::invalid_argument, "LTDC handle is null");
    }
    return map_hal_status(HAL_LTDC_SetAddress(handle_, framebuffer_address, layer_index),
                          "HAL_LTDC_SetAddress failed");
}

Status LtdcDisplay::set_window(std::uint32_t layer_index,
                               std::uint16_t x0,
                               std::uint16_t y0,
                               std::uint16_t width,
                               std::uint16_t height)
{
    if ((handle_ == nullptr) || (width == 0U) || (height == 0U)) {
        return set_error(Status::invalid_argument, "LTDC window is invalid");
    }
    Status status = map_hal_status(HAL_LTDC_SetWindowPosition(handle_, x0, y0, layer_index),
                                   "HAL_LTDC_SetWindowPosition failed");
    if (status != Status::ok) {
        return status;
    }
    return map_hal_status(HAL_LTDC_SetWindowSize(handle_, width, height, layer_index),
                          "HAL_LTDC_SetWindowSize failed");
}

Status LtdcDisplay::reload(bool vertical_blank)
{
    if (handle_ == nullptr) {
        return set_error(Status::invalid_argument, "LTDC handle is null");
    }
    const std::uint32_t reload_type = vertical_blank ? LTDC_RELOAD_VERTICAL_BLANKING : LTDC_RELOAD_IMMEDIATE;
    return map_hal_status(HAL_LTDC_Reload(handle_, reload_type), "HAL_LTDC_Reload failed");
}

Status LtdcDisplay::program_line_event(std::uint32_t line)
{
    if (handle_ == nullptr) {
        return set_error(Status::invalid_argument, "LTDC handle is null");
    }
    return map_hal_status(HAL_LTDC_ProgramLineEvent(handle_, line),
                          "HAL_LTDC_ProgramLineEvent failed");
}

Error LtdcDisplay::last_error() const
{
    return last_error_;
}

LTDC_HandleTypeDef* LtdcDisplay::native_handle() const
{
    return handle_;
}

LtdcDisplay* LtdcDisplay::from_handle(LTDC_HandleTypeDef* handle)
{
    if (handle == nullptr) {
        return nullptr;
    }
    for (LtdcDisplay* instance : instances_) {
        if ((instance != nullptr) && (instance->handle_ == handle)) {
            return instance;
        }
    }
    return nullptr;
}

void LtdcDisplay::handle_line_event()
{
    set_error(Status::ok, "ok");
    if (config_.line_callback != nullptr) {
        config_.line_callback(*this, config_.line_context);
    }
}

void LtdcDisplay::handle_reload_event()
{
    set_error(Status::ok, "ok");
    if (config_.reload_callback != nullptr) {
        config_.reload_callback(*this, config_.reload_context);
    }
}

void LtdcDisplay::handle_error()
{
    set_error(Status::hal_error, "LTDC HAL error", HAL_LTDC_GetError(handle_));
    if (config_.error_callback != nullptr) {
        config_.error_callback(*this, last_error_, config_.error_context);
    }
}

Status LtdcDisplay::register_instance()
{
    if (handle_ == nullptr) {
        return set_error(Status::invalid_argument, "LTDC handle is null");
    }
    for (LtdcDisplay*& instance : instances_) {
        if (instance == nullptr) {
            instance = this;
            return set_error(Status::ok, "ok");
        }
        if ((instance == this) || (instance->handle_ == handle_)) {
            return set_error(Status::ok, "ok");
        }
    }
    return set_error(Status::overflow, "LTDC instance registry is full");
}

Status LtdcDisplay::set_error(Status status, const char* message, std::uint32_t hal_error)
{
    last_error_ = Error{status, hal_error, message};
    return status;
}

Status LtdcDisplay::map_hal_status(HAL_StatusTypeDef status, const char* message)
{
    switch (status) {
    case HAL_OK:
        return set_error(Status::ok, "ok");
    case HAL_BUSY:
        return set_error(Status::busy, message, HAL_LTDC_GetError(handle_));
    case HAL_TIMEOUT:
        return set_error(Status::timeout, message, HAL_LTDC_GetError(handle_));
    case HAL_ERROR:
    default:
        return set_error(Status::hal_error, message, HAL_LTDC_GetError(handle_));
    }
}

}  // namespace bsp::stm32

extern "C" void HAL_LTDC_LineEventCallback(LTDC_HandleTypeDef* hltdc)
{
    if (bsp::LtdcDisplay* display = bsp::LtdcDisplay::from_handle(hltdc)) {
        display->handle_line_event();
    }
}

extern "C" void HAL_LTDC_ReloadEventCallback(LTDC_HandleTypeDef* hltdc)
{
    if (bsp::LtdcDisplay* display = bsp::LtdcDisplay::from_handle(hltdc)) {
        display->handle_reload_event();
    }
}

extern "C" void HAL_LTDC_ErrorCallback(LTDC_HandleTypeDef* hltdc)
{
    if (bsp::LtdcDisplay* display = bsp::LtdcDisplay::from_handle(hltdc)) {
        display->handle_error();
    }
}

#endif  // BSP_HAS_LTDC
