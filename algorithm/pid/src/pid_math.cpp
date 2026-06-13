#include "pid_math.hpp"

#include <cmath>

namespace algorithm {

/**
 * @brief 判断浮点数是否有效。
 */
bool pid_valid_float(float value)
{
    return std::isfinite(value);
}

/**
 * @brief 返回浮点数绝对值。
 */
float pid_abs_float(float value)
{
    return (value >= 0.0F) ? value : -value;
}

/**
 * @brief 将数值限制在指定范围内。
 */
float pid_clamp_float(float value, float min_value, float max_value)
{
    if (value < min_value) {
        return min_value;
    }
    if (value > max_value) {
        return max_value;
    }
    return value;
}

/**
 * @brief 判断数值是否在闭区间内。
 */
bool pid_in_range(float value, float min_value, float max_value)
{
    return (value >= min_value) && (value <= max_value);
}

}  // namespace algorithm
