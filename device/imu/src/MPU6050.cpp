#include "MPU6050.hpp"

#if DEVICE_HAS_MPU6050

#include <cmath>

namespace device {

namespace {

constexpr std::uint8_t kRegSampleRateDivider = 0x19U;
constexpr std::uint8_t kRegConfig = 0x1AU;
constexpr std::uint8_t kRegGyroConfig = 0x1BU;
constexpr std::uint8_t kRegAccelConfig = 0x1CU;
constexpr std::uint8_t kRegAccelXoutH = 0x3BU;
constexpr std::uint8_t kRegPwrMgmt1 = 0x6BU;
constexpr std::uint8_t kRegWhoAmI = 0x75U;
constexpr std::uint8_t kWhoAmI = 0x68U;
constexpr float kDegreesToRadians = 0.017453292519943295F;

std::int16_t parse_i16_be(std::uint8_t high, std::uint8_t low)
{
    return static_cast<std::int16_t>((static_cast<std::uint16_t>(high) << 8U) |
                                     static_cast<std::uint16_t>(low));
}

}  // namespace

MPU6050::MPU6050(const Config& config)
    : config_(config),
      raw_{},
      scaled_{},
      mahony_(),
      last_error_{bsp::Status::not_ready, 0U, "MPU6050 is not initialized"},
      initialized_(false)
{
}

/**
 * @brief 检查 WHO_AM_I，唤醒芯片，配置量程、DLPF 和 Mahony。
 */
bsp::Status MPU6050::init()
{
    bsp::Status status = validate_config();
    if (status != bsp::Status::ok) {
        initialized_ = false;
        return status;
    }

    std::uint8_t who = 0U;
    status = read_regs(kRegWhoAmI, &who, 1U);
    if (status != bsp::Status::ok) {
        initialized_ = false;
        return status;
    }
    if ((who & 0x7EU) != kWhoAmI) {
        initialized_ = false;
        return set_error(bsp::Status::not_ready, "MPU6050 WHO_AM_I mismatch");
    }

    status = write_reg(kRegPwrMgmt1, 0x01U);
    if (status != bsp::Status::ok) {
        return status;
    }
    HAL_Delay(10U);

    status = write_reg(kRegConfig, static_cast<std::uint8_t>(config_.dlpf_config & 0x07U));
    if (status != bsp::Status::ok) {
        return status;
    }
    status = write_reg(kRegSampleRateDivider, config_.sample_rate_divider);
    if (status != bsp::Status::ok) {
        return status;
    }
    status = write_reg(kRegAccelConfig, static_cast<std::uint8_t>(static_cast<std::uint8_t>(config_.accel_range) << 3U));
    if (status != bsp::Status::ok) {
        return status;
    }
    status = write_reg(kRegGyroConfig, static_cast<std::uint8_t>(static_cast<std::uint8_t>(config_.gyro_range) << 3U));
    if (status != bsp::Status::ok) {
        return status;
    }

    algorithm::MahonyAHRS::Config mahony_config{};
    mahony_config.sample_period_s = config_.sample_period_s;
    mahony_config.two_kp = config_.mahony_two_kp;
    mahony_config.two_ki = config_.mahony_two_ki;
    mahony_.init(mahony_config);

    initialized_ = true;
    return set_error(bsp::Status::ok, "ok");
}

/**
 * @brief 读取一帧 IMU 数据，并用物理量更新 Mahony 姿态。
 */
bsp::Status MPU6050::update(float dt_s)
{
    if (!initialized_) {
        return set_error(bsp::Status::not_ready, "MPU6050 is not initialized");
    }

    const bsp::Status status = read_raw();
    if (status != bsp::Status::ok) {
        return status;
    }
    mahony_.update_imu(scaled_.gyro_x_rad_s,
                       scaled_.gyro_y_rad_s,
                       scaled_.gyro_z_rad_s,
                       scaled_.accel_x_g,
                       scaled_.accel_y_g,
                       scaled_.accel_z_g,
                       dt_s);
    return set_error(bsp::Status::ok, "ok");
}

/**
 * @brief 从 ACCEL_XOUT_H 连续读取 14 字节原始数据。
 */
bsp::Status MPU6050::read_raw()
{
    std::uint8_t buffer[14] = {};
    const bsp::Status status = read_regs(kRegAccelXoutH, buffer, sizeof(buffer));
    if (status != bsp::Status::ok) {
        return status;
    }

    raw_.accel_x = parse_i16_be(buffer[0], buffer[1]);
    raw_.accel_y = parse_i16_be(buffer[2], buffer[3]);
    raw_.accel_z = parse_i16_be(buffer[4], buffer[5]);
    raw_.temperature = parse_i16_be(buffer[6], buffer[7]);
    raw_.gyro_x = parse_i16_be(buffer[8], buffer[9]);
    raw_.gyro_y = parse_i16_be(buffer[10], buffer[11]);
    raw_.gyro_z = parse_i16_be(buffer[12], buffer[13]);
    convert_raw_to_scaled();
    return set_error(bsp::Status::ok, "ok");
}

const MPU6050::RawData& MPU6050::raw() const { return raw_; }
const MPU6050::ScaledData& MPU6050::data() const { return scaled_; }
algorithm::EulerAngles MPU6050::euler_rad() const { return mahony_.euler_rad(); }
algorithm::Quaternion MPU6050::quaternion() const { return mahony_.quaternion(); }
bsp::Error MPU6050::last_error() const { return last_error_; }

/**
 * @brief 校验 I2C 对象、地址、周期和旋转矩阵。
 */
bsp::Status MPU6050::validate_config()
{
    if ((config_.i2c == nullptr) || (config_.i2c->native_handle() == nullptr) ||
        (config_.address == 0U) || (config_.sample_period_s <= 0.0F) ||
        (config_.timeout_ms == 0U)) {
        return set_error(bsp::Status::invalid_argument, "MPU6050 config is invalid");
    }
    for (std::uint8_t row = 0U; row < 3U; ++row) {
        for (std::uint8_t column = 0U; column < 3U; ++column) {
            if (!std::isfinite(config_.rotation_matrix[row][column])) {
                return set_error(bsp::Status::invalid_argument, "MPU6050 rotation matrix is invalid");
            }
        }
    }
    return set_error(bsp::Status::ok, "ok");
}

/**
 * @brief 写 MPU6050 单个 8 位寄存器。
 */
bsp::Status MPU6050::write_reg(std::uint8_t reg, std::uint8_t value)
{
    const HAL_StatusTypeDef status = HAL_I2C_Mem_Write(config_.i2c->native_handle(),
                                                       config_.address,
                                                       reg,
                                                       I2C_MEMADD_SIZE_8BIT,
                                                       &value,
                                                       1U,
                                                       config_.timeout_ms);
    if (status == HAL_OK) {
        return set_error(bsp::Status::ok, "ok");
    }
    return set_error(bsp::Status::hal_error, "MPU6050 I2C write failed",
                     HAL_I2C_GetError(config_.i2c->native_handle()));
}

/**
 * @brief 从 MPU6050 连续读取寄存器。
 */
bsp::Status MPU6050::read_regs(std::uint8_t reg, std::uint8_t* data, std::uint16_t length)
{
    if ((data == nullptr) || (length == 0U)) {
        return set_error(bsp::Status::invalid_argument, "MPU6050 read buffer is invalid");
    }
    const HAL_StatusTypeDef status = HAL_I2C_Mem_Read(config_.i2c->native_handle(),
                                                      config_.address,
                                                      reg,
                                                      I2C_MEMADD_SIZE_8BIT,
                                                      data,
                                                      length,
                                                      config_.timeout_ms);
    if (status == HAL_OK) {
        return set_error(bsp::Status::ok, "ok");
    }
    return set_error(bsp::Status::hal_error, "MPU6050 I2C read failed",
                     HAL_I2C_GetError(config_.i2c->native_handle()));
}

/**
 * @brief 将原始 ADC/寄存器值转换为 g、rad/s 和摄氏度。
 */
void MPU6050::convert_raw_to_scaled()
{
    const float sensor_accel_x_g = static_cast<float>(raw_.accel_x) / accel_lsb_per_g();
    const float sensor_accel_y_g = static_cast<float>(raw_.accel_y) / accel_lsb_per_g();
    const float sensor_accel_z_g = static_cast<float>(raw_.accel_z) / accel_lsb_per_g();
    const float sensor_gyro_x_rad_s = (static_cast<float>(raw_.gyro_x) / gyro_lsb_per_dps()) * kDegreesToRadians;
    const float sensor_gyro_y_rad_s = (static_cast<float>(raw_.gyro_y) / gyro_lsb_per_dps()) * kDegreesToRadians;
    const float sensor_gyro_z_rad_s = (static_cast<float>(raw_.gyro_z) / gyro_lsb_per_dps()) * kDegreesToRadians;

    rotate_sensor_to_body(sensor_accel_x_g, sensor_accel_y_g, sensor_accel_z_g,
                          scaled_.accel_x_g, scaled_.accel_y_g, scaled_.accel_z_g);
    rotate_sensor_to_body(sensor_gyro_x_rad_s, sensor_gyro_y_rad_s, sensor_gyro_z_rad_s,
                          scaled_.gyro_x_rad_s, scaled_.gyro_y_rad_s, scaled_.gyro_z_rad_s);
    scaled_.temperature_c = (static_cast<float>(raw_.temperature) / 340.0F) + 36.53F;
}

/**
 * @brief 使用安装旋转矩阵把传感器坐标转换到机体坐标。
 */
void MPU6050::rotate_sensor_to_body(float sx, float sy, float sz, float& bx, float& by, float& bz) const
{
    bx = (config_.rotation_matrix[0][0] * sx) + (config_.rotation_matrix[0][1] * sy) + (config_.rotation_matrix[0][2] * sz);
    by = (config_.rotation_matrix[1][0] * sx) + (config_.rotation_matrix[1][1] * sy) + (config_.rotation_matrix[1][2] * sz);
    bz = (config_.rotation_matrix[2][0] * sx) + (config_.rotation_matrix[2][1] * sy) + (config_.rotation_matrix[2][2] * sz);
}

/**
 * @brief 返回当前加速度量程对应的 LSB/g。
 */
float MPU6050::accel_lsb_per_g() const
{
    switch (config_.accel_range) {
    case AccelRange::g2:
        return 16384.0F;
    case AccelRange::g4:
        return 8192.0F;
    case AccelRange::g8:
        return 4096.0F;
    case AccelRange::g16:
    default:
        return 2048.0F;
    }
}

/**
 * @brief 返回当前陀螺仪量程对应的 LSB/(deg/s)。
 */
float MPU6050::gyro_lsb_per_dps() const
{
    switch (config_.gyro_range) {
    case GyroRange::dps250:
        return 131.0F;
    case GyroRange::dps500:
        return 65.5F;
    case GyroRange::dps1000:
        return 32.8F;
    case GyroRange::dps2000:
    default:
        return 16.4F;
    }
}

bsp::Status MPU6050::set_error(bsp::Status status, const char* message, std::uint32_t hal_error)
{
    last_error_ = bsp::Error{status, hal_error, message};
    return status;
}

}  // namespace device

#endif  // DEVICE_HAS_MPU6050
