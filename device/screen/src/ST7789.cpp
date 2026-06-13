#include "ST7789.hpp"

#if DEVICE_HAS_ST7789

namespace device {
namespace {
constexpr std::uint8_t kColorMode[] = {0x55U};
constexpr TftRgb565Screen::InitCommand kInit[] = {
    {0x01U, nullptr, 0U, 120U},
    {0x11U, nullptr, 0U, 120U},
    {0x3AU, kColorMode, sizeof(kColorMode), 0U},
    {0x21U, nullptr, 0U, 0U},
    {0x29U, nullptr, 0U, 20U},
};
}  // namespace

ST7789::ST7789(const Config& config) : TftRgb565Screen(config) {}
ST7789::ST7789() : TftRgb565Screen(default_config()) {}

ST7789::Config ST7789::default_config()
{
    Config config{};
    config.interface.interface = ScreenInterfaceType::spi_4wire;
    config.width = kDefaultWidth;
    config.height = kDefaultHeight;
    config.madctl = 0x00U;
    config.invert = true;
    config.wire_format = WirePixelFormat::rgb565;
    config.init_sequence = kInit;
    config.init_sequence_length = sizeof(kInit) / sizeof(kInit[0]);
    return config;
}

}  // namespace device

#endif  // DEVICE_HAS_ST7789
