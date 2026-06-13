#include "PCD8544.hpp"

#if DEVICE_HAS_PCD8544

namespace device {

PCD8544::PCD8544(const Config& config)
    : MonoScreen(config)
{
}

PCD8544::PCD8544()
    : MonoScreen(default_config())
{
}

PCD8544::Config PCD8544::default_config()
{
    Config config{};
    config.interface.interface = ScreenInterfaceType::spi_4wire;
    config.width = kDefaultWidth;
    config.height = kDefaultHeight;
    return config;
}

bsp::Status PCD8544::set_rotation(ScreenRotation rotation)
{
    rotation_ = rotation;
    return bsp::Status::ok;
}

bsp::Status PCD8544::write_init_sequence()
{
    const std::uint8_t init[] = {
        0x21U, 0xB8U, 0x04U, 0x14U, 0x20U, 0x0CU,
    };
    for (std::uint8_t command : init) {
        const bsp::Status status = write_command(command);
        if (status != bsp::Status::ok) {
            return status;
        }
    }
    return bsp::Status::ok;
}

bsp::Status PCD8544::set_page_address(std::uint8_t page, std::uint16_t column)
{
    bsp::Status status = write_command(static_cast<std::uint8_t>(0x40U | (page & 0x07U)));
    if (status != bsp::Status::ok) {
        return status;
    }
    return write_command(static_cast<std::uint8_t>(0x80U | (column & 0x7FU)));
}

}  // namespace device

#endif  // DEVICE_HAS_PCD8544
