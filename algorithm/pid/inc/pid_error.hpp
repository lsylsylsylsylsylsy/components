#ifndef ALGORITHM_PID_ERROR_HPP_
#define ALGORITHM_PID_ERROR_HPP_

#include "pid_status.hpp"

namespace algorithm {

/**
 * @brief PID 误差计算组件，支持普通误差和周期最短路径误差。
 */
class PidErrorCalculator {
public:
    /**
     * @brief 误差计算配置。
     */
    struct Config {
        bool use_period = false; /**< 是否启用周期误差。 */
        float period = 0.0F;     /**< 周期长度，例如 360 或 2*pi。 */
    };

    /**
     * @brief 构造默认误差计算组件。
     */
    PidErrorCalculator();

    /**
     * @brief 配置误差计算方式。
     *
     * @param config 误差计算配置。
     * @return 配置合法返回 PidStatus::ok。
     */
    PidStatus configure(const Config& config);

    /**
     * @brief 计算参考值和反馈值之间的误差。
     *
     * @param reference 参考值。
     * @param feedback 反馈值。
     * @return 误差值。
     */
    float compute(float reference, float feedback) const;

private:
    Config config_;
};

}  // namespace algorithm

#endif  // ALGORITHM_PID_ERROR_HPP_
