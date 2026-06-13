#ifndef DEVICE_UC1701_HPP_
#define DEVICE_UC1701_HPP_

#include "mono_screen.hpp"

#if BSP_HAS_CLOCK && BSP_HAS_SPI && BSP_HAS_GPIO
#define DEVICE_HAS_UC1701 1

namespace device {

class UC1701 : public MonoScreen {
public:
    using Config = MonoScreen::Config;
    static constexpr std::uint16_t kDefaultWidth = 128U;
    static constexpr std::uint16_t kDefaultHeight = 64U;

    explicit UC1701(const Config& config);
    UC1701();
    static Config default_config();

protected:
    bsp::Status write_init_sequence() override;
};

}  // namespace device

#else
#define DEVICE_HAS_UC1701 0
#endif

#endif  // DEVICE_UC1701_HPP_
