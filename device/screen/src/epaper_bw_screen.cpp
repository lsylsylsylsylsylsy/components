#include "epaper_bw_screen.hpp"

#if BSP_HAS_CLOCK && BSP_HAS_SPI && BSP_HAS_GPIO

namespace device {

EpaperBwScreen::EpaperBwScreen(const Config& config)
    : config_(config),
      rotation_(config.rotation)
{
}

bsp::Status EpaperBwScreen::init()
{
    if ((config_.interface.spi_bus == nullptr) || (config_.interface.data_command == nullptr)) {
        return bsp::Status::invalid_argument;
    }
    bsp::Status status = reset_panel();
    if (status != bsp::Status::ok) {
        return status;
    }
    status = run_init_sequence();
    if (status != bsp::Status::ok) {
        return status;
    }
    return wait_until_idle();
}

std::uint16_t EpaperBwScreen::width() const
{
    return config_.width;
}

std::uint16_t EpaperBwScreen::height() const
{
    return config_.height;
}

algorithm::graphics::PixelFormat EpaperBwScreen::pixel_format() const
{
    return algorithm::graphics::PixelFormat::mono1;
}

bsp::Status EpaperBwScreen::set_rotation(ScreenRotation rotation)
{
    rotation_ = rotation;
    return bsp::Status::ok;
}

bsp::Status EpaperBwScreen::set_backlight(bool enabled)
{
    (void)enabled;
    return bsp::Status::ok;
}

bsp::Status EpaperBwScreen::clear(bool enabled)
{
    std::uint8_t chunk[32] = {};
    const std::uint8_t value = enabled ? 0x00U : 0xFFU;
    for (std::uint8_t& item : chunk) {
        item = value;
    }

    bsp::Status status = write_command(config_.write_ram_command);
    if (status != bsp::Status::ok) {
        return status;
    }
    std::size_t remain = static_cast<std::size_t>((config_.width + 7U) / 8U) * config_.height;
    while (remain > 0U) {
        const std::size_t count = (remain > sizeof(chunk)) ? sizeof(chunk) : remain;
        status = write_data(chunk, count);
        if (status != bsp::Status::ok) {
            return status;
        }
        remain -= count;
    }
    return refresh();
}

bsp::Status EpaperBwScreen::flush_rect(const ScreenArea& area,
                                       const void* pixels,
                                       std::size_t length)
{
    if ((pixels == nullptr) || (area.x != 0U) || (area.y != 0U) ||
        (area.width != config_.width) || (area.height != config_.height)) {
        return bsp::Status::unsupported;
    }

    const std::size_t required = static_cast<std::size_t>((config_.width + 7U) / 8U) * config_.height;
    if (length < required) {
        return bsp::Status::invalid_argument;
    }

    bsp::Status status = write_command(config_.write_ram_command);
    if (status != bsp::Status::ok) {
        return status;
    }
    status = write_data(static_cast<const std::uint8_t*>(pixels), required);
    if (status != bsp::Status::ok) {
        return status;
    }
    return refresh();
}

bsp::Status EpaperBwScreen::sleep()
{
    const std::uint8_t data = config_.deep_sleep_data;
    return write_command_data(config_.deep_sleep_command, &data, 1U);
}

bsp::Status EpaperBwScreen::reset_panel()
{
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
    return bsp::Status::ok;
}

bsp::Status EpaperBwScreen::wait_until_idle()
{
    if ((config_.busy == nullptr) || (config_.interface.clock == nullptr)) {
        return bsp::Status::ok;
    }

    const std::uint32_t start = config_.interface.clock->millis();
    while (config_.busy->read() == config_.busy_level) {
        if ((config_.interface.clock->millis() - start) >= config_.busy_timeout_ms) {
            return bsp::Status::timeout;
        }
        config_.interface.clock->delay_ms(1U);
    }
    return bsp::Status::ok;
}

bsp::Status EpaperBwScreen::write_command(std::uint8_t command)
{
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

bsp::Status EpaperBwScreen::write_data(const std::uint8_t* data, std::size_t length)
{
    if ((data == nullptr) || (length == 0U)) {
        return bsp::Status::invalid_argument;
    }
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

bsp::Status EpaperBwScreen::write_command_data(std::uint8_t command,
                                               const std::uint8_t* data,
                                               std::size_t length)
{
    bsp::Status status = write_command(command);
    if (status != bsp::Status::ok) {
        return status;
    }
    if ((data == nullptr) || (length == 0U)) {
        return bsp::Status::ok;
    }
    return write_data(data, length);
}

bsp::Status EpaperBwScreen::run_init_sequence()
{
    for (std::size_t i = 0U; i < config_.init_sequence_length; ++i) {
        const InitCommand& item = config_.init_sequence[i];
        const bsp::Status status = write_command_data(item.command, item.data, item.length);
        if (status != bsp::Status::ok) {
            return status;
        }
        if ((item.delay_ms > 0U) && (config_.interface.clock != nullptr)) {
            config_.interface.clock->delay_ms(item.delay_ms);
        }
    }
    return bsp::Status::ok;
}

bsp::Status EpaperBwScreen::refresh()
{
    bsp::Status status = write_command(config_.refresh_command);
    if (status != bsp::Status::ok) {
        return status;
    }
    return wait_until_idle();
}

}  // namespace device

#endif  // BSP_HAS_CLOCK && BSP_HAS_SPI && BSP_HAS_GPIO
