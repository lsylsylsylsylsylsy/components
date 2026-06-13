#include "UC1609C.hpp"

#if DEVICE_HAS_UC1609C

namespace device {

UC1609C::UC1609C(const Config& config) : MonoScreen(config) {}
UC1609C::UC1609C() : MonoScreen(default_config()) {}

UC1609C::Config UC1609C::default_config()
{
    Config config{};
    config.interface.interface = ScreenInterfaceType::spi_4wire;
    config.width = kDefaultWidth;
    config.height = kDefaultHeight;
    return config;
}

bsp::Status UC1609C::write_init_sequence()
{
    const std::uint8_t inverse = config_.inverse ? 0xA7U : 0xA6U;
    const std::uint8_t init[] = {
        0xE2U, 0x2FU, 0x27U, 0x81U, 0x7FU, 0xA0U, 0xC8U, inverse, 0xAFU,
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

#endif  // DEVICE_HAS_UC1609C
