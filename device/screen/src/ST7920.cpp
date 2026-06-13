#include "ST7920.hpp"

#if DEVICE_HAS_ST7920

namespace device {

ST7920::ST7920(const Config& config)
    : config_(config),
      rotation_(config.rotation)
{
}

ST7920::ST7920()
    : ST7920(default_config())
{
}

ST7920::Config ST7920::default_config()
{
    Config config{};
    config.interface.interface = ScreenInterfaceType::st7920_serial;
    return config;
}

bsp::Status ST7920::init()
{
    if (config_.interface.spi_bus == nullptr) {
        return bsp::Status::invalid_argument;
    }
    bsp::Status status = reset_panel();
    if (status != bsp::Status::ok) {
        return status;
    }
    const std::uint8_t init[] = {0x30U, 0x0CU, 0x01U, 0x06U, 0x34U, 0x36U};
    for (std::uint8_t command : init) {
        status = write_command(command);
        if (status != bsp::Status::ok) {
            return status;
        }
        if ((command == 0x01U) && (config_.interface.clock != nullptr)) {
            config_.interface.clock->delay_ms(2U);
        }
    }
    return bsp::Status::ok;
}

std::uint16_t ST7920::width() const
{
    return config_.width;
}

std::uint16_t ST7920::height() const
{
    return config_.height;
}

algorithm::graphics::PixelFormat ST7920::pixel_format() const
{
    return algorithm::graphics::PixelFormat::mono1;
}

bsp::Status ST7920::set_rotation(ScreenRotation rotation)
{
    rotation_ = rotation;
    return bsp::Status::ok;
}

bsp::Status ST7920::set_backlight(bool enabled)
{
    if (config_.interface.backlight == nullptr) {
        return bsp::Status::ok;
    }
    return enabled ? config_.interface.backlight->set() : config_.interface.backlight->reset();
}

bsp::Status ST7920::clear(bool enabled)
{
    std::uint8_t row[16] = {};
    for (std::uint8_t& item : row) {
        item = enabled ? 0xFFU : 0x00U;
    }
    const ScreenArea area{0U, 0U, config_.width, config_.height};
    return flush_rect(area, row, sizeof(row));
}

bsp::Status ST7920::flush_rect(const ScreenArea& area,
                               const void* pixels,
                               std::size_t length)
{
    if ((pixels == nullptr) || (area.x != 0U) || (area.y != 0U) ||
        (area.width != config_.width) || (area.height != config_.height)) {
        return bsp::Status::unsupported;
    }

    const std::size_t row_bytes = config_.width / 8U;
    const std::size_t full_size = row_bytes * config_.height;
    const std::uint8_t* bytes = static_cast<const std::uint8_t*>(pixels);
    const bool repeated_row = (length == row_bytes);
    if ((length < full_size) && !repeated_row) {
        return bsp::Status::invalid_argument;
    }

    for (std::uint8_t y = 0U; y < config_.height; ++y) {
        const std::uint8_t y_addr = static_cast<std::uint8_t>(y & 0x1FU);
        const std::uint8_t x_addr = (y < 32U) ? 0x80U : 0x88U;
        bsp::Status status = write_command(static_cast<std::uint8_t>(0x80U | y_addr));
        if (status != bsp::Status::ok) {
            return status;
        }
        status = write_command(x_addr);
        if (status != bsp::Status::ok) {
            return status;
        }
        const std::uint8_t* row = repeated_row ? bytes : (bytes + static_cast<std::size_t>(y) * row_bytes);
        for (std::size_t i = 0U; i < row_bytes; ++i) {
            status = write_data(row[i]);
            if (status != bsp::Status::ok) {
                return status;
            }
        }
    }
    return bsp::Status::ok;
}

bsp::Status ST7920::reset_panel()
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

bsp::Status ST7920::write_command(std::uint8_t command)
{
    return write_serial(0xF8U, command);
}

bsp::Status ST7920::write_data(std::uint8_t value)
{
    return write_serial(0xFAU, value);
}

bsp::Status ST7920::write_serial(std::uint8_t sync, std::uint8_t value)
{
    if (config_.interface.spi_bus == nullptr) {
        return bsp::Status::invalid_argument;
    }
    const std::uint8_t packet[3] = {
        sync,
        static_cast<std::uint8_t>(value & 0xF0U),
        static_cast<std::uint8_t>((value << 4U) & 0xF0U),
    };
    if (config_.interface.chip_select != nullptr) {
        config_.interface.chip_select->reset();
    }
    const bsp::Status status = config_.interface.spi_bus->transmit(packet, sizeof(packet), config_.interface.timeout_ms);
    if (config_.interface.chip_select != nullptr) {
        config_.interface.chip_select->set();
    }
    return status;
}

}  // namespace device

#endif  // DEVICE_HAS_ST7920
