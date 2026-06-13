# Algorithm 层说明

Algorithm 层只放平台无关算法，不依赖 CubeMX、HAL 或 BSP 外设句柄。设备层可以调用这里的算法，但算法层不能反向包含设备层或 BSP 层头文件。

## 模块

- `pid`：PID 控制器，包含限幅、积分、微分、前馈、死区和目标斜坡。
- `fliter`：滤波器目录，保留原有拼写以兼容旧路径，包含 IIR、Ramp、TD 等。
- `mahony`：姿态解算算法。
- `crc`：软件 CRC，并附带可选 STM32 硬件 CRC 适配器。
- `graphics`：平台无关图形命令层，生成稳定的 `DrawList` / `Command`，并提供 Basic、U8g2、LVGL、ThorVG 渲染后端接口。

## 使用方法

直接包含对应头文件，并把 `algorithm` 或根目标 `components` 链接到工程。

算法输入输出使用普通 C++ 类型。采样周期、限幅、增益、屏幕尺寸和资源内存均由调用者提供。

## CubeMX 配置

Algorithm 层不需要 CubeMX 配置。

如果算法数据来自 IMU、编码器、ADC 或屏幕输入，应先在 BSP/Device 层完成采样和设备适配，再把数据传入 Algorithm 层。

`graphics` 只描述绘图命令，不直接配置 SPI/IIC/FSMC/LTDC/DMA/GPIO；这些外设应在 BSP 和 `device/screen` 中配置。
