#include "mono_screen.hpp"

#if BSP_HAS_CLOCK && (BSP_HAS_I2C || (BSP_HAS_SPI && BSP_HAS_GPIO))

namespace device {

MonoScreen::MonoScreen(const Config& config)
    : config_(config),
      rotation_(config.rotation)
{
}

bsp::Status MonoScreen::init()
{
    const bsp::Status reset_status = reset_panel();
    if (reset_status != bsp::Status::ok) {
        return reset_status;
    }
    const bsp::Status init_status = write_init_sequence();
    if (init_status != bsp::Status::ok) {
        return init_status;
    }
    return set_rotation(rotation_);
}

std::uint16_t MonoScreen::width() const
{
    return config_.width;
}

std::uint16_t MonoScreen::height() const
{
    return config_.height;
}

algorithm::graphics::PixelFormat MonoScreen::pixel_format() const
{
    return algorithm::graphics::PixelFormat::mono1;
}

bsp::Status MonoScreen::set_rotation(ScreenRotation rotation)
{
    rotation_ = rotation;
    const bool flip = (rotation == ScreenRotation::rotate_180) || (rotation == ScreenRotation::rotate_270);
    bsp::Status status = write_command(static_cast<std::uint8_t>(flip ? 0xA1U : 0xA0U));
    if (status != bsp::Status::ok) {
        return status;
    }
    return write_command(static_cast<std::uint8_t>(flip ? 0xC8U : 0xC0U));
}

bsp::Status MonoScreen::set_backlight(bool enabled)
{
    (void)enabled;
    return bsp::Status::ok;
}

bsp::Status MonoScreen::clear(bool enabled)
{
    const std::uint8_t value = enabled ? 0xFFU : 0x00U;
    std::uint8_t line[32] = {};
    for (std::uint8_t& item : line) {
        item = value;
    }

    const std::uint8_t pages = static_cast<std::uint8_t>((config_.height + 7U) / 8U);
    for (std::uint8_t page = 0U; page < pages; ++page) {
        bsp::Status status = set_page_address(page, 0U);
        if (status != bsp::Status::ok) {
            return status;
        }
        std::uint16_t remain = config_.width;
        while (remain > 0U) {
            const std::size_t chunk = (remain > sizeof(line)) ? sizeof(line) : remain;
            status = write_data(line, chunk);
            if (status != bsp::Status::ok) {
                return status;
            }
            remain = static_cast<std::uint16_t>(remain - chunk);
        }
    }
    return bsp::Status::ok;
}

bsp::Status MonoScreen::flush_rect(const ScreenArea& area,
                                   const void* pixels,
                                   std::size_t length)
{
    if ((pixels == nullptr) || (area.width == 0U) || (area.height == 0U)) {
        return bsp::Status::invalid_argument;
    }
    if ((area.x != 0U) || (area.width != config_.width) || ((area.y % 8U) != 0U) || ((area.height % 8U) != 0U)) {
        return bsp::Status::unsupported;
    }
    const std::size_t required = static_cast<std::size_t>(area.width) * (area.height / 8U);
    if (length < required) {
        return bsp::Status::invalid_argument;
    }

    const std::uint8_t* bytes = static_cast<const std::uint8_t*>(pixels);
    const std::uint8_t start_page = static_cast<std::uint8_t>(area.y / 8U);
    const std::uint8_t page_count = static_cast<std::uint8_t>(area.height / 8U);
    for (std::uint8_t page = 0U; page < page_count; ++page) {
        bsp::Status status = set_page_address(static_cast<std::uint8_t>(start_page + page), area.x);
        if (status != bsp::Status::ok) {
            return status;
        }
        status = write_data(bytes + static_cast<std::size_t>(page) * area.width, area.width);
        if (status != bsp::Status::ok) {
            return status;
        }
    }
    return bsp::Status::ok;
}

bsp::Status MonoScreen::write_init_sequence()
{
    static constexpr std::uint8_t kInit[] = {
        0xAEU, 0x20U, 0x02U, 0x40U, 0xA0U, 0xC0U, 0xA6U, 0xA8U,
        0x3FU, 0xD3U, 0x00U, 0xD5U, 0x80U, 0xD9U, 0xF1U, 0xDAU,
        0x12U, 0xDBU, 0x40U, 0x8DU, 0x14U, 0xAFU,
    };
    for (std::uint8_t command : kInit) {
        const bsp::Status status = write_command(command);
        if (status != bsp::Status::ok) {
            return status;
        }
    }
    return bsp::Status::ok;
}

bsp::Status MonoScreen::set_page_address(std::uint8_t page, std::uint16_t column)
{
    column = static_cast<std::uint16_t>(column + config_.column_offset);
    bsp::Status status = write_command(static_cast<std::uint8_t>(0xB0U | ((page + config_.page_offset) & 0x0FU)));
    if (status != bsp::Status::ok) {
        return status;
    }
    status = write_command(static_cast<std::uint8_t>(0x00U | (column & 0x0FU)));
    if (status != bsp::Status::ok) {
        return status;
    }
    return write_command(static_cast<std::uint8_t>(0x10U | ((column >> 4U) & 0x0FU)));
}

bsp::Status MonoScreen::reset_panel()
{
#if BSP_HAS_GPIO
    if (config_.interface.reset != nullptr) {
        bsp::Status status = config_.interface.reset->reset();
        if (status != bsp::Status::ok) {
            return status;
        }
        if (config_.interface.clock != nullptr) {
            config_.interface.clock->delay_ms(config_.interface.reset_low_ms);
        }
        status = config_.interface.reset->set();
        if (status != bsp::Status::ok) {
            return status;
        }
        if (config_.interface.clock != nullptr) {
            config_.interface.clock->delay_ms(config_.interface.reset_wait_ms);
        }
    }
#endif
    return bsp::Status::ok;
}

bsp::Status MonoScreen::write_command(std::uint8_t command)
{
#if BSP_HAS_I2C
    if (config_.interface.interface == ScreenInterfaceType::iic) {
        if (config_.interface.iic_bus == nullptr) {
            return bsp::Status::invalid_argument;
        }
        const std::uint8_t packet[2] = {0x00U, command};
        return config_.interface.iic_bus->master_transmit(config_.interface.iic_address_8bit,
                                                          packet,
                                                          sizeof(packet),
                                                          config_.interface.timeout_ms);
    }
#endif
#if BSP_HAS_SPI && BSP_HAS_GPIO
    if (config_.interface.interface == ScreenInterfaceType::spi_4wire) {
        if ((config_.interface.spi_bus == nullptr) || (config_.interface.data_command == nullptr)) {
            return bsp::Status::invalid_argument;
        }
        if (config_.interface.chip_select != nullptr) {
            config_.interface.chip_select->reset();
        }
        config_.interface.data_command->reset();
        const bsp::Status status = config_.interface.spi_bus->transmit(&command, 1U, config_.interface.timeout_ms);
        if (config_.interface.chip_select != nullptr) {
            config_.interface.chip_select->set();
        }
        return status;
    }
#endif
    return bsp::Status::unsupported;
}

bsp::Status MonoScreen::write_command_pair(std::uint8_t command, std::uint8_t value)
{
    bsp::Status status = write_command(command);
    if (status != bsp::Status::ok) {
        return status;
    }
    return write_command(value);
}

bsp::Status MonoScreen::write_data(const std::uint8_t* data, std::size_t length)
{
    if ((data == nullptr) || (length == 0U)) {
        return bsp::Status::invalid_argument;
    }
#if BSP_HAS_I2C
    if (config_.interface.interface == ScreenInterfaceType::iic) {
        if (config_.interface.iic_bus == nullptr) {
            return bsp::Status::invalid_argument;
        }
        std::uint8_t packet[17] = {0x40U};
        std::size_t offset = 0U;
        while (offset < length) {
            const std::size_t chunk = ((length - offset) > 16U) ? 16U : (length - offset);
            for (std::size_t i = 0U; i < chunk; ++i) {
                packet[i + 1U] = data[offset + i];
            }
            const bsp::Status status = config_.interface.iic_bus->master_transmit(config_.interface.iic_address_8bit,
                                                                                  packet,
                                                                                  chunk + 1U,
                                                                                  config_.interface.timeout_ms);
            if (status != bsp::Status::ok) {
                return status;
            }
            offset += chunk;
        }
        return bsp::Status::ok;
    }
#endif
#if BSP_HAS_SPI && BSP_HAS_GPIO
    if (config_.interface.interface == ScreenInterfaceType::spi_4wire) {
        if ((config_.interface.spi_bus == nullptr) || (config_.interface.data_command == nullptr)) {
            return bsp::Status::invalid_argument;
        }
        if (config_.interface.chip_select != nullptr) {
            config_.interface.chip_select->reset();
        }
        config_.interface.data_command->set();
        const bsp::Status status = config_.interface.spi_bus->transmit(data, length, config_.interface.timeout_ms);
        if (config_.interface.chip_select != nullptr) {
            config_.interface.chip_select->set();
        }
        return status;
    }
#endif
    return bsp::Status::unsupported;
}

}  // namespace device

#endif  // BSP_HAS_CLOCK && (BSP_HAS_I2C || (BSP_HAS_SPI && BSP_HAS_GPIO))
