# Servo 设备

`Servo` 用于标准 PWM 舵机控制。底层 PWM 由 `bsp::PwmOutput` 提供，设备层只负责角度与脉宽映射。

## 参数含义

- `pwm`：已初始化的 `bsp::PwmOutput`。
- `min_pulse_us`、`neutral_pulse_us`、`max_pulse_us`：最小、中位、最大脉宽。
- `min_angle_rad`、`neutral_angle_rad`、`max_angle_rad`：脉宽对应角度。
- `clamp_angle`：角度越界时是否自动限幅。
- `auto_start`：初始化后是否启动 PWM 输出。
- `start_at_neutral`：初始化时是否先输出中位脉宽。

## 使用模式

先配置 TIM PWM 并创建 `PwmOutput`，再创建 `Servo`。调用 `set_angle_rad()` 输出目标角度，或调用 `set_pulse_us()` 直接输出脉宽。

## CubeMX 配置

TIM Channel 配置为 PWM Generation。常见舵机周期为 20ms，建议把 TIM 计数频率配置为 1MHz，`PwmOutput::period_us` 设为 20000。
