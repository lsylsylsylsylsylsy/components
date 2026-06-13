#ifndef DEVICE_UC8176_HPP_
#define DEVICE_UC8176_HPP_

#include "epaper_bw_screen.hpp"

#if BSP_HAS_CLOCK && BSP_HAS_SPI && BSP_HAS_GPIO
#define DEVICE_HAS_UC8176 1

namespace device {

class UC8176 : public EpaperBwScreen {
public:
    using Config = EpaperBwScreen::Config;
    static constexpr std::uint16_t kDefaultWidth = 400U;
    static constexpr std::uint16_t kDefaultHeight = 300U;

    explicit UC8176(const Config& config);
    UC8176();
    static Config default_config();
};

}  // namespace device

#else
#define DEVICE_HAS_UC8176 0
#endif

#endif  // DEVICE_UC8176_HPP_
