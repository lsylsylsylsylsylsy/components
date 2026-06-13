#ifndef DEVICE_LCD1602_HPP_
#define DEVICE_LCD1602_HPP_

#include "bsp_status.hpp"
#include "clock.hpp"
#include "gpio.hpp"
#include "i2c.hpp"

#if BSP_HAS_CLOCK && (BSP_HAS_GPIO || BSP_HAS_I2C)
#define DEVICE_HAS_LCD1602 1

#include <cstddef>
#include <cstdint>

namespace device {

/**
 * @brief HD44780 兼容 LCD1602 字符屏驱动。
 *
 * 支持 GPIO 4 位总线和 PCF8574 I2C 背包两种模式。设备层只依赖 BSP
 * 的 GPIO、I2C 和 Clock 抽象，迁移平台时无需在本文件中保留 STM32 HAL 类型。
 */
class Lcd1602 {
public:
    enum class BusMode : std::uint8_t {
        gpio4bit = 0,
        i2c_pcf8574,
    };

    struct GpioPins {
        bsp::GpioPin* rs = nullptr;
        bsp::GpioPin* en = nullptr;
        bsp::GpioPin* d4 = nullptr;
        bsp::GpioPin* d5 = nullptr;
        bsp::GpioPin* d6 = nullptr;
        bsp::GpioPin* d7 = nullptr;
    };

    struct I2cPins {
        bsp::I2cBus* bus = nullptr;
        std::uint16_t address = 0x4EU;
        std::uint8_t rs_mask = 0x01U;
        std::uint8_t rw_mask = 0x02U;
        std::uint8_t en_mask = 0x04U;
        std::uint8_t backlight_mask = 0x08U;
        std::uint8_t d4_mask = 0x10U;
        std::uint8_t d5_mask = 0x20U;
        std::uint8_t d6_mask = 0x40U;
        std::uint8_t d7_mask = 0x80U;
    };

    struct Config {
        bsp::Clock* clock = nullptr;
        BusMode mode = BusMode::gpio4bit;
        GpioPins gpio = {};
        I2cPins i2c = {};
        std::uint8_t columns = 16U;
        std::uint8_t rows = 2U;
        bool backlight = true;
        std::uint32_t command_delay_us = 40U;
        std::uint32_t clear_delay_ms = 2U;
    };

    Lcd1602();
    explicit Lcd1602(const Config& config);

    bsp::Status init(const Config& config);
    bsp::Status clear();
    bsp::Status home();
    bsp::Status set_cursor(std::uint8_t column, std::uint8_t row);
    bsp::Status write_char(char value);
    bsp::Status write_string(const char* text);
    bsp::Status command(std::uint8_t value);
    bsp::Status data(std::uint8_t value);
    bsp::Status set_backlight(bool enabled);
    bsp::Error last_error() const;

private:
    bsp::Status validate_config(const Config& config);
    bsp::Status write_byte(std::uint8_t value, bool rs);
    bsp::Status write_nibble(std::uint8_t value, bool rs);
    bsp::Status write_i2c_expander(std::uint8_t value);
    bsp::Status write_gpio_nibble(std::uint8_t value, bool rs);
    bsp::Status pulse_enable(std::uint8_t expander_value);
    void delay_ms(std::uint32_t value_ms) const;
    bsp::Status set_error(bsp::Status status, const char* message, std::uint32_t hal_error = 0U);

    Config config_;
    bsp::Error last_error_;
    bool initialized_;
    bool backlight_;
};

}  // namespace device

#else
#define DEVICE_HAS_LCD1602 0
#endif

#endif  // DEVICE_LCD1602_HPP_
