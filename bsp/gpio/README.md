# GPIO BSP

`GpioPin` 封装 STM32 GPIO 读写和 EXTI 外部中断回调，是设备层访问基础 IO 的统一入口。

## 参数含义

- `port`：CubeMX 生成的 GPIO 端口，例如 `GPIOA`。
- `pin`：CubeMX 生成的引脚宏，例如 `GPIO_PIN_5`。

## 使用方法

```cpp
bsp::GpioPin led(GPIOC, GPIO_PIN_13);
led.write(true);
led.toggle();
bool level = led.read();
```

设备层应保存 `bsp::GpioPin*`，不要保存 `GPIO_TypeDef*` 和 pin 宏。

外部中断模式：

```cpp
button.attach_interrupt([](bsp::GpioPin& pin, void* context) {
    (void)pin;
    (void)context;
});
```

CubeMX 生成的 `HAL_GPIO_EXTI_Callback` 会进入 BSP，并按 pin 分发到已注册的 `GpioPin`。

## CubeMX 配置

在 GPIO 页面把对应引脚配置为 Input、Output、Alternate Function 或 External Interrupt。普通输出引脚需要配置输出速度、上下拉和初始电平。EXTI 引脚需要打开 NVIC 中对应的 EXTI 中断。只要工程能包含 `gpio.h` 或 `main.h`，本模块即可编译。
