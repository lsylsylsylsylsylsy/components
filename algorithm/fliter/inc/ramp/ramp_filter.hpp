#ifndef ALGORITHM_RAMP_FILTER_HPP_
#define ALGORITHM_RAMP_FILTER_HPP_

#include "fliter.hpp"

namespace algorithm {

/**
 * @brief 斜坡滤波器，用于限制信号变化率。
 */
class RampFilter final : public Fliter {
public:
    /**
     * @brief Ramp 滤波器参数。
     */
    struct Config {
        float rising_rate = 1.0F;    /**< 上升最大速率，单位 输出单位/s。 */
        float falling_rate = 1.0F;   /**< 下降最大速率，单位 输出单位/s。 */
        float default_dt_s = 0.001F; /**< 默认采样周期，单位 s。 */
        float initial_value = 0.0F;  /**< 初始输出值。 */
    };

    /**
     * @brief 构造未初始化 Ramp 滤波器。
     */
    RampFilter();

    /**
     * @brief 使用配置构造 Ramp 滤波器。
     *
     * @param config Ramp 配置。
     */
    explicit RampFilter(const Config& config);

    /**
     * @brief 初始化 Ramp 滤波器。
     *
     * @param config Ramp 配置。
     * @return 成功返回 FilterStatus::ok。
     */
    FilterStatus init(const Config& config);

    /**
     * @brief 重置输出值。
     *
     * @param value 输出初值。
     */
    void reset(float value = 0.0F) override;

    /**
     * @brief 输入目标值并输出受斜率限制后的值。
     *
     * @param target 目标值。
     * @param dt_s 本次采样周期，单位 s；小于等于 0 时使用默认周期。
     * @return 当前输出值。
     */
    float update(float target, float dt_s = 0.0F) override;

    /**
     * @brief 获取当前输出值。
     *
     * @return 当前输出值。
     */
    float value() const override;

    /**
     * @brief 获取最近一次状态。
     *
     * @return 最近一次状态。
     */
    FilterStatus last_status() const override;

private:
    Config config_;
    float output_;
    FilterStatus last_status_;
    bool initialized_;
};

}  // namespace algorithm

#endif  // ALGORITHM_RAMP_FILTER_HPP_
