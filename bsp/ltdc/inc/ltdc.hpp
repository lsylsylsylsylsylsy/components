#ifndef BSP_LTDC_HPP_
#define BSP_LTDC_HPP_

#include "bsp_status.hpp"

#if __has_include("ltdc.h")
#define BSP_HAS_LTDC 1
#include "ltdc.h"

#include <cstddef>
#include <cstdint>

namespace bsp::stm32 {

/**
 * @brief STM32 LTDC 显示控制器封装。
 *
 * LTDC 通常用于 RGB 并口屏、带显存 framebuffer 的 GUI 场景。设备层只通过本类
 * 配置图层、更新 framebuffer 地址和触发行事件，不直接依赖 HAL 类型。
 */
class LtdcDisplay {
public:
    using EventCallback = void (*)(LtdcDisplay& display, void* context);
    using ErrorCallback = void (*)(LtdcDisplay& display, const Error& error, void* context);

    struct Config {
        EventCallback line_callback = nullptr;   /**< LineEvent 到达后的回调。 */
        void* line_context = nullptr;            /**< 行事件回调上下文。 */
        EventCallback reload_callback = nullptr; /**< Reload 完成后的回调。 */
        void* reload_context = nullptr;          /**< Reload 回调上下文。 */
        ErrorCallback error_callback = nullptr;  /**< LTDC 错误回调。 */
        void* error_context = nullptr;           /**< 错误回调上下文。 */
    };

    struct LayerConfig {
        std::uint32_t layer_index = 0U;          /**< LTDC 图层序号。 */
        std::uint32_t framebuffer_address = 0U;  /**< framebuffer 首地址。 */
        std::uint16_t x0 = 0U;                   /**< 图层窗口左上角 X。 */
        std::uint16_t y0 = 0U;                   /**< 图层窗口左上角 Y。 */
        std::uint16_t width = 0U;                /**< 图层宽度，单位像素。 */
        std::uint16_t height = 0U;               /**< 图层高度，单位像素。 */
        std::uint32_t pixel_format = 0U;         /**< HAL LTDC PixelFormat，例如 LTDC_PIXEL_FORMAT_RGB565。 */
        std::uint8_t alpha = 255U;               /**< 图层整体透明度。 */
        std::uint8_t alpha0 = 0U;                /**< 默认颜色透明度。 */
        std::uint32_t blending_factor1 = 0U;     /**< HAL LTDC BlendingFactor1。 */
        std::uint32_t blending_factor2 = 0U;     /**< HAL LTDC BlendingFactor2。 */
        std::uint32_t default_color = 0U;        /**< ARGB8888 默认颜色。 */
    };

    explicit LtdcDisplay(LTDC_HandleTypeDef& handle);

    Status init(const Config& config);
    Status configure_layer(const LayerConfig& config);
    Status set_framebuffer(std::uint32_t layer_index, std::uint32_t framebuffer_address);
    Status set_window(std::uint32_t layer_index,
                      std::uint16_t x0,
                      std::uint16_t y0,
                      std::uint16_t width,
                      std::uint16_t height);
    Status reload(bool vertical_blank = true);
    Status program_line_event(std::uint32_t line);
    Error last_error() const;
    LTDC_HandleTypeDef* native_handle() const;

    static LtdcDisplay* from_handle(LTDC_HandleTypeDef* handle);
    void handle_line_event();
    void handle_reload_event();
    void handle_error();

private:
    static constexpr std::size_t kMaxInstances = 2U;

    Status register_instance();
    Status set_error(Status status, const char* message, std::uint32_t hal_error = 0U);
    Status map_hal_status(HAL_StatusTypeDef status, const char* message);

    LTDC_HandleTypeDef* handle_;
    Config config_;
    Error last_error_;
    bool initialized_;

    static LtdcDisplay* instances_[kMaxInstances];
};

}  // namespace bsp::stm32

namespace bsp {
using LtdcDisplay = stm32::LtdcDisplay;
}

#else
#define BSP_HAS_LTDC 0
#endif

#endif  // BSP_LTDC_HPP_
