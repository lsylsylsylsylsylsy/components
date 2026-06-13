# UART BSP

`UartPort` 封装串口收发，保留对象指针列表，可在 HAL 回调中按句柄分发接收数据。

## 参数含义

- `tx_buffer`、`tx_length`：默认发送缓冲区和长度。
- `rx_buffer`、`rx_length`：默认接收缓冲区和长度。
- `tx_mode`、`rx_mode`：阻塞、中断或 DMA。
- `timeout_ms`：阻塞超时。
- `tx_callback`、`rx_callback`、`error_callback`：发送完成、接收完成和错误回调。

## 使用模式

阻塞模式用于调试打印和短命令；中断模式用于定长帧；DMA 模式适合高速串口或空闲中断配合环形缓冲。

## CubeMX 配置

启用 USART/UART，设置波特率、数据位、校验和停止位。中断模式打开 global interrupt，DMA 模式配置 TX/RX DMA。
