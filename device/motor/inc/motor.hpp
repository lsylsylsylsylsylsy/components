#ifndef DEVICE_MOTOR_HPP_
#define DEVICE_MOTOR_HPP_

#include "can.hpp"
#include "td/td_filter.hpp"

#include <cstdint>

namespace device {

/**
 * @brief 电机安全状态。
 */
enum class MotorSafetyState : std::uint8_t {
    disabled = 0, /**< 电机处于失能或零力矩状态。 */
    ready,        /**< 已初始化，尚未确认在线。 */
    online,       /**< 已收到合法反馈，可以正常控制。 */
    offline,      /**< 超过掉线时间没有收到合法反馈。 */
    fault,        /**< 反馈异常或物理量超过安全限制。 */
};

/**
 * @brief 所有 CAN 电机共同继承的纯虚基类。
 */
class Motor {
public:
    /**
     * @brief 构造电机基类，并保存 CAN 总线对象指针。
     *
     * @param can 用于收发电机 CAN 报文的 BSP CAN 对象。
     */
    explicit Motor(bsp::CanBus* can);

    /**
     * @brief 虚析构函数，保证通过基类指针释放派生对象时行为正确。
     */
    virtual ~Motor() = default;

    /**
     * @brief 初始化电机对象内部配置。
     *
     * @return 成功返回 Status::ok，否则返回具体错误。
     */
    virtual bsp::Status init() = 0;

    /**
     * @brief 发送当前内部保存的控制命令。
     *
     * @return 成功返回 Status::ok，否则返回具体错误。
     */
    virtual bsp::Status transmit() = 0;

    /**
     * @brief 解析一帧 CAN 反馈数据。
     *
     * @param frame 收到的 CAN 报文。
     * @return 成功解析返回 Status::ok；不是本电机报文或异常则返回具体状态。
     */
    virtual bsp::Status receive(const bsp::CanFrame& frame) = 0;

    /**
     * @brief 周期性安全检查，主要用于掉线检测。
     *
     * @return 安全返回 Status::ok；发现风险返回具体错误，并触发保护动作。
     */
    virtual bsp::Status update() = 0;

    /**
     * @brief 发送零力矩或零电流命令，使电机尽快停止输出。
     *
     * @return 成功返回 Status::ok，否则返回具体错误。
     */
    virtual bsp::Status stop() = 0;

    /**
     * @brief 失能电机；不支持硬失能的电机应退化为零力矩输出。
     *
     * @return 成功返回 Status::ok，否则返回具体错误。
     */
    virtual bsp::Status disable() = 0;

    /**
     * @brief 查询电机是否处于在线状态。
     *
     * @return 在线返回 true，否则返回 false。
     */
    virtual bool is_online() const = 0;

    /**
     * @brief 查询电机是否处于故障状态。
     *
     * @return 故障返回 true，否则返回 false。
     */
    virtual bool has_fault() const = 0;

    /**
     * @brief 获取最近一次电机层错误。
     *
     * @return 错误快照。
     */
    bsp::Error last_error() const;

    /**
     * @brief 获取当前电机安全状态。
     *
     * @return 当前安全状态。
     */
    MotorSafetyState safety_state() const;

protected:
    /**
     * @brief 保存电机层错误信息。
     *
     * @param status BSP 状态码。
     * @param message 静态诊断文本。
     * @param hal_error 可选 HAL 错误位。
     * @return 输入的 status。
     */
    bsp::Status set_error(bsp::Status status, const char* message, std::uint32_t hal_error = 0U);

    /**
     * @brief 检查 CAN 指针是否有效。
     *
     * @return 有效返回 Status::ok，否则返回 Status::invalid_argument。
     */
    bsp::Status validate_can();

    /**
     * @brief 配置位置微分速度估计器。
     *
     * @param enabled true 表示使用位置微分滤波后的速度替代反馈速度。
     * @param config TD 微分滤波器配置。
     * @return 配置合法返回 Status::ok。
     */
    bsp::Status configure_velocity_estimator(bool enabled, const algorithm::TdFilter::Config& config);

    /**
     * @brief 使用位置差分估计速度，并按配置决定是否替代反馈速度。
     *
     * @param position_rad 当前归一化位置，单位 rad，范围 (-pi, pi]。
     * @param feedback_velocity_rad_s 电机反馈速度，单位 rad/s。
     * @param tick_ms 当前系统 tick，单位 ms。
     * @return use_position_derivative_velocity_ 为 true 时返回滤波后的差分速度，否则返回反馈速度。
     */
    float select_velocity_feedback(float position_rad, float feedback_velocity_rad_s, std::uint32_t tick_ms);

    /**
     * @brief 将角度归一化到 (-pi, pi]。
     *
     * @param angle_rad 输入角度，单位 rad。
     * @return 归一化后的角度，单位 rad。
     */
    static float normalize_angle_rad(float angle_rad);

    bsp::CanBus* can_;                 /**< 电机使用的 CAN 总线对象。 */
    bsp::Error last_error_;            /**< 最近一次错误。 */
    MotorSafetyState safety_state_;    /**< 当前安全状态。 */
    std::uint32_t last_rx_tick_ms_;    /**< 最近一次合法反馈时间。 */
    std::uint32_t offline_timeout_ms_; /**< 掉线判定时间。 */
    bool feedback_seen_;               /**< 是否收到过合法反馈。 */
    algorithm::TdFilter velocity_filter_;       /**< 位置微分速度 TD 滤波器。 */
    bool use_position_derivative_velocity_;     /**< 是否使用位置微分滤波速度替代反馈速度。 */
    bool velocity_estimator_seen_;              /**< 速度估计器是否已有上一拍位置。 */
    float last_position_rad_;                   /**< 上一拍归一化位置，单位 rad。 */
    std::uint32_t last_velocity_tick_ms_;       /**< 上一拍速度估计时间，单位 ms。 */
};

}  // namespace device

#endif  // DEVICE_MOTOR_HPP_
