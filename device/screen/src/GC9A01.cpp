#include "GC9A01.hpp"

#if DEVICE_HAS_GC9A01

namespace device {
namespace {
constexpr std::uint8_t kColorMode[] = {0x55U};
constexpr std::uint8_t kDisplayFunction[] = {0x00U, 0x20U};
constexpr TftRgb565Screen::InitCommand kInit[] = {
    {0x01U, nullptr, 0U, 120U},
    {0x11U, nullptr, 0U, 120U},
    {0x3AU, kColorMode, sizeof(kColorMode), 0U},
    {0xB6U, kDisplayFunction, sizeof(kDisplayFunction), 0U},
    {0x21U, nullptr, 0U, 0U},
    {0x29U, nullptr, 0U, 20U},
};
}  // namespace

GC9A01::GC9A01(const Config& config) : TftRgb565Screen(config) {}
GC9A01::GC9A01() : TftRgb565Screen(default_config()) {}

GC9A01::Config GC9A01::default_config()
{
    Config config{};
    config.interface.interface = ScreenInterfaceType::spi_4wire;
    config.width = kDefaultWidth;
    config.height = kDefaultHeight;
    config.madctl = 0x08U;
    config.invert = true;
    config.wire_format = WirePixelFormat::rgb565;
    config.init_sequence = kInit;
    config.init_sequence_length = sizeof(kInit) / sizeof(kInit[0]);
    return config;
}

}  // namespace device

#endif  // DEVICE_HAS_GC9A01
