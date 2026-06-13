#ifndef DEVICE_ST7789_HPP_
#define DEVICE_ST7789_HPP_

#include "tft_rgb565_screen.hpp"

#if BSP_HAS_CLOCK && BSP_HAS_SPI && BSP_HAS_GPIO
#define DEVICE_HAS_ST7789 1

namespace device {

class ST7789 : public TftRgb565Screen {
public:
    using Config = TftRgb565Screen::Config;
    static constexpr std::uint16_t kDefaultWidth = 240U;
    static constexpr std::uint16_t kDefaultHeight = 240U;

    explicit ST7789(const Config& config);
    ST7789();
    static Config default_config();
};

}  // namespace device

#else
#define DEVICE_HAS_ST7789 0
#endif

#endif  // DEVICE_ST7789_HPP_
