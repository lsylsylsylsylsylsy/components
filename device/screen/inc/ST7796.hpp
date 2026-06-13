#ifndef DEVICE_ST7796_HPP_
#define DEVICE_ST7796_HPP_

#include "tft_rgb565_screen.hpp"

#if BSP_HAS_CLOCK && BSP_HAS_SPI && BSP_HAS_GPIO
#define DEVICE_HAS_ST7796 1

namespace device {

class ST7796 : public TftRgb565Screen {
public:
    using Config = TftRgb565Screen::Config;
    static constexpr std::uint16_t kDefaultWidth = 320U;
    static constexpr std::uint16_t kDefaultHeight = 480U;

    explicit ST7796(const Config& config);
    ST7796();
    static Config default_config();
};

}  // namespace device

#else
#define DEVICE_HAS_ST7796 0
#endif

#endif  // DEVICE_ST7796_HPP_
