#include "tft_rgb565_screen.hpp"

#if BSP_HAS_CLOCK && BSP_HAS_SPI && BSP_HAS_GPIO

namespace device {

namespace {

constexpr std::uint8_t kCommandColumnAddress = 0x2AU;
constexpr std::uint8_t kCommandRowAddress = 0x2BU;
constexpr std::uint8_t kCommandMemoryWrite = 0x2CU;
constexpr std::uint8_t kCommandMemoryAccess = 0x36U;

void put_u16_be(std::uint8_t* out, std::uint16_t value)
{
    out[0] = static_cast<std::uint8_t>(value >> 8U);
    out[1] = static_cast<std::uint8_t>(value & 0xFFU);
}

}  // namespace

TftRgb565Screen::TftRgb565Screen(const Config& config)
    : config_(config),
      rotation_(config.rotation)
{
}

bsp::Status TftRgb565Screen::init()
{
    if ((config_.interface.interface != ScreenInterfaceType::spi_4wire) ||
        (config_.interface.spi_bus == nullptr) ||
        (config_.interface.data_command == nullptr)) {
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
    status = write_command(config_.invert ? 0x21U : 0x20U);
    if (status != bsp::Status::ok) {
        return status;
    }
    status = set_rotation(rotation_);
    if (status != bsp::Status::ok) {
        return status;
    }
    return set_backlight(true);
}

std::uint16_t TftRgb565Screen::width() const
{
    if ((rotation_ == ScreenRotation::rotate_90) || (rotation_ == ScreenRotation::rotate_270)) {
        return config_.height;
    }
    return config_.width;
}

std::uint16_t TftRgb565Screen::height() const
{
    if ((rotation_ == ScreenRotation::rotate_90) || (rotation_ == ScreenRotation::rotate_270)) {
        return config_.width;
    }
    return config_.height;
}

algorithm::graphics::PixelFormat TftRgb565Screen::pixel_format() const
{
    return algorithm::graphics::PixelFormat::rgb565;
}

bsp::Status TftRgb565Screen::set_rotation(ScreenRotation rotation)
{
    rotation_ = rotation;
    const std::uint8_t madctl = madctl_for_rotation(rotation);
    return write_command_data(kCommandMemoryAccess, &madctl, 1U);
}

bsp::Status TftRgb565Screen::set_backlight(bool enabled)
{
    if (config_.interface.backlight == nullptr) {
        return bsp::Status::ok;
    }
    return enabled ? config_.interface.backlight->set() : config_.interface.backlight->reset();
}

bsp::Status TftRgb565Screen::clear(bool enabled)
{
    const std::uint16_t color = enabled ? 0xFFFFU : 0x0000U;
    std::uint8_t line[64] = {};
    for (std::size_t i = 0U; i < sizeof(line); i += 2U) {
        put_u16_be(&line[i], color);
    }

    const ScreenArea area{0U, 0U, width(), height()};
    bsp::Status status = set_window(area);
    if (status != bsp::Status::ok) {
        return status;
    }
    status = write_command(kCommandMemoryWrite);
    if (status != bsp::Status::ok) {
        return status;
    }

    if (config_.wire_format == WirePixelFormat::rgb565) {
        std::size_t remain = static_cast<std::size_t>(area.width) * area.height * 2U;
        while (remain > 0U) {
            const std::size_t chunk = (remain > sizeof(line)) ? sizeof(line) : remain;
            status = write_data(line, chunk);
            if (status != bsp::Status::ok) {
                return status;
            }
            remain -= chunk;
        }
        return bsp::Status::ok;
    }

    std::uint8_t rgb666[96] = {};
    const std::uint8_t red = static_cast<std::uint8_t>(color >> 8U) & 0xF8U;
    const std::uint8_t green = static_cast<std::uint8_t>(color >> 3U) & 0xFCU;
    const std::uint8_t blue = static_cast<std::uint8_t>(color << 3U) & 0xF8U;
    for (std::size_t i = 0U; i < 32U; ++i) {
        rgb666[i * 3U] = red;
        rgb666[i * 3U + 1U] = green;
        rgb666[i * 3U + 2U] = blue;
    }
    std::size_t remain_pixels = static_cast<std::size_t>(area.width) * area.height;
    while (remain_pixels > 0U) {
        const std::size_t chunk_pixels = (remain_pixels > 32U) ? 32U : remain_pixels;
        status = write_data(rgb666, chunk_pixels * 3U);
        if (status != bsp::Status::ok) {
            return status;
        }
        remain_pixels -= chunk_pixels;
    }
    return bsp::Status::ok;
}

bsp::Status TftRgb565Screen::flush_rect(const ScreenArea& area,
                                        const void* pixels,
                                        std::size_t length)
{
    if ((pixels == nullptr) || (area.width == 0U) || (area.height == 0U)) {
        return bsp::Status::invalid_argument;
    }
    const std::size_t pixel_count = static_cast<std::size_t>(area.width) * area.height;
    if (length < pixel_count * 2U) {
        return bsp::Status::invalid_argument;
    }

    bsp::Status status = set_window(area);
    if (status != bsp::Status::ok) {
        return status;
    }
    status = write_command(kCommandMemoryWrite);
    if (status != bsp::Status::ok) {
        return status;
    }

    const std::uint8_t* bytes = static_cast<const std::uint8_t*>(pixels);
    if (config_.wire_format == WirePixelFormat::rgb565) {
        return write_data(bytes, pixel_count * 2U);
    }

    std::uint8_t converted[96] = {};
    std::size_t offset = 0U;
    while (offset < pixel_count) {
        const std::size_t chunk_pixels = ((pixel_count - offset) > 32U) ? 32U : (pixel_count - offset);
        for (std::size_t i = 0U; i < chunk_pixels; ++i) {
            const std::uint16_t color = static_cast<std::uint16_t>((bytes[(offset + i) * 2U] << 8U) |
                                                                   bytes[(offset + i) * 2U + 1U]);
            converted[i * 3U] = static_cast<std::uint8_t>(color >> 8U) & 0xF8U;
            converted[i * 3U + 1U] = static_cast<std::uint8_t>(color >> 3U) & 0xFCU;
            converted[i * 3U + 2U] = static_cast<std::uint8_t>(color << 3U) & 0xF8U;
        }
        status = write_data(converted, chunk_pixels * 3U);
        if (status != bsp::Status::ok) {
            return status;
        }
        offset += chunk_pixels;
    }
    return bsp::Status::ok;
}

bsp::Status TftRgb565Screen::reset_panel()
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

bsp::Status TftRgb565Screen::write_command(std::uint8_t command)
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

bsp::Status TftRgb565Screen::write_data(const std::uint8_t* data, std::size_t length)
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

bsp::Status TftRgb565Screen::write_command_data(std::uint8_t command,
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

bsp::Status TftRgb565Screen::run_init_sequence()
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

bsp::Status TftRgb565Screen::set_window(const ScreenArea& area)
{
    if ((area.x + area.width) > width() || (area.y + area.height) > height()) {
        return bsp::Status::invalid_argument;
    }

    const std::uint16_t x0 = static_cast<std::uint16_t>(area.x + config_.column_offset);
    const std::uint16_t x1 = static_cast<std::uint16_t>(x0 + area.width - 1U);
    const std::uint16_t y0 = static_cast<std::uint16_t>(area.y + config_.row_offset);
    const std::uint16_t y1 = static_cast<std::uint16_t>(y0 + area.height - 1U);

    std::uint8_t data[4] = {};
    put_u16_be(&data[0], x0);
    put_u16_be(&data[2], x1);
    bsp::Status status = write_command_data(kCommandColumnAddress, data, sizeof(data));
    if (status != bsp::Status::ok) {
        return status;
    }
    put_u16_be(&data[0], y0);
    put_u16_be(&data[2], y1);
    return write_command_data(kCommandRowAddress, data, sizeof(data));
}

std::uint8_t TftRgb565Screen::madctl_for_rotation(ScreenRotation rotation) const
{
    constexpr std::uint8_t kMx = 0x40U;
    constexpr std::uint8_t kMy = 0x80U;
    constexpr std::uint8_t kMv = 0x20U;
    const std::uint8_t color_order = static_cast<std::uint8_t>(config_.madctl & 0x08U);
    switch (rotation) {
    case ScreenRotation::rotate_90:
        return static_cast<std::uint8_t>(kMv | kMx | color_order);
    case ScreenRotation::rotate_180:
        return static_cast<std::uint8_t>(kMx | kMy | color_order);
    case ScreenRotation::rotate_270:
        return static_cast<std::uint8_t>(kMv | kMy | color_order);
    case ScreenRotation::rotate_0:
    default:
        return static_cast<std::uint8_t>(config_.madctl & static_cast<std::uint8_t>(~(kMx | kMy | kMv)));
    }
}

}  // namespace device

#endif  // BSP_HAS_CLOCK && BSP_HAS_SPI && BSP_HAS_GPIO
