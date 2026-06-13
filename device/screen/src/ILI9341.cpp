#include "ILI9341.hpp"

#if DEVICE_HAS_ILI9341

namespace device {
namespace {
constexpr std::uint8_t kPowerB[] = {0x00U, 0xC1U, 0x30U};
constexpr std::uint8_t kPowerSeq[] = {0x64U, 0x03U, 0x12U, 0x81U};
constexpr std::uint8_t kDriverTimingA[] = {0x85U, 0x00U, 0x78U};
constexpr std::uint8_t kPowerA[] = {0x39U, 0x2CU, 0x00U, 0x34U, 0x02U};
constexpr std::uint8_t kPumpRatio[] = {0x20U};
constexpr std::uint8_t kDriverTimingB[] = {0x00U, 0x00U};
constexpr std::uint8_t kPower1[] = {0x23U};
constexpr std::uint8_t kPower2[] = {0x10U};
constexpr std::uint8_t kVcom1[] = {0x3EU, 0x28U};
constexpr std::uint8_t kVcom2[] = {0x86U};
constexpr std::uint8_t kColorMode[] = {0x55U};
constexpr TftRgb565Screen::InitCommand kInit[] = {
    {0x01U, nullptr, 0U, 120U},
    {0xCFU, kPowerB, sizeof(kPowerB), 0U},
    {0xEDU, kPowerSeq, sizeof(kPowerSeq), 0U},
    {0xE8U, kDriverTimingA, sizeof(kDriverTimingA), 0U},
    {0xCBU, kPowerA, sizeof(kPowerA), 0U},
    {0xF7U, kPumpRatio, sizeof(kPumpRatio), 0U},
    {0xEAU, kDriverTimingB, sizeof(kDriverTimingB), 0U},
    {0xC0U, kPower1, sizeof(kPower1), 0U},
    {0xC1U, kPower2, sizeof(kPower2), 0U},
    {0xC5U, kVcom1, sizeof(kVcom1), 0U},
    {0xC7U, kVcom2, sizeof(kVcom2), 0U},
    {0x3AU, kColorMode, sizeof(kColorMode), 0U},
    {0x11U, nullptr, 0U, 120U},
    {0x29U, nullptr, 0U, 20U},
};
}  // namespace

ILI9341::ILI9341(const Config& config) : TftRgb565Screen(config) {}
ILI9341::ILI9341() : TftRgb565Screen(default_config()) {}

ILI9341::Config ILI9341::default_config()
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

#endif  // DEVICE_HAS_ILI9341
