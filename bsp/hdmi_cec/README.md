# HDMI_CEC BSP 使用说明

`HdmiCecBus` 封装 STM32 HDMI-CEC 外设，用于 HDMI 设备之间的控制消息通信。

## CubeMX 配置

- 启用 `CEC` 或 `HDMI_CEC` 外设。
- 配置 CEC 引脚为对应复用功能，按硬件参考设计连接 HDMI CEC 线。
- 开启 CEC 中断，接收完成和发送完成依赖 HAL 回调分发。
- 工程需要生成 `cec.h` 或 `hdmi_cec.h`。

## 配置参数

- `own_address`：本机 CEC 逻辑地址，由应用层根据设备类型和地址分配流程决定。
- `rx_buffer`：接收帧缓冲区。
- `rx_capacity`：接收缓冲区容量。
- `timeout_ms`：阻塞发送超时时间。
- `tx_callback`：发送完成回调。
- `rx_callback`：接收完成回调，参数中会给出接收缓冲区和实际长度。
- `error_callback`：CEC 错误回调。

## 使用方式

```cpp
std::uint8_t cec_rx[16];

bsp::HdmiCecBus::Config config{
    .own_address = 1U,
    .rx_buffer = cec_rx,
    .rx_capacity = sizeof(cec_rx),
    .timeout_ms = 100U,
};

bsp::HdmiCecBus cec(hcec);
cec.init(config);

const std::uint8_t payload[] = {0x44U, 0x41U};
cec.transmit(1U, 0U, payload, sizeof(payload), true);
```
