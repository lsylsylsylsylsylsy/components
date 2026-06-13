#ifndef DEVICE_SSD1681_HPP_
#define DEVICE_SSD1681_HPP_

#include "epaper_bw_screen.hpp"

#if BSP_HAS_CLOCK && BSP_HAS_SPI && BSP_HAS_GPIO
#define DEVICE_HAS_SSD1681 1

namespace device {

class SSD1681 : public EpaperBwScreen {
public:
    using Config = EpaperBwScreen::Config;
    static constexpr std::uint16_t kDefaultWidth = 200U;
    static constexpr std::uint16_t kDefaultHeight = 200U;

    explicit SSD1681(const Config& config);
    SSD1681();
    static Config default_config();
};

}  // namespace device

#else
#define DEVICE_HAS_SSD1681 0
#endif

#endif  // DEVICE_SSD1681_HPP_
