#include "ST7735.hpp"

#if DEVICE_HAS_ST7735

namespace device {
namespace {
constexpr std::uint8_t kFrameRate1[] = {0x01U, 0x2CU, 0x2DU};
constexpr std::uint8_t kFrameRate2[] = {0x01U, 0x2CU, 0x2DU};
constexpr std::uint8_t kFrameRate3[] = {0x01U, 0x2CU, 0x2DU, 0x01U, 0x2CU, 0x2DU};
constexpr std::uint8_t kInversion[] = {0x07U};
constexpr std::uint8_t kPower1[] = {0xA2U, 0x02U, 0x84U};
constexpr std::uint8_t kPower2[] = {0xC5U};
constexpr std::uint8_t kPower3[] = {0x0AU, 0x00U};
constexpr std::uint8_t kPower4[] = {0x8AU, 0x2AU};
constexpr std::uint8_t kPower5[] = {0x8AU, 0xEEU};
constexpr std::uint8_t kVcom[] = {0x0EU};
constexpr std::uint8_t kColorMode[] = {0x05U};
constexpr TftRgb565Screen::InitCommand kInit[] = {
    {0x01U, nullptr, 0U, 120U},
    {0x11U, nullptr, 0U, 120U},
    {0xB1U, kFrameRate1, sizeof(kFrameRate1), 0U},
    {0xB2U, kFrameRate2, sizeof(kFrameRate2), 0U},
    {0xB3U, kFrameRate3, sizeof(kFrameRate3), 0U},
    {0xB4U, kInversion, sizeof(kInversion), 0U},
    {0xC0U, kPower1, sizeof(kPower1), 0U},
    {0xC1U, kPower2, sizeof(kPower2), 0U},
    {0xC2U, kPower3, sizeof(kPower3), 0U},
    {0xC3U, kPower4, sizeof(kPower4), 0U},
    {0xC4U, kPower5, sizeof(kPower5), 0U},
    {0xC5U, kVcom, sizeof(kVcom), 0U},
    {0x3AU, kColorMode, sizeof(kColorMode), 0U},
    {0x29U, nullptr, 0U, 20U},
};
}  // namespace

ST7735::ST7735(const Config& config) : TftRgb565Screen(config) {}
ST7735::ST7735() : TftRgb565Screen(default_config()) {}

ST7735::Config ST7735::default_config()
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

#endif  // DEVICE_HAS_ST7735
