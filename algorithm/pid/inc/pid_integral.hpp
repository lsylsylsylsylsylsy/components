#ifndef ALGORITHM_PID_INTEGRAL_HPP_
#define ALGORITHM_PID_INTEGRAL_HPP_

#include "pid_limit.hpp"
#include "pid_status.hpp"

namespace algorithm {

/**
 * @brief PID 积分项组件，包含梯形积分、抗饱和、积分分离和变速积分。
 */
class PidIntegralTerm {
public:
    /**
     * @brief 积分项配置。
     */
    struct Config {
        float ki = 0.0F;                            /**< 积分增益。 */
        bool use_trapezoidal = false;               /**< 是否启用梯形积分，默认关闭。 */
        bool use_anti_windup = false;               /**< 是否启用抗积分饱和，默认关闭。 */
        bool use_separation = false;                /**< 是否启用积分分离。 */
        float separation_error = 0.0F;              /**< 积分分离阈值。 */
        bool use_changing_rate = false;             /**< 是否启用变速积分。 */
        float changing_rate_lower_error = 0.0F;     /**< 变速积分下阈值。 */
        float changing_rate_upper_error = 0.0F;     /**< 变速积分上阈值。 */
        FloatLimit integral_limit{};                /**< 积分项限幅。 */
        bool output_limit_enabled = false;          /**< 输出限幅是否启用，用于抗饱和判断。 */
    };

    /**
     * @brief 构造默认积分项组件。
     */
    PidIntegralTerm();

    /**
     * @brief 配置积分项。
     *
     * @param config 积分项配置。
     * @return 配置合法返回 PidStatus::ok。
     */
    PidStatus configure(const Config& config);

    /**
     * @brief 清空积分项。
     */
    void reset();

    /**
     * @brief 更新积分项。
     *
     * @param error 当前误差。
     * @param last_error 上一拍误差。
     * @param dt_s 采样周期，单位 s。
     * @param has_history 是否已有上一拍数据。
     * @param last_output 上一拍输出。
     * @param last_output_saturated 上一拍输出是否饱和。
     * @return 当前积分项输出。
     */
    float update(float error,
                 float last_error,
                 float dt_s,
                 bool has_history,
                 float last_output,
                 bool last_output_saturated);

    /**
     * @brief 获取当前积分项。
     *
     * @return 当前积分项输出。
     */
    float value() const;

private:
    /**
     * @brief 判断当前误差是否允许积分。
     *
     * @param error 当前误差。
     * @param last_output 上一拍输出。
     * @param last_output_saturated 上一拍输出是否饱和。
     * @return 允许积分返回 true。
     */
    bool should_integrate(float error, float last_output, bool last_output_saturated) const;

    /**
     * @brief 计算变速积分系数。
     *
     * @param error 当前误差。
     * @return 积分系数，范围 0~1。
     */
    float changing_rate_scale(float error) const;

    Config config_;
    float integral_;
};

}  // namespace algorithm

#endif  // ALGORITHM_PID_INTEGRAL_HPP_
