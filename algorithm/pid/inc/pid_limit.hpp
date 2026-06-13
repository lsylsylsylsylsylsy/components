#ifndef ALGORITHM_PID_LIMIT_HPP_
#define ALGORITHM_PID_LIMIT_HPP_

namespace algorithm {

/**
 * @brief 浮点限幅配置和执行组件。
 */
struct FloatLimit {
    bool enabled = false;       /**< 是否启用限幅。 */
    float min_value = 0.0F;     /**< 最小值。 */
    float max_value = 0.0F;     /**< 最大值。 */

    /**
     * @brief 设置限幅参数。
     *
     * @param enable 是否启用限幅。
     * @param min_limit 最小值。
     * @param max_limit 最大值。
     */
    void set_params(bool enable, float min_limit, float max_limit);

    /**
     * @brief 判断限幅配置是否合法。
     *
     * @return 合法返回 true。
     */
    bool valid() const;

    /**
     * @brief 对输入值执行限幅。
     *
     * @param value 输入值。
     * @return 限幅后的输出值。
     */
    float apply(float value) const;

    /**
     * @brief 判断输入值是否处于限幅区间内。
     *
     * @param value 输入值。
     * @return 未启用限幅或处于区间内返回 true。
     */
    bool contains(float value) const;
};

}  // namespace algorithm

#endif  // ALGORITHM_PID_LIMIT_HPP_
