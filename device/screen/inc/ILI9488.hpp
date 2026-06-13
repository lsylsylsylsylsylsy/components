#ifndef DEVICE_ILI9488_HPP_
#define DEVICE_ILI9488_HPP_

#include "tft_rgb565_screen.hpp"

#if BSP_HAS_CLOCK && BSP_HAS_SPI && BSP_HAS_GPIO
#define DEVICE_HAS_ILI9488 1

namespace device {

class ILI9488 : public TftRgb565Screen {
public:
    using Config = TftRgb565Screen::Config;
    static constexpr std::uint16_t kDefaultWidth = 320U;
    static constexpr std::uint16_t kDefaultHeight = 480U;

    explicit ILI9488(const Config& config);
    ILI9488();
    static Config default_config();
};

}  // namespace device

#else
#define DEVICE_HAS_ILI9488 0
#endif

#endif  // DEVICE_ILI9488_HPP_
