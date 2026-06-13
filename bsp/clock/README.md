# Clock BSP

`Clock` 封装系统 tick 和阻塞延时，设备层用它替代 `HAL_GetTick()` 和 `HAL_Delay()`。

## 接口含义

- `millis()`：返回系统启动后的毫秒 tick。
- `delay_ms(delay_ms)`：阻塞延时指定毫秒数。

## 使用方法

```cpp
bsp::Clock clock;
clock.delay_ms(10);
auto now = clock.millis();
```

## CubeMX 配置

保持 SysTick 或 HAL tick 正常工作即可。CubeMX 默认生成的 `main.h` 和 HAL 初始化满足本模块要求。
