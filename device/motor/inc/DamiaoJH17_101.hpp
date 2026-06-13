#ifndef DEVICE_DAMIAO_JH17_101_HPP_
#define DEVICE_DAMIAO_JH17_101_HPP_

#include "Damiao.hpp"

namespace device {

/**
 * @brief 达妙 DM-JH17-101-2EC 谐波关节电机 完整实现。
 *
 * 本文件保留完整协议实现，默认参数直接定义在本头文件中；
 * 可在工程中按需单独复制使用。
 */
class DamiaoJH17_101 : public DamiaoMotor {
public:
    using ControlMode = DamiaoMotor::ControlMode;
    using DeviceError = DamiaoMotor::DeviceError;
    using Feedback = DamiaoMotor::Feedback;
    using Profile = DamiaoMotor::Profile;

    static Profile default_profile()
    {
        return Profile{
            .model = DamiaoMotorModel::jh17_101,
            .name = "DM-JH17-101-2EC",
            .transport = DamiaoTransport::can_or_canfd,
            .p_max = 12.566F,
            .v_max = 20.0F,
            .t_max = 80.0F,
            .max_continuous_torque_nm = 24.0F,
            .max_peak_torque_nm = 54.0F,
            .rated_phase_current_a = 6.31F,
            .peak_phase_current_a = 16.85F,
            .max_rotor_temperature_c = 100.0F,
            .max_mos_temperature_c = 100.0F,
            .critical_mos_temperature_c = 120.0F,
        };
    }

    struct Config : public DamiaoMotor::Config {
        Profile profile = default_profile();
    };

    DamiaoJH17_101(bsp::CanBus* can, const Config& config);

    bsp::Status init() override;
    bsp::Status transmit() override;
    bsp::Status receive(const bsp::CanFrame& frame) override;
    bool matches_feedback_frame(const bsp::CanFrame& frame) const;
    bsp::Status update() override;
    bsp::Status stop() override;
    bsp::Status disable() override;
    bool is_online() const override;
    bool has_fault() const override;

    DamiaoMotorModel model() const override;
    const Profile& profile() const override;

    bsp::Status enable() override;
    bsp::Status set_mit_command(float position_rad, float velocity_rad_s, float kp, float kd, float torque_nm) override;
    bsp::Status set_velocity_command(float velocity_rad_s) override;
    bsp::Status set_position_velocity_command(float position_rad, float velocity_rad_s) override;
    bsp::Status set_position_torque_command(float position_rad, float velocity_rad_s, float current_limit_ratio) override;
    const Feedback& feedback() const override;

private:
    bsp::Status send_special_frame(std::uint8_t tail);
    std::uint32_t command_id() const;
    static void put_float_le(float value, std::uint8_t* data);
    static std::uint32_t float_to_uint(float value, float min, float max, std::uint8_t bits);
    static float uint_to_float(std::uint32_t value, float min, float max, std::uint8_t bits);
    bsp::Status validate_command_safety();

    Config config_;
    Feedback feedback_;
    float position_command_rad_;
    float velocity_command_rad_s_;
    float kp_;
    float kd_;
    float torque_command_nm_;
    float current_limit_ratio_;
};

}  // namespace device

#endif  // DEVICE_DAMIAO_JH17_101_HPP_
