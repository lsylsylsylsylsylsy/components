#include "NT35510.hpp"

#if DEVICE_HAS_NT35510

namespace device {
namespace {
constexpr std::uint16_t kColorMode[] = {0x55U};
constexpr ParallelRgb565Screen::InitCommand kInit[] = {
    {0x01U, nullptr, 0U, 120U},
    {0x11U, nullptr, 0U, 120U},
    {0x3AU, kColorMode, sizeof(kColorMode) / sizeof(kColorMode[0]), 0U},
    {0x29U, nullptr, 0U, 20U},
};
}  // namespace

NT35510::NT35510(const Config& config) : ParallelRgb565Screen(config) {}
NT35510::NT35510() : ParallelRgb565Screen(default_config()) {}

NT35510::Config NT35510::default_config()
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

#endif  // DEVICE_HAS_NT35510
