# ADC DMA BSP

`AdcDma` 管理 TIM 触发 ADC 并通过 DMA 写入缓冲区。

## 参数含义

- `buffer`：DMA 写入的 `uint32_t` 缓冲区。
- `length`：采样点数。
- `trigger_timer`：触发 ADC 的 TIM，可为空。
- `start_timer`：启动 ADC DMA 时是否同时启动 TIM。
- `circular`：期望 DMA 循环模式；实际循环/普通模式由 CubeMX DMA 配置决定。
- `half_callback`、`complete_callback`、`error_callback`：DMA 半满、全满和错误回调。

## 使用模式

单次采样使用普通 DMA，完成后在 `complete_callback` 处理数据。连续采样使用 Circular DMA，并在半满/全满回调中分块处理。

## CubeMX 配置

ADC 配置 External Trigger Source 为对应 TIM TRGO，DMA Continuous Request 按需求打开。TIM 配置 Update Event 作为 TRGO，频率决定采样率。DMA 数据宽度建议 Word，缓冲区长度与 `length` 一致。
