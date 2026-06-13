#include "UC1701.hpp"

#if DEVICE_HAS_UC1701

namespace device {

UC1701::UC1701(const Config& config) : MonoScreen(config) {}
UC1701::UC1701() : MonoScreen(default_config()) {}

UC1701::Config UC1701::default_config()
{
    Config config{};
    config.interface.interface = ScreenInterfaceType::spi_4wire;
    config.width = kDefaultWidth;
    config.height = kDefaultHeight;
    return config;
}

bsp::Status UC1701::write_init_sequence()
{
    const std::uint8_t inverse = config_.inverse ? 0xA7U : 0xA6U;
    const std::uint8_t init[] = {
        0xE2U, 0x2CU, 0x2EU, 0x2FU, 0xA2U, 0xC8U, 0xA0U, inverse,
        0x81U, 0x20U, 0xAFU,
    };
    for (std::uint8_t command : init) {
        const bsp::Status status = write_command(command);
        if (status != bsp::Status::ok) {
            return status;
        }
    }
    return bsp::Status::ok;
}

}  // namespace device

#endif  // DEVICE_HAS_UC1701
