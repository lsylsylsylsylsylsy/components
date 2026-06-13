#ifndef DEVICE_PARALLEL_RGB565_SCREEN_HPP_
#define DEVICE_PARALLEL_RGB565_SCREEN_HPP_

#include "screen_types.hpp"

#if BSP_HAS_CLOCK && BSP_HAS_FSMC

namespace device {

/**
 * @brief FSMC/FMC 8080 并口 RGB565 彩屏公共驱动。
 *
 * 适用于常见命令/数据双地址映射的 TFT 控制器。默认使用 0x2A/0x2B/0x2C
 * 开窗写显存，具体型号可覆盖初始化命令表和默认尺寸。
 */
class ParallelRgb565Screen : public PixelDisplay {
public:
    struct InitCommand {
        std::uint16_t command = 0U;           /**< 控制器命令。 */
        const std::uint16_t* data = nullptr;  /**< 16bit 参数表，可为空。 */
        std::uint16_t length = 0U;            /**< 参数数量。 */
        std::uint16_t delay_ms = 0U;          /**< 命令后的等待时间。 */
    };

    struct Config {
        ScreenInterfaceConfig interface{};        /**< 屏幕接口配置，parallel_bus 必填。 */
        std::uint16_t width = 480U;               /**< 逻辑宽度，单位像素。 */
        std::uint16_t height = 800U;              /**< 逻辑高度，单位像素。 */
        std::size_t command_offset = 0U;          /**< FSMC 命令地址偏移。 */
        std::size_t data_offset = 2U;             /**< FSMC 数据地址偏移。 */
        std::uint16_t column_offset = 0U;         /**< 控制器列偏移。 */
        std::uint16_t row_offset = 0U;            /**< 控制器行偏移。 */
        std::uint16_t madctl = 0x00U;             /**< 0x36 显存访问控制值。 */
        bool invert = false;                      /**< 是否反色显示。 */
        const InitCommand* init_sequence = nullptr; /**< 初始化序列表。 */
        std::size_t init_sequence_length = 0U;    /**< 初始化命令数量。 */
        ScreenRotation rotation = ScreenRotation::rotate_0; /**< 初始旋转方向。 */
    };

    explicit ParallelRgb565Screen(const Config& config);
    ~ParallelRgb565Screen() override = default;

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
    bsp::Status write_command(std::uint16_t command);
    bsp::Status write_data(std::uint16_t data);
    bsp::Status write_data_buffer(const std::uint16_t* data, std::size_t length);
    bsp::Status write_command_data(std::uint16_t command, const std::uint16_t* data, std::size_t length);
    bsp::Status run_init_sequence();
    bsp::Status set_window(const ScreenArea& area);
    std::uint16_t madctl_for_rotation(ScreenRotation rotation) const;

    Config config_;
    ScreenRotation rotation_;
};

}  // namespace device

#endif  // BSP_HAS_CLOCK && BSP_HAS_FSMC

#endif  // DEVICE_PARALLEL_RGB565_SCREEN_HPP_
