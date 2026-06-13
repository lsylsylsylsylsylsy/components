# CAN/FDCAN BSP

`CanBus` 同时支持 Classic CAN 和 FDCAN。编译时若能找到 `fdcan.h` 则使用 FDCAN HAL，若只能找到 `can.h` 则使用 Classic CAN HAL。

## 关键参数

- `tx_frame`、`rx_frame`：对象内部默认发送帧和最近接收帧。
- `tx_mode`：`blocking` 会等待发送完成，`interrupt` 只提交发送请求，`dma` 当前不支持。
- `rx_mode`：`blocking` 手动调用 `receive()`，`interrupt` 在 HAL RX 回调中自动取帧并调用 `rx_callback`。
- `rx_fifo`：选择 FIFO0 或 FIFO1。
- `configure_accept_all_filter`：Classic CAN 下自动配置全接收过滤器；FDCAN 下建议在 CubeMX 或用户初始化代码中配置过滤器。
- `rx_callback`、`tx_mailbox_callback`、`error_callback`：中断分发后的用户回调。

## 使用模式

阻塞发送：

```cpp
bsp::CanBus can(hcan1);
bsp::CanBus::Config cfg{};
cfg.tx_frame.id = 0x201;
cfg.tx_frame.dlc = 8;
can.init(cfg);
can.transmit();
```

中断接收：把 `rx_mode` 设为 `bsp::TransferMode::interrupt` 并填写 `rx_callback`。HAL 的 RX FIFO 回调会通过对象指针列表查找 `CanBus`，再逐帧发放数据。

## CubeMX 配置

Classic CAN：启用 CAN 外设，配置波特率、过滤器数量和 RX FIFO 中断，生成 `can.h`。

FDCAN：启用 FDCAN 外设，配置 bit timing、Message RAM、标准/扩展过滤器，打开 RX FIFO new message 中断，生成 `fdcan.h`。当前发送使用 Classic CAN 帧格式，DLC 限制为 0 到 8。
