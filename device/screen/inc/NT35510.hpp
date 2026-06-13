#ifndef DEVICE_NT35510_HPP_
#define DEVICE_NT35510_HPP_

#include "parallel_rgb565_screen.hpp"

#if BSP_HAS_CLOCK && BSP_HAS_FSMC
#define DEVICE_HAS_NT35510 1

namespace device {

class NT35510 : public ParallelRgb565Screen {
public:
    using Config = ParallelRgb565Screen::Config;
    static constexpr std::uint16_t kDefaultWidth = 480U;
    static constexpr std::uint16_t kDefaultHeight = 800U;

    explicit NT35510(const Config& config);
    NT35510();
    static Config default_config();
};

}  // namespace device

#else
#define DEVICE_HAS_NT35510 0
#endif

#endif  // DEVICE_NT35510_HPP_
