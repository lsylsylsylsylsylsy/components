#ifndef DEVICE_SERVO_HPP_
#define DEVICE_SERVO_HPP_

#include "bsp_status.hpp"
#include "pwm_output.hpp"

#if BSP_HAS_PWM_OUTPUT
#define DEVICE_HAS_SERVO 1

#include <cstdint>

namespace device {

/**
 * @brief 标准 PWM 舵机控制类。
 *
 * 底层 PWM 输出由 BSP PwmOutput 提供，设备层只负责角度和脉宽映射。
 */
class Servo {
public:
    static constexpr float kPi = 3.14159265358979323846F;

    struct Config {
        bsp::PwmOutput* pwm = nullptr;
        std::uint16_t min_pulse_us = 500U;
        std::uint16_t neutral_pulse_us = 1500U;
        std::uint16_t max_pulse_us = 2500U;
        float min_angle_rad = -kPi / 2.0F;
        float neutral_angle_rad = 0.0F;
        float max_angle_rad = kPi / 2.0F;
        bool clamp_angle = true;
        bool auto_start = true;
        bool start_at_neutral = true;
    };

    struct Data {
        float target_angle_rad = 0.0F;
        std::uint16_t pulse_us = 1500U;
        bool enabled = false;
        bool initialized = false;
    };

    Servo();
    explicit Servo(const Config& config);

    bsp::Status init(const Config& config);
    bsp::Status enable();
    bsp::Status disable();
    bsp::Status set_angle_rad(float angle_rad);
    bsp::Status set_pulse_us(std::uint16_t pulse_us);
    bsp::Status transmit();

    const Data& data() const;
    const Data& gettxdata() const;
    bsp::Error last_error() const;

private:
    bsp::Status validate_config(const Config& config);
    std::uint16_t angle_to_pulse_us(float angle_rad) const;
    float clamp_float(float value, float min_value, float max_value) const;
    bsp::Status set_error(bsp::Status status, const char* message, std::uint32_t hal_error = 0U);

    Config config_;
    Data data_;
    bsp::Error last_error_;
};

}  // namespace device

#else
#define DEVICE_HAS_SERVO 0
#endif

#endif  // DEVICE_SERVO_HPP_
