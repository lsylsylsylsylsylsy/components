# I2S BSP

`I2sBus` 封装音频或数字麦克风 I2S 收发。

## 参数含义

- `tx_buffer`、`rx_buffer`：I2S 数据缓冲区。
- `tx_length`、`rx_length`：传输长度，单位遵循 HAL I2S API。
- `tx_mode`、`rx_mode`：阻塞、中断或 DMA。
- `timeout_ms`：阻塞超时。
- 回调：用于 DMA 或中断完成通知。

## 使用模式

音频流建议使用 DMA 循环模式；短数据调试可使用阻塞模式。

## CubeMX 配置

启用 I2S，配置主从模式、采样率、数据格式和 MCLK。DMA 模式需要配置 TX/RX DMA，并按音频缓冲长度设置中断优先级。
