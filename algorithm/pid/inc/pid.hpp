#ifndef ALGORITHM_PID_HPP_
#define ALGORITHM_PID_HPP_

#include "pid_deadband.hpp"
#include "pid_derivative.hpp"
#include "pid_error.hpp"
#include "pid_feedforward.hpp"
#include "pid_integral.hpp"
#include "pid_limit.hpp"
#include "pid_setpoint_ramp.hpp"
#include "pid_status.hpp"

#include <cstddef>
#include <cstdint>

namespace algorithm {

/**
 * @brief 单节点 PID 控制器，内部通过多个小组件组合实现。
 */
class BasicPid {
public:
    /**
     * @brief PID 参数。
     */
    struct Params {
        bool auto_reset = false;                    /**< 采样周期异常时是否自动清空动态数据。 */
        float kp = 0.0F;                            /**< 比例增益。 */
        float default_dt_s = 0.001F;                /**< calc 未传入有效 dt 时使用的默认周期，单位 s。 */
        float max_interval_s = 0.0F;                /**< 最大允许采样周期；小于等于 0 表示不检查。 */
        FloatLimit output_limit{};                  /**< 输出限幅组件配置，默认关闭。 */
        PidErrorCalculator::Config error{};         /**< 误差计算组件配置，默认关闭周期误差。 */
        PidSetpointRamp::Config setpoint_ramp{};    /**< 给定值斜坡组件配置，默认关闭。 */
        PidDeadband::Config deadband{};             /**< 死区组件配置，默认关闭。 */
        PidIntegralTerm::Config integral{};         /**< 积分组件配置，默认 ki=0 且积分优化关闭。 */
        PidDerivativeTerm::Config derivative{};     /**< 微分组件配置，默认 kd=0 且微分优化关闭。 */
        PidFeedForward::Config feedforward{};       /**< 前馈组件配置，默认关闭。 */
    };

    /**
     * @brief PID 运行时监视数据。
     */
    struct Datas {
        float reference = 0.0F;          /**< 原始参考值。 */
        float setpoint = 0.0F;           /**< 经过斜坡处理后的参考值。 */
        float feedback = 0.0F;           /**< 反馈值。 */
        float error = 0.0F;              /**< 当前误差。 */
        float last_error = 0.0F;         /**< 上一次误差。 */
        float proportional = 0.0F;       /**< 比例项输出。 */
        float integral = 0.0F;           /**< 积分项输出。 */
        float derivative = 0.0F;         /**< 微分项输出。 */
        float feedforward = 0.0F;        /**< 前馈项输出。 */
        float output = 0.0F;             /**< 最终输出。 */
        float dt_s = 0.0F;               /**< 本次计算周期，单位 s。 */
        bool output_saturated = false;   /**< 输出是否被限幅截断。 */
    };

    /**
     * @brief 构造默认参数 PID。
     */
    BasicPid();

    /**
     * @brief 使用 kp、ki、kd 构造 PID，其余参数保持默认。
     *
     * @param kp 比例增益。
     * @param ki 积分增益。
     * @param kd 微分增益。
     */
    BasicPid(float kp, float ki, float kd);

    /**
     * @brief 使用完整参数构造 PID。
     *
     * @param params PID 参数。
     */
    explicit BasicPid(const Params& params);

    /**
     * @brief 初始化 PID 参数并清空动态数据。
     *
     * @param params PID 参数。
     * @return 参数合法返回 PidStatus::ok。
     */
    PidStatus init(const Params& params);

    /**
     * @brief 清空动态数据，但保留参数。
     */
    void reset();

    /**
     * @brief 使用指针接口计算 PID 输出，便于兼容组件式调用风格。
     *
     * @param reference 参考值指针。
     * @param feedback 反馈值指针。
     * @param feedforward 前馈值指针，可以为 nullptr。
     * @param output 输出值指针。
     * @param dt_s 本次采样周期，单位 s；小于等于 0 时使用默认周期。
     * @return 计算成功返回 PidStatus::ok。
     */
    PidStatus calc(const float* reference,
                   const float* feedback,
                   const float* feedforward,
                   float* output,
                   float dt_s = 0.0F);

    /**
     * @brief 使用值接口计算 PID 输出。
     *
     * @param reference 参考值。
     * @param feedback 反馈值。
     * @param feedforward 前馈值。
     * @param dt_s 本次采样周期，单位 s；小于等于 0 时使用默认周期。
     * @return PID 输出。
     */
    float calc(float reference, float feedback, float feedforward = 0.0F, float dt_s = 0.0F);

    /**
     * @brief 获取可修改参数引用。
     *
     * @return PID 参数引用。
     */
    Params& params();

    /**
     * @brief 获取只读参数引用。
     *
     * @return PID 参数只读引用。
     */
    const Params& params() const;

    /**
     * @brief 获取运行时监视数据。
     *
     * @return 运行时数据只读引用。
     */
    const Datas& datas() const;

    /**
     * @brief 获取最近一次错误状态。
     *
     * @return 最近一次状态。
     */
    PidStatus last_status() const;

private:
    /**
     * @brief 将 Params 同步到各个小组件。
     *
     * @return 同步成功返回 PidStatus::ok。
     */
    PidStatus configure_components();

    /**
     * @brief 校验基础参数。
     *
     * @return 合法返回 PidStatus::ok。
     */
    PidStatus validate_base_params() const;

    Params params_;
    Datas datas_;
    PidStatus last_status_;
    bool initialized_;
    PidSetpointRamp setpoint_ramp_;
    PidErrorCalculator error_calculator_;
    PidDeadband deadband_;
    PidIntegralTerm integral_term_;
    PidDerivativeTerm derivative_term_;
    PidFeedForward feedforward_;
};

/**
 * @brief 固定容量多节点 PID，支持串级和并联两种计算方式。
 *
 * @tparam MaxNodes 最大节点数量，编译期固定，避免动态内存分配。
 */
template <std::size_t MaxNodes>
class MultiNodesPid {
public:
    /**
     * @brief 多节点 PID 类型。
     */
    enum class Type : std::uint8_t {
        cascade = 0,  /**< 串级 PID，上一个节点输出作为下一个节点参考值。 */
        parallel,     /**< 并联 PID，各节点输出求和。 */
    };

    /**
     * @brief 多节点 PID 参数。
     */
    struct Params {
        Type type = Type::cascade;       /**< 计算类型。 */
        FloatLimit output_limit{};       /**< 多节点最终输出限幅。 */
    };

    /**
     * @brief 构造空的多节点 PID。
     */
    MultiNodesPid();

    /**
     * @brief 使用参数和节点数量构造多节点 PID。
     *
     * @param params 多节点参数。
     * @param node_count 节点数量。
     */
    MultiNodesPid(const Params& params, std::size_t node_count);

    /**
     * @brief 初始化多节点 PID。
     *
     * @param params 多节点参数。
     * @param node_count 节点数量。
     * @return 成功返回 PidStatus::ok。
     */
    PidStatus init(const Params& params, std::size_t node_count);

    /**
     * @brief 设置指定节点的 PID 参数。
     *
     * @param index 节点索引。
     * @param params 单节点 PID 参数。
     * @return 成功返回 PidStatus::ok。
     */
    PidStatus set_node_params(std::size_t index, const BasicPid::Params& params);

    /**
     * @brief 清空所有节点动态数据。
     */
    void reset();

    /**
     * @brief 执行多节点 PID 计算。
     *
     * @param references 参考值数组；串级时至少 1 个，并联时至少 node_count 个。
     * @param feedbacks 反馈值数组，至少 node_count 个。
     * @param feedforward 前馈值指针，可以为 nullptr，前馈只加到最终输出。
     * @param output 输出值指针。
     * @param dt_s 本次采样周期，单位 s。
     * @return 计算成功返回 PidStatus::ok。
     */
    PidStatus calc(const float* references,
                   const float* feedbacks,
                   const float* feedforward,
                   float* output,
                   float dt_s = 0.0F);

    /**
     * @brief 获取指定节点 PID。
     *
     * @param index 节点索引。
     * @return 节点 PID 指针，索引非法时返回 nullptr。
     */
    BasicPid* node(std::size_t index);

    /**
     * @brief 获取指定节点 PID 只读指针。
     *
     * @param index 节点索引。
     * @return 节点 PID 只读指针，索引非法时返回 nullptr。
     */
    const BasicPid* node(std::size_t index) const;

    /**
     * @brief 获取指定节点运行时数据。
     *
     * @param index 节点索引。
     * @return 节点数据指针，索引非法时返回 nullptr。
     */
    const BasicPid::Datas* datas_at(std::size_t index) const;

    /**
     * @brief 获取节点数量。
     *
     * @return 当前节点数量。
     */
    std::size_t node_count() const;

    /**
     * @brief 获取最近一次错误状态。
     *
     * @return 最近一次状态。
     */
    PidStatus last_status() const;

private:
    /**
     * @brief 保存最近一次状态并返回该状态。
     *
     * @param status 状态值。
     * @return 输入状态。
     */
    PidStatus set_status(PidStatus status);

    Params params_;
    BasicPid nodes_[MaxNodes];
    bool node_ready_[MaxNodes];
    std::size_t node_count_;
    PidStatus last_status_;
};

template <std::size_t MaxNodes>
MultiNodesPid<MaxNodes>::MultiNodesPid()
    : params_{},
      nodes_{},
      node_ready_{},
      node_count_(0U),
      last_status_(PidStatus::not_ready)
{
}

template <std::size_t MaxNodes>
MultiNodesPid<MaxNodes>::MultiNodesPid(const Params& params, std::size_t node_count)
    : MultiNodesPid()
{
    (void)init(params, node_count);
}

template <std::size_t MaxNodes>
PidStatus MultiNodesPid<MaxNodes>::init(const Params& params, std::size_t node_count)
{
    if (node_count > MaxNodes) {
        return set_status(PidStatus::overflow);
    }
    if ((node_count == 0U) || !params.output_limit.valid()) {
        return set_status(PidStatus::invalid_argument);
    }
    params_ = params;
    node_count_ = node_count;
    for (std::size_t i = 0U; i < MaxNodes; ++i) {
        node_ready_[i] = false;
    }
    return set_status(PidStatus::ok);
}

template <std::size_t MaxNodes>
PidStatus MultiNodesPid<MaxNodes>::set_node_params(std::size_t index, const BasicPid::Params& params)
{
    if (index >= node_count_) {
        return set_status(PidStatus::invalid_argument);
    }
    const PidStatus status = nodes_[index].init(params);
    if (status == PidStatus::ok) {
        node_ready_[index] = true;
    }
    return set_status(status);
}

template <std::size_t MaxNodes>
void MultiNodesPid<MaxNodes>::reset()
{
    for (std::size_t i = 0U; i < node_count_; ++i) {
        nodes_[i].reset();
    }
    last_status_ = PidStatus::not_ready;
}

template <std::size_t MaxNodes>
PidStatus MultiNodesPid<MaxNodes>::calc(const float* references,
                                         const float* feedbacks,
                                         const float* feedforward,
                                         float* output,
                                         float dt_s)
{
    if ((references == nullptr) || (feedbacks == nullptr) || (output == nullptr) || (node_count_ == 0U)) {
        return set_status(PidStatus::invalid_argument);
    }
    for (std::size_t i = 0U; i < node_count_; ++i) {
        if (!node_ready_[i]) {
            return set_status(PidStatus::not_ready);
        }
    }

    float result = 0.0F;
    if (params_.type == Type::cascade) {
        float node_reference = references[0];
        for (std::size_t i = 0U; i < node_count_; ++i) {
            PidStatus status = nodes_[i].calc(&node_reference, &feedbacks[i], nullptr, &result, dt_s);
            if (status != PidStatus::ok) {
                return set_status(status);
            }
            node_reference = result;
        }
    } else {
        result = 0.0F;
        for (std::size_t i = 0U; i < node_count_; ++i) {
            float node_output = 0.0F;
            PidStatus status = nodes_[i].calc(&references[i], &feedbacks[i], nullptr, &node_output, dt_s);
            if (status != PidStatus::ok) {
                return set_status(status);
            }
            result += node_output;
        }
    }

    if (feedforward != nullptr) {
        result += *feedforward;
    }
    *output = params_.output_limit.apply(result);
    return set_status(PidStatus::ok);
}

template <std::size_t MaxNodes>
BasicPid* MultiNodesPid<MaxNodes>::node(std::size_t index)
{
    if (index >= node_count_) {
        return nullptr;
    }
    return &nodes_[index];
}

template <std::size_t MaxNodes>
const BasicPid* MultiNodesPid<MaxNodes>::node(std::size_t index) const
{
    if (index >= node_count_) {
        return nullptr;
    }
    return &nodes_[index];
}

template <std::size_t MaxNodes>
const BasicPid::Datas* MultiNodesPid<MaxNodes>::datas_at(std::size_t index) const
{
    const BasicPid* pid = node(index);
    if (pid == nullptr) {
        return nullptr;
    }
    return &pid->datas();
}

template <std::size_t MaxNodes>
std::size_t MultiNodesPid<MaxNodes>::node_count() const
{
    return node_count_;
}

template <std::size_t MaxNodes>
PidStatus MultiNodesPid<MaxNodes>::last_status() const
{
    return last_status_;
}

template <std::size_t MaxNodes>
PidStatus MultiNodesPid<MaxNodes>::set_status(PidStatus status)
{
    last_status_ = status;
    return status;
}

}  // namespace algorithm

#endif  // ALGORITHM_PID_HPP_
