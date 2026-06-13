#ifndef ALGORITHM_IIR_FILTER_HPP_
#define ALGORITHM_IIR_FILTER_HPP_

#include "fliter.hpp"

namespace algorithm {

/**
 * @brief 一阶 IIR 低通滤波器。
 */
class IirFilter final : public Fliter {
public:
    /**
     * @brief IIR 滤波器参数。
     */
    struct Config {
        float alpha = 0.1F;          /**< 新输入权重，范围 0~1；越大响应越快。 */
        float initial_value = 0.0F;  /**< 初始化输出值。 */
    };

    /**
     * @brief 构造未初始化 IIR 滤波器。
     */
    IirFilter();

    /**
     * @brief 使用配置构造 IIR 滤波器。
     *
     * @param config IIR 配置。
     */
    explicit IirFilter(const Config& config);

    /**
     * @brief 初始化 IIR 滤波器。
     *
     * @param config IIR 配置。
     * @return 成功返回 FilterStatus::ok。
     */
    FilterStatus init(const Config& config);

    /**
     * @brief 使用指定值重置滤波输出。
     *
     * @param value 输出初值。
     */
    void reset(float value = 0.0F) override;

    /**
     * @brief 输入一个新采样并计算一阶 IIR 输出。
     *
     * @param input 新采样值。
     * @param dt_s 采样周期，IIR 不使用该参数。
     * @return 当前滤波输出。
     */
    float update(float input, float dt_s = 0.0F) override;

    /**
     * @brief 获取当前滤波输出。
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

#endif  // ALGORITHM_IIR_FILTER_HPP_
