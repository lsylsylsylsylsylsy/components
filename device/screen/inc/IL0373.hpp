#ifndef DEVICE_IL0373_HPP_
#define DEVICE_IL0373_HPP_

#include "epaper_bw_screen.hpp"

#if BSP_HAS_CLOCK && BSP_HAS_SPI && BSP_HAS_GPIO
#define DEVICE_HAS_IL0373 1

namespace device {

class IL0373 : public EpaperBwScreen {
public:
    using Config = EpaperBwScreen::Config;
    static constexpr std::uint16_t kDefaultWidth = 212U;
    static constexpr std::uint16_t kDefaultHeight = 104U;

    explicit IL0373(const Config& config);
    IL0373();
    static Config default_config();
};

}  // namespace device

#else
#define DEVICE_HAS_IL0373 0
#endif

#endif  // DEVICE_IL0373_HPP_
