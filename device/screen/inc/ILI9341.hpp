#ifndef DEVICE_ILI9341_HPP_
#define DEVICE_ILI9341_HPP_

#include "tft_rgb565_screen.hpp"

#if BSP_HAS_CLOCK && BSP_HAS_SPI && BSP_HAS_GPIO
#define DEVICE_HAS_ILI9341 1

namespace device {

class ILI9341 : public TftRgb565Screen {
public:
    using Config = TftRgb565Screen::Config;
    static constexpr std::uint16_t kDefaultWidth = 240U;
    static constexpr std::uint16_t kDefaultHeight = 320U;

    explicit ILI9341(const Config& config);
    ILI9341();
    static Config default_config();
};

}  // namespace device

#else
#define DEVICE_HAS_ILI9341 0
#endif

#endif  // DEVICE_ILI9341_HPP_
