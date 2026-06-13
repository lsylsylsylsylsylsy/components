#ifndef ALGORITHM_PID_DEADBAND_HPP_
#define ALGORITHM_PID_DEADBAND_HPP_

#include "pid_status.hpp"

namespace algorithm {

/**
 * @brief PID 死区组件。
 */
class PidDeadband {
public:
    /**
     * @brief 死区配置。
     */
    struct Config {
        bool enabled = false;   /**< 是否启用死区。 */
        float threshold = 0.0F; /**< 误差绝对值阈值。 */
    };

    /**
     * @brief 构造默认死区组件。
     */
    PidDeadband();

    /**
     * @brief 配置死区。
     *
     * @param config 死区配置。
     * @return 配置合法返回 PidStatus::ok。
     */
    PidStatus configure(const Config& config);

    /**
     * @brief 判断误差是否落入死区。
     *
     * @param error 当前误差。
     * @return 落入死区返回 true。
     */
    bool active(float error) const;

private:
    Config config_;
};

}  // namespace algorithm

#endif  // ALGORITHM_PID_DEADBAND_HPP_
