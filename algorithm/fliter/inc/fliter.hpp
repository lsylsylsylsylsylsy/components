#ifndef ALGORITHM_FLITER_HPP_
#define ALGORITHM_FLITER_HPP_

#include "filter_status.hpp"

namespace algorithm {

/**
 * @brief 所有滤波器共同继承的纯虚基类。
 */
class Fliter {
public:
    /**
     * @brief 默认析构函数，保证通过基类指针释放派生类时行为正确。
     */
    virtual ~Fliter() = default;

    /**
     * @brief 重置滤波器内部状态。
     *
     * @param value 重置后的输出初值。
     */
    virtual void reset(float value = 0.0F) = 0;

    /**
     * @brief 输入一个新值并更新滤波输出。
     *
     * @param input 输入值或目标值。
     * @param dt_s 采样周期，单位 s；不需要周期的滤波器可以忽略。
     * @return 当前滤波输出。
     */
    virtual float update(float input, float dt_s = 0.0F) = 0;

    /**
     * @brief 获取当前滤波输出。
     *
     * @return 当前滤波输出。
     */
    virtual float value() const = 0;

    /**
     * @brief 获取最近一次状态。
     *
     * @return 最近一次状态。
     */
    virtual FilterStatus last_status() const = 0;
};

/**
 * @brief 兼容英文命名的滤波器基类别名。
 */
using Filter = Fliter;

}  // namespace algorithm

#endif  // ALGORITHM_FLITER_HPP_
