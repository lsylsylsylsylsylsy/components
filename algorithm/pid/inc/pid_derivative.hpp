#ifndef ALGORITHM_PID_DERIVATIVE_HPP_
#define ALGORITHM_PID_DERIVATIVE_HPP_

#include "pid_status.hpp"

namespace algorithm {

/**
 * @brief PID 微分项组件，支持微分先行和微分滤波。
 */
class PidDerivativeTerm {
public:
    /**
     * @brief 微分项配置。
     */
    struct Config {
        float kd = 0.0F;                         /**< 微分增益。 */
        float measurement_weight = 0.0F;         /**< 微分先行权重，0 为误差微分，1 为反馈微分。 */
        bool use_filter = false;                 /**< 是否启用微分滤波。 */
        float filter_alpha = 0.0F;               /**< 微分滤波上一拍权重，范围 0~1。 */
    };

    /**
     * @brief 构造默认微分项组件。
     */
    PidDerivativeTerm();

    /**
     * @brief 配置微分项。
     *
     * @param config 微分项配置。
     * @return 配置合法返回 PidStatus::ok。
     */
    PidStatus configure(const Config& config);

    /**
     * @brief 清空微分项历史。
     */
    void reset();

    /**
     * @brief 更新微分项。
     *
     * @param error 当前误差。
     * @param last_error 上一拍误差。
     * @param feedback 当前反馈。
     * @param last_feedback 上一拍反馈。
     * @param dt_s 采样周期，单位 s。
     * @param has_history 是否已有上一拍数据。
     * @return 当前微分项输出。
     */
    float update(float error,
                 float last_error,
                 float feedback,
                 float last_feedback,
                 float dt_s,
                 bool has_history);

    /**
     * @brief 获取当前微分项。
     *
     * @return 当前微分项输出。
     */
    float value() const;

private:
    Config config_;
    float derivative_;
};

}  // namespace algorithm

#endif  // ALGORITHM_PID_DERIVATIVE_HPP_
