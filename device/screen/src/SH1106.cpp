#include "SH1106.hpp"

#if DEVICE_HAS_SH1106

namespace device {

SH1106::SH1106(const Config& config)
    : MonoScreen(config)
{
}

SH1106::SH1106()
    : MonoScreen(default_config())
{
}

SH1106::Config SH1106::default_config()
{
    Config config{};
    config.interface.interface = ScreenInterfaceType::iic;
#if BSP_HAS_I2C
    config.interface.iic_address_8bit = kDefaultIicAddress8bit;
#endif
    config.width = kDefaultWidth;
    config.height = kDefaultHeight;
    config.column_offset = kDefaultColumnOffset;
    config.page_offset = 0U;
    return config;
}

bsp::Status SH1106::write_init_sequence()
{
    const std::uint8_t inverse = config_.inverse ? 0xA7U : 0xA6U;
    const std::uint8_t init[] = {
        0xAEU, 0xD5U, 0x80U, 0xA8U, 0x3FU, 0xD3U, 0x00U,
        0x40U, 0xADU, 0x8BU, 0xA0U, 0xC0U, 0xDAU, 0x12U,
        0x81U, 0x80U, 0xD9U, 0x1FU, 0xDBU, 0x40U, inverse, 0xAFU,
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

#endif  // DEVICE_HAS_SH1106
