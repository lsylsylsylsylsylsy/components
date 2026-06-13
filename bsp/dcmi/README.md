# DCMI BSP

`DcmiCamera` 封装 STM32 DCMI 摄像头采集，支持 Snapshot 和 Continuous DMA 模式。

## 参数含义

- `frame_callback`：一帧 DMA 采集完成后调用。
- `line_callback`：行事件回调，需要 CubeMX/HAL 对应中断支持。
- `vsync_callback`：VSync 事件回调。
- `error_callback`：DCMI 错误回调。
- `start_dma(buffer, word_length, continuous)`：启动 DMA 采集，`word_length` 单位为 32 位 word。

## CubeMX 配置

启用 DCMI，配置同步极性、数据宽度和 DMA。摄像头 SCCB/I2C 配置通常由设备层独立完成，DCMI 只负责像素并口采集。
