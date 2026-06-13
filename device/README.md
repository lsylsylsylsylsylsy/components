# Device 层说明

Device 层负责具体设备协议和数据转换，不应直接依赖 STM32 HAL。新增设备应通过 BSP 类组合外设能力，例如 `bsp::CanBus`、`bsp::I2cBus`、`bsp::GpioPin`、`bsp::PwmOutput`。

## 已有设备

- `motor`：CAN 电机。
- `imu`：BMI088、MPU6050。
- `screen`：LCD1602。
- `sensor`：TSL1401 线性 CCD。
- `remote`：HT6A PWM 遥控接收。
- `servo`：标准 PWM 舵机。

## 迁移注意

LCD1602、TSL1401、Servo 已改为使用 BSP 抽象。BMI088、HT6A 等历史设备仍存在少量 HAL 直接调用，后续迁移 ESP/ROS 时应优先把片选 GPIO、延时、TIM 捕获等能力收敛到 BSP。
