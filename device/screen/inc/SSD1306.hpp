#ifndef DEVICE_SSD1306_HPP_
#define DEVICE_SSD1306_HPP_

#include "mono_screen.hpp"

#if BSP_HAS_CLOCK && (BSP_HAS_I2C || (BSP_HAS_SPI && BSP_HAS_GPIO))
#define DEVICE_HAS_SSD1306 1

namespace device {

/**
 * @brief SSD1306 OLED 控制器驱动，支持 128x64/128x32 IIC 或 4 线 SPI 模块。
 */
class SSD1306 : public MonoScreen {
public:
    using Config = MonoScreen::Config;

    static constexpr std::uint16_t kDefaultWidth = 128U;
    static constexpr std::uint16_t kDefaultHeight = 64U;
    static constexpr std::uint16_t kDefaultIicAddress8bit = 0x78U;

    explicit SSD1306(const Config& config);
    SSD1306();

    static Config default_config();

protected:
    bsp::Status write_init_sequence() override;
};

}  // namespace device

#else
#define DEVICE_HAS_SSD1306 0
#endif

#endif  // DEVICE_SSD1306_HPP_
