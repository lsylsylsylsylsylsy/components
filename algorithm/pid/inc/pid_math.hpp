#ifndef ALGORITHM_PID_MATH_HPP_
#define ALGORITHM_PID_MATH_HPP_

namespace algorithm {

/**
 * @brief 判断浮点数是否有效。
 *
 * @param value 待检查数值。
 * @return 有效有限值返回 true。
 */
bool pid_valid_float(float value);

/**
 * @brief 返回浮点数绝对值。
 *
 * @param value 输入值。
 * @return 绝对值。
 */
float pid_abs_float(float value);

/**
 * @brief 将数值限制在指定范围内。
 *
 * @param value 输入值。
 * @param min_value 最小值。
 * @param max_value 最大值。
 * @return 限幅后的值。
 */
float pid_clamp_float(float value, float min_value, float max_value);

/**
 * @brief 判断数值是否在闭区间内。
 *
 * @param value 输入值。
 * @param min_value 最小值。
 * @param max_value 最大值。
 * @return 位于区间内返回 true。
 */
bool pid_in_range(float value, float min_value, float max_value);

}  // namespace algorithm

#endif  // ALGORITHM_PID_MATH_HPP_
