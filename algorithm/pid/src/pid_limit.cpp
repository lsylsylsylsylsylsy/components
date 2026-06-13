#include "pid_limit.hpp"

#include "pid_math.hpp"

namespace algorithm {

/**
 * @brief 设置限幅参数。
 */
void FloatLimit::set_params(bool enable, float min_limit, float max_limit)
{
    enabled = enable;
    min_value = min_limit;
    max_value = max_limit;
}

/**
 * @brief 判断限幅配置是否合法。
 */
bool FloatLimit::valid() const
{
    if (!enabled) {
        return true;
    }
    return pid_valid_float(min_value) && pid_valid_float(max_value) && (min_value <= max_value);
}

/**
 * @brief 对输入值执行限幅。
 */
float FloatLimit::apply(float value) const
{
    if (!enabled) {
        return value;
    }
    return pid_clamp_float(value, min_value, max_value);
}

/**
 * @brief 判断输入值是否处于限幅区间内。
 */
bool FloatLimit::contains(float value) const
{
    if (!enabled) {
        return true;
    }
    return pid_in_range(value, min_value, max_value);
}

}  // namespace algorithm
