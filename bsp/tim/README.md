# TIM BSP

TIM BSP 提供三类常用能力：PWM 输入捕获、PWM 输出、编码器计数。
另外提供 `TimerInterrupt` 用于 TIM Update 中断分发。

## PWM 输入捕获

`PwmInputCapture` 用于测量遥控器 PWM 或其他高电平脉宽信号。

- `channels[i].timer`：输入捕获 TIM 句柄。
- `channels[i].channel`：`TIM_CHANNEL_x`。
- `timer_tick_hz`：计数频率，建议 1MHz，此时 1 tick = 1us。
- `timeout_ms`：超过该时间未更新则通道无效。
- `auto_start`：`init()` 后是否自动启动 `HAL_TIM_IC_Start_IT`。

CubeMX：TIM Channel 配置为 Input Capture，开启对应 TIM 中断。

## PWM 输出

`PwmOutput` 用于舵机、蜂鸣器、PWM 电机等。

- `timer`：PWM TIM 句柄。
- `channel`：PWM 输出通道。
- `timer_tick_hz`：计数频率。
- `period_us`：PWM 周期。
- `initial_pulse_us`：初始脉宽。

CubeMX：TIM Channel 配置为 PWM Generation，设置 Prescaler 让计数频率符合 `timer_tick_hz`，Period 可由 CubeMX 配好，也可由 `init()` 根据 `period_us` 写入 ARR。

## 编码器

`Encoder` 用于 TIM Encoder Mode。

- `timer`：编码器 TIM 句柄。
- `counts_per_revolution`：每圈计数，用于换算弧度。
- `auto_start`：`init()` 后是否自动启动。

CubeMX：TIM Combined Channels 选择 Encoder Mode，配置 CH1/CH2 输入滤波、极性和计数周期。

## 定时器中断

`TimerInterrupt` 用于周期任务：

- `callback`：`HAL_TIM_PeriodElapsedCallback` 触发后的用户回调。
- `auto_start`：初始化后是否自动调用 `HAL_TIM_Base_Start_IT`。

CubeMX：TIM 配置 Prescaler 和 Period，打开 Update interrupt，并在 NVIC 中启用对应 TIM 中断。
