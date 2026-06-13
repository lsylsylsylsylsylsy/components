#ifndef DEVICE_RM68140_HPP_
#define DEVICE_RM68140_HPP_

#include "parallel_rgb565_screen.hpp"

#if BSP_HAS_CLOCK && BSP_HAS_FSMC
#define DEVICE_HAS_RM68140 1

namespace device {

class RM68140 : public ParallelRgb565Screen {
public:
    using Config = ParallelRgb565Screen::Config;
    static constexpr std::uint16_t kDefaultWidth = 480U;
    static constexpr std::uint16_t kDefaultHeight = 800U;

    explicit RM68140(const Config& config);
    RM68140();
    static Config default_config();
};

}  // namespace device

#else
#define DEVICE_HAS_RM68140 0
#endif

#endif  // DEVICE_RM68140_HPP_
