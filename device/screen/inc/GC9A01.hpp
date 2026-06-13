#ifndef DEVICE_GC9A01_HPP_
#define DEVICE_GC9A01_HPP_

#include "tft_rgb565_screen.hpp"

#if BSP_HAS_CLOCK && BSP_HAS_SPI && BSP_HAS_GPIO
#define DEVICE_HAS_GC9A01 1

namespace device {

class GC9A01 : public TftRgb565Screen {
public:
    using Config = TftRgb565Screen::Config;
    static constexpr std::uint16_t kDefaultWidth = 240U;
    static constexpr std::uint16_t kDefaultHeight = 240U;

    explicit GC9A01(const Config& config);
    GC9A01();
    static Config default_config();
};

}  // namespace device

#else
#define DEVICE_HAS_GC9A01 0
#endif

#endif  // DEVICE_GC9A01_HPP_
