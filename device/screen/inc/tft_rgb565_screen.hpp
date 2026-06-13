#ifndef DEVICE_TFT_RGB565_SCREEN_HPP_
#define DEVICE_TFT_RGB565_SCREEN_HPP_

#include "screen_types.hpp"

#if BSP_HAS_CLOCK && BSP_HAS_SPI && BSP_HAS_GPIO

namespace device {

/**
 * @brief SPI RGB565 彩色 TFT 屏公共驱动。
 *
 * 适用于 ST7789、ST7735、GC9A01、ILI9341、ILI9486、ILI9488、ST7796 等
 * 使用命令 0x2A/0x2B/0x2C 开窗写显存的控制器。
 */
class TftRgb565Screen : public PixelDisplay {
public:
    enum class WirePixelFormat : std::uint8_t {
        rgb565 = 0,          /**< 总线按 RGB565 两字节发送。 */
        rgb666_from_rgb565,  /**< framebuffer 为 RGB565，总线扩展为 RGB666 三字节发送。 */
    };

    struct InitCommand {
        std::uint8_t command = 0U;      /**< 控制器命令。 */
        const std::uint8_t* data = nullptr; /**< 命令参数，可为空。 */
        std::uint8_t length = 0U;       /**< 参数长度。 */
        std::uint16_t delay_ms = 0U;    /**< 命令发送后的等待时间。 */
    };

    struct Config {
        ScreenInterfaceConfig interface{};      /**< 屏幕连接方式和 BSP 外设对象。 */
        std::uint16_t width = 240U;             /**< 逻辑宽度，单位像素。 */
        std::uint16_t height = 320U;            /**< 逻辑高度，单位像素。 */
        std::uint16_t column_offset = 0U;       /**< 控制器列偏移。 */
        std::uint16_t row_offset = 0U;          /**< 控制器行偏移。 */
        std::uint8_t madctl = 0x00U;            /**< 0x36 MADCTL 基础值，BGR/RGB 也在这里配置。 */
        bool invert = false;                    /**< 是否启用反色显示。 */
        WirePixelFormat wire_format = WirePixelFormat::rgb565; /**< 总线像素格式。 */
        const InitCommand* init_sequence = nullptr; /**< 初始化命令表。 */
        std::size_t init_sequence_length = 0U;  /**< 初始化命令数量。 */
        ScreenRotation rotation = ScreenRotation::rotate_0; /**< 初始旋转方向。 */
    };

    explicit TftRgb565Screen(const Config& config);
    ~TftRgb565Screen() override = default;

    bsp::Status init() override;
    std::uint16_t width() const override;
    std::uint16_t height() const override;
    algorithm::graphics::PixelFormat pixel_format() const override;
    bsp::Status set_rotation(ScreenRotation rotation) override;
    bsp::Status set_backlight(bool enabled) override;
    bsp::Status clear(bool enabled) override;
    bsp::Status flush_rect(const ScreenArea& area,
                           const void* pixels,
                           std::size_t length) override;

protected:
    bsp::Status reset_panel();
    bsp::Status write_command(std::uint8_t command);
    bsp::Status write_data(const std::uint8_t* data, std::size_t length);
    bsp::Status write_command_data(std::uint8_t command, const std::uint8_t* data, std::size_t length);
    bsp::Status run_init_sequence();
    bsp::Status set_window(const ScreenArea& area);
    std::uint8_t madctl_for_rotation(ScreenRotation rotation) const;

    Config config_;
    ScreenRotation rotation_;
};

}  // namespace device

#endif  // BSP_HAS_CLOCK && BSP_HAS_SPI && BSP_HAS_GPIO

#endif  // DEVICE_TFT_RGB565_SCREEN_HPP_
