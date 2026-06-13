#ifndef ALGORITHM_TD_FILTER_HPP_
#define ALGORITHM_TD_FILTER_HPP_

#include "fliter.hpp"

namespace algorithm {

/**
 * @brief 二阶跟踪微分 TD 滤波器。
 */
class TdFilter final : public Fliter {
public:
    /**
     * @brief TD 滤波器参数。
     */
    struct Config {
        float natural_frequency = 20.0F;  /**< 跟踪自然频率，单位 rad/s；越大响应越快。 */
        float damping_ratio = 1.0F;       /**< 阻尼比，1.0 约为临界阻尼。 */
        float default_dt_s = 0.001F;      /**< 默认采样周期，单位 s。 */
        float max_accel = 0.0F;           /**< 最大加速度限制；小于等于 0 表示不限制。 */
        float initial_value = 0.0F;       /**< 初始跟踪值。 */
    };

    /**
     * @brief TD 滤波器输出数据。
     */
    struct Data {
        float value = 0.0F;        /**< 跟踪后的平滑值。 */
        float velocity = 0.0F;     /**< 跟踪值的一阶导数估计。 */
        float acceleration = 0.0F; /**< 本次使用的加速度。 */
    };

    /**
     * @brief 构造未初始化 TD 滤波器。
     */
    TdFilter();

    /**
     * @brief 使用配置构造 TD 滤波器。
     *
     * @param config TD 配置。
     */
    explicit TdFilter(const Config& config);

    /**
     * @brief 初始化 TD 滤波器。
     *
     * @param config TD 配置。
     * @return 成功返回 FilterStatus::ok。
     */
    FilterStatus init(const Config& config);

    /**
     * @brief 重置 TD 内部状态。
     *
     * @param value 跟踪值初值。
     */
    void reset(float value = 0.0F) override;

    /**
     * @brief 重置 TD 内部状态。
     *
     * @param value 跟踪值初值。
     * @param velocity 速度初值。
     */
    void reset(float value, float velocity);

    /**
     * @brief 输入目标值并更新 TD 输出。
     *
     * @param target 目标值。
     * @param dt_s 本次采样周期，单位 s；小于等于 0 时使用默认周期。
     * @return 当前 TD 平滑值。
     */
    float update(float target, float dt_s = 0.0F) override;

    /**
     * @brief 输入目标值并更新 TD 输出，返回完整数据。
     *
     * @param target 目标值。
     * @param dt_s 本次采样周期，单位 s；小于等于 0 时使用默认周期。
     * @return 当前 TD 输出数据。
     */
    Data update_data(float target, float dt_s = 0.0F);

    /**
     * @brief 获取当前 TD 输出数据。
     *
     * @return 当前数据。
     */
    const Data& data() const;

    /**
     * @brief 获取当前平滑值。
     *
     * @return 当前跟踪值。
     */
    float value() const override;

    /**
     * @brief 获取当前速度估计。
     *
     * @return 当前速度。
     */
    float velocity() const;

    /**
     * @brief 获取最近一次状态。
     *
     * @return 最近一次状态。
     */
    FilterStatus last_status() const override;

private:
    Config config_;
    Data data_;
    FilterStatus last_status_;
    bool initialized_;
};

}  // namespace algorithm

#endif  // ALGORITHM_TD_FILTER_HPP_
