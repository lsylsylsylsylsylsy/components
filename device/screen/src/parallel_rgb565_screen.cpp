#include "parallel_rgb565_screen.hpp"

#if BSP_HAS_CLOCK && BSP_HAS_FSMC

namespace device {

namespace {
constexpr std::uint16_t kCommandColumnAddress = 0x2AU;
constexpr std::uint16_t kCommandRowAddress = 0x2BU;
constexpr std::uint16_t kCommandMemoryWrite = 0x2CU;
constexpr std::uint16_t kCommandMemoryAccess = 0x36U;
}  // namespace

ParallelRgb565Screen::ParallelRgb565Screen(const Config& config)
    : config_(config),
      rotation_(config.rotation)
{
}

bsp::Status ParallelRgb565Screen::init()
{
    if (config_.interface.parallel_bus == nullptr) {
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

std::uint16_t ParallelRgb565Screen::width() const
{
    if ((rotation_ == ScreenRotation::rotate_90) || (rotation_ == ScreenRotation::rotate_270)) {
        return config_.height;
    }
    return config_.width;
}

std::uint16_t ParallelRgb565Screen::height() const
{
    if ((rotation_ == ScreenRotation::rotate_90) || (rotation_ == ScreenRotation::rotate_270)) {
        return config_.width;
    }
    return config_.height;
}

algorithm::graphics::PixelFormat ParallelRgb565Screen::pixel_format() const
{
    return algorithm::graphics::PixelFormat::rgb565;
}

bsp::Status ParallelRgb565Screen::set_rotation(ScreenRotation rotation)
{
    rotation_ = rotation;
    const std::uint16_t madctl = madctl_for_rotation(rotation);
    return write_command_data(kCommandMemoryAccess, &madctl, 1U);
}

bsp::Status ParallelRgb565Screen::set_backlight(bool enabled)
{
#if BSP_HAS_GPIO
    if (config_.interface.backlight != nullptr) {
        return enabled ? config_.interface.backlight->set() : config_.interface.backlight->reset();
    }
#else
    (void)enabled;
#endif
    return bsp::Status::ok;
}

bsp::Status ParallelRgb565Screen::clear(bool enabled)
{
    std::uint16_t line[64] = {};
    const std::uint16_t color = enabled ? 0xFFFFU : 0x0000U;
    for (std::uint16_t& item : line) {
        item = color;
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

    std::size_t remain = static_cast<std::size_t>(area.width) * area.height;
    while (remain > 0U) {
        const std::size_t chunk = (remain > 64U) ? 64U : remain;
        status = write_data_buffer(line, chunk);
        if (status != bsp::Status::ok) {
            return status;
        }
        remain -= chunk;
    }
    return bsp::Status::ok;
}

bsp::Status ParallelRgb565Screen::flush_rect(const ScreenArea& area,
                                             const void* pixels,
                                             std::size_t length)
{
    if ((pixels == nullptr) || (area.width == 0U) || (area.height == 0U)) {
        return bsp::Status::invalid_argument;
    }
    const std::size_t pixel_count = static_cast<std::size_t>(area.width) * area.height;
    if (length < pixel_count * sizeof(std::uint16_t)) {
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
    return write_data_buffer(static_cast<const std::uint16_t*>(pixels), pixel_count);
}

bsp::Status ParallelRgb565Screen::reset_panel()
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

bsp::Status ParallelRgb565Screen::write_command(std::uint16_t command)
{
    if (config_.interface.parallel_bus == nullptr) {
        return bsp::Status::invalid_argument;
    }
    return config_.interface.parallel_bus->write16(config_.command_offset, command);
}

bsp::Status ParallelRgb565Screen::write_data(std::uint16_t data)
{
    if (config_.interface.parallel_bus == nullptr) {
        return bsp::Status::invalid_argument;
    }
    return config_.interface.parallel_bus->write16(config_.data_offset, data);
}

bsp::Status ParallelRgb565Screen::write_data_buffer(const std::uint16_t* data, std::size_t length)
{
    if (config_.interface.parallel_bus == nullptr) {
        return bsp::Status::invalid_argument;
    }
    return config_.interface.parallel_bus->write_buffer16(config_.data_offset, data, length);
}

bsp::Status ParallelRgb565Screen::write_command_data(std::uint16_t command,
                                                     const std::uint16_t* data,
                                                     std::size_t length)
{
    bsp::Status status = write_command(command);
    if (status != bsp::Status::ok) {
        return status;
    }
    for (std::size_t i = 0U; i < length; ++i) {
        status = write_data(data[i]);
        if (status != bsp::Status::ok) {
            return status;
        }
    }
    return bsp::Status::ok;
}

bsp::Status ParallelRgb565Screen::run_init_sequence()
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

bsp::Status ParallelRgb565Screen::set_window(const ScreenArea& area)
{
    if ((area.x + area.width) > width() || (area.y + area.height) > height()) {
        return bsp::Status::invalid_argument;
    }

    const std::uint16_t x0 = static_cast<std::uint16_t>(area.x + config_.column_offset);
    const std::uint16_t x1 = static_cast<std::uint16_t>(x0 + area.width - 1U);
    const std::uint16_t y0 = static_cast<std::uint16_t>(area.y + config_.row_offset);
    const std::uint16_t y1 = static_cast<std::uint16_t>(y0 + area.height - 1U);
    const std::uint16_t x_data[] = {x0, x1};
    const std::uint16_t y_data[] = {y0, y1};

    bsp::Status status = write_command_data(kCommandColumnAddress, x_data, 2U);
    if (status != bsp::Status::ok) {
        return status;
    }
    return write_command_data(kCommandRowAddress, y_data, 2U);
}

std::uint16_t ParallelRgb565Screen::madctl_for_rotation(ScreenRotation rotation) const
{
    constexpr std::uint16_t kMx = 0x40U;
    constexpr std::uint16_t kMy = 0x80U;
    constexpr std::uint16_t kMv = 0x20U;
    const std::uint16_t color_order = static_cast<std::uint16_t>(config_.madctl & 0x08U);
    switch (rotation) {
    case ScreenRotation::rotate_90:
        return static_cast<std::uint16_t>(kMv | kMx | color_order);
    case ScreenRotation::rotate_180:
        return static_cast<std::uint16_t>(kMx | kMy | color_order);
    case ScreenRotation::rotate_270:
        return static_cast<std::uint16_t>(kMv | kMy | color_order);
    case ScreenRotation::rotate_0:
    default:
        return static_cast<std::uint16_t>(config_.madctl & static_cast<std::uint16_t>(~(kMx | kMy | kMv)));
    }
}

}  // namespace device

#endif  // BSP_HAS_CLOCK && BSP_HAS_FSMC
