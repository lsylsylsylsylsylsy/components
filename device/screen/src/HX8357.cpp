#include "HX8357.hpp"

#if DEVICE_HAS_HX8357

namespace device {
namespace {
constexpr std::uint16_t kColorMode[] = {0x55U};
constexpr std::uint16_t kPower[] = {0x44U, 0x41U, 0x06U};
constexpr ParallelRgb565Screen::InitCommand kInit[] = {
    {0x01U, nullptr, 0U, 120U},
    {0x11U, nullptr, 0U, 120U},
    {0xB9U, kPower, sizeof(kPower) / sizeof(kPower[0]), 0U},
    {0x3AU, kColorMode, sizeof(kColorMode) / sizeof(kColorMode[0]), 0U},
    {0x29U, nullptr, 0U, 20U},
};
}  // namespace

HX8357::HX8357(const Config& config) : ParallelRgb565Screen(config) {}
HX8357::HX8357() : ParallelRgb565Screen(default_config()) {}

HX8357::Config HX8357::default_config()
{
    Config config{};
    config.interface.interface = ScreenInterfaceType::parallel_8080;
    config.width = kDefaultWidth;
    config.height = kDefaultHeight;
    config.madctl = 0x08U;
    config.init_sequence = kInit;
    config.init_sequence_length = sizeof(kInit) / sizeof(kInit[0]);
    return config;
}

}  // namespace device

#endif  // DEVICE_HAS_HX8357
