#include "DJI.hpp"

namespace device {

// DJI 基类仅保存通用参数，具体型号在各自源文件中实现协议细节。
DjiMotor::Profile DjiMotor::m2006_c610_profile()
{
    return Profile{
        .name = "M2006+C610",
        .output_type = OutputType::current,
        .gear_ratio = 36.0F,
        .torque_constant_nm_per_a = 0.18F,
        .max_current_a = 10.0F,
        .max_continuous_torque_nm = 1.0F,
        .max_temperature_c = 90.0F,
        .command_raw_limit = 10000,
        .feedback_base_id = 0x200U,
        .command_low_id = 0x200U,
        .command_high_id = 0x1FFU,
        .low_group_max_id = 4U,
    };
}

DjiMotor::Profile DjiMotor::m3508_c620_profile()
{
    return Profile{
        .name = "M3508+C620",
        .output_type = OutputType::current,
        .gear_ratio = 19.0F,
        .torque_constant_nm_per_a = 0.3F,
        .max_current_a = 20.0F,
        .max_continuous_torque_nm = 3.0F,
        .max_temperature_c = 90.0F,
        .command_raw_limit = 16384,
        .feedback_base_id = 0x200U,
        .command_low_id = 0x200U,
        .command_high_id = 0x1FFU,
        .low_group_max_id = 4U,
    };
}

DjiMotor::Profile DjiMotor::gm6020_profile()
{
    return Profile{
        .name = "GM6020",
        .output_type = OutputType::voltage,
        .gear_ratio = 1.0F,
        .torque_constant_nm_per_a = 0.0F,
        .max_current_a = 3.0F,
        .max_continuous_torque_nm = 0.0F,
        .max_temperature_c = 90.0F,
        .command_raw_limit = 25000,
        .feedback_base_id = 0x204U,
        .command_low_id = 0x1FFU,
        .command_high_id = 0x2FFU,
        .low_group_max_id = 4U,
    };
}

}  // namespace device
