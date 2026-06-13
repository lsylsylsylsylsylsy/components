#ifndef ALGORITHM_FIR_FILTER_HPP_
#define ALGORITHM_FIR_FILTER_HPP_

#include "filter_math.hpp"
#include "fliter.hpp"

#include <cstddef>

namespace algorithm {

/**
 * @brief 固定容量 FIR 滤波器。
 *
 * @tparam MaxTaps 最大抽头数量，编译期固定，避免动态内存分配。
 */
template <std::size_t MaxTaps>
class FirFilter final : public Fliter {
public:
    /**
     * @brief FIR 滤波器参数。
     */
    struct Config {
        const float* coefficients = nullptr;  /**< FIR 抽头系数数组，长度为 tap_count。 */
        std::size_t tap_count = 0U;           /**< 抽头数量，必须大于 0 且不超过 MaxTaps。 */
        float initial_value = 0.0F;           /**< 初始化和 reset 时填充历史窗口的值。 */
    };

    /**
     * @brief 构造未初始化 FIR 滤波器。
     */
    FirFilter();

    /**
     * @brief 使用配置构造 FIR 滤波器。
     *
     * @param config FIR 配置。
     */
    explicit FirFilter(const Config& config);

    /**
     * @brief 初始化 FIR 系数和历史窗口。
     *
     * @param config FIR 配置。
     * @return 成功返回 FilterStatus::ok。
     */
    FilterStatus init(const Config& config);

    /**
     * @brief 使用指定值重置 FIR 历史窗口。
     *
     * @param value 填充历史窗口的值。
     */
    void reset(float value = 0.0F) override;

    /**
     * @brief 输入一个新采样并计算 FIR 输出。
     *
     * @param input 新采样值。
     * @param dt_s 采样周期，FIR 不使用该参数。
     * @return 当前滤波输出；未初始化或输入非法时保持上一次输出。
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

    /**
     * @brief 获取当前抽头数量。
     *
     * @return 抽头数量。
     */
    std::size_t tap_count() const;

private:
    /**
     * @brief 保存状态并返回该状态。
     *
     * @param status 状态值。
     * @return 输入状态。
     */
    FilterStatus set_status(FilterStatus status);

    float coefficients_[MaxTaps];
    float history_[MaxTaps];
    std::size_t tap_count_;
    std::size_t write_index_;
    float output_;
    FilterStatus last_status_;
    bool initialized_;
};

template <std::size_t MaxTaps>
FirFilter<MaxTaps>::FirFilter()
    : coefficients_{},
      history_{},
      tap_count_(0U),
      write_index_(0U),
      output_(0.0F),
      last_status_(FilterStatus::not_ready),
      initialized_(false)
{
    static_assert(MaxTaps > 0U, "FirFilter MaxTaps must be greater than zero");
}

template <std::size_t MaxTaps>
FirFilter<MaxTaps>::FirFilter(const Config& config)
    : FirFilter()
{
    (void)init(config);
}

template <std::size_t MaxTaps>
FilterStatus FirFilter<MaxTaps>::init(const Config& config)
{
    if (config.tap_count > MaxTaps) {
        return set_status(FilterStatus::overflow);
    }
    if ((config.coefficients == nullptr) ||
        (config.tap_count == 0U) ||
        !filter_is_finite(config.initial_value)) {
        initialized_ = false;
        return set_status(FilterStatus::invalid_argument);
    }

    for (std::size_t i = 0U; i < config.tap_count; ++i) {
        if (!filter_is_finite(config.coefficients[i])) {
            initialized_ = false;
            return set_status(FilterStatus::invalid_argument);
        }
        coefficients_[i] = config.coefficients[i];
    }
    tap_count_ = config.tap_count;
    initialized_ = true;
    reset(config.initial_value);
    return set_status(FilterStatus::ok);
}

template <std::size_t MaxTaps>
void FirFilter<MaxTaps>::reset(float value)
{
    if (!filter_is_finite(value)) {
        last_status_ = FilterStatus::invalid_argument;
        return;
    }
    for (std::size_t i = 0U; i < MaxTaps; ++i) {
        history_[i] = value;
    }
    write_index_ = 0U;
    output_ = value;
}

template <std::size_t MaxTaps>
float FirFilter<MaxTaps>::update(float input, float dt_s)
{
    (void)dt_s;
    if (!initialized_) {
        set_status(FilterStatus::not_ready);
        return output_;
    }
    if (!filter_is_finite(input)) {
        set_status(FilterStatus::invalid_argument);
        return output_;
    }

    history_[write_index_] = input;
    float sum = 0.0F;
    std::size_t history_index = write_index_;
    for (std::size_t i = 0U; i < tap_count_; ++i) {
        sum += coefficients_[i] * history_[history_index];
        if (history_index == 0U) {
            history_index = tap_count_ - 1U;
        } else {
            --history_index;
        }
    }

    ++write_index_;
    if (write_index_ >= tap_count_) {
        write_index_ = 0U;
    }
    output_ = sum;
    set_status(FilterStatus::ok);
    return output_;
}

template <std::size_t MaxTaps>
float FirFilter<MaxTaps>::value() const
{
    return output_;
}

template <std::size_t MaxTaps>
FilterStatus FirFilter<MaxTaps>::last_status() const
{
    return last_status_;
}

template <std::size_t MaxTaps>
std::size_t FirFilter<MaxTaps>::tap_count() const
{
    return tap_count_;
}

template <std::size_t MaxTaps>
FilterStatus FirFilter<MaxTaps>::set_status(FilterStatus status)
{
    last_status_ = status;
    return status;
}

}  // namespace algorithm

#endif  // ALGORITHM_FIR_FILTER_HPP_
