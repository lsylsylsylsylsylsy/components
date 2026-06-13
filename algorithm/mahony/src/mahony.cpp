#include "mahony.hpp"

#include <cmath>

namespace algorithm {

namespace {

constexpr float kPi = 3.14159265358979323846F;
constexpr float kTwoPi = 6.28318530717958647692F;

/**
 * @brief 判断浮点数是否大于一个很小的正数。
 */
bool is_positive(float value)
{
    return value > 1.0e-12F;
}

/**
 * @brief 将角度归一化到 (-pi, pi]。
 */
float normalize_angle_rad(float angle_rad)
{
    float normalized = std::fmod(angle_rad + kPi, kTwoPi);
    if (normalized <= 0.0F) {
        normalized += kTwoPi;
    }
    return normalized - kPi;
}

}  // namespace

/**
 * @brief 构造 Mahony 解算器，并使用默认参数。
 */
MahonyAHRS::MahonyAHRS()
    : MahonyAHRS(Config{})
{
}

/**
 * @brief 使用指定参数初始化 Mahony 解算器。
 */
MahonyAHRS::MahonyAHRS(const Config& config)
    : config_(config),
      q_{},
      integral_fb_x_(0.0F),
      integral_fb_y_(0.0F),
      integral_fb_z_(0.0F)
{
    reset();
}

/**
 * @brief 重新设置 Mahony 参数并清空姿态和积分项。
 */
void MahonyAHRS::init(const Config& config)
{
    config_ = config;
    reset();
}

/**
 * @brief 将姿态重置为水平朝向并清空积分项。
 */
void MahonyAHRS::reset()
{
    q_ = Quaternion{};
    integral_fb_x_ = 0.0F;
    integral_fb_y_ = 0.0F;
    integral_fb_z_ = 0.0F;
}

/**
 * @brief 根据一帧 IMU 数据更新姿态。
 */
bool MahonyAHRS::update_imu(float gx_rad_s,
                            float gy_rad_s,
                            float gz_rad_s,
                            float ax_g,
                            float ay_g,
                            float az_g,
                            float dt_s)
{
    const float period_s = (dt_s > 0.0F) ? dt_s : config_.sample_period_s;
    bool accel_valid = false;

    const float accel_norm_sq = (ax_g * ax_g) + (ay_g * ay_g) + (az_g * az_g);
    if (is_positive(accel_norm_sq)) {
        const float recip_norm = 1.0F / std::sqrt(accel_norm_sq);
        ax_g *= recip_norm;
        ay_g *= recip_norm;
        az_g *= recip_norm;
        accel_valid = true;

        const float half_vx = (q_.x * q_.z) - (q_.w * q_.y);
        const float half_vy = (q_.w * q_.x) + (q_.y * q_.z);
        const float half_vz = (q_.w * q_.w) - 0.5F + (q_.z * q_.z);

        const float half_ex = (ay_g * half_vz) - (az_g * half_vy);
        const float half_ey = (az_g * half_vx) - (ax_g * half_vz);
        const float half_ez = (ax_g * half_vy) - (ay_g * half_vx);

        if (config_.two_ki > 0.0F) {
            integral_fb_x_ += config_.two_ki * half_ex * period_s;
            integral_fb_y_ += config_.two_ki * half_ey * period_s;
            integral_fb_z_ += config_.two_ki * half_ez * period_s;
            gx_rad_s += integral_fb_x_;
            gy_rad_s += integral_fb_y_;
            gz_rad_s += integral_fb_z_;
        } else {
            integral_fb_x_ = 0.0F;
            integral_fb_y_ = 0.0F;
            integral_fb_z_ = 0.0F;
        }

        gx_rad_s += config_.two_kp * half_ex;
        gy_rad_s += config_.two_kp * half_ey;
        gz_rad_s += config_.two_kp * half_ez;
    }

    gx_rad_s *= 0.5F * period_s;
    gy_rad_s *= 0.5F * period_s;
    gz_rad_s *= 0.5F * period_s;

    const Quaternion previous = q_;
    q_.w += (-previous.x * gx_rad_s) - (previous.y * gy_rad_s) - (previous.z * gz_rad_s);
    q_.x += (previous.w * gx_rad_s) + (previous.y * gz_rad_s) - (previous.z * gy_rad_s);
    q_.y += (previous.w * gy_rad_s) - (previous.x * gz_rad_s) + (previous.z * gx_rad_s);
    q_.z += (previous.w * gz_rad_s) + (previous.x * gy_rad_s) - (previous.y * gx_rad_s);
    normalize_quaternion();

    return accel_valid;
}

/**
 * @brief 获取当前姿态四元数。
 */
Quaternion MahonyAHRS::quaternion() const
{
    return q_;
}

/**
 * @brief 获取当前欧拉角姿态。
 */
EulerAngles MahonyAHRS::euler_rad() const
{
    EulerAngles euler{};
    const float sinr_cosp = 2.0F * ((q_.w * q_.x) + (q_.y * q_.z));
    const float cosr_cosp = 1.0F - (2.0F * ((q_.x * q_.x) + (q_.y * q_.y)));
    euler.roll_rad = normalize_angle_rad(std::atan2(sinr_cosp, cosr_cosp));

    const float sinp = 2.0F * ((q_.w * q_.y) - (q_.z * q_.x));
    if (sinp >= 1.0F) {
        euler.pitch_rad = 0.5F * kPi;
    } else if (sinp <= -1.0F) {
        euler.pitch_rad = -0.5F * kPi;
    } else {
        euler.pitch_rad = normalize_angle_rad(std::asin(sinp));
    }

    const float siny_cosp = 2.0F * ((q_.w * q_.z) + (q_.x * q_.y));
    const float cosy_cosp = 1.0F - (2.0F * ((q_.y * q_.y) + (q_.z * q_.z)));
    euler.yaw_rad = normalize_angle_rad(std::atan2(siny_cosp, cosy_cosp));
    return euler;
}

/**
 * @brief 兼容旧命名的欧拉角接口，实际返回单位为 rad。
 */
EulerAngles MahonyAHRS::euler_deg() const
{
    return euler_rad();
}

/**
 * @brief 将四元数归一化，防止数值积分造成模长漂移。
 */
void MahonyAHRS::normalize_quaternion()
{
    const float norm_sq = (q_.w * q_.w) + (q_.x * q_.x) + (q_.y * q_.y) + (q_.z * q_.z);
    if (!is_positive(norm_sq)) {
        q_ = Quaternion{};
        return;
    }
    const float recip_norm = 1.0F / std::sqrt(norm_sq);
    q_.w *= recip_norm;
    q_.x *= recip_norm;
    q_.y *= recip_norm;
    q_.z *= recip_norm;
}

}  // namespace algorithm
