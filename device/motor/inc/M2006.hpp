#ifndef DEVICE_M2006_HPP_
#define DEVICE_M2006_HPP_

#include "DJI.hpp"

namespace device {

/**
 * @brief DJI RoboMaster M2006 + C610 电流控制电机。
 */
class Motor2006 final : public DjiMotor {
public:
    using Feedback = DjiMotor::Feedback;

    struct Config : public DjiMotor::Config {
        Config()
        {
            profile = DjiMotor::m2006_c610_profile();
        }
    };

    Motor2006(bsp::CanBus* can, const Config& config);

    bsp::Status init() override;
    bsp::Status transmit() override;
    bsp::Status receive(const bsp::CanFrame& frame) override;
    bsp::Status update() override;
    bsp::Status stop() override;
    bsp::Status disable() override;
    bool is_online() const override;
    bool has_fault() const override;

    bsp::Status set_torque_nm(float torque_nm);
    bsp::Status set_command_raw(std::int16_t command_raw) override;
    float target_torque_nm() const;
    std::int16_t target_command_raw() const override;
    const Feedback& feedback() const override;

private:
    bsp::Status send_command_raw(std::int16_t command_raw);
    std::int16_t torque_to_raw(float torque_nm) const;
    static float abs_float(float value);
    static float clamp_float(float value, float min_value, float max_value);

    Config config_;
    Feedback feedback_;
    float target_torque_nm_;
    std::int16_t target_command_raw_;
    bool rotor_position_initialized_;
    std::uint16_t previous_angle_raw_;
    float accumulated_rotor_angle_rad_;

    static std::int16_t group_0x200_[4];
    static std::int16_t group_0x1ff_[4];
};

}  // namespace device

#endif  // DEVICE_M2006_HPP_
