#include "lcd1602.hpp"

#if DEVICE_HAS_LCD1602

namespace device {

namespace {

constexpr std::uint8_t kClearDisplay = 0x01U;
constexpr std::uint8_t kReturnHome = 0x02U;
constexpr std::uint8_t kEntryModeSet = 0x06U;
constexpr std::uint8_t kDisplayOn = 0x0CU;
constexpr std::uint8_t kFunctionSet4Bit2Line = 0x28U;
constexpr std::uint8_t kSetDdramAddress = 0x80U;
constexpr std::uint8_t kRowOffsets[4] = {0x00U, 0x40U, 0x14U, 0x54U};

}  // namespace

Lcd1602::Lcd1602()
    : config_{},
      last_error_{bsp::Status::not_ready, 0U, "LCD1602 is not initialized"},
      initialized_(false),
      backlight_(true)
{
}

Lcd1602::Lcd1602(const Config& config)
    : Lcd1602()
{
    config_ = config;
}

bsp::Status Lcd1602::init(const Config& config)
{
    const bsp::Status status = validate_config(config);
    if (status != bsp::Status::ok) {
        initialized_ = false;
        return status;
    }

    config_ = config;
    backlight_ = config.backlight;

    delay_ms(50U);
    (void)write_nibble(0x03U, false);
    delay_ms(5U);
    (void)write_nibble(0x03U, false);
    delay_ms(5U);
    (void)write_nibble(0x03U, false);
    delay_ms(1U);
    (void)write_nibble(0x02U, false);

    initialized_ = true;
    if (command(kFunctionSet4Bit2Line) != bsp::Status::ok) {
        return last_error_.status;
    }
    if (command(kDisplayOn) != bsp::Status::ok) {
        return last_error_.status;
    }
    if (command(kEntryModeSet) != bsp::Status::ok) {
        return last_error_.status;
    }
    return clear();
}

bsp::Status Lcd1602::clear()
{
    const bsp::Status status = command(kClearDisplay);
    delay_ms(config_.clear_delay_ms);
    return status;
}

bsp::Status Lcd1602::home()
{
    const bsp::Status status = command(kReturnHome);
    delay_ms(config_.clear_delay_ms);
    return status;
}

bsp::Status Lcd1602::set_cursor(std::uint8_t column, std::uint8_t row)
{
    if (!initialized_) {
        return set_error(bsp::Status::not_ready, "LCD1602 is not initialized");
    }
    if ((column >= config_.columns) || (row >= config_.rows) || (row >= 4U)) {
        return set_error(bsp::Status::invalid_argument, "LCD1602 cursor is out of range");
    }
    return command(static_cast<std::uint8_t>(kSetDdramAddress | (kRowOffsets[row] + column)));
}

bsp::Status Lcd1602::write_char(char value)
{
    return data(static_cast<std::uint8_t>(value));
}

bsp::Status Lcd1602::write_string(const char* text)
{
    if (text == nullptr) {
        return set_error(bsp::Status::invalid_argument, "LCD1602 text is null");
    }
    while (*text != '\0') {
        const bsp::Status status = write_char(*text++);
        if (status != bsp::Status::ok) {
            return status;
        }
    }
    return set_error(bsp::Status::ok, "ok");
}

bsp::Status Lcd1602::command(std::uint8_t value)
{
    if (!initialized_ && value != kFunctionSet4Bit2Line && value != kDisplayOn && value != kEntryModeSet) {
        return set_error(bsp::Status::not_ready, "LCD1602 is not initialized");
    }
    const bsp::Status status = write_byte(value, false);
    if (config_.command_delay_us > 0U) {
        delay_ms(1U);
    }
    return status;
}

bsp::Status Lcd1602::data(std::uint8_t value)
{
    if (!initialized_) {
        return set_error(bsp::Status::not_ready, "LCD1602 is not initialized");
    }
    return write_byte(value, true);
}

bsp::Status Lcd1602::set_backlight(bool enabled)
{
    backlight_ = enabled;
    if (config_.mode == BusMode::i2c_pcf8574) {
        return write_i2c_expander(backlight_ ? config_.i2c.backlight_mask : 0U);
    }
    return set_error(bsp::Status::ok, "ok");
}

bsp::Error Lcd1602::last_error() const
{
    return last_error_;
}

bsp::Status Lcd1602::validate_config(const Config& config)
{
    if ((config.clock == nullptr) || (config.columns == 0U) || (config.rows == 0U)) {
        return set_error(bsp::Status::invalid_argument, "LCD1602 basic config is invalid");
    }
    if (config.mode == BusMode::gpio4bit) {
#if BSP_HAS_GPIO
        const GpioPins& gpio = config.gpio;
        if ((gpio.rs == nullptr) || (gpio.en == nullptr) || (gpio.d4 == nullptr) ||
            (gpio.d5 == nullptr) || (gpio.d6 == nullptr) || (gpio.d7 == nullptr) ||
            !gpio.rs->is_valid() || !gpio.en->is_valid() || !gpio.d4->is_valid() ||
            !gpio.d5->is_valid() || !gpio.d6->is_valid() || !gpio.d7->is_valid()) {
            return set_error(bsp::Status::invalid_argument, "LCD1602 GPIO config is invalid");
        }
#else
        return set_error(bsp::Status::unsupported, "LCD1602 GPIO mode requires BSP GPIO");
#endif
    } else {
#if BSP_HAS_I2C
        if (config.i2c.bus == nullptr) {
            return set_error(bsp::Status::invalid_argument, "LCD1602 I2C config is invalid");
        }
#else
        return set_error(bsp::Status::unsupported, "LCD1602 I2C mode requires BSP I2C");
#endif
    }
    return set_error(bsp::Status::ok, "ok");
}

bsp::Status Lcd1602::write_byte(std::uint8_t value, bool rs)
{
    bsp::Status status = write_nibble(static_cast<std::uint8_t>(value >> 4U), rs);
    if (status != bsp::Status::ok) {
        return status;
    }
    return write_nibble(static_cast<std::uint8_t>(value & 0x0FU), rs);
}

bsp::Status Lcd1602::write_nibble(std::uint8_t value, bool rs)
{
    if (config_.mode == BusMode::gpio4bit) {
        return write_gpio_nibble(value, rs);
    }

#if BSP_HAS_I2C
    std::uint8_t expander = backlight_ ? config_.i2c.backlight_mask : 0U;
    if (rs) {
        expander |= config_.i2c.rs_mask;
    }
    if ((value & 0x01U) != 0U) {
        expander |= config_.i2c.d4_mask;
    }
    if ((value & 0x02U) != 0U) {
        expander |= config_.i2c.d5_mask;
    }
    if ((value & 0x04U) != 0U) {
        expander |= config_.i2c.d6_mask;
    }
    if ((value & 0x08U) != 0U) {
        expander |= config_.i2c.d7_mask;
    }
    return pulse_enable(expander);
#else
    (void)value;
    (void)rs;
    return set_error(bsp::Status::unsupported, "LCD1602 I2C mode requires BSP I2C");
#endif
}

bsp::Status Lcd1602::write_i2c_expander(std::uint8_t value)
{
#if BSP_HAS_I2C
    const bsp::Status status = config_.i2c.bus->master_transmit(config_.i2c.address,
                                                                &value,
                                                                1U,
                                                                bsp::kDefaultTimeoutMs);
    if (status != bsp::Status::ok) {
        return set_error(status, "LCD1602 I2C write failed", config_.i2c.bus->last_error().hal_error);
    }
    return set_error(bsp::Status::ok, "ok");
#else
    (void)value;
    return set_error(bsp::Status::unsupported, "LCD1602 I2C mode requires BSP I2C");
#endif
}

bsp::Status Lcd1602::write_gpio_nibble(std::uint8_t value, bool rs)
{
#if BSP_HAS_GPIO
    (void)config_.gpio.rs->write(rs);
    (void)config_.gpio.d4->write((value & 0x01U) != 0U);
    (void)config_.gpio.d5->write((value & 0x02U) != 0U);
    (void)config_.gpio.d6->write((value & 0x04U) != 0U);
    (void)config_.gpio.d7->write((value & 0x08U) != 0U);
    (void)config_.gpio.en->set();
    delay_ms(1U);
    (void)config_.gpio.en->reset();
    delay_ms(1U);
    return set_error(bsp::Status::ok, "ok");
#else
    (void)value;
    (void)rs;
    return set_error(bsp::Status::unsupported, "LCD1602 GPIO mode requires BSP GPIO");
#endif
}

bsp::Status Lcd1602::pulse_enable(std::uint8_t expander_value)
{
    bsp::Status status = write_i2c_expander(static_cast<std::uint8_t>(expander_value | config_.i2c.en_mask));
    if (status != bsp::Status::ok) {
        return status;
    }
    delay_ms(1U);
    status = write_i2c_expander(static_cast<std::uint8_t>(expander_value & ~config_.i2c.en_mask));
    delay_ms(1U);
    return status;
}

void Lcd1602::delay_ms(std::uint32_t value_ms) const
{
    config_.clock->delay_ms(value_ms);
}

bsp::Status Lcd1602::set_error(bsp::Status status, const char* message, std::uint32_t hal_error)
{
    last_error_ = bsp::Error{status, hal_error, message};
    return status;
}

}  // namespace device

#endif  // DEVICE_HAS_LCD1602
