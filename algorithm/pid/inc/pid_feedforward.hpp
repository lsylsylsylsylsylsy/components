#ifndef ALGORITHM_PID_FEEDFORWARD_HPP_
#define ALGORITHM_PID_FEEDFORWARD_HPP_

#include "pid_status.hpp"

namespace algorithm {

/**
 * @brief PID 前馈组件。
 */
class PidFeedForward {
public:
    /**
     * @brief 前馈配置。
     */
    struct Config {
        bool enabled = false; /**< 是否启用前馈。 */
        float gain = 1.0F;    /**< 前馈增益。 */
    };

    /**
     * @brief 构造默认前馈组件。
     */
    PidFeedForward();

    /**
     * @brief 配置前馈增益。
     *
     * @param config 前馈配置。
     * @return 配置合法返回 PidStatus::ok。
     */
    PidStatus configure(const Config& config);

    /**
     * @brief 计算前馈项。
     *
     * @param feedforward 前馈输入指针，可以为 nullptr。
     * @return 前馈项输出。
     */
    float compute(const float* feedforward) const;

private:
    Config config_;
};

}  // namespace algorithm

#endif  // ALGORITHM_PID_FEEDFORWARD_HPP_
