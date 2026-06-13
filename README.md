# STM32 通用组件库

本库把代码分为三层：`bsp` 负责平台相关外设封装，`device` 负责传感器、电机、屏幕等设备逻辑，`algorithm` 负责平台无关算法。上层工程只需要引用根目录 `CMakeLists.txt` 生成的 `components` 目标。

## CMake 使用

```cmake
set(COMPONENTS_PLATFORM stm32 CACHE STRING "")
add_subdirectory(path/to/components)
target_link_libraries(${PROJECT_NAME} PRIVATE components)
```

当前已实现的平台是 `stm32`。以后迁移到 ESP 或 ROS 时，保持类名不变，在对应平台命名空间下实现同名 BSP 类，例如 `bsp::esp::GpioPin`、`bsp::ros::CanBus`，设备层继续使用 `bsp::GpioPin`、`bsp::CanBus` 这样的平台别名。

## 目录规则

- `bsp/<外设>/inc`、`bsp/<外设>/src`：平台外设封装，例如 CAN/FDCAN、GPIO/EXTI、TIM、I2C、ADC DMA、DAC、RTC、Watchdog、FSMC、SDIO、DCMI。
- `device/<类型>/inc`、`device/<类型>/src`：设备驱动，例如 motor、imu、screen、sensor、servo。
- `docx`：存放数据手册、原理图或模块说明。没有资料的目录可以为空。
- 每个 README 都说明参数意义、模式选择和 CubeMX 配置要求。

## CubeMX 总体要求

- 需要什么外设就生成对应头文件，例如 `can.h`、`fdcan.h`、`tim.h`、`i2c.h`。
- CMake 会按头文件自动决定是否编译对应 BSP/设备源文件；没有生成头文件的模块不会参与编译。
- CAN 会自动识别 `can.h` 或 `fdcan.h`。若两者都存在，当前优先使用 FDCAN。
- USB CDC 使用 CubeMX 的 CDC 虚拟串口工程配置。

## 迁移原则

设备层不要直接调用 `HAL_GPIO_*`、`HAL_Delay`、`HAL_TIM_PWM_*` 等平台 API。GPIO/EXTI、Clock、PWM、I2C、CAN、Flash、RTC 等基础能力应先进入 BSP 类，再由设备层组合使用。旧设备中仍有少量历史 HAL 依赖，后续迁移时应优先把这些调用收敛到 BSP。
