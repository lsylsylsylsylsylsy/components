#ifndef DEVICE_ST7920_HPP_
#define DEVICE_ST7920_HPP_

#include "screen_types.hpp"

#if BSP_HAS_CLOCK && BSP_HAS_SPI && BSP_HAS_GPIO
#define DEVICE_HAS_ST7920 1

namespace device {

/**
 * @brief ST7920 128x64 点阵液晶控制器串行模式驱动。
 *
 * framebuffer 格式为横向 8 像素一字节，索引为 y * 16 + x_byte。
 */
class ST7920 : public PixelDisplay {
public:
    struct Config {
        ScreenInterfaceConfig interface{};             /**< ST7920 串行接口配置。 */
        std::uint16_t width = 128U;                    /**< 逻辑宽度，通常为 128。 */
        std::uint16_t height = 64U;                    /**< 逻辑高度，通常为 64。 */
        ScreenRotation rotation = ScreenRotation::rotate_0; /**< 初始旋转方向，目前仅记录。 */
    };

    explicit ST7920(const Config& config);
    ST7920();

    static Config default_config();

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

private:
    bsp::Status reset_panel();
    bsp::Status write_command(std::uint8_t command);
    bsp::Status write_data(std::uint8_t value);
    bsp::Status write_serial(std::uint8_t sync, std::uint8_t value);

    Config config_;
    ScreenRotation rotation_;
};

}  // namespace device

#else
#define DEVICE_HAS_ST7920 0
#endif

#endif  // DEVICE_ST7920_HPP_
