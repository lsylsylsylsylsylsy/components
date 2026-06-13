#ifndef DEVICE_GM6020_HPP_
#define DEVICE_GM6020_HPP_

#include "DJI.hpp"

namespace device {

/**
 * @brief DJI RoboMaster GM6020 电压控制电机。
 */
class Motor6020 final : public DjiMotor {
public:
    using Feedback = DjiMotor::Feedback;

    struct Config : public DjiMotor::Config {
        Config()
        {
            profile = DjiMotor::gm6020_profile();
        }
    };

    Motor6020(bsp::CanBus* can, const Config& config);

    bsp::Status init() override;
    bsp::Status transmit() override;
    bsp::Status receive(const bsp::CanFrame& frame) override;
    bsp::Status update() override;
    bsp::Status stop() override;
    bsp::Status disable() override;
    bool is_online() const override;
    bool has_fault() const override;

    bsp::Status set_voltage_raw(std::int16_t voltage_raw);
    bsp::Status set_command_raw(std::int16_t command_raw) override;
    std::int16_t target_command_raw() const override;
    const Feedback& feedback() const override;

private:
    bsp::Status send_voltage_raw(std::int16_t voltage_raw);
    static float clamp_float(float value, float min_value, float max_value);

    Config config_;
    Feedback feedback_;
    std::int16_t target_voltage_raw_;
    bool rotor_position_initialized_;
    std::uint16_t previous_angle_raw_;
    float accumulated_angle_rad_;

    static std::int16_t group_0x1ff_[4];
    static std::int16_t group_0x2ff_[4];
};

}  // namespace device

#endif  // DEVICE_GM6020_HPP_
