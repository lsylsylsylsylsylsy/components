#include "UC8176.hpp"

#if DEVICE_HAS_UC8176

namespace device {
namespace {
constexpr std::uint8_t kPsr[] = {0xCFU, 0x08U};
constexpr std::uint8_t kPower[] = {0x07U, 0x07U, 0x3FU, 0x3FU};
constexpr std::uint8_t kTcon[] = {0x22U};
constexpr EpaperBwScreen::InitCommand kInit[] = {
    {0x12U, nullptr, 0U, 10U},
    {0x00U, kPsr, sizeof(kPsr), 0U},
    {0x01U, kPower, sizeof(kPower), 0U},
    {0x60U, kTcon, sizeof(kTcon), 0U},
};
}  // namespace

UC8176::UC8176(const Config& config) : EpaperBwScreen(config) {}
UC8176::UC8176() : EpaperBwScreen(default_config()) {}

UC8176::Config UC8176::default_config()
{
    Config config{};
    config.interface.interface = ScreenInterfaceType::spi_4wire;
    config.width = kDefaultWidth;
    config.height = kDefaultHeight;
    config.init_sequence = kInit;
    config.init_sequence_length = sizeof(kInit) / sizeof(kInit[0]);
    config.write_ram_command = 0x10U;
    config.refresh_command = 0x12U;
    config.deep_sleep_command = 0x02U;
    config.deep_sleep_data = 0x00U;
    return config;
}

}  // namespace device

#endif  // DEVICE_HAS_UC8176
