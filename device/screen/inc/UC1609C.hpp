#ifndef DEVICE_UC1609C_HPP_
#define DEVICE_UC1609C_HPP_

#include "mono_screen.hpp"

#if BSP_HAS_CLOCK && BSP_HAS_SPI && BSP_HAS_GPIO
#define DEVICE_HAS_UC1609C 1

namespace device {

class UC1609C : public MonoScreen {
public:
    using Config = MonoScreen::Config;
    static constexpr std::uint16_t kDefaultWidth = 192U;
    static constexpr std::uint16_t kDefaultHeight = 64U;

    explicit UC1609C(const Config& config);
    UC1609C();
    static Config default_config();

protected:
    bsp::Status write_init_sequence() override;
};

}  // namespace device

#else
#define DEVICE_HAS_UC1609C 0
#endif

#endif  // DEVICE_UC1609C_HPP_
