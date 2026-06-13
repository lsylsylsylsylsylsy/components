# BSP 层说明

BSP 层是组件库中唯一允许直接依赖 STM32 HAL/CubeMX 头文件的层。所有外设类放在 `bsp::stm32` 命名空间，并提供 `bsp::类名` 兼容别名。未来迁移到 ESP、ROS 或其他平台时，保持类名和公共接口不变，替换平台命名空间下的实现即可。

## 已有模块

- `common`：统一状态码、错误快照和聚合头文件。
- `clock`：`Clock`，提供 `millis()` 和 `delay_ms()`。
- `gpio`：`GpioPin`，提供读写、翻转和 EXTI 回调分发。
- `flash`：`FlashMemory`、`EepromEmulator`，用于参数和标定值保存。
- `can`：`CanBus`，自动适配 Classic CAN 或 FDCAN。
- `spi`：`SpiBus`，支持内部缓冲区收发和临时缓冲区直发。
- `i2c`：`I2cBus`，支持主机收发、寄存器读写和设备探测。
- `i2s`：`I2sBus`，用于基础音频数据收发。
- `sai`：`SaiBus`，用于音频 codec、数字麦克风、TDM、多声道音频。
- `uart`：`UartPort`，支持串口收发和接收中断分发。
- `usb`：`UsbCdcPort`，用于 CDC 虚拟串口。
- `tim`：`PwmInputCapture`、`PwmOutput`、`Encoder`、`TimerInterrupt`。
- `adc`：`AdcDma`，用于 TIM 触发 ADC + DMA。
- `dac`：`DacOutput`，用于 DAC 单点输出和 DMA 波形输出。
- `rtc`：`RtcClock`，用于日期时间读写。
- `watchdog`：`IndependentWatchdog`、`WindowWatchdog`。
- `fsmc`：`MemoryMappedBus`，用于 FSMC/FMC 外部设备。
- `sdio`：`SdBlockDevice`，用于 SDIO/SDMMC 块读写。
- `dcmi`：`DcmiCamera`，用于摄像头 DMA 采集。
- `ltdc`：`LtdcDisplay`，用于 RGB 屏 framebuffer、图层和行事件。
- `hdmi_cec`：`HdmiCecBus`，用于 HDMI CEC 控制消息。

## 编译规则

CMake 会搜索 CubeMX 生成的头文件，找到对应头文件才编译对应源码。例如找到 `tim.h` 才编译 TIM 输入捕获、PWM 输出、编码器和定时器中断；找到 `can.h` 或 `fdcan.h` 才编译 CAN 总线；找到 `ltdc.h` 才编译 LTDC；找到 `cec.h` 或 `hdmi_cec.h` 才编译 HDMI CEC；找到 `sai.h` 才编译 SAI。

头文件内部也使用 `__has_include()` 做防护。未启用某个 CubeMX 外设时，对应 `BSP_HAS_xxx` 宏为 `0`，不会暴露该外设类。

## 中断分发规则

支持中断或 DMA 回调的 BSP 类会保留静态对象指针列表。HAL 回调进入后按原生句柄查找对象，再调用对象的 `handle_*` 分发给用户回调。用户不应在多个 BSP 对象中绑定同一个 HAL 句柄。

## CubeMX 使用建议

- 先在 CubeMX 中启用目标外设，并确认生成了对应 `.h` 文件。
- BSP 构造函数只绑定 HAL 句柄，不重新初始化外设时钟和 GPIO。
- GPIO、DMA、NVIC、中断优先级、缓存一致性等仍由 CubeMX 和工程启动代码负责。
- 设备层和算法层不要直接包含 HAL 头文件，应通过 BSP 类访问底层外设。
