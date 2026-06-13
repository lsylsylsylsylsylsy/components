#ifndef DEVICE_DJI_HPP_
#define DEVICE_DJI_HPP_

#include "motor.hpp"

#include <cstdint>

namespace device {

/**
 * @brief DJI RoboMaster 电机纯虚模板基类。
 *
 * 该类只描述 DJI 电机共同具备的数据与接口，不实现任何通信协议。M2006/C610、
 * M3508/C620、GM6020 等型号的 CAN ID、命令量程和反馈解析细节分别在各自文件中实现，
 * 方便在不同工程中只复制需要的型号文件。
 */
class DjiMotor : public Motor {
public:
    enum class OutputType : std::uint8_t {
        current = 0, /**< 电流控制型，例如 C610/C620。 */
        voltage,     /**< 电压控制型，例如 GM6020。 */
    };

    struct Profile {
        const char* name = "DJI";
        OutputType output_type = OutputType::current;
        float gear_ratio = 1.0F;
        float torque_constant_nm_per_a = 0.18F;
        float max_current_a = 10.0F;
        float max_continuous_torque_nm = 1.0F;
        float max_temperature_c = 90.0F;
        std::int16_t command_raw_limit = 10000;
        std::uint32_t feedback_base_id = 0x200U;
        std::uint32_t command_low_id = 0x200U;
        std::uint32_t command_high_id = 0x1FFU;
        std::uint8_t low_group_max_id = 4U;
    };

    struct Feedback {
        std::uint16_t angle_raw = 0U;       /**< 编码器原始角度，通常为 0~8191。 */
        float angle_rad = 0.0F;             /**< 换算后的输出轴角度，单位 rad。 */
        std::int16_t speed_raw = 0;         /**< 反馈速度原始值。 */
        float velocity_rad_s = 0.0F;        /**< 输出轴角速度，单位 rad/s。 */
        std::int16_t output_raw = 0;        /**< 电流或电压反馈原始值。 */
        float current_a = 0.0F;             /**< 电流控制型电机的估算电流。 */
        float torque_nm = 0.0F;             /**< 电流控制型电机的估算输出扭矩。 */
        float temperature_c = 0.0F;         /**< 电机温度，单位摄氏度。 */
    };

    struct Config {
        Profile profile = {};
        std::uint8_t esc_id = 1U;
        float zero_position_rad = 0.0F;
        bool feedback_direction_reversed = false;
        std::uint32_t offline_timeout_ms = 50U;
        bool require_feedback_before_output = true;
        bool use_position_derivative_velocity = false;
        algorithm::TdFilter::Config velocity_filter{};
    };

    explicit DjiMotor(bsp::CanBus* can)
        : Motor(can)
    {
    }

    DjiMotor(bsp::CanBus* can, const Config&)
        : Motor(can)
    {
    }

    virtual ~DjiMotor() = default;

    virtual bsp::Status set_command_raw(std::int16_t command_raw) = 0;
    virtual std::int16_t target_command_raw() const = 0;
    virtual const Feedback& feedback() const = 0;

    static Profile m2006_c610_profile();
    static Profile m3508_c620_profile();
    static Profile gm6020_profile();
};

}  // namespace device

#endif  // DEVICE_DJI_HPP_
