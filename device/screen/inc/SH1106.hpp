#ifndef DEVICE_SH1106_HPP_
#define DEVICE_SH1106_HPP_

#include "mono_screen.hpp"

#if BSP_HAS_CLOCK && (BSP_HAS_I2C || (BSP_HAS_SPI && BSP_HAS_GPIO))
#define DEVICE_HAS_SH1106 1

namespace device {

/**
 * @brief SH1106 OLED 控制器驱动，常见模块为 128x64，显存列偏移通常为 2。
 */
class SH1106 : public MonoScreen {
public:
    using Config = MonoScreen::Config;

    static constexpr std::uint16_t kDefaultWidth = 128U;
    static constexpr std::uint16_t kDefaultHeight = 64U;
    static constexpr std::uint8_t kDefaultColumnOffset = 2U;
    static constexpr std::uint16_t kDefaultIicAddress8bit = 0x78U;

    explicit SH1106(const Config& config);
    SH1106();

    static Config default_config();

protected:
    bsp::Status write_init_sequence() override;
};

}  // namespace device

#else
#define DEVICE_HAS_SH1106 0
#endif

#endif  // DEVICE_SH1106_HPP_
