#include "DamiaoJH17_101.hpp"

#include <cmath>
#include <cstring>

namespace device {

namespace {

float abs_float(float value)
{
    return (value >= 0.0F) ? value : -value;
}

float clamp_float(float value, float min_value, float max_value)
{
    if (value < min_value) {
        return min_value;
    }
    if (value > max_value) {
        return max_value;
    }
    return value;
}

std::uint16_t parse_u16_be(std::uint8_t high, std::uint8_t low)
{
    return static_cast<std::uint16_t>((static_cast<std::uint16_t>(high) << 8U) |
                                      static_cast<std::uint16_t>(low));
}

}  // namespace

DamiaoJH17_101::DamiaoJH17_101(bsp::CanBus* can, const Config& config)
    : DamiaoMotor(can),
      config_(config),
      feedback_{},
      position_command_rad_(0.0F),
      velocity_command_rad_s_(0.0F),
      kp_(0.0F),
      kd_(0.0F),
      torque_command_nm_(0.0F),
      current_limit_ratio_(0.0F)
{
    offline_timeout_ms_ = config_.offline_timeout_ms;
}

bsp::Status DamiaoJH17_101::init()
{
    if (validate_can() != bsp::Status::ok) {
        return last_error_.status;
    }
    if ((config_.can_id == 0U) || (config_.can_id > 0x7FFU) || (config_.master_id > 0x7FFU)) {
        safety_state_ = MotorSafetyState::fault;
        return set_error(bsp::Status::invalid_argument, "Damiao motor CAN id is invalid");
    }
    if (!std::isfinite(config_.zero_position_rad) ||
        (config_.profile.p_max <= 0.0F) || (config_.profile.v_max <= 0.0F) ||
        (config_.profile.t_max <= 0.0F) ||
        (config_.profile.max_continuous_torque_nm <= 0.0F) ||
        (config_.profile.max_peak_torque_nm < config_.profile.max_continuous_torque_nm) ||
        (config_.profile.rated_phase_current_a <= 0.0F) ||
        (config_.profile.peak_phase_current_a <= 0.0F) ||
        (config_.profile.rated_phase_current_a > config_.profile.peak_phase_current_a) ||
        (config_.profile.max_rotor_temperature_c >= config_.profile.critical_mos_temperature_c)) {
        safety_state_ = MotorSafetyState::fault;
        return set_error(bsp::Status::invalid_argument, "Damiao motor safety config is invalid");
    }
    if (configure_velocity_estimator(config_.use_position_derivative_velocity,
                                     config_.velocity_filter) != bsp::Status::ok) {
        return last_error_.status;
    }

    safety_state_ = MotorSafetyState::ready;
    if (config_.auto_enable) {
        return enable();
    }
    return set_error(bsp::Status::ok, "ok");
}

bsp::Status DamiaoJH17_101::transmit()
{
    if ((config_.require_feedback_before_output && !feedback_seen_) &&
        ((abs_float(torque_command_nm_) > 0.0F) || (abs_float(velocity_command_rad_s_) > 0.0F))) {
        disable();
        safety_state_ = MotorSafetyState::offline;
        return set_error(bsp::Status::not_ready, "Damiao motor refuses nonzero output before valid feedback");
    }
    if (update() != bsp::Status::ok) {
        return last_error_.status;
    }
    if (config_.auto_enable &&
        (!feedback_seen_ || (feedback_.error == DeviceError::disabled))) {
        return enable();
    }
    if (validate_command_safety() != bsp::Status::ok) {
        return last_error_.status;
    }

    bsp::CanFrame& tx = can_->gettxdata();
    tx.id = command_id();
    tx.dlc = 8U;
    tx.extended = false;
    tx.remote = false;
    for (std::uint8_t& byte : tx.data) {
        byte = 0U;
    }

    switch (config_.mode) {
    case ControlMode::mit: {
        const float direction_scale = config_.feedback_direction_reversed ? -1.0F : 1.0F;
        const float device_position_rad = normalize_angle_rad(config_.zero_position_rad +
                                                              direction_scale * position_command_rad_);
        const float device_velocity_rad_s = direction_scale * velocity_command_rad_s_;
        const float device_torque_nm = direction_scale * torque_command_nm_;
        const std::uint16_t p = static_cast<std::uint16_t>(
            float_to_uint(device_position_rad, -config_.profile.p_max, config_.profile.p_max, 16U));
        const std::uint16_t v = static_cast<std::uint16_t>(
            float_to_uint(device_velocity_rad_s, -config_.profile.v_max, config_.profile.v_max, 12U));
        const std::uint16_t kp = static_cast<std::uint16_t>(float_to_uint(kp_, 0.0F, 500.0F, 12U));
        const std::uint16_t kd = static_cast<std::uint16_t>(float_to_uint(kd_, 0.0F, 5.0F, 12U));
        const std::uint16_t t = static_cast<std::uint16_t>(
            float_to_uint(device_torque_nm, -config_.profile.t_max, config_.profile.t_max, 12U));

        tx.data[0] = static_cast<std::uint8_t>((p >> 8U) & 0xFFU);
        tx.data[1] = static_cast<std::uint8_t>(p & 0xFFU);
        tx.data[2] = static_cast<std::uint8_t>((v >> 4U) & 0xFFU);
        tx.data[3] = static_cast<std::uint8_t>(((v & 0x0FU) << 4U) | ((kp >> 8U) & 0x0FU));
        tx.data[4] = static_cast<std::uint8_t>(kp & 0xFFU);
        tx.data[5] = static_cast<std::uint8_t>((kd >> 4U) & 0xFFU);
        tx.data[6] = static_cast<std::uint8_t>(((kd & 0x0FU) << 4U) | ((t >> 8U) & 0x0FU));
        tx.data[7] = static_cast<std::uint8_t>(t & 0xFFU);
        break;
    }
    case ControlMode::position_velocity: {
        const float direction_scale = config_.feedback_direction_reversed ? -1.0F : 1.0F;
        put_float_le(normalize_angle_rad(config_.zero_position_rad + direction_scale * position_command_rad_),
                     &tx.data[0]);
        put_float_le(direction_scale * velocity_command_rad_s_, &tx.data[4]);
        break;
    }
    case ControlMode::velocity: {
        const float direction_scale = config_.feedback_direction_reversed ? -1.0F : 1.0F;
        put_float_le(direction_scale * velocity_command_rad_s_, &tx.data[0]);
        break;
    }
    case ControlMode::position_torque: {
        const float direction_scale = config_.feedback_direction_reversed ? -1.0F : 1.0F;
        put_float_le(normalize_angle_rad(config_.zero_position_rad + direction_scale * position_command_rad_),
                     &tx.data[0]);
        const float limited_velocity = clamp_float(abs_float(direction_scale * velocity_command_rad_s_),
                                                   0.0F,
                                                   100.0F);
        const std::uint16_t v = static_cast<std::uint16_t>(limited_velocity * 100.0F);
        const std::uint16_t i = static_cast<std::uint16_t>(clamp_float(current_limit_ratio_, 0.0F, 1.0F) * 10000.0F);
        tx.data[4] = static_cast<std::uint8_t>(v & 0xFFU);
        tx.data[5] = static_cast<std::uint8_t>((v >> 8U) & 0xFFU);
        tx.data[6] = static_cast<std::uint8_t>(i & 0xFFU);
        tx.data[7] = static_cast<std::uint8_t>((i >> 8U) & 0xFFU);
        break;
    }
    }

    return can_->transmit();
}

bool DamiaoJH17_101::matches_feedback_frame(const bsp::CanFrame& frame) const
{
    if ((frame.id != config_.master_id) || frame.extended || frame.remote || (frame.dlc != 8U)) {
        return false;
    }

    const std::uint8_t feedback_id = static_cast<std::uint8_t>(frame.data[0] & 0x0FU);
    return feedback_id == static_cast<std::uint8_t>(config_.can_id & 0x0FU);
}

bsp::Status DamiaoJH17_101::receive(const bsp::CanFrame& frame)
{
    if ((frame.id != config_.master_id) || frame.extended || frame.remote) {
        return set_error(bsp::Status::no_message, "CAN frame does not belong to this Damiao motor");
    }
    if (frame.dlc != 8U) {
        safety_state_ = MotorSafetyState::fault;
        disable();
        return set_error(bsp::Status::invalid_argument, "Damiao motor feedback DLC must be 8");
    }

    feedback_.id = static_cast<std::uint8_t>(frame.data[0] & 0x0FU);
    feedback_.error = static_cast<DeviceError>((frame.data[0] >> 4U) & 0x0FU);
    if (feedback_.id != static_cast<std::uint8_t>(config_.can_id & 0x0FU)) {
        return set_error(bsp::Status::no_message, "Damiao motor feedback id mismatch");
    }

    const std::uint16_t p = parse_u16_be(frame.data[1], frame.data[2]);
    const std::uint16_t v = static_cast<std::uint16_t>((static_cast<std::uint16_t>(frame.data[3]) << 4U) |
                                                       (static_cast<std::uint16_t>(frame.data[4]) >> 4U));
    const std::uint16_t t = static_cast<std::uint16_t>(((static_cast<std::uint16_t>(frame.data[4]) & 0x0FU) << 8U) |
                                                       static_cast<std::uint16_t>(frame.data[5]));
    const float direction_scale = config_.feedback_direction_reversed ? -1.0F : 1.0F;
    feedback_.position_rad = normalize_angle_rad(direction_scale *
                                                 (uint_to_float(p, -config_.profile.p_max, config_.profile.p_max, 16U) -
                                                  config_.zero_position_rad));
    const float hardware_velocity_rad_s = direction_scale *
                                          uint_to_float(v, -config_.profile.v_max, config_.profile.v_max, 12U);
    feedback_.velocity_rad_s = select_velocity_feedback(feedback_.position_rad,
                                                        hardware_velocity_rad_s,
                                                        HAL_GetTick());
    feedback_.torque_nm = direction_scale *
                           uint_to_float(t, -config_.profile.t_max, config_.profile.t_max, 12U);
    feedback_.mos_temperature_c = static_cast<float>(frame.data[6]);
    feedback_.rotor_temperature_c = static_cast<float>(frame.data[7]);

    if ((feedback_.error != DeviceError::disabled) && (feedback_.error != DeviceError::enabled)) {
        safety_state_ = MotorSafetyState::fault;
        disable();
        return set_error(bsp::Status::hal_error, "Damiao motor feedback reports device fault");
    }
    if (feedback_.rotor_temperature_c >= config_.profile.max_rotor_temperature_c) {
        safety_state_ = MotorSafetyState::fault;
        disable();
        return set_error(bsp::Status::hal_error, "Damiao motor rotor temperature exceeds safe limit");
    }
    if ((feedback_.mos_temperature_c >= config_.profile.max_mos_temperature_c) ||
        (feedback_.mos_temperature_c >= config_.profile.critical_mos_temperature_c)) {
        safety_state_ = MotorSafetyState::fault;
        disable();
        return set_error(bsp::Status::hal_error, "Damiao motor MOS temperature exceeds safe limit");
    }
    if (abs_float(feedback_.torque_nm) > config_.profile.max_continuous_torque_nm) {
        safety_state_ = MotorSafetyState::fault;
        disable();
        return set_error(bsp::Status::hal_error, "Damiao motor feedback torque exceeds continuous limit");
    }

    feedback_seen_ = true;
    last_rx_tick_ms_ = HAL_GetTick();
    safety_state_ = (feedback_.error == DeviceError::enabled) ? MotorSafetyState::online : MotorSafetyState::ready;
    return set_error(bsp::Status::ok, "ok");
}

bsp::Status DamiaoJH17_101::update()
{
    if (!feedback_seen_) {
        return set_error(bsp::Status::ok, "ok");
    }
    if ((HAL_GetTick() - last_rx_tick_ms_) > offline_timeout_ms_) {
        safety_state_ = MotorSafetyState::offline;
        disable();
        return set_error(bsp::Status::timeout, "Damiao motor feedback timeout");
    }
    return set_error(bsp::Status::ok, "ok");
}

bsp::Status DamiaoJH17_101::stop()
{
    torque_command_nm_ = 0.0F;
    velocity_command_rad_s_ = 0.0F;
    current_limit_ratio_ = 0.0F;
    return transmit();
}

bsp::Status DamiaoJH17_101::disable()
{
    safety_state_ = MotorSafetyState::disabled;
    return send_special_frame(0xFDU);
}

bool DamiaoJH17_101::is_online() const
{
    return safety_state_ == MotorSafetyState::online;
}

bool DamiaoJH17_101::has_fault() const
{
    return safety_state_ == MotorSafetyState::fault;
}

DamiaoMotorModel DamiaoJH17_101::model() const
{
    return config_.profile.model;
}

const DamiaoJH17_101::Profile& DamiaoJH17_101::profile() const
{
    return config_.profile;
}

bsp::Status DamiaoJH17_101::enable()
{
    return send_special_frame(0xFCU);
}

bsp::Status DamiaoJH17_101::set_mit_command(float position_rad, float velocity_rad_s, float kp, float kd, float torque_nm)
{
    config_.mode = ControlMode::mit;
    position_command_rad_ = normalize_angle_rad(position_rad);
    velocity_command_rad_s_ = velocity_rad_s;
    kp_ = kp;
    kd_ = kd;
    torque_command_nm_ = torque_nm;
    return validate_command_safety();
}

bsp::Status DamiaoJH17_101::set_velocity_command(float velocity_rad_s)
{
    config_.mode = ControlMode::velocity;
    velocity_command_rad_s_ = velocity_rad_s;
    torque_command_nm_ = 0.0F;
    return validate_command_safety();
}

bsp::Status DamiaoJH17_101::set_position_velocity_command(float position_rad, float velocity_rad_s)
{
    config_.mode = ControlMode::position_velocity;
    position_command_rad_ = normalize_angle_rad(position_rad);
    velocity_command_rad_s_ = velocity_rad_s;
    torque_command_nm_ = 0.0F;
    return validate_command_safety();
}

bsp::Status DamiaoJH17_101::set_position_torque_command(float position_rad, float velocity_rad_s, float current_limit_ratio)
{
    config_.mode = ControlMode::position_torque;
    position_command_rad_ = normalize_angle_rad(position_rad);
    velocity_command_rad_s_ = velocity_rad_s;
    current_limit_ratio_ = current_limit_ratio;
    torque_command_nm_ = 0.0F;
    return validate_command_safety();
}

const DamiaoJH17_101::Feedback& DamiaoJH17_101::feedback() const
{
    return feedback_;
}

bsp::Status DamiaoJH17_101::send_special_frame(std::uint8_t tail)
{
    if (validate_can() != bsp::Status::ok) {
        return last_error_.status;
    }

    bsp::CanFrame& tx = can_->gettxdata();
    tx.id = config_.can_id;
    tx.dlc = 8U;
    tx.extended = false;
    tx.remote = false;
    for (std::uint8_t i = 0U; i < 7U; ++i) {
        tx.data[i] = 0xFFU;
    }
    tx.data[7] = tail;
    return can_->transmit();
}

std::uint32_t DamiaoJH17_101::command_id() const
{
    switch (config_.mode) {
    case ControlMode::position_velocity:
        return 0x100U + config_.can_id;
    case ControlMode::velocity:
        return 0x200U + config_.can_id;
    case ControlMode::position_torque:
        return 0x300U + config_.can_id;
    case ControlMode::mit:
    default:
        return config_.can_id;
    }
}

void DamiaoJH17_101::put_float_le(float value, std::uint8_t* data)
{
    static_assert(sizeof(float) == 4U, "float must be 32-bit");
    std::uint8_t raw[4] = {};
    std::memcpy(raw, &value, sizeof(raw));
    data[0] = raw[0];
    data[1] = raw[1];
    data[2] = raw[2];
    data[3] = raw[3];
}

std::uint32_t DamiaoJH17_101::float_to_uint(float value, float min, float max, std::uint8_t bits)
{
    const float span = max - min;
    const float limited = clamp_float(value, min, max);
    const std::uint32_t max_int = (1UL << bits) - 1UL;
    return static_cast<std::uint32_t>((limited - min) * static_cast<float>(max_int) / span);
}

float DamiaoJH17_101::uint_to_float(std::uint32_t value, float min, float max, std::uint8_t bits)
{
    const float span = max - min;
    const std::uint32_t max_int = (1UL << bits) - 1UL;
    return (static_cast<float>(value) * span / static_cast<float>(max_int)) + min;
}

bsp::Status DamiaoJH17_101::validate_command_safety()
{
    if (abs_float(position_command_rad_) > config_.profile.p_max) {
        disable();
        safety_state_ = MotorSafetyState::fault;
        return set_error(bsp::Status::invalid_argument, "Damiao motor position command exceeds P_MAX");
    }
    if (abs_float(velocity_command_rad_s_) > config_.profile.v_max) {
        disable();
        safety_state_ = MotorSafetyState::fault;
        return set_error(bsp::Status::invalid_argument, "Damiao motor velocity command exceeds V_MAX");
    }
    if (abs_float(torque_command_nm_) > config_.profile.max_continuous_torque_nm) {
        disable();
        safety_state_ = MotorSafetyState::fault;
        return set_error(bsp::Status::invalid_argument, "Damiao motor torque command exceeds continuous safe limit");
    }
    const float software_current_ratio_limit =
        config_.profile.rated_phase_current_a / config_.profile.peak_phase_current_a;
    if ((current_limit_ratio_ < 0.0F) || (current_limit_ratio_ > software_current_ratio_limit)) {
        disable();
        safety_state_ = MotorSafetyState::fault;
        return set_error(bsp::Status::invalid_argument, "Damiao motor current limit ratio exceeds software current limit");
    }
    return set_error(bsp::Status::ok, "ok");
}

}  // namespace device
