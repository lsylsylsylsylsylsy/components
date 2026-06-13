# IMU 设备

当前包含 BMI088 和 MPU6050。

## MPU6050

MPU6050 通过 `bsp::I2cBus` 访问寄存器。配置中应提供 I2C 总线对象、设备地址、量程和滤波参数。CubeMX 需要启用 I2C，配置开漏上拉和目标速率。

## BMI088

BMI088 当前仍保留部分历史 STM32 HAL 依赖，包括片选 GPIO 和延时。迁移到新平台时，应把 CS 引脚改成 `bsp::GpioPin`，把延时改成 `bsp::Clock`。

## 使用建议

IMU 初始化一般使用阻塞通信，周期读取可使用阻塞或 DMA。姿态解算建议把 IMU 原始数据送入 `algorithm/mahony`。
