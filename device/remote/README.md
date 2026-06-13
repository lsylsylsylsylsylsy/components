# Remote 设备

当前包含 HT6A PWM 遥控接收。

## 参数含义

HT6A 依赖 PWM 输入捕获通道，通道对应遥控器输出的每一路 PWM。脉宽通常在 1000us 到 2000us 之间，中位约 1500us。

## 使用模式

推荐先用 `bsp::PwmInputCapture` 管理 TIM 输入捕获，再由遥控设备读取各通道脉宽并转换成归一化摇杆值。旧实现仍有直接 HAL 头文件依赖，后续可继续迁移到 `PwmInputCapture`。

## CubeMX 配置

对应 TIM Channel 配置为 Input Capture，计数频率建议 1MHz，打开 TIM 中断。
