# USB CDC BSP

`UsbCdcPort` 封装 USB CDC 虚拟串口发送与接收分发。

## 参数含义

- `rx_buffer`、`rx_capacity`：CDC 接收缓冲区。
- `rx_callback`：收到 USB CDC 数据后的用户回调。
- `tx_timeout_ms`：发送忙等待超时。

## 使用模式

发送调试信息或上位机协议时调用 `transmit()`。接收数据应在 `USBD_CDC_ReceivePacket` 对应回调中交给 BSP 分发。

## CubeMX 配置

Middleware 选择 USB_DEVICE，Class For FS IP 选择 Communication Device Class。时钟需满足 USB 48MHz 要求，生成 `usb_device.h` 和 CDC 相关文件。
