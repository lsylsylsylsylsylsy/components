#include "ST7796.hpp"

#if DEVICE_HAS_ST7796

namespace device {
namespace {
constexpr std::uint8_t kPower1[] = {0x10U, 0x10U};
constexpr std::uint8_t kPower2[] = {0x41U};
constexpr std::uint8_t kVcom[] = {0x00U, 0x22U, 0x80U};
constexpr std::uint8_t kFrameRate[] = {0xA0U};
constexpr std::uint8_t kColorMode[] = {0x55U};
constexpr TftRgb565Screen::InitCommand kInit[] = {
    {0x01U, nullptr, 0U, 120U},
    {0x11U, nullptr, 0U, 120U},
    {0xC0U, kPower1, sizeof(kPower1), 0U},
    {0xC1U, kPower2, sizeof(kPower2), 0U},
    {0xC5U, kVcom, sizeof(kVcom), 0U},
    {0xB1U, kFrameRate, sizeof(kFrameRate), 0U},
    {0x3AU, kColorMode, sizeof(kColorMode), 0U},
    {0x29U, nullptr, 0U, 20U},
};
}  // namespace

ST7796::ST7796(const Config& config) : TftRgb565Screen(config) {}
ST7796::ST7796() : TftRgb565Screen(default_config()) {}

ST7796::Config ST7796::default_config()
{
    Config config{};
    config.interface.interface = ScreenInterfaceType::spi_4wire;
    config.width = kDefaultWidth;
    config.height = kDefaultHeight;
    config.madctl = 0x08U;
    config.wire_format = WirePixelFormat::rgb565;
    config.init_sequence = kInit;
    config.init_sequence_length = sizeof(kInit) / sizeof(kInit[0]);
    return config;
}

}  // namespace device

#endif  // DEVICE_HAS_ST7796
