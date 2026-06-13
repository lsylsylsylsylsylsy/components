# SAI BSP 使用说明

`SaiBus` 封装 STM32 SAI 外设，用于音频 codec、数字麦克风、TDM、多声道音频输入输出等场景。

## CubeMX 配置

- 启用 `SAI` 外设，并选择 Block A / Block B 的 Master 或 Slave 模式。
- 根据 codec 或麦克风配置采样率、数据位宽、Frame Sync、Slot 数量和时钟源。
- 若使用 DMA，给 SAI TX/RX 配置 DMA 通道，并打开对应 DMA 中断。
- 若使用中断模式，开启 SAI 全局中断。
- 工程需要生成 `sai.h`。

## 配置参数

- `tx_buffer` / `tx_length`：发送缓冲区和长度。
- `rx_buffer` / `rx_length`：接收缓冲区和长度。
- `tx_mode` / `rx_mode`：可选 `blocking`、`interrupt`、`dma`。
- `timeout_ms`：阻塞收发超时时间。
- `tx_callback` / `rx_callback`：中断或 DMA 完成回调。
- `error_callback`：HAL 错误回调。

## 使用方式

```cpp
std::uint8_t audio_tx[1024];
std::uint8_t audio_rx[1024];

bsp::SaiBus::Config config{
    .tx_buffer = audio_tx,
    .tx_length = sizeof(audio_tx),
    .rx_buffer = audio_rx,
    .rx_length = sizeof(audio_rx),
    .tx_mode = bsp::TransferMode::dma,
    .rx_mode = bsp::TransferMode::dma,
    .timeout_ms = 100U,
};

bsp::SaiBus sai(hsai_BlockA1);
sai.init(config);
sai.transmit();
```
