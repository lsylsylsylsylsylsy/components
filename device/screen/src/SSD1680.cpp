#include "SSD1680.hpp"

#if DEVICE_HAS_SSD1680

namespace device {
namespace {
constexpr std::uint8_t kDriverOutput[] = {0x79U, 0x00U, 0x00U};
constexpr std::uint8_t kDataEntry[] = {0x03U};
constexpr std::uint8_t kBorder[] = {0x05U};
constexpr std::uint8_t kDisplayUpdate[] = {0xF7U};
constexpr EpaperBwScreen::InitCommand kInit[] = {
    {0x12U, nullptr, 0U, 10U},
    {0x01U, kDriverOutput, sizeof(kDriverOutput), 0U},
    {0x11U, kDataEntry, sizeof(kDataEntry), 0U},
    {0x3CU, kBorder, sizeof(kBorder), 0U},
    {0x22U, kDisplayUpdate, sizeof(kDisplayUpdate), 0U},
};
}  // namespace

SSD1680::SSD1680(const Config& config) : EpaperBwScreen(config) {}
SSD1680::SSD1680() : EpaperBwScreen(default_config()) {}

SSD1680::Config SSD1680::default_config()
{
    Config config{};
    config.interface.interface = ScreenInterfaceType::spi_4wire;
    config.width = kDefaultWidth;
    config.height = kDefaultHeight;
    config.init_sequence = kInit;
    config.init_sequence_length = sizeof(kInit) / sizeof(kInit[0]);
    config.write_ram_command = 0x24U;
    config.refresh_command = 0x20U;
    return config;
}

}  // namespace device

#endif  // DEVICE_HAS_SSD1680
