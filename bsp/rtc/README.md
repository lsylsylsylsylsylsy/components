# RTC BSP

`RtcClock` 封装 STM32 RTC 时间读写，对外使用 `DateTime` 结构。

## 参数含义

- `year`：完整年份，例如 2026。
- `month/day`：日期。
- `weekday`：星期，可直接使用 HAL 的 `RTC_WEEKDAY_x`。
- `hour/minute/second`：24 小时时间。

## 使用模式

初始化 RTC 后创建 `RtcClock rtc(hrtc)`。使用 `set_datetime()` 设置时间，使用 `get_datetime()` 读取时间。HAL 要求读取时间后再读取日期，本类已经按该顺序处理。

## CubeMX 配置

启用 RTC，选择 LSE 或 LSI 时钟源，按需求开启备份域。若需要掉电保持，需要外接 VBAT。
