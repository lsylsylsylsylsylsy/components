#ifndef DEVICE_SSD1680_HPP_
#define DEVICE_SSD1680_HPP_

#include "epaper_bw_screen.hpp"

#if BSP_HAS_CLOCK && BSP_HAS_SPI && BSP_HAS_GPIO
#define DEVICE_HAS_SSD1680 1

namespace device {

class SSD1680 : public EpaperBwScreen {
public:
    using Config = EpaperBwScreen::Config;
    static constexpr std::uint16_t kDefaultWidth = 250U;
    static constexpr std::uint16_t kDefaultHeight = 122U;

    explicit SSD1680(const Config& config);
    SSD1680();
    static Config default_config();
};

}  // namespace device

#else
#define DEVICE_HAS_SSD1680 0
#endif

#endif  // DEVICE_SSD1680_HPP_
