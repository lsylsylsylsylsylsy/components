#include "SSD1963.hpp"

#if DEVICE_HAS_SSD1963

namespace device {
namespace {
constexpr std::uint16_t kPllMnp[] = {0x23U, 0x02U, 0x54U};
constexpr std::uint16_t kPllStart[] = {0x01U};
constexpr std::uint16_t kPllUse[] = {0x03U};
constexpr std::uint16_t kLshift[] = {0x03U, 0xFFU, 0xFFU};
constexpr std::uint16_t kPixelFormat[] = {0x55U};
constexpr std::uint16_t kRgbMode[] = {0x0CU, 0x00U, 0x0BU};
constexpr ParallelRgb565Screen::InitCommand kInit[] = {
    {0x01U, nullptr, 0U, 20U},
    {0xE2U, kPllMnp, sizeof(kPllMnp) / sizeof(kPllMnp[0]), 0U},
    {0xE0U, kPllStart, sizeof(kPllStart) / sizeof(kPllStart[0]), 10U},
    {0xE0U, kPllUse, sizeof(kPllUse) / sizeof(kPllUse[0]), 10U},
    {0x01U, nullptr, 0U, 20U},
    {0xE6U, kLshift, sizeof(kLshift) / sizeof(kLshift[0]), 0U},
    {0xF0U, kPixelFormat, sizeof(kPixelFormat) / sizeof(kPixelFormat[0]), 0U},
    {0xB0U, kRgbMode, sizeof(kRgbMode) / sizeof(kRgbMode[0]), 0U},
    {0x29U, nullptr, 0U, 20U},
};
}  // namespace

SSD1963::SSD1963(const Config& config) : ParallelRgb565Screen(config) {}
SSD1963::SSD1963() : ParallelRgb565Screen(default_config()) {}

SSD1963::Config SSD1963::default_config()
{
    Config config{};
    config.interface.interface = ScreenInterfaceType::parallel_8080;
    config.width = kDefaultWidth;
    config.height = kDefaultHeight;
    config.madctl = 0x00U;
    config.init_sequence = kInit;
    config.init_sequence_length = sizeof(kInit) / sizeof(kInit[0]);
    return config;
}

}  // namespace device

#endif  // DEVICE_HAS_SSD1963
