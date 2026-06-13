# Watchdog BSP

`watchdog.hpp` 根据 CubeMX 头文件提供独立看门狗 `IndependentWatchdog` 和窗口看门狗 `WindowWatchdog`。

## 使用模式

- IWDG：系统启动后 `start()`，主循环或关键任务周期内 `feed()`。
- WWDG：必须在窗口时间内 `feed()`，适合检测任务过早或过晚运行。

## CubeMX 配置

启用 IWDG 会生成 `iwdg.h`，启用 WWDG 会生成 `wwdg.h`。在 CubeMX 中配置分频、重装载值和窗口值，确保喂狗周期覆盖最坏任务执行时间。
