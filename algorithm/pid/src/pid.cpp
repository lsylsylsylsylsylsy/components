#include "pid.hpp"

#include "pid_math.hpp"

namespace algorithm {

/**
 * @brief 构造默认参数 PID。
 */
BasicPid::BasicPid()
    : BasicPid(Params{})
{
}

/**
 * @brief 使用 kp、ki、kd 构造 PID，其余参数保持默认。
 */
BasicPid::BasicPid(float kp, float ki, float kd)
    : BasicPid()
{
    Params params{};
    params.kp = kp;
    params.integral.ki = ki;
    params.derivative.kd = kd;
    (void)init(params);
}

/**
 * @brief 使用完整参数构造 PID。
 */
BasicPid::BasicPid(const Params& params)
    : params_(params),
      datas_{},
      last_status_(PidStatus::not_ready),
      initialized_(false),
      setpoint_ramp_(),
      error_calculator_(),
      deadband_(),
      integral_term_(),
      derivative_term_(),
      feedforward_()
{
    (void)init(params);
}

/**
 * @brief 初始化 PID 参数并清空动态数据。
 */
PidStatus BasicPid::init(const Params& params)
{
    params_ = params;
    const PidStatus status = configure_components();
    if (status != PidStatus::ok) {
        initialized_ = false;
        last_status_ = status;
        return status;
    }

    reset();
    initialized_ = true;
    last_status_ = PidStatus::ok;
    return last_status_;
}

/**
 * @brief 清空动态数据，但保留参数。
 */
void BasicPid::reset()
{
    datas_ = Datas{};
    setpoint_ramp_.reset();
    integral_term_.reset();
    derivative_term_.reset();
}

/**
 * @brief 使用指针接口计算 PID 输出，便于兼容组件式调用风格。
 */
PidStatus BasicPid::calc(const float* reference,
                         const float* feedback,
                         const float* feedforward,
                         float* output,
                         float dt_s)
{
    if (!initialized_) {
        last_status_ = PidStatus::not_ready;
        return last_status_;
    }
    if ((reference == nullptr) || (feedback == nullptr) || (output == nullptr) ||
        !pid_valid_float(*reference) || !pid_valid_float(*feedback)) {
        last_status_ = PidStatus::invalid_argument;
        return last_status_;
    }
    if ((feedforward != nullptr) && !pid_valid_float(*feedforward)) {
        last_status_ = PidStatus::invalid_argument;
        return last_status_;
    }

    PidStatus status = configure_components();
    if (status != PidStatus::ok) {
        last_status_ = status;
        return last_status_;
    }

    const float period_s = (dt_s > 0.0F) ? dt_s : params_.default_dt_s;
    if (!pid_valid_float(period_s) || (period_s <= 0.0F)) {
        last_status_ = PidStatus::invalid_argument;
        return last_status_;
    }
    if ((params_.max_interval_s > 0.0F) && (period_s > params_.max_interval_s)) {
        if (params_.auto_reset) {
            reset();
        }
        last_status_ = PidStatus::invalid_argument;
        return last_status_;
    }

    const bool had_history = setpoint_ramp_.has_history();
    const float previous_error = datas_.error;
    const float previous_feedback = datas_.feedback;
    const float previous_output = datas_.output;
    const bool previous_output_saturated = datas_.output_saturated;

    datas_.reference = *reference;
    datas_.setpoint = setpoint_ramp_.update(*reference, period_s);
    datas_.feedback = *feedback;
    datas_.last_error = previous_error;
    datas_.error = error_calculator_.compute(datas_.setpoint, datas_.feedback);
    datas_.dt_s = period_s;

    if (deadband_.active(datas_.error)) {
        datas_.proportional = 0.0F;
        datas_.integral = integral_term_.value();
        datas_.derivative = 0.0F;
        datas_.feedforward = feedforward_.compute(feedforward);
        datas_.output = 0.0F;
        datas_.output_saturated = false;
        *output = datas_.output;
        last_status_ = PidStatus::ok;
        return last_status_;
    }

    datas_.proportional = params_.kp * datas_.error;
    datas_.integral = integral_term_.update(datas_.error,
                                            previous_error,
                                            period_s,
                                            had_history,
                                            previous_output,
                                            previous_output_saturated);
    datas_.derivative = derivative_term_.update(datas_.error,
                                                previous_error,
                                                datas_.feedback,
                                                previous_feedback,
                                                period_s,
                                                had_history);
    datas_.feedforward = feedforward_.compute(feedforward);

    const float unlimited_output =
        datas_.proportional + datas_.integral + datas_.derivative + datas_.feedforward;
    datas_.output = params_.output_limit.apply(unlimited_output);
    datas_.output_saturated = (datas_.output != unlimited_output);
    *output = datas_.output;
    last_status_ = PidStatus::ok;
    return last_status_;
}

/**
 * @brief 使用值接口计算 PID 输出。
 */
float BasicPid::calc(float reference, float feedback, float feedforward, float dt_s)
{
    float output = datas_.output;
    (void)calc(&reference, &feedback, &feedforward, &output, dt_s);
    return output;
}

/**
 * @brief 获取可修改参数引用。
 */
BasicPid::Params& BasicPid::params()
{
    return params_;
}

/**
 * @brief 获取只读参数引用。
 */
const BasicPid::Params& BasicPid::params() const
{
    return params_;
}

/**
 * @brief 获取运行时监视数据。
 */
const BasicPid::Datas& BasicPid::datas() const
{
    return datas_;
}

/**
 * @brief 获取最近一次错误状态。
 */
PidStatus BasicPid::last_status() const
{
    return last_status_;
}

/**
 * @brief 将 Params 同步到各个小组件。
 */
PidStatus BasicPid::configure_components()
{
    PidStatus status = validate_base_params();
    if (status != PidStatus::ok) {
        return status;
    }

    status = error_calculator_.configure(params_.error);
    if (status != PidStatus::ok) {
        return status;
    }

    status = setpoint_ramp_.configure(params_.setpoint_ramp);
    if (status != PidStatus::ok) {
        return status;
    }

    status = deadband_.configure(params_.deadband);
    if (status != PidStatus::ok) {
        return status;
    }

    PidIntegralTerm::Config integral_config = params_.integral;
    integral_config.output_limit_enabled = params_.output_limit.enabled;
    status = integral_term_.configure(integral_config);
    if (status != PidStatus::ok) {
        return status;
    }

    status = derivative_term_.configure(params_.derivative);
    if (status != PidStatus::ok) {
        return status;
    }

    return feedforward_.configure(params_.feedforward);
}

/**
 * @brief 校验基础参数。
 */
PidStatus BasicPid::validate_base_params() const
{
    if (!pid_valid_float(params_.kp) ||
        !pid_valid_float(params_.default_dt_s) ||
        !pid_valid_float(params_.max_interval_s) ||
        (params_.default_dt_s <= 0.0F) ||
        (params_.max_interval_s < 0.0F) ||
        !params_.output_limit.valid()) {
        return PidStatus::invalid_argument;
    }
    return PidStatus::ok;
}

}  // namespace algorithm
