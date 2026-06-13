#ifndef DEVICE_HX8357_HPP_
#define DEVICE_HX8357_HPP_

#include "parallel_rgb565_screen.hpp"

#if BSP_HAS_CLOCK && BSP_HAS_FSMC
#define DEVICE_HAS_HX8357 1

namespace device {

class HX8357 : public ParallelRgb565Screen {
public:
    using Config = ParallelRgb565Screen::Config;
    static constexpr std::uint16_t kDefaultWidth = 320U;
    static constexpr std::uint16_t kDefaultHeight = 480U;

    explicit HX8357(const Config& config);
    HX8357();
    static Config default_config();
};

}  // namespace device

#else
#define DEVICE_HAS_HX8357 0
#endif

#endif  // DEVICE_HX8357_HPP_
