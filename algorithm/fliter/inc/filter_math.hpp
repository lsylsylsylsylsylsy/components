#ifndef ALGORITHM_FILTER_MATH_HPP_
#define ALGORITHM_FILTER_MATH_HPP_

namespace algorithm {

/**
 * @brief 判断浮点数是否为有限值。
 *
 * @param value 待检查数值。
 * @return 有限值返回 true。
 */
bool filter_is_finite(float value);

/**
 * @brief 返回浮点绝对值。
 *
 * @param value 输入值。
 * @return 绝对值。
 */
float filter_abs_float(float value);

/**
 * @brief 将数值限制到给定范围。
 *
 * @param value 输入值。
 * @param min_value 最小值。
 * @param max_value 最大值。
 * @return 限幅后的值。
 */
float filter_clamp_float(float value, float min_value, float max_value);

}  // namespace algorithm

#endif  // ALGORITHM_FILTER_MATH_HPP_
