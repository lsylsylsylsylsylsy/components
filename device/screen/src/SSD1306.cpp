#include "SSD1306.hpp"

#if DEVICE_HAS_SSD1306

namespace device {

SSD1306::SSD1306(const Config& config)
    : MonoScreen(config)
{
}

SSD1306::SSD1306()
    : MonoScreen(default_config())
{
}

SSD1306::Config SSD1306::default_config()
{
    Config config{};
    config.interface.interface = ScreenInterfaceType::iic;
#if BSP_HAS_I2C
    config.interface.iic_address_8bit = kDefaultIicAddress8bit;
#endif
    config.width = kDefaultWidth;
    config.height = kDefaultHeight;
    config.column_offset = 0U;
    config.page_offset = 0U;
    config.charge_pump = true;
    return config;
}

bsp::Status SSD1306::write_init_sequence()
{
    const std::uint8_t multiplex = static_cast<std::uint8_t>(config_.height - 1U);
    const std::uint8_t compins = (config_.height == 32U) ? 0x02U : 0x12U;
    const std::uint8_t pump = config_.charge_pump ? 0x14U : 0x10U;
    const std::uint8_t inverse = config_.inverse ? 0xA7U : 0xA6U;
    const std::uint8_t init[] = {
        0xAEU, 0x20U, 0x02U, 0x40U, 0xA0U, 0xC0U, inverse,
        0xA8U, multiplex, 0xD3U, 0x00U, 0xD5U, 0x80U,
        0xD9U, 0xF1U, 0xDAU, compins, 0xDBU, 0x40U,
        0x8DU, pump, 0xAFU,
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

#endif  // DEVICE_HAS_SSD1306
