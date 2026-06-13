#ifndef DEVICE_MPU6050_HPP_
#define DEVICE_MPU6050_HPP_

#include "bsp_status.hpp"
#include "i2c.hpp"
#include "mahony.hpp"

#if BSP_HAS_I2C
#define DEVICE_HAS_MPU6050 1

#include <cstdint>

namespace device {

/**
 * @brief MPU6050 六轴 IMU 设备封装。
 *
 * 使用 BSP I2C 访问 MPU6050 寄存器，读取加速度、陀螺仪和温度，
 * 并可调用 Mahony 算法输出姿态。
 */
class MPU6050 {
public:
    /** @brief 加速度计量程。 */
    enum class AccelRange : std::uint8_t {
        g2 = 0U,   /**< +/-2g。 */
        g4 = 1U,   /**< +/-4g。 */
        g8 = 2U,   /**< +/-8g。 */
        g16 = 3U,  /**< +/-16g。 */
    };

    /** @brief 陀螺仪量程。 */
    enum class GyroRange : std::uint8_t {
        dps250 = 0U,  /**< +/-250 deg/s。 */
        dps500 = 1U,  /**< +/-500 deg/s。 */
        dps1000 = 2U, /**< +/-1000 deg/s。 */
        dps2000 = 3U, /**< +/-2000 deg/s。 */
    };

    /** @brief MPU6050 初始化和姿态解算配置。 */
    struct Config {
        bsp::I2cBus* i2c = nullptr;       /**< 已初始化的 BSP I2C 对象。 */
        std::uint16_t address = 0xD0U;    /**< HAL 8 位设备地址。 */
        AccelRange accel_range = AccelRange::g2;     /**< 加速度计量程。 */
        GyroRange gyro_range = GyroRange::dps2000;   /**< 陀螺仪量程。 */
        std::uint8_t dlpf_config = 0x03U; /**< CONFIG 寄存器 DLPF_CFG。 */
        std::uint8_t sample_rate_divider = 0x00U; /**< 采样率分频寄存器。 */
        std::uint32_t timeout_ms = 10U;   /**< I2C 寄存器访问超时。 */
        float sample_period_s = 0.001F;   /**< Mahony 默认采样周期。 */
        float mahony_two_kp = 2.0F;       /**< Mahony 比例反馈 2 倍系数。 */
        float mahony_two_ki = 0.0F;       /**< Mahony 积分反馈 2 倍系数。 */
        float rotation_matrix[3][3] = {   /**< 传感器坐标到机体坐标的旋转矩阵。 */
            {1.0F, 0.0F, 0.0F},
            {0.0F, 1.0F, 0.0F},
            {0.0F, 0.0F, 1.0F},
        };
    };

    /** @brief MPU6050 原始寄存器数据。 */
    struct RawData {
        std::int16_t accel_x = 0;    /**< X 轴加速度原始值。 */
        std::int16_t accel_y = 0;    /**< Y 轴加速度原始值。 */
        std::int16_t accel_z = 0;    /**< Z 轴加速度原始值。 */
        std::int16_t temperature = 0;/**< 温度原始值。 */
        std::int16_t gyro_x = 0;     /**< X 轴角速度原始值。 */
        std::int16_t gyro_y = 0;     /**< Y 轴角速度原始值。 */
        std::int16_t gyro_z = 0;     /**< Z 轴角速度原始值。 */
    };

    /** @brief MPU6050 转换后的物理量。 */
    struct ScaledData {
        float accel_x_g = 0.0F;       /**< X 轴加速度，单位 g。 */
        float accel_y_g = 0.0F;       /**< Y 轴加速度，单位 g。 */
        float accel_z_g = 0.0F;       /**< Z 轴加速度，单位 g。 */
        float gyro_x_rad_s = 0.0F;    /**< X 轴角速度，单位 rad/s。 */
        float gyro_y_rad_s = 0.0F;    /**< Y 轴角速度，单位 rad/s。 */
        float gyro_z_rad_s = 0.0F;    /**< Z 轴角速度，单位 rad/s。 */
        float temperature_c = 0.0F;   /**< 温度，单位摄氏度。 */
    };

    /** @brief 构造 MPU6050 对象并保存配置。 */
    explicit MPU6050(const Config& config);

    /** @brief 初始化 MPU6050 寄存器并初始化 Mahony 解算器。 */
    bsp::Status init();

    /** @brief 读取传感器并更新姿态。 */
    bsp::Status update(float dt_s = 0.0F);

    /** @brief 只读取原始传感器数据并转换物理量，不更新姿态。 */
    bsp::Status read_raw();

    /** @brief 获取最近一次原始数据。 */
    const RawData& raw() const;

    /** @brief 获取最近一次物理量数据。 */
    const ScaledData& data() const;

    /** @brief 获取 Mahony 输出欧拉角，单位 rad。 */
    algorithm::EulerAngles euler_rad() const;

    /** @brief 获取 Mahony 输出四元数。 */
    algorithm::Quaternion quaternion() const;

    /** @brief 获取最近一次错误。 */
    bsp::Error last_error() const;

private:
    bsp::Status validate_config();
    bsp::Status write_reg(std::uint8_t reg, std::uint8_t value);
    bsp::Status read_regs(std::uint8_t reg, std::uint8_t* data, std::uint16_t length);
    void convert_raw_to_scaled();
    void rotate_sensor_to_body(float sx, float sy, float sz, float& bx, float& by, float& bz) const;
    float accel_lsb_per_g() const;
    float gyro_lsb_per_dps() const;
    bsp::Status set_error(bsp::Status status, const char* message, std::uint32_t hal_error = 0U);

    Config config_;
    RawData raw_;
    ScaledData scaled_;
    algorithm::MahonyAHRS mahony_;
    bsp::Error last_error_;
    bool initialized_;
};

}  // namespace device

#else
#define DEVICE_HAS_MPU6050 0
#endif

#endif  // DEVICE_MPU6050_HPP_
