#ifndef DEVICE_MONO_SCREEN_HPP_
#define DEVICE_MONO_SCREEN_HPP_

#include "screen_types.hpp"

#if BSP_HAS_CLOCK && (BSP_HAS_I2C || (BSP_HAS_SPI && BSP_HAS_GPIO))

namespace device {

/**
 * @brief 页寻址 1bit 单色屏公共驱动。
 *
 * 适用于 SSD1306、SH1106、PCD8544 这类按照页写入显存的屏幕控制器。
 * framebuffer 格式为纵向 8 像素一字节，索引为 x + page * width。
 */
class MonoScreen : public PixelDisplay {
public:
    struct Config {
        ScreenInterfaceConfig interface{};  /**< 屏幕连接方式和 BSP 外设对象。 */
        std::uint16_t width = 128U;         /**< 逻辑宽度，单位像素。 */
        std::uint16_t height = 64U;         /**< 逻辑高度，单位像素。 */
        std::uint8_t column_offset = 0U;    /**< 控制器显存列偏移，SH1106 常用 2。 */
        std::uint8_t page_offset = 0U;      /**< 控制器显存页偏移。 */
        bool inverse = false;               /**< 是否反色显示。 */
        bool charge_pump = true;            /**< SSD1306 是否启用内部升压。 */
        ScreenRotation rotation = ScreenRotation::rotate_0; /**< 初始旋转方向。 */
    };

    explicit MonoScreen(const Config& config);
    ~MonoScreen() override = default;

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
    virtual bsp::Status write_init_sequence();
    virtual bsp::Status set_page_address(std::uint8_t page, std::uint16_t column);
    bsp::Status reset_panel();
    bsp::Status write_command(std::uint8_t command);
    bsp::Status write_command_pair(std::uint8_t command, std::uint8_t value);
    bsp::Status write_data(const std::uint8_t* data, std::size_t length);

    Config config_;
    ScreenRotation rotation_;
};

}  // namespace device

#endif  // BSP_HAS_CLOCK && (BSP_HAS_I2C || (BSP_HAS_SPI && BSP_HAS_GPIO))

#endif  // DEVICE_MONO_SCREEN_HPP_
