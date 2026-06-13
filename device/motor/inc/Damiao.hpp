#ifndef DEVICE_DAMIAO_HPP_
#define DEVICE_DAMIAO_HPP_

#include "motor.hpp"

namespace device {

enum class DamiaoMotorModel : std::uint8_t {
    j3507,
    j4310,
    j4340,
    j6006,
    j6248p,
    j8006,
    j8009,
    j8520p,
    j10010,
    j10422p,
    s2325,
    s3519,
    h3510,
    h55,
    h6215,
    h65,
    g6220,
    d5730,
    jh11_51,
    jh11_101,
    jh14_51,
    jh14_101,
    jh17_51,
    jh17_101,
};

enum class DamiaoTransport : std::uint8_t {
    can,
    can_or_canfd,
    ethercat_canfd,
};

/**
 * @brief 达妙电机纯虚模板基类。
 *
 * 该类只定义达妙电机共同的模式、反馈和参数结构，不实现 CAN/CANFD/EtherCAT
 * 协议。每个具体电机文件应自行保存配置、打包命令、解析反馈并
 * 执行安全保护，这样工程可以只复制实际使用的型号文件。
 */
class DamiaoMotor : public Motor {
public:
    enum class ControlMode : std::uint8_t {
        mit = 1,
        position_velocity = 2,
        velocity = 3,
        position_torque = 4,
    };

    enum class DeviceError : std::uint8_t {
        disabled = 0x0,
        enabled = 0x1,
        over_voltage = 0x8,
        under_voltage = 0x9,
        over_current = 0xA,
        mos_over_temp = 0xB,
        rotor_over_temp = 0xC,
        communication_lost = 0xD,
        overload = 0xE,
    };

    struct Feedback {
        std::uint8_t id = 0U;
        DeviceError error = DeviceError::disabled;
        float position_rad = 0.0F;
        float velocity_rad_s = 0.0F;
        float torque_nm = 0.0F;
        float mos_temperature_c = 0.0F;
        float rotor_temperature_c = 0.0F;
    };

    struct Profile {
        DamiaoMotorModel model = DamiaoMotorModel::j4310;
        const char* name = "DM-J4310-2EC";
        DamiaoTransport transport = DamiaoTransport::can_or_canfd;
        float p_max = 12.5F;
        float v_max = 21.0F;
        float t_max = 7.5F;
        float max_continuous_torque_nm = 3.0F;
        float max_peak_torque_nm = 7.0F;
        float rated_phase_current_a = 3.7F;
        float peak_phase_current_a = 7.2F;
        float max_rotor_temperature_c = 100.0F;
        float max_mos_temperature_c = 100.0F;
        float critical_mos_temperature_c = 120.0F;
    };

    struct Config {
        std::uint16_t can_id = 1U;
        std::uint16_t master_id = 0U;
        ControlMode mode = ControlMode::mit;
        float zero_position_rad = 0.0F;
        bool feedback_direction_reversed = false;
        std::uint32_t offline_timeout_ms = 50U;
        bool auto_enable = false;
        bool require_feedback_before_output = true;
        bool use_position_derivative_velocity = false;
        algorithm::TdFilter::Config velocity_filter{};
    };

    explicit DamiaoMotor(bsp::CanBus* can)
        : Motor(can)
    {
    }

    virtual ~DamiaoMotor() = default;

    virtual DamiaoMotorModel model() const = 0;
    virtual const Profile& profile() const = 0;
    virtual bsp::Status enable() = 0;
    virtual bsp::Status set_mit_command(float position_rad,
                                        float velocity_rad_s,
                                        float kp,
                                        float kd,
                                        float torque_nm) = 0;
    virtual bsp::Status set_velocity_command(float velocity_rad_s) = 0;
    virtual bsp::Status set_position_velocity_command(float position_rad, float velocity_rad_s) = 0;
    virtual bsp::Status set_position_torque_command(float position_rad,
                                                    float velocity_rad_s,
                                                    float current_limit_ratio) = 0;
    virtual const Feedback& feedback() const = 0;
};

}  // namespace device

#endif  // DEVICE_DAMIAO_HPP_
