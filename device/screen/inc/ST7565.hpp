#ifndef DEVICE_ST7565_HPP_
#define DEVICE_ST7565_HPP_

#include "mono_screen.hpp"

#if BSP_HAS_CLOCK && BSP_HAS_SPI && BSP_HAS_GPIO
#define DEVICE_HAS_ST7565 1

namespace device {

class ST7565 : public MonoScreen {
public:
    using Config = MonoScreen::Config;
    static constexpr std::uint16_t kDefaultWidth = 128U;
    static constexpr std::uint16_t kDefaultHeight = 64U;

    explicit ST7565(const Config& config);
    ST7565();
    static Config default_config();

protected:
    bsp::Status write_init_sequence() override;
};

}  // namespace device

#else
#define DEVICE_HAS_ST7565 0
#endif

#endif  // DEVICE_ST7565_HPP_
