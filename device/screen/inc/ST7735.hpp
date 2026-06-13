#ifndef DEVICE_ST7735_HPP_
#define DEVICE_ST7735_HPP_

#include "tft_rgb565_screen.hpp"

#if BSP_HAS_CLOCK && BSP_HAS_SPI && BSP_HAS_GPIO
#define DEVICE_HAS_ST7735 1

namespace device {

class ST7735 : public TftRgb565Screen {
public:
    using Config = TftRgb565Screen::Config;
    static constexpr std::uint16_t kDefaultWidth = 128U;
    static constexpr std::uint16_t kDefaultHeight = 160U;

    explicit ST7735(const Config& config);
    ST7735();
    static Config default_config();
};

}  // namespace device

#else
#define DEVICE_HAS_ST7735 0
#endif

#endif  // DEVICE_ST7735_HPP_
