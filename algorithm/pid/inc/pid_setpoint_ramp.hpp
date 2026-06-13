#ifndef ALGORITHM_PID_SETPOINT_RAMP_HPP_
#define ALGORITHM_PID_SETPOINT_RAMP_HPP_

#include "pid_status.hpp"

namespace algorithm {

/**
 * @brief PID 给定值斜坡组件，用于限制参考值变化率。
 */
class PidSetpointRamp {
public:
    /**
     * @brief 给定值斜坡配置。
     */
    struct Config {
        bool enabled = false;   /**< 是否启用斜坡。 */
        float rate = 0.0F;      /**< 最大变化率，单位为参考值单位/s。 */
    };

    /**
     * @brief 构造默认给定值斜坡组件。
     */
    PidSetpointRamp();

    /**
     * @brief 配置给定值斜坡。
     *
     * @param config 给定值斜坡配置。
     * @return 配置合法返回 PidStatus::ok。
     */
    PidStatus configure(const Config& config);

    /**
     * @brief 重置内部历史值。
     */
    void reset();

    /**
     * @brief 根据斜坡限制更新参考值。
     *
     * @param reference 原始参考值。
     * @param dt_s 采样周期，单位 s。
     * @return 处理后的参考值。
     */
    float update(float reference, float dt_s);

    /**
     * @brief 查询是否已经有历史参考值。
     *
     * @return 有历史值返回 true。
     */
    bool has_history() const;

private:
    Config config_;
    float value_;
    bool has_history_;
};

}  // namespace algorithm

#endif  // ALGORITHM_PID_SETPOINT_RAMP_HPP_
