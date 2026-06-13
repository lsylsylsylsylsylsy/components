#ifndef ALGORITHM_MAHONY_HPP_
#define ALGORITHM_MAHONY_HPP_

namespace algorithm {

/**
 * @brief 三轴欧拉角，单位为 rad。
 */
struct EulerAngles {
    float roll_rad = 0.0F;   /**< 绕 X 轴旋转角，单位 rad，范围 (-pi, pi]。 */
    float pitch_rad = 0.0F;  /**< 绕 Y 轴旋转角，单位 rad，范围 (-pi, pi]。 */
    float yaw_rad = 0.0F;    /**< 绕 Z 轴旋转角，单位 rad，范围 (-pi, pi]；无磁力计时会随陀螺零偏缓慢漂移。 */
};

/**
 * @brief 姿态四元数。
 */
struct Quaternion {
    float w = 1.0F;  /**< 标量分量。 */
    float x = 0.0F;  /**< X 轴虚部分量。 */
    float y = 0.0F;  /**< Y 轴虚部分量。 */
    float z = 0.0F;  /**< Z 轴虚部分量。 */
};

/**
 * @brief Mahony IMU 姿态解算器，只使用陀螺仪和加速度计。
 */
class MahonyAHRS {
public:
    /**
     * @brief Mahony 算法参数。
     */
    struct Config {
        float two_kp = 2.0F;             /**< 比例反馈增益的 2 倍，越大越相信加速度计方向。 */
        float two_ki = 0.0F;             /**< 积分反馈增益的 2 倍，用于补偿陀螺零偏；为 0 时关闭积分。 */
        float sample_period_s = 0.001F;  /**< 默认采样周期，单位 s。 */
    };

    /**
     * @brief 构造 Mahony 解算器，并使用默认参数。
     */
    MahonyAHRS();

    /**
     * @brief 使用指定参数初始化 Mahony 解算器。
     *
     * @param config Mahony 算法参数。
     */
    explicit MahonyAHRS(const Config& config);

    /**
     * @brief 重新设置 Mahony 参数并清空姿态和积分项。
     *
     * @param config Mahony 算法参数。
     */
    void init(const Config& config);

    /**
     * @brief 将姿态重置为水平朝向并清空积分项。
     */
    void reset();

    /**
     * @brief 根据一帧 IMU 数据更新姿态。
     *
     * @param gx_rad_s X 轴角速度，单位 rad/s。
     * @param gy_rad_s Y 轴角速度，单位 rad/s。
     * @param gz_rad_s Z 轴角速度，单位 rad/s。
     * @param ax_g X 轴加速度，单位 g。
     * @param ay_g Y 轴加速度，单位 g。
     * @param az_g Z 轴加速度，单位 g。
     * @param dt_s 本次更新周期，单位 s；小于等于 0 时使用默认采样周期。
     * @return 加速度计向量合法并完成归一化返回 true；加速度计全零时只积分陀螺并返回 false。
     */
    bool update_imu(float gx_rad_s,
                    float gy_rad_s,
                    float gz_rad_s,
                    float ax_g,
                    float ay_g,
                    float az_g,
                    float dt_s = 0.0F);

    /**
     * @brief 获取当前姿态四元数。
     *
     * @return 当前姿态四元数。
     */
    Quaternion quaternion() const;

    /**
     * @brief 获取当前欧拉角姿态。
     *
     * @return 当前 roll、pitch、yaw，单位 rad，范围 (-pi, pi]。
     */
    EulerAngles euler_rad() const;

    /**
     * @brief 兼容旧命名的欧拉角接口，实际返回单位为 rad。
     *
     * @return 当前 roll、pitch、yaw，单位 rad，范围 (-pi, pi]。
     */
    EulerAngles euler_deg() const;

private:
    /**
     * @brief 将四元数归一化，防止数值积分造成模长漂移。
     */
    void normalize_quaternion();

    Config config_;
    Quaternion q_;
    float integral_fb_x_;
    float integral_fb_y_;
    float integral_fb_z_;
};

}  // namespace algorithm

#endif  // ALGORITHM_MAHONY_HPP_
