# I2C BSP

`I2cBus` 封装 STM32 I2C 主机通信，支持阻塞、中断和 DMA 传输。

## 参数含义

- `device_address`：HAL 使用的 8 位设备地址。
- `tx_buffer`、`tx_length`：默认发送缓冲区和长度。
- `rx_buffer`、`rx_length`：默认接收缓冲区和长度。
- `tx_mode`、`rx_mode`：`blocking`、`interrupt`、`dma`。
- `timeout_ms`：阻塞模式超时。
- `tx_callback`、`rx_callback`、`error_callback`：异步完成或错误回调。

## 使用模式

配置式传输：先 `init(config)`，再调用 `transmit()` 或 `receive()`。

短调用：设备驱动可直接调用 `master_transmit(address, data, length)` 或 `master_receive(...)`，适合 LCD 背包、寄存器初始化等小包通信。

寄存器访问：使用 `mem_write()` 和 `mem_read()`。

## CubeMX 配置

启用 I2C，配置时钟速度、地址模式和 GPIO 开漏上拉。中断模式需要打开 I2C event/error 中断，DMA 模式需要配置 TX/RX DMA 通道。
