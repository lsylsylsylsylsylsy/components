#include "M2006.hpp"

#include <cmath>

namespace device {

namespace {

constexpr float kTwoPi = 6.28318530717958647692F;
constexpr float kRpmToRadPerSecond = 0.10471975511965977F;

std::int16_t parse_i16_be(std::uint8_t high, std::uint8_t low)
{
    return static_cast<std::int16_t>((static_cast<std::uint16_t>(high) << 8U) |
                                     static_cast<std::uint16_t>(low));
}

std::uint16_t parse_u16_be(std::uint8_t high, std::uint8_t low)
{
    return static_cast<std::uint16_t>((static_cast<std::uint16_t>(high) << 8U) |
                                      static_cast<std::uint16_t>(low));
}

}  // namespace

std::int16_t Motor2006::group_0x200_[4] = {0, 0, 0, 0};
std::int16_t Motor2006::group_0x1ff_[4] = {0, 0, 0, 0};

Motor2006::Motor2006(bsp::CanBus* can, const Config& config)
    : DjiMotor(can),
      config_(config),
      feedback_{},
      target_torque_nm_(0.0F),
      target_command_raw_(0),
      rotor_position_initialized_(false),
      previous_angle_raw_(0U),
      accumulated_rotor_angle_rad_(0.0F)
{
    offline_timeout_ms_ = config_.offline_timeout_ms;
}

bsp::Status Motor2006::init()
{
    if (validate_can() != bsp::Status::ok) {
        return last_error_.status;
    }
    if ((config_.esc_id < 1U) || (config_.esc_id > 8U) ||
        (config_.profile.gear_ratio <= 0.0F) ||
        (config_.profile.command_raw_limit <= 0)) {
        safety_state_ = MotorSafetyState::fault;
        return set_error(bsp::Status::invalid_argument, "DJI motor config is invalid");
    }
    if (configure_velocity_estimator(config_.use_position_derivative_velocity,
                                     config_.velocity_filter) != bsp::Status::ok) {
        return last_error_.status;
    }
    target_torque_nm_ = 0.0F;
    target_command_raw_ = 0;
    rotor_position_initialized_ = false;
    previous_angle_raw_ = 0U;
    accumulated_rotor_angle_rad_ = 0.0F;
    safety_state_ = MotorSafetyState::ready;
    return stop();
}

bsp::Status Motor2006::transmit()
{
    if ((config_.require_feedback_before_output && !feedback_seen_) && (target_command_raw_ != 0)) {
        stop();
        safety_state_ = MotorSafetyState::offline;
        return set_error(bsp::Status::not_ready, "DJI motor refuses nonzero output before valid feedback");
    }
    if (update() != bsp::Status::ok) {
        return last_error_.status;
    }
    return send_command_raw(target_command_raw_);
}

bsp::Status Motor2006::receive(const bsp::CanFrame& frame)
{
    const std::uint32_t expected_id = config_.profile.feedback_base_id + static_cast<std::uint32_t>(config_.esc_id);
    if ((frame.id != expected_id) || frame.extended || frame.remote) {
        return set_error(bsp::Status::no_message, "CAN frame does not belong to this DJI motor");
    }
    if (frame.dlc != 8U) {
        safety_state_ = MotorSafetyState::fault;
        stop();
        return set_error(bsp::Status::invalid_argument, "DJI motor feedback DLC must be 8");
    }

    feedback_.angle_raw = parse_u16_be(frame.data[0], frame.data[1]);
    feedback_.speed_raw = parse_i16_be(frame.data[2], frame.data[3]);
    feedback_.output_raw = parse_i16_be(frame.data[4], frame.data[5]);
    feedback_.temperature_c = static_cast<float>(frame.data[6]);

    const float rotor_angle_rad = static_cast<float>(feedback_.angle_raw) * kTwoPi / 8192.0F;
    if (!rotor_position_initialized_) {
        accumulated_rotor_angle_rad_ = rotor_angle_rad;
        previous_angle_raw_ = feedback_.angle_raw;
        rotor_position_initialized_ = true;
    } else {
        std::int32_t delta_raw = static_cast<std::int32_t>(feedback_.angle_raw) -
                                 static_cast<std::int32_t>(previous_angle_raw_);
        if (delta_raw > 4096) {
            delta_raw -= 8192;
        } else if (delta_raw < -4096) {
            delta_raw += 8192;
        }
        accumulated_rotor_angle_rad_ += static_cast<float>(delta_raw) * kTwoPi / 8192.0F;
        previous_angle_raw_ = feedback_.angle_raw;
    }

    const float direction_scale = config_.feedback_direction_reversed ? -1.0F : 1.0F;
    const float output_angle_rad = accumulated_rotor_angle_rad_ / config_.profile.gear_ratio;
    feedback_.angle_rad = normalize_angle_rad(direction_scale * (output_angle_rad - config_.zero_position_rad));
    const float hardware_velocity_rad_s =
        direction_scale * static_cast<float>(feedback_.speed_raw) * kRpmToRadPerSecond / config_.profile.gear_ratio;
    feedback_.velocity_rad_s = select_velocity_feedback(feedback_.angle_rad,
                                                        hardware_velocity_rad_s,
                                                        HAL_GetTick());
    feedback_.current_a = direction_scale * static_cast<float>(feedback_.output_raw) *
                          config_.profile.max_current_a /
                          static_cast<float>(config_.profile.command_raw_limit);
    feedback_.torque_nm = feedback_.current_a * config_.profile.torque_constant_nm_per_a;

    if (feedback_.temperature_c >= config_.profile.max_temperature_c) {
        safety_state_ = MotorSafetyState::fault;
        stop();
        return set_error(bsp::Status::hal_error, "DJI motor temperature exceeds safety limit");
    }

    feedback_seen_ = true;
    last_rx_tick_ms_ = HAL_GetTick();
    safety_state_ = MotorSafetyState::online;
    return set_error(bsp::Status::ok, "ok");
}

bsp::Status Motor2006::update()
{
    if (!feedback_seen_) {
        return set_error(bsp::Status::ok, "ok");
    }
    if ((HAL_GetTick() - last_rx_tick_ms_) > offline_timeout_ms_) {
        safety_state_ = MotorSafetyState::offline;
        stop();
        return set_error(bsp::Status::timeout, "DJI motor feedback timeout");
    }
    return set_error(bsp::Status::ok, "ok");
}

bsp::Status Motor2006::stop()
{
    target_torque_nm_ = 0.0F;
    target_command_raw_ = 0;
    return send_command_raw(0);
}

bsp::Status Motor2006::disable()
{
    safety_state_ = MotorSafetyState::disabled;
    return stop();
}

bool Motor2006::is_online() const
{
    return safety_state_ == MotorSafetyState::online;
}

bool Motor2006::has_fault() const
{
    return safety_state_ == MotorSafetyState::fault;
}

bsp::Status Motor2006::set_torque_nm(float torque_nm)
{
    if (abs_float(torque_nm) > config_.profile.max_continuous_torque_nm) {
        safety_state_ = MotorSafetyState::fault;
        stop();
        return set_error(bsp::Status::invalid_argument, "DJI torque command exceeds safety limit");
    }
    target_torque_nm_ = torque_nm;
    target_command_raw_ = torque_to_raw(torque_nm);
    return set_error(bsp::Status::ok, "ok");
}

bsp::Status Motor2006::set_command_raw(std::int16_t command_raw)
{
    target_command_raw_ = static_cast<std::int16_t>(clamp_float(static_cast<float>(command_raw),
                                                               -static_cast<float>(config_.profile.command_raw_limit),
                                                               static_cast<float>(config_.profile.command_raw_limit)));
    const float current_a = static_cast<float>(target_command_raw_) *
                            config_.profile.max_current_a /
                            static_cast<float>(config_.profile.command_raw_limit);
    target_torque_nm_ = current_a * config_.profile.torque_constant_nm_per_a;
    return set_error(bsp::Status::ok, "ok");
}

float Motor2006::target_torque_nm() const
{
    return target_torque_nm_;
}

std::int16_t Motor2006::target_command_raw() const
{
    return target_command_raw_;
}

const Motor2006::Feedback& Motor2006::feedback() const
{
    return feedback_;
}

bsp::Status Motor2006::send_command_raw(std::int16_t command_raw)
{
    if (validate_can() != bsp::Status::ok) {
        return last_error_.status;
    }
    const std::int16_t limit = config_.profile.command_raw_limit;
    if (command_raw > limit) {
        command_raw = limit;
    } else if (command_raw < -limit) {
        command_raw = static_cast<std::int16_t>(-limit);
    }

    std::int16_t* group = (config_.esc_id <= 4U) ? group_0x200_ : group_0x1ff_;
    const std::uint32_t command_id = (config_.esc_id <= 4U) ? 0x200U : 0x1FFU;
    const std::uint8_t slot = static_cast<std::uint8_t>((config_.esc_id - 1U) % 4U);
    group[slot] = command_raw;

    bsp::CanFrame& tx = can_->gettxdata();
    tx.id = command_id;
    tx.dlc = 8U;
    tx.extended = false;
    tx.remote = false;
    for (std::uint8_t i = 0U; i < 4U; ++i) {
        const std::uint16_t raw = static_cast<std::uint16_t>(group[i]);
        tx.data[i * 2U] = static_cast<std::uint8_t>((raw >> 8U) & 0xFFU);
        tx.data[i * 2U + 1U] = static_cast<std::uint8_t>(raw & 0xFFU);
    }
    return can_->transmit();
}

std::int16_t Motor2006::torque_to_raw(float torque_nm) const
{
    const float direction_scale = config_.feedback_direction_reversed ? -1.0F : 1.0F;
    const float current_a = direction_scale * torque_nm / config_.profile.torque_constant_nm_per_a;
    const float raw = current_a * static_cast<float>(config_.profile.command_raw_limit) /
                      config_.profile.max_current_a;
    return static_cast<std::int16_t>(clamp_float(raw,
                                                -static_cast<float>(config_.profile.command_raw_limit),
                                                static_cast<float>(config_.profile.command_raw_limit)));
}

float Motor2006::abs_float(float value)
{
    return (value >= 0.0F) ? value : -value;
}

float Motor2006::clamp_float(float value, float min_value, float max_value)
{
    if (value < min_value) {
        return min_value;
    }
    if (value > max_value) {
        return max_value;
    }
    return value;
}

}  // namespace device
