#include "filter_math.hpp"

#include <cmath>

namespace algorithm {

/**
 * @brief 判断浮点数是否为有限值。
 */
bool filter_is_finite(float value)
{
    return std::isfinite(value);
}

/**
 * @brief 返回浮点绝对值。
 */
float filter_abs_float(float value)
{
    return (value >= 0.0F) ? value : -value;
}

/**
 * @brief 将数值限制到给定范围。
 */
float filter_clamp_float(float value, float min_value, float max_value)
{
    if (value < min_value) {
        return min_value;
    }
    if (value > max_value) {
        return max_value;
    }
    return value;
}

}  // namespace algorithm
