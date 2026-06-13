#ifndef DEVICE_BMI_HPP_
#define DEVICE_BMI_HPP_

#include "bsp_status.hpp"
#include "mahony.hpp"
#include "spi.hpp"

#include <cstdint>

namespace device {

/**
 * @brief BMI088 六轴 IMU 设备封装，使用 SPI 同时访问加速度计和陀螺仪。
 */
class BMI088 {
public:
    /**
     * @brief BMI088 加速度计量程。
     */
    enum class AccelRange : std::uint8_t {
        g3 = 0x00U,   /**< +/- 3 g，灵敏度约 10920 LSB/g。 */
        g6 = 0x01U,   /**< +/- 6 g，灵敏度约 5460 LSB/g。 */
        g12 = 0x02U,  /**< +/- 12 g，灵敏度约 2730 LSB/g。 */
        g24 = 0x03U,  /**< +/- 24 g，灵敏度约 1365 LSB/g。 */
    };

    /**
     * @brief BMI088 陀螺仪量程。
     */
    enum class GyroRange : std::uint8_t {
        dps2000 = 0x00U,  /**< +/- 2000 deg/s，灵敏度约 16.4 LSB/(deg/s)。 */
        dps1000 = 0x01U,  /**< +/- 1000 deg/s，灵敏度约 32.8 LSB/(deg/s)。 */
        dps500 = 0x02U,   /**< +/- 500 deg/s，灵敏度约 65.6 LSB/(deg/s)。 */
        dps250 = 0x03U,   /**< +/- 250 deg/s，灵敏度约 131.2 LSB/(deg/s)。 */
        dps125 = 0x04U,   /**< +/- 125 deg/s，灵敏度约 262.4 LSB/(deg/s)。 */
    };

    /**
     * @brief BMI088 初始化和姿态解算配置。
     */
    struct Config {
        bsp::SpiBus* spi = nullptr;                 /**< 已初始化的 BSP SPI 对象，C 型开发板通常使用 SPI1。 */
        GPIO_TypeDef* accel_cs_port = nullptr;      /**< 加速度计 CSB1 GPIO 端口，C 型开发板为 PA4。 */
        std::uint16_t accel_cs_pin = 0U;            /**< 加速度计 CSB1 GPIO 引脚。 */
        GPIO_TypeDef* gyro_cs_port = nullptr;       /**< 陀螺仪 CSB2 GPIO 端口，C 型开发板为 PB0。 */
        std::uint16_t gyro_cs_pin = 0U;             /**< 陀螺仪 CSB2 GPIO 引脚。 */
        AccelRange accel_range = AccelRange::g6;    /**< 加速度计量程，默认 +/-6g。 */
        GyroRange gyro_range = GyroRange::dps2000;  /**< 陀螺仪量程，默认 +/-2000 deg/s。 */
        std::uint8_t accel_conf = 0xACU;            /**< ACC_CONF，默认 1600Hz ODR、正常带宽。 */
        std::uint8_t gyro_bandwidth = 0x02U;        /**< GYRO_BANDWIDTH，默认 1000Hz ODR、116Hz 带宽。 */
        std::uint32_t timeout_ms = 10U;             /**< SPI 阻塞传输超时，单位 ms。 */
        float sample_period_s = 0.001F;             /**< Mahony 默认更新周期，单位 s。 */
        float mahony_two_kp = 2.0F;                 /**< Mahony 比例反馈增益的 2 倍。 */
        float mahony_two_ki = 0.0F;                 /**< Mahony 积分反馈增益的 2 倍。 */
        std::uint32_t gyro_bias_sample_count = 1000U; /**< 陀螺仪零飘采样次数，设为 0 表示不进行零飘采样。 */
        float rotation_matrix[3][3] = {             /**< 传感器坐标系到车体坐标系的旋转矩阵，默认不旋转。 */
            {1.0F, 0.0F, 0.0F},
            {0.0F, 1.0F, 0.0F},
            {0.0F, 0.0F, 1.0F},
        };
    };

    /**
     * @brief BMI088 原始采样值。
     */
    struct RawData {
        std::int16_t accel_x = 0;        /**< X 轴加速度原始值。 */
        std::int16_t accel_y = 0;        /**< Y 轴加速度原始值。 */
        std::int16_t accel_z = 0;        /**< Z 轴加速度原始值。 */
        std::int16_t gyro_x = 0;         /**< X 轴角速度原始值。 */
        std::int16_t gyro_y = 0;         /**< Y 轴角速度原始值。 */
        std::int16_t gyro_z = 0;         /**< Z 轴角速度原始值。 */
        std::int16_t temperature_raw = 0;/**< 加速度计温度原始值，11 位补码扩展到 int16。 */
    };

    /**
     * @brief BMI088 转换后的物理量。
     */
    struct ScaledData {
        float accel_x_g = 0.0F;          /**< X 轴加速度，单位 g。 */
        float accel_y_g = 0.0F;          /**< Y 轴加速度，单位 g。 */
        float accel_z_g = 0.0F;          /**< Z 轴加速度，单位 g。 */
        float gyro_x_rad_s = 0.0F;       /**< X 轴角速度，单位 rad/s。 */
        float gyro_y_rad_s = 0.0F;       /**< Y 轴角速度，单位 rad/s。 */
        float gyro_z_rad_s = 0.0F;       /**< Z 轴角速度，单位 rad/s。 */
        float temperature_c = 0.0F;      /**< 温度，单位 ℃。 */
    };

    /**
     * @brief BMI088 SPI 调试快照，用于排查片选、时钟模式和 MISO 返回值。
     */
    struct DebugData {
        std::uint8_t accel_chip_id = 0U;              /**< 最近一次确认到的加速度计芯片 ID，正常应为 0x1E。 */
        std::uint8_t gyro_chip_id = 0U;               /**< 最近一次确认到的陀螺仪芯片 ID，正常应为 0x0F。 */
        std::uint8_t last_accel_reg = 0U;             /**< 最近一次加速度计读寄存器地址。 */
        std::uint8_t last_gyro_reg = 0U;              /**< 最近一次陀螺仪读寄存器地址。 */
        std::uint8_t last_accel_transfer_length = 0U; /**< 最近一次加速度计 SPI 传输字节数。 */
        std::uint8_t last_gyro_transfer_length = 0U;  /**< 最近一次陀螺仪 SPI 传输字节数。 */
        std::uint8_t last_accel_hal_status = 0U;      /**< 最近一次加速度计 HAL_SPI_TransmitReceive 返回值。 */
        std::uint8_t last_gyro_hal_status = 0U;       /**< 最近一次陀螺仪 HAL_SPI_TransmitReceive 返回值。 */
        std::uint8_t last_accel_rx[8] = {};           /**< 最近一次加速度计 SPI 原始接收前 8 字节，含 dummy 字节。 */
        std::uint8_t last_gyro_rx[8] = {};            /**< 最近一次陀螺仪 SPI 原始接收前 8 字节。 */
    };

    /**
     * @brief 构造 BMI088 对象，配置会在对象内部保存。
     *
     * @param config BMI088 配置。
     */
    explicit BMI088(const Config& config);

    /**
     * @brief 初始化 BMI088 加速度计、陀螺仪和 Mahony 解算器。
     *
     * @return 成功返回 Status::ok；芯片 ID、GPIO、SPI 或配置异常会返回对应错误。
     */
    bsp::Status init();

    /**
     * @brief 读取一帧传感器数据并更新 Mahony 姿态。
     *
     * @param dt_s 本帧实际周期，单位 s；小于等于 0 时使用配置里的 sample_period_s。
     * @return 成功返回 Status::ok；读取失败、数据异常或未初始化会返回对应错误。
     */
    bsp::Status update(float dt_s = 0.0F);

    /**
     * @brief 只读取 BMI088 原始数据，不更新姿态。
     *
     * @return 成功返回 Status::ok；读取失败或数据异常返回错误。
     */
    bsp::Status read_raw();

    /**
     * @brief 获取最近一次原始采样值。
     *
     * @return 原始数据只读引用。
     */
    const RawData& raw() const;

    /**
     * @brief 获取最近一次转换后的物理量。
     *
     * @return 物理量数据只读引用。
     */
    const ScaledData& data() const;

    /**
     * @brief 获取最近一次 SPI 通信调试快照，不触发新的总线访问。
     *
     * @return 调试数据只读引用。
     */
    const DebugData& debug() const;

    /**
     * @brief 获取最近一次 Mahony 解算出的欧拉角。
     *
     * @return 三轴角度，单位 rad，范围 (-pi, pi]。
     */
    algorithm::EulerAngles euler_rad() const;

    /**
     * @brief 兼容旧命名的欧拉角接口，实际返回单位为 rad。
     *
     * @return 三轴角度，单位 rad，范围 (-pi, pi]。
     */
    algorithm::EulerAngles euler_deg() const;

    /**
     * @brief 获取最近一次 Mahony 解算出的四元数。
     *
     * @return 姿态四元数。
     */
    algorithm::Quaternion quaternion() const;

    /**
     * @brief 获取最近一次错误信息。
     *
     * @return BSP 风格错误快照。
     */
    bsp::Error last_error() const;

    /**
     * @brief 获取对象内部保存的安装旋转矩阵。
     *
     * @return 3x3 旋转矩阵只读指针，矩阵含义为 body_vector = R * sensor_vector。
     */
    const float (*rotation_matrix() const)[3];

    /**
     * @brief 查询陀螺仪零飘采样是否已经完成。
     * @return 完成或配置为 0 次采样时返回 true，否则返回 false。
     */
    bool gyro_bias_sample_completed() const;

    /**
     * @brief 兼容更直观命名的陀螺仪零飘采样完成查询接口。
     * @return 完成或配置为 0 次采样时返回 true，否则返回 false。
     */
    bool is_gyro_bias_sample_done() const;

    /**
     * @brief 获取当前已经累计的陀螺仪零飘采样次数。
     * @return 已累计采样次数。
     */
    std::uint32_t gyro_bias_sample_counter() const;

    /**
     * @brief 获取陀螺仪 X 轴零飘估计值。
     * @return X 轴零飘，单位 rad/s。
     */
    float gyro_bias_x_rad_s() const;

    /**
     * @brief 获取陀螺仪 Y 轴零飘估计值。
     * @return Y 轴零飘，单位 rad/s。
     */
    float gyro_bias_y_rad_s() const;

    /**
     * @brief 获取陀螺仪 Z 轴零飘估计值。
     * @return Z 轴零飘，单位 rad/s。
     */
    float gyro_bias_z_rad_s() const;

private:
    /**
     * @brief 校验初始化配置中的指针、GPIO 和采样周期。
     *
     * @return 合法返回 Status::ok，否则返回 Status::invalid_argument。
     */
    bsp::Status validate_config();

    /**
     * @brief 初始化加速度计寄存器。
     *
     * @return 成功返回 Status::ok，否则返回具体错误。
     */
    bsp::Status init_accel();

    /**
     * @brief 初始化陀螺仪寄存器。
     *
     * @return 成功返回 Status::ok，否则返回具体错误。
     */
    bsp::Status init_gyro();

    /**
     * @brief 初始化失败时仍尝试探测两个芯片 ID，便于区分总线故障和单个片选故障。
     */
    void probe_chip_ids_for_debug();

    /**
     * @brief 从加速度计寄存器连续读取数据。
     *
     * @param reg 起始寄存器地址。
     * @param data 数据输出缓冲区。
     * @param length 读取字节数。
     * @return 成功返回 Status::ok，否则返回具体错误。
     */
    bsp::Status read_accel_regs(std::uint8_t reg, std::uint8_t* data, std::uint16_t length);

    /**
     * @brief 从陀螺仪寄存器连续读取数据。
     *
     * @param reg 起始寄存器地址。
     * @param data 数据输出缓冲区。
     * @param length 读取字节数。
     * @return 成功返回 Status::ok，否则返回具体错误。
     */
    bsp::Status read_gyro_regs(std::uint8_t reg, std::uint8_t* data, std::uint16_t length);

    /**
     * @brief 写入加速度计寄存器。
     *
     * @param reg 寄存器地址。
     * @param value 写入值。
     * @return 成功返回 Status::ok，否则返回具体错误。
     */
    bsp::Status write_accel_reg(std::uint8_t reg, std::uint8_t value);

    /**
     * @brief 写入陀螺仪寄存器。
     *
     * @param reg 寄存器地址。
     * @param value 写入值。
     * @return 成功返回 Status::ok，否则返回具体错误。
     */
    bsp::Status write_gyro_reg(std::uint8_t reg, std::uint8_t value);

    /**
     * @brief 将一帧原始数据转换为物理量。
     */
    void convert_raw_to_scaled();

    /**
     * @brief 复位陀螺仪零飘采样状态。
     */
    void reset_gyro_bias_sampling();

    /**
     * @brief 使用当前转换后的角速度累计陀螺仪零飘采样。
     */
    void update_gyro_bias_sampling();

    /**
     * @brief 从当前角速度物理量中扣除已经完成采样的零飘。
     */
    void apply_gyro_bias();

    /**
     * @brief 使用安装旋转矩阵将传感器坐标系向量转换到车体坐标系。
     *
     * @param sensor_x 传感器坐标系 X 分量。
     * @param sensor_y 传感器坐标系 Y 分量。
     * @param sensor_z 传感器坐标系 Z 分量。
     * @param body_x 车体坐标系 X 分量输出。
     * @param body_y 车体坐标系 Y 分量输出。
     * @param body_z 车体坐标系 Z 分量输出。
     */
    void rotate_sensor_to_body(float sensor_x,
                               float sensor_y,
                               float sensor_z,
                               float& body_x,
                               float& body_y,
                               float& body_z) const;

    /**
     * @brief 检查原始数据是否明显异常。
     *
     * @return 正常返回 Status::ok；三轴全零或温度异常返回错误。
     */
    bsp::Status validate_sample();

    /**
     * @brief 返回当前加速度计量程下的 LSB/g 灵敏度。
     *
     * @return LSB/g。
     */
    float accel_lsb_per_g() const;

    /**
     * @brief 返回当前陀螺仪量程下的 LSB/(deg/s) 灵敏度。
     *
     * @return LSB/(deg/s)。
     */
    float gyro_lsb_per_dps() const;

    /**
     * @brief 拉低或拉高加速度计片选。
     *
     * @param selected true 表示选中，false 表示释放。
     */
    void select_accel(bool selected);

    /**
     * @brief 拉低或拉高陀螺仪片选。
     *
     * @param selected true 表示选中，false 表示释放。
     */
    void select_gyro(bool selected);

    /**
     * @brief 将 HAL 返回值转换为 BSP 状态并保存错误。
     *
     * @param status HAL SPI 返回状态。
     * @param message 错误说明。
     * @return BSP 状态。
     */
    bsp::Status map_hal_status(HAL_StatusTypeDef status, const char* message);

    /**
     * @brief 保存最近一次错误并返回同一个状态。
     *
     * @param status BSP 状态。
     * @param message 错误说明。
     * @param hal_error HAL 错误位。
     * @return 输入的 status。
     */
    bsp::Status set_error(bsp::Status status, const char* message, std::uint32_t hal_error = 0U);

    Config config_;
    RawData raw_;
    ScaledData scaled_;
    DebugData debug_;
    algorithm::MahonyAHRS mahony_;
    bsp::Error last_error_;
    float gyro_bias_x_rad_s_;
    float gyro_bias_y_rad_s_;
    float gyro_bias_z_rad_s_;
    float gyro_bias_accumulator_x_rad_s_;
    float gyro_bias_accumulator_y_rad_s_;
    float gyro_bias_accumulator_z_rad_s_;
    std::uint32_t gyro_bias_sample_counter_;
    bool gyro_bias_sample_completed_;
    bool initialized_;
};

}  // namespace device

#endif  // DEVICE_BMI_HPP_
