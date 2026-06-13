#ifndef DEVICE_EPAPER_BW_SCREEN_HPP_
#define DEVICE_EPAPER_BW_SCREEN_HPP_

#include "screen_types.hpp"

#if BSP_HAS_CLOCK && BSP_HAS_SPI && BSP_HAS_GPIO

namespace device {

/**
 * @brief SPI 黑白电子纸公共驱动。
 *
 * framebuffer 格式为横向 8 像素一字节，1 通常表示白色，0 表示黑色。电子纸刷新慢，
 * 推荐应用层只在内容变化后调用 flush_rect()，并尽量整屏刷新。
 */
class EpaperBwScreen : public PixelDisplay {
public:
    struct InitCommand {
        std::uint8_t command = 0U;       /**< 控制器命令。 */
        const std::uint8_t* data = nullptr; /**< 命令参数。 */
        std::uint8_t length = 0U;        /**< 参数长度。 */
        std::uint16_t delay_ms = 0U;     /**< 命令后的等待时间。 */
    };

    struct Config {
        ScreenInterfaceConfig interface{};      /**< SPI 接口配置。 */
        bsp::GpioPin* busy = nullptr;           /**< BUSY 引脚，忙电平由 busy_level 指定。 */
        bool busy_level = true;                 /**< BUSY 有效电平。 */
        std::uint16_t width = 250U;             /**< 逻辑宽度。 */
        std::uint16_t height = 122U;            /**< 逻辑高度。 */
        const InitCommand* init_sequence = nullptr; /**< 初始化序列。 */
        std::size_t init_sequence_length = 0U;  /**< 初始化命令数量。 */
        std::uint8_t write_ram_command = 0x24U; /**< 黑白 RAM 写入命令。 */
        std::uint8_t refresh_command = 0x20U;   /**< 触发刷新命令。 */
        std::uint8_t deep_sleep_command = 0x10U; /**< 深度休眠命令。 */
        std::uint8_t deep_sleep_data = 0x01U;   /**< 深度休眠参数。 */
        std::uint32_t busy_timeout_ms = 5000U;  /**< 等待 BUSY 超时时间。 */
        ScreenRotation rotation = ScreenRotation::rotate_0; /**< 初始旋转方向，目前仅记录。 */
    };

    explicit EpaperBwScreen(const Config& config);
    ~EpaperBwScreen() override = default;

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
    bsp::Status sleep();

protected:
    bsp::Status reset_panel();
    bsp::Status wait_until_idle();
    bsp::Status write_command(std::uint8_t command);
    bsp::Status write_data(const std::uint8_t* data, std::size_t length);
    bsp::Status write_command_data(std::uint8_t command, const std::uint8_t* data, std::size_t length);
    bsp::Status run_init_sequence();
    bsp::Status refresh();

    Config config_;
    ScreenRotation rotation_;
};

}  // namespace device

#endif  // BSP_HAS_CLOCK && BSP_HAS_SPI && BSP_HAS_GPIO

#endif  // DEVICE_EPAPER_BW_SCREEN_HPP_
