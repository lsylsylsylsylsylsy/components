# SPI BSP

`SpiBus` 封装 STM32 SPI 收发，适合 IMU、Flash、显示屏等设备。

## 参数含义

- `tx_buffer`、`tx_length`：发送缓冲区和长度。
- `rx_buffer`、`rx_length`：接收缓冲区和长度。
- `tx_mode`、`rx_mode`：阻塞、中断或 DMA。
- `timeout_ms`：阻塞超时。
- `tx_callback`、`rx_callback`、`error_callback`：异步回调。

## 使用模式

阻塞模式适合初始化寄存器和短包通信；中断/DMA 适合持续采样或大块数据。片选 CS 建议由设备层持有 `bsp::GpioPin` 控制。

## CubeMX 配置

启用 SPI Master，配置 CPOL/CPHA、数据宽度、NSS 为 Software。中断模式打开 SPI global interrupt，DMA 模式配置 TX/RX DMA。
