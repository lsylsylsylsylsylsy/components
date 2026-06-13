#ifndef DEVICE_PCD8544_HPP_
#define DEVICE_PCD8544_HPP_

#include "mono_screen.hpp"

#if BSP_HAS_CLOCK && BSP_HAS_SPI && BSP_HAS_GPIO
#define DEVICE_HAS_PCD8544 1

namespace device {

/**
 * @brief PCD8544/Nokia5110 单色 LCD 控制器驱动，默认分辨率 84x48。
 */
class PCD8544 : public MonoScreen {
public:
    using Config = MonoScreen::Config;

    static constexpr std::uint16_t kDefaultWidth = 84U;
    static constexpr std::uint16_t kDefaultHeight = 48U;

    explicit PCD8544(const Config& config);
    PCD8544();

    static Config default_config();
    bsp::Status set_rotation(ScreenRotation rotation) override;

protected:
    bsp::Status write_init_sequence() override;
    bsp::Status set_page_address(std::uint8_t page, std::uint16_t column) override;
};

}  // namespace device

#else
#define DEVICE_HAS_PCD8544 0
#endif

#endif  // DEVICE_PCD8544_HPP_
