#include "ST7565.hpp"

#if DEVICE_HAS_ST7565

namespace device {

ST7565::ST7565(const Config& config) : MonoScreen(config) {}
ST7565::ST7565() : MonoScreen(default_config()) {}

ST7565::Config ST7565::default_config()
{
    Config config{};
    config.interface.interface = ScreenInterfaceType::spi_4wire;
    config.width = kDefaultWidth;
    config.height = kDefaultHeight;
    return config;
}

bsp::Status ST7565::write_init_sequence()
{
    const std::uint8_t inverse = config_.inverse ? 0xA7U : 0xA6U;
    const std::uint8_t init[] = {
        0xA2U, 0xA0U, 0xC8U, inverse, 0x40U, 0x25U, 0x81U, 0x18U,
        0x2FU, 0xAFU,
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

#endif  // DEVICE_HAS_ST7565
