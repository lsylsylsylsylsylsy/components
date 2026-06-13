#ifndef DEVICE_SSD1963_HPP_
#define DEVICE_SSD1963_HPP_

#include "parallel_rgb565_screen.hpp"

#if BSP_HAS_CLOCK && BSP_HAS_FSMC
#define DEVICE_HAS_SSD1963 1

namespace device {

class SSD1963 : public ParallelRgb565Screen {
public:
    using Config = ParallelRgb565Screen::Config;
    static constexpr std::uint16_t kDefaultWidth = 800U;
    static constexpr std::uint16_t kDefaultHeight = 480U;

    explicit SSD1963(const Config& config);
    SSD1963();
    static Config default_config();
};

}  // namespace device

#else
#define DEVICE_HAS_SSD1963 0
#endif

#endif  // DEVICE_SSD1963_HPP_
